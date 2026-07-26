/*
 * sqlite_runner.c
 * ────────────────────────────────────────────────────────────
 * Baseline simulation using the SQLite C library.
 *
 * Creates tables (Students, Courses, Enrollments), inserts synthetic
 * rows for multiple dataset sizes, then runs SELECTION and JOIN queries
 * collecting cache metrics via sqlite3_db_status().
 *
 * Compile:
 *   make sqlite   (from project root — auto-downloads SQLite amalgamation)
 *
 * Run:
 *   ./sqlite_runner [output_csv]
 * ────────────────────────────────────────────────────────────
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "sqlite3.h"

#define DB_PATH "test.db"

/* ─── helpers ─────────────────────────────────────────────── */
static void check(int rc, sqlite3* db, const char* ctx) {
    if (rc != SQLITE_OK && rc != SQLITE_DONE && rc != SQLITE_ROW) {
        fprintf(stderr, "[ERROR] %s: %s\n", ctx, sqlite3_errmsg(db));
        sqlite3_close(db);
        exit(EXIT_FAILURE);
    }
}

static double elapsed_ms(struct timespec start, struct timespec end) {
    return (end.tv_sec  - start.tv_sec)  * 1000.0 +
           (end.tv_nsec - start.tv_nsec) / 1e6;
}

/* ─── schema ──────────────────────────────────────────────── */
static const char* DDL =
    "CREATE TABLE Students ("
    "  student_id INTEGER PRIMARY KEY,"
    "  name       TEXT,"
    "  gpa        REAL"
    ");"
    "CREATE TABLE Courses ("
    "  course_id  INTEGER PRIMARY KEY,"
    "  title      TEXT,"
    "  credits    INTEGER"
    ");"
    "CREATE TABLE Enrollments ("
    "  enroll_id  INTEGER PRIMARY KEY,"
    "  student_id INTEGER,"
    "  course_id  INTEGER,"
    "  grade      TEXT,"
    "  FOREIGN KEY(student_id) REFERENCES Students(student_id),"
    "  FOREIGN KEY(course_id)  REFERENCES Courses(course_id)"
    ");";

/* ─── data insertion ──────────────────────────────────────── */
static void insert_data(sqlite3* db, int num_students) {
    int num_courses     = num_students / 25 > 10 ? num_students / 25 : 10;
    int num_enrollments = num_students * 2;

    sqlite3_exec(db, "BEGIN TRANSACTION;", NULL, NULL, NULL);

    char sql[256];
    for (int i = 1; i <= num_students; ++i) {
        double gpa = 2.0 + (rand() % 200) / 100.0;
        snprintf(sql, sizeof(sql),
                 "INSERT INTO Students VALUES(%d,'Student_%d',%.2f);",
                 i, i, gpa);
        sqlite3_exec(db, sql, NULL, NULL, NULL);
    }

    for (int i = 1; i <= num_courses; ++i) {
        int credits = 2 + (i % 3);
        snprintf(sql, sizeof(sql),
                 "INSERT INTO Courses VALUES(%d,'Course_%d',%d);",
                 i, i, credits);
        sqlite3_exec(db, sql, NULL, NULL, NULL);
    }

    for (int i = 1; i <= num_enrollments; ++i) {
        int sid = (rand() % num_students) + 1;
        int cid = (rand() % num_courses) + 1;
        const char* grades[] = {"A","B","C","D","F"};
        const char* grade = grades[rand() % 5];
        snprintf(sql, sizeof(sql),
                 "INSERT INTO Enrollments VALUES(%d,%d,%d,'%s');",
                 i, sid, cid, grade);
        sqlite3_exec(db, sql, NULL, NULL, NULL);
    }

    sqlite3_exec(db, "COMMIT;", NULL, NULL, NULL);
}

/* ─── cache metrics via sqlite3_db_status() ───────────────── */
typedef struct {
    int cache_hits;
    int cache_misses;
    int cache_writes;
} CacheStats;

static CacheStats get_cache_stats(sqlite3* db) {
    CacheStats s = {0, 0, 0};
    int cur, hi;
    sqlite3_db_status(db, SQLITE_DBSTATUS_CACHE_HIT,   &cur, &hi, 0);
    s.cache_hits   = cur;
    sqlite3_db_status(db, SQLITE_DBSTATUS_CACHE_MISS,  &cur, &hi, 0);
    s.cache_misses = cur;
    sqlite3_db_status(db, SQLITE_DBSTATUS_CACHE_WRITE, &cur, &hi, 0);
    s.cache_writes = cur;
    return s;
}

static void reset_cache_stats(sqlite3* db) {
    int cur, hi;
    sqlite3_db_status(db, SQLITE_DBSTATUS_CACHE_HIT,   &cur, &hi, 1);
    sqlite3_db_status(db, SQLITE_DBSTATUS_CACHE_MISS,  &cur, &hi, 1);
    sqlite3_db_status(db, SQLITE_DBSTATUS_CACHE_WRITE, &cur, &hi, 1);
}

/* ─── benchmark a query ───────────────────────────────────── */
typedef struct {
    long       row_count;
    double     duration_ms;
    int        cache_hits;
    int        cache_misses;
    int        cache_writes;
    int        total_io;
    double     hit_ratio;
} QueryResult;

