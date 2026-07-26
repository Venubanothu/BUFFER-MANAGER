#include "QueryExecutor.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <unordered_map>

// ═══════════════════════════════════════════════════════════════════════
//  QueryResult helpers
// ═══════════════════════════════════════════════════════════════════════
void QueryResult::print() const {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "  Query        : " << queryType    << "\n"
              << "  Rows Scanned : " << rowsScanned  << "\n"
              << "  Rows Returned: " << rowsReturned << "\n"
              << "  Buffer Hits  : " << bufferHits   << "\n"
              << "  Buffer Misses: " << bufferMisses << "\n"
              << "  Hit Ratio    : " << hitRatio()   << " %\n"
              << "  Disk Reads   : " << diskReads    << "\n"
              << "  Disk Writes  : " << diskWrites   << "\n"
              << "  Total Disk IO: " << totalIO()    << "\n"
              << "  Evictions    : " << evictions    << "\n"
              << "  Duration (ms): " << durationMs   << "\n";
}

void QueryResult::exportCSV(const std::string& filepath,
                             const std::string& policy,
                             int                bufferSize,
                             int                numRows) const {
    std::ifstream check(filepath);
    bool needsHeader = !check.good();
    check.close();

    std::ofstream ofs(filepath, std::ios::app);
    if (needsHeader)
        ofs << "num_rows,query_type,policy,buffer_size,rows_scanned,rows_returned,"
               "hits,misses,hit_ratio,disk_reads,disk_writes,total_io,evictions,duration_ms\n";

    ofs << numRows      << ","
        << queryType    << ","
        << policy       << ","
        << bufferSize   << ","
        << rowsScanned  << ","
        << rowsReturned << ","
        << bufferHits   << ","
        << bufferMisses << ","
        << hitRatio()   << ","
        << diskReads    << ","
        << diskWrites   << ","
        << totalIO()    << ","
        << evictions    << ","
        << std::fixed << std::setprecision(3) << durationMs << "\n";
}

// ═══════════════════════════════════════════════════════════════════════
//  Constructor
// ═══════════════════════════════════════════════════════════════════════
QueryExecutor::QueryExecutor(BufferManager& bm, const DiskStore& disk)
    : bm_(bm), disk_(disk) {}

// ─────────────────────────────────────────────
//  snapshot  –  copy current metrics after query
// ─────────────────────────────────────────────
QueryResult QueryExecutor::snapshotMetrics(const std::string& type,
                                            int scanned,
                                            int returned) const {
    const auto& m = bm_.metrics();
    QueryResult r;
    r.queryType    = type;
    r.rowsScanned  = scanned;
    r.rowsReturned = returned;
    r.bufferHits   = m.bufferHits;
    r.bufferMisses = m.bufferMisses;
    r.diskReads    = m.diskReads;
    r.diskWrites   = m.diskWrites;
    r.evictions    = m.evictions;
    return r;
}

// ═══════════════════════════════════════════════════════════════════════
//  SELECTION QUERY
//
//  SELECT student_id, name, gpa
//  FROM   Students
//  WHERE  gpa >= minGpa
//
//  Access pattern: sequential page scan
//    Page 0 → Page 1 → Page 2 → Page 3
//    Each page is fetched once, rows filtered, page unpinned.
//
//  Why this matters for buffer management:
//    Sequential scan does NOT benefit from large buffer pools —
//    each page is read once and never needed again.
//    LRU and MRU behave identically; CLOCK is equally good.
// ═══════════════════════════════════════════════════════════════════════
QueryResult QueryExecutor::selectionQuery(float minGpa) {
    const TableDescriptor& td = disk_.students();
    int scanned  = 0;
    int returned = 0;

    auto t0 = std::chrono::steady_clock::now();

    for (int p = 0; p < td.numPages; ++p) {
        int pageId = td.firstPageId + p;

        Page* pg = bm_.fetchPage(pageId);              // may cause a disk read

        std::vector<StudentRow> rows = disk_.readStudents(*pg);
        for (const auto& row : rows) {
            ++scanned;
            if (row.gpa >= minGpa) ++returned;
        }

        bm_.unpinPage(pageId, /*dirty=*/false);         // read-only query
    }

    auto t1 = std::chrono::steady_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    QueryResult r = snapshotMetrics("SELECTION", scanned, returned);
    r.durationMs = ms;
    return r;
}

