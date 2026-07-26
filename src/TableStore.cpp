#include "TableStore.h"
#include <iostream>
#include <iomanip>
#include <cstring>
#include <cmath>

// ═══════════════════════════════════════════════════════════════════════
//  Helpers
// ═══════════════════════════════════════════════════════════════════════

// Pack a slice of rows into a 4 KB page using raw memcpy
template<typename Row>
void DiskStore::packPage(Page& page, int pageId,
                          const std::vector<Row>& rows,
                          int rowOffset, int rowsPerPage) {
    int count = std::min(rowsPerPage,
                         static_cast<int>(rows.size()) - rowOffset);
    if (count <= 0) return;

    page.pageId  = pageId;
    page.isDirty = false;
    std::memset(page.data, 0, sizeof(page.data));

    // Write header
    PageHeader hdr{ pageId, count };
    std::memcpy(page.data, &hdr, PAGE_HEADER_SIZE);

    // Write rows back-to-back after header
    for (int i = 0; i < count; ++i) {
        std::memcpy(page.data + PAGE_HEADER_SIZE + i * sizeof(Row),
                    &rows[rowOffset + i],
                    sizeof(Row));
    }
}

// ═══════════════════════════════════════════════════════════════════════
//  DiskStore constructor  –  builds all three tables
// ═══════════════════════════════════════════════════════════════════════
DiskStore::DiskStore() : DiskStore(500) {}

DiskStore::DiskStore(int numStudents) : numStudents_(numStudents) {
    int numCourses     = std::max(numStudents / 25, 10);
    int numEnrollments = numStudents * 2;
    int nextId = 0;
    buildStudents   (nextId, numStudents);
    buildCourses    (nextId, numCourses);
    buildEnrollments(nextId, numEnrollments, numStudents, numCourses);
}