static QueryResult run_query(sqlite3* db, const char* sql) {
    QueryResult qr;
    memset(&qr, 0, sizeof(qr));

    reset_cache_stats(db);

    sqlite3_stmt* stmt;
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);

    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    check(rc, db, "prepare");

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW)
        ++qr.row_count;

    sqlite3_finalize(stmt);
    clock_gettime(CLOCK_MONOTONIC, &t1);

    qr.duration_ms = elapsed_ms(t0, t1);

    CacheStats after = get_cache_stats(db);
    qr.cache_hits   = after.cache_hits;
    qr.cache_misses = after.cache_misses;
    qr.cache_writes = after.cache_writes;
    qr.total_io     = qr.cache_misses + qr.cache_writes;

    int total = qr.cache_hits + qr.cache_misses;
    qr.hit_ratio = total > 0 ? 100.0 * qr.cache_hits / total : 0.0;

    return qr;
}

/* ─── main ────────────────────────────────────────────────── */
static void mkdir_p(const char* path) {
    char tmp[512];
    snprintf(tmp, sizeof(tmp), "%s", path);
    for (char* p = tmp + 1; *p; ++p) {
        if (*p == '/') {
            *p = '\0';
            mkdir(tmp, 0755);
            *p = '/';
        }
    }
    mkdir(tmp, 0755);
}

int main(int argc, char* argv[]) {
    const char* out = (argc > 1) ? argv[1] : "data/results/sqlite_baseline.csv";

    srand((unsigned)time(NULL));

    /* Dataset sizes matching the C++ buffer manager */
    int dataset_sizes[] = { 100, 500, 1000, 2000, 5000 };
    int num_sizes = sizeof(dataset_sizes) / sizeof(dataset_sizes[0]);

    const char* selection_sql = "SELECT * FROM Students WHERE gpa >= 3.5;";
    const char* join_sql =
        "SELECT s.name, c.title, e.grade "
        "FROM   Students s "
        "JOIN   Enrollments e ON s.student_id = e.student_id "
        "JOIN   Courses c     ON e.course_id  = c.course_id "
        "WHERE  c.credits >= 3;";

    /* Ensure output dir exists */
    {
        char dir[512];
        snprintf(dir, sizeof(dir), "%s", out);
        char *slash = strrchr(dir, '/');
        if (slash) { *slash = '\0'; mkdir_p(dir); }
    }

    FILE* fp = fopen(out, "w");
    if (!fp) {
        fprintf(stderr, "[ERROR] Cannot open %s for writing\n", out);
        return 1;
    }
    fprintf(fp, "num_rows,query_type,rows_returned,"
                "cache_hits,cache_misses,cache_writes,"
                "hit_ratio,total_io,duration_ms\n");

    for (int s = 0; s < num_sizes; ++s) {
        int num_students = dataset_sizes[s];

        printf("\n========================================\n");
        printf("  Dataset: %d students\n", num_students);
        printf("========================================\n");

        /* Fresh DB for each dataset size on disk */
        remove(DB_PATH); // ensure fresh file
        sqlite3* db = NULL;
        int rc = sqlite3_open(DB_PATH, &db);
        check(rc, db, "open");

        sqlite3_exec(db, "PRAGMA cache_size = 16;",  NULL, NULL, NULL);
        sqlite3_exec(db, "PRAGMA page_size  = 4096;", NULL, NULL, NULL);

        printf("  Creating schema and inserting data...\n");
        rc = sqlite3_exec(db, DDL, NULL, NULL, NULL);
        check(rc, db, "DDL");
        insert_data(db, num_students);

        /* CLOSE and RECONNECT to create a completely COLD cache, just like our simulator */
        sqlite3_close(db);
        rc = sqlite3_open(DB_PATH, &db);
        check(rc, db, "reopen");
        sqlite3_exec(db, "PRAGMA cache_size = 16;",  NULL, NULL, NULL);
        sqlite3_exec(db, "PRAGMA page_size  = 4096;", NULL, NULL, NULL);

        /* SELECTION */
        printf("  Running SELECTION...\n");
        QueryResult sel = run_query(db, selection_sql);
        printf("    rows=%ld  hits=%d  misses=%d  hit%%=%.1f  io=%d  time=%.3fms\n",
               sel.row_count, sel.cache_hits, sel.cache_misses,
               sel.hit_ratio, sel.total_io, sel.duration_ms);

        fprintf(fp, "%d,SELECTION,%ld,%d,%d,%d,%.1f,%d,%.3f\n",
                num_students, sel.row_count,
                sel.cache_hits, sel.cache_misses, sel.cache_writes,
                sel.hit_ratio, sel.total_io, sel.duration_ms);

        /* JOIN */
        printf("  Running JOIN...\n");
        QueryResult jn = run_query(db, join_sql);
        printf("    rows=%ld  hits=%d  misses=%d  hit%%=%.1f  io=%d  time=%.3fms\n",
               jn.row_count, jn.cache_hits, jn.cache_misses,
               jn.hit_ratio, jn.total_io, jn.duration_ms);

        fprintf(fp, "%d,JOIN,%ld,%d,%d,%d,%.1f,%d,%.3f\n",
                num_students, jn.row_count,
                jn.cache_hits, jn.cache_misses, jn.cache_writes,
                jn.hit_ratio, jn.total_io, jn.duration_ms);

        sqlite3_close(db);
        remove(DB_PATH); // cleanup disk
    }

    fclose(fp);
    printf("\n✓ Results written to: %s\n", out);
    return 0;
}