#pragma once
#include <string>
#include <vector>
#include <chrono>
#include "TableStore.h"
#include "BufferManager.h"

// ═══════════════════════════════════════════════════════════════════════
//  QueryResult  –  returned by every query execution
// ═══════════════════════════════════════════════════════════════════════
struct QueryResult {
    std::string queryType;       // "SELECTION" or "JOIN"
    int         rowsScanned  = 0;
    int         rowsReturned = 0;

    // Buffer metrics snapshot after the query
    int         bufferHits   = 0;
    int         bufferMisses = 0;
    int         diskReads    = 0;
    int         diskWrites   = 0;
    int         evictions    = 0;
    double      durationMs   = 0.0;  // wall-clock time (ms)

    double hitRatio()  const {
        int t = bufferHits + bufferMisses;
        return t == 0 ? 0.0 : 100.0 * bufferHits / t;
    }
    int totalIO() const { return diskReads + diskWrites; }

    void print()  const;
    void exportCSV(const std::string& filepath,
                   const std::string& policy,
                   int                bufferSize,
                   int                numRows = 0) const;
};

// ═══════════════════════════════════════════════════════════════════════
//  QueryExecutor
//  All queries run through the supplied BufferManager so that every
//  page access is counted, cached, and evicted according to the policy.
// ═══════════════════════════════════════════════════════════════════════
class QueryExecutor {
public:
    QueryExecutor(BufferManager& bm, const DiskStore& disk);

    // ── SELECT * FROM Students WHERE gpa >= minGpa ───────────────────
    //  Access pattern: sequential scan of all Students pages (page 0 … N)
    QueryResult selectionQuery(float minGpa = 3.0f);

    // ── SELECT s.name, c.title, e.grade                              ─
    //    FROM Students s                                               ─
    //    JOIN Enrollments e ON s.student_id = e.student_id            ─
    //    JOIN Courses     c ON e.course_id  = c.course_id             ─
    //                                                                  ─
    //  Algorithm: Classic Page-Oriented Nested-Loop Join               ─
    //    for each page P_s  in Students:          (outer loop)         ─
    //      pin P_s                                                      ─
    //      for each page P_e in Enrollments:      (inner loop)         ─
    //        fetch P_e                                                  ─
    //        for each row in P_e that matches student_id in P_s:       ─
    //          fetch Courses page (tiny table – usually stays cached)  ─
    //          emit result row                                          ─
    //        unpin P_e                                                  ─
    //      unpin P_s                                                    ─
    QueryResult joinQuery();

private:
    BufferManager& bm_;
    const DiskStore& disk_;

    QueryResult snapshotMetrics(const std::string& type,
                                int scanned, int returned) const;
};