// ── Students ─────────────────────────────────────────────────────────
//  500 rows · 28 bytes/row · (4096-8)/28 = 146 rows/page → 4 pages
void DiskStore::buildStudents(int& nextPageId, int TOTAL_ROWS) {
    constexpr int ROW_SIZE      = sizeof(StudentRow);
    constexpr int ROWS_PER_PAGE = PAGE_DATA_SIZE / ROW_SIZE;  // 146
    const int     NUM_PAGES     = (TOTAL_ROWS + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE;

    // Synthesise rows
    std::vector<StudentRow> rows;
    rows.reserve(TOTAL_ROWS);
    const char* names[] = {
        "Alice","Bob","Charlie","Diana","Eve","Frank","Grace","Hank",
        "Iris","Jake","Kara","Leo","Mia","Nate","Olivia","Paul"
    };
    for (int i = 0; i < TOTAL_ROWS; ++i) {
        StudentRow r{};
        r.student_id = i + 1;
        std::snprintf(r.name, sizeof(r.name), "%s_%d",
                      names[i % 16], i / 16 + 1);
        // GPA 2.0 – 4.0, spread to make WHERE gpa>=3.0 filter ~half
        r.gpa = 2.0f + static_cast<float>(i % 200) / 100.0f;
        rows.push_back(r);
    }

    int firstPage = nextPageId;
    for (int p = 0; p < NUM_PAGES; ++p) {
        pages_.emplace_back();
        packPage(pages_.back(), nextPageId++, rows, p * ROWS_PER_PAGE, ROWS_PER_PAGE);
    }

    students_ = { "Students", firstPage, NUM_PAGES, ROW_SIZE,
                  ROWS_PER_PAGE, TOTAL_ROWS };
}

// ── Courses ───────────────────────────────────────────────────────────
//  20 rows · 28 bytes/row → 1 page
void DiskStore::buildCourses(int& nextPageId, int TOTAL_ROWS) {
    constexpr int ROW_SIZE      = sizeof(CourseRow);
    constexpr int ROWS_PER_PAGE = PAGE_DATA_SIZE / ROW_SIZE;
    const int     NUM_PAGES     = (TOTAL_ROWS + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE;

    const char* titles[] = {
        "DBMS","OS","Networks","Algorithms","AI","CompArch",
        "SoftEng","Compilers","LinAlgebra","Calculus",
        "Physics","Chemistry","Statistics","HCI","Security",
        "CloudComp","MachineLrn","DataMining","Graphics","Robotics"
    };
    std::vector<CourseRow> rows;
    for (int i = 0; i < TOTAL_ROWS; ++i) {
        CourseRow r{};
        r.course_id = i + 1;
        std::snprintf(r.title, sizeof(r.title), "%s_%d", titles[i % 20], i / 20 + 1);
        r.credits = 2 + (i % 3);
        rows.push_back(r);
    }

    int firstPage = nextPageId;
    for (int p = 0; p < NUM_PAGES; ++p) {
        pages_.emplace_back();
        packPage(pages_.back(), nextPageId++, rows, p * ROWS_PER_PAGE, ROWS_PER_PAGE);
    }

    courses_ = { "Courses", firstPage, NUM_PAGES, ROW_SIZE,
                 ROWS_PER_PAGE, TOTAL_ROWS };
}

// ── Enrollments ───────────────────────────────────────────────────────
//  1000 rows · 16 bytes/row · (4096-8)/16 = 255 rows/page → 4 pages
void DiskStore::buildEnrollments(int& nextPageId, int TOTAL_ROWS, int numStudents, int numCourses) {
    constexpr int ROW_SIZE      = sizeof(EnrollmentRow);
    constexpr int ROWS_PER_PAGE = PAGE_DATA_SIZE / ROW_SIZE;  // 255
    const int     NUM_PAGES     = (TOTAL_ROWS + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE;

    const char grades[] = {'A','B','C','D','F'};
    std::vector<EnrollmentRow> rows;
    for (int i = 0; i < TOTAL_ROWS; ++i) {
        EnrollmentRow r{};
        r.enroll_id  = i + 1;
        r.student_id = (i % numStudents) + 1;
        r.course_id  = (i % numCourses)  + 1;
        r.grade      = grades[i % 5];
        rows.push_back(r);
    }

    int firstPage = nextPageId;
    for (int p = 0; p < NUM_PAGES; ++p) {
        pages_.emplace_back();
        packPage(pages_.back(), nextPageId++, rows, p * ROWS_PER_PAGE, ROWS_PER_PAGE);
    }

    enrollments_ = { "Enrollments", firstPage, NUM_PAGES, ROW_SIZE,
                     ROWS_PER_PAGE, TOTAL_ROWS };
}

// ═══════════════════════════════════════════════════════════════════════
//  Row deserialisers  –  read typed rows out of a fetched page
// ═══════════════════════════════════════════════════════════════════════
std::vector<StudentRow> DiskStore::readStudents(const Page& p) const {
    PageHeader hdr;
    std::memcpy(&hdr, p.data, PAGE_HEADER_SIZE);
    std::vector<StudentRow> out(hdr.numRows);
    for (int i = 0; i < hdr.numRows; ++i)
        std::memcpy(&out[i],
                    p.data + PAGE_HEADER_SIZE + i * sizeof(StudentRow),
                    sizeof(StudentRow));
    return out;
}

std::vector<CourseRow> DiskStore::readCourses(const Page& p) const {
    PageHeader hdr;
    std::memcpy(&hdr, p.data, PAGE_HEADER_SIZE);
    std::vector<CourseRow> out(hdr.numRows);
    for (int i = 0; i < hdr.numRows; ++i)
        std::memcpy(&out[i],
                    p.data + PAGE_HEADER_SIZE + i * sizeof(CourseRow),
                    sizeof(CourseRow));
    return out;
}

std::vector<EnrollmentRow> DiskStore::readEnrollments(const Page& p) const {
    PageHeader hdr;
    std::memcpy(&hdr, p.data, PAGE_HEADER_SIZE);
    std::vector<EnrollmentRow> out(hdr.numRows);
    for (int i = 0; i < hdr.numRows; ++i)
        std::memcpy(&out[i],
                    p.data + PAGE_HEADER_SIZE + i * sizeof(EnrollmentRow),
                    sizeof(EnrollmentRow));
    return out;
}

// ═══════════════════════════════════════════════════════════════════════
//  printSchema
// ═══════════════════════════════════════════════════════════════════════
void DiskStore::printSchema() const {
    auto& s = students_;
    auto& c = courses_;
    auto& e = enrollments_;

    std::cout << "\n┌────────────────────────────────────────────────────────┐\n";
    std::cout <<   "│                    Database Schema                     │\n";
    std::cout <<   "├──────────────┬───────────┬─────────────┬──────────────┤\n";
    std::cout <<   "│ Table        │ Rows      │ Pages       │ Page IDs     │\n";
    std::cout <<   "├──────────────┼───────────┼─────────────┼──────────────┤\n";
    std::cout << "│ " << std::setw(12) << std::left << s.name
              << " │ " << std::setw(9)  << s.totalRows
              << " │ " << std::setw(11) << s.numPages
              << " │ " << s.firstPageId << "–"
              << (s.firstPageId + s.numPages - 1) << std::setw(8) << " " << "│\n";
    std::cout << "│ " << std::setw(12) << std::left << c.name
              << " │ " << std::setw(9)  << c.totalRows
              << " │ " << std::setw(11) << c.numPages
              << " │ " << c.firstPageId << "–"
              << (c.firstPageId + c.numPages - 1) << std::setw(8) << " " << "│\n";
    std::cout << "│ " << std::setw(12) << std::left << e.name
              << " │ " << std::setw(9)  << e.totalRows
              << " │ " << std::setw(11) << e.numPages
              << " │ " << e.firstPageId << "–"
              << (e.firstPageId + e.numPages - 1) << std::setw(8) << " " << "│\n";
    std::cout <<   "└──────────────┴───────────┴─────────────┴──────────────┘\n";
    std::cout << "  Total pages on disk: " << pages_.size() << "\n\n";
}