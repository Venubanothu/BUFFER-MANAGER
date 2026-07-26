#pragma once
#include <vector>
#include <string>
#include <cstring>
#include <cstdlib>
#include "Page.h"

// ═══════════════════════════════════════════════════════════════════════
//  Row Definitions
//  All structs are packed to match exactly what is written into page data.
// ═══════════════════════════════════════════════════════════════════════

struct StudentRow {
    int   student_id;       //  4 bytes
    char  name[20];         // 20 bytes
    float gpa;              //  4 bytes
};                          // = 28 bytes total

struct CourseRow {
    int   course_id;        //  4 bytes
    char  title[20];        // 20 bytes
    int   credits;          //  4 bytes
};                          // = 28 bytes total

struct EnrollmentRow {
    int   enroll_id;        //  4 bytes
    int   student_id;       //  4 bytes
    int   course_id;        //  4 bytes
    char  grade;            //  1 byte
    char  pad[3];           //  3 bytes padding
};                          // = 16 bytes total

// ═══════════════════════════════════════════════════════════════════════
//  Page Header  –  first 8 bytes of every data page
// ═══════════════════════════════════════════════════════════════════════
struct PageHeader {
    int pageId;
    int numRows;
};

static constexpr int PAGE_HEADER_SIZE = sizeof(PageHeader);   // 8 bytes
static constexpr int PAGE_DATA_SIZE   = 4096 - PAGE_HEADER_SIZE;

// ═══════════════════════════════════════════════════════════════════════
//  TableDescriptor  –  metadata about a table's layout on "disk"
// ═══════════════════════════════════════════════════════════════════════
struct TableDescriptor {
    std::string name;
    int         firstPageId;  // index of first page in the DiskStore
    int         numPages;
    int         rowSize;
    int         rowsPerPage;
    int         totalRows;
};

// ═══════════════════════════════════════════════════════════════════════
//  DiskStore  –  simulated disk holding all table pages
//
//  Page layout on disk:
//    bytes 0–3  : PageHeader.pageId   (int)
//    bytes 4–7  : PageHeader.numRows  (int)
//    bytes 8–N  : packed row data
// ═══════════════════════════════════════════════════════════════════════
class DiskStore {
public:
    DiskStore();                          // default: 500 students
    explicit DiskStore(int numStudents);  // configurable dataset size

    // ── Accessors ────────────────────────────
    const std::vector<Page>& pages()           const { return pages_; }
    const TableDescriptor&   students()        const { return students_; }
    const TableDescriptor&   courses()         const { return courses_; }
    const TableDescriptor&   enrollments()     const { return enrollments_; }

    // Read typed rows from an already-fetched page
    std::vector<StudentRow>    readStudents   (const Page& p) const;
    std::vector<CourseRow>     readCourses    (const Page& p) const;
    std::vector<EnrollmentRow> readEnrollments(const Page& p) const;

    // Summary
    void printSchema() const;

    int totalStudentRows() const { return numStudents_; }

private:
    int                numStudents_ = 500;
    std::vector<Page>  pages_;
    TableDescriptor    students_;
    TableDescriptor    courses_;
    TableDescriptor    enrollments_;

    void buildStudents   (int& nextPageId, int numRows);
    void buildCourses    (int& nextPageId, int numRows);
    void buildEnrollments(int& nextPageId, int numRows, int numStudents, int numCourses);

    template<typename Row>
    void packPage(Page& page, int pageId,
                  const std::vector<Row>& rows,
                  int rowOffset, int rowsPerPage);
};