// ═══════════════════════════════════════════════════════════════════════
//  JOIN QUERY  –  Page-Oriented Nested-Loop Join
//
//  SELECT s.name, c.title, e.grade
//  FROM   Students    s
//  JOIN   Enrollments e ON s.student_id = e.student_id
//  JOIN   Courses     c ON e.course_id  = c.course_id
//
//  Algorithm:
//    for each Students page  P_s  (outer loop):
//      pin P_s  ← keeps it in buffer pool for the entire inner scan
//      for each Enrollments page  P_e  (inner loop):
//        fetch P_e
//        for each row in P_e:
//          if row.student_id matches any student on P_s:
//            fetch the correct Courses page (usually stays cached)
//            emit (student.name, course.title, enrollment.grade)
//        unpin P_e
//      unpin P_s
//
//  Why this exposes policy differences:
//    With a small buffer (4 frames) and 4 Students + 4 Enrollments pages:
//      - LRU keeps the outer (Students) page alive → fewer re-reads
//      - MRU immediately evicts the outer page after use → thrashes
//      - CLOCK gives it a second chance → sits between LRU and MRU
//
//    With buffer >= 5 (fits all Enrollments + 1 Students page):
//      inner loop pages are never evicted → both policies converge
// ═══════════════════════════════════════════════════════════════════════
QueryResult QueryExecutor::joinQuery() {
    const TableDescriptor& sTd = disk_.students();
    const TableDescriptor& eTd = disk_.enrollments();
    const TableDescriptor& cTd = disk_.courses();

    int scanned  = 0;
    int returned = 0;

    // Build course page map: course_id → page ID  (courses table is tiny)
    // This is done outside the loops so we only compute it once.
    auto coursePageFor = [&](int course_id) -> int {
        // All courses fit in one page in our schema
        return cTd.firstPageId + (course_id - 1) / cTd.rowsPerPage;
    };

    auto t0 = std::chrono::steady_clock::now();

    // ── OUTER LOOP: Students pages ──────────────────────────────────
    for (int sp = 0; sp < sTd.numPages; ++sp) {
        int sPageId = sTd.firstPageId + sp;
        Page* sPg   = bm_.fetchPage(sPageId);   // pin outer page

        std::vector<StudentRow> students = disk_.readStudents(*sPg);

        // Build a quick lookup: student_id → row index for this page
        std::unordered_map<int,int> studentIdx;
        for (int i = 0; i < (int)students.size(); ++i)
            studentIdx[students[i].student_id] = i;

        // ── INNER LOOP: Enrollments pages ────────────────────────────
        for (int ep = 0; ep < eTd.numPages; ++ep) {
            int ePageId = eTd.firstPageId + ep;
            Page* ePg   = bm_.fetchPage(ePageId);

            std::vector<EnrollmentRow> enrollments = disk_.readEnrollments(*ePg);

            for (const auto& enr : enrollments) {
                ++scanned;
                auto it = studentIdx.find(enr.student_id);
                if (it == studentIdx.end()) continue;

                // Match found — now look up the Course
                int cPageId = coursePageFor(enr.course_id);
                Page* cPg   = bm_.fetchPage(cPageId);   // usually cached

                std::vector<CourseRow> courses = disk_.readCourses(*cPg);
                for (const auto& crs : courses) {
                    if (crs.course_id == enr.course_id) {
                        ++returned;
                        // result row: students[it->second].name,
                        //             crs.title, enr.grade
                        break;
                    }
                }
                bm_.unpinPage(cPageId, /*dirty=*/false);
            }

            bm_.unpinPage(ePageId, /*dirty=*/false);     // release inner page
        }

        bm_.unpinPage(sPageId, /*dirty=*/false);         // release outer page
    }

    auto t1 = std::chrono::steady_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    bm_.flushAll();

    QueryResult r = snapshotMetrics("JOIN", scanned, returned);
    r.durationMs = ms;
    return r;
}