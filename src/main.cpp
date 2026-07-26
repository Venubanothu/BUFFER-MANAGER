#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <filesystem>

#include "BufferManager.h"
#include "TableStore.h"
#include "QueryExecutor.h"

namespace fs = std::filesystem;

void runQueries(const DiskStore&  disk,
                int               bufferSize,
                ReplacementPolicy policy,
                const std::string& outputPath,
                int               numRows) {

    std::string pname = policyName(policy);

    // ── SELECTION query ──────────────────────
    {
        BufferManager bm(bufferSize, policy);
        bm.setDisk(&disk.pages());
        QueryExecutor qe(bm, disk);
        QueryResult   r = qe.selectionQuery(3.0f);

        std::cout << "  [" << std::setw(5) << pname
                  << "  buf=" << std::setw(2) << bufferSize << "]"
                  << "  SELECTION"
                  << "  rows=" << std::setw(4) << r.rowsReturned
                  << "  hits="   << std::setw(4) << r.bufferHits
                  << "  misses=" << std::setw(3) << r.bufferMisses
                  << "  io="     << std::setw(3) << r.totalIO()
                  << "  hit%="   << std::fixed << std::setprecision(1) << r.hitRatio()
                  << "  time="   << std::setprecision(3) << r.durationMs << "ms\n";

        r.exportCSV(outputPath, pname, bufferSize, numRows);
    }

    // ── JOIN query ───────────────────────────
    {
        BufferManager bm(bufferSize, policy);
        bm.setDisk(&disk.pages());
        QueryExecutor qe(bm, disk);
        QueryResult   r = qe.joinQuery();

        std::cout << "  [" << std::setw(5) << pname
                  << "  buf=" << std::setw(2) << bufferSize << "]"
                  << "  JOIN     "
                  << "  rows=" << std::setw(4) << r.rowsReturned
                  << "  hits="   << std::setw(4) << r.bufferHits
                  << "  misses=" << std::setw(3) << r.bufferMisses
                  << "  io="     << std::setw(3) << r.totalIO()
                  << "  hit%="   << std::fixed << std::setprecision(1) << r.hitRatio()
                  << "  time="   << std::setprecision(3) << r.durationMs << "ms\n";

        r.exportCSV(outputPath, pname, bufferSize, numRows);
    }
}

int main(int argc, char* argv[]) {

    std::string outputPath = "data/results/benchmark_results.csv";
    if (argc > 1) outputPath = argv[1];

    fs::create_directories(fs::path(outputPath).parent_path());
    std::remove(outputPath.c_str());

    // Dataset sizes to test (number of students)
    std::vector<int> datasetSizes = { 100, 500, 1000, 2000, 5000 };

    // Buffer sizes chosen to expose policy differences
    std::vector<int>               bufferSizes = { 4, 8, 16, 32, 64 };
    std::vector<ReplacementPolicy> policies    = {
        ReplacementPolicy::LRU,
        ReplacementPolicy::MRU,
        ReplacementPolicy::CLOCK
    };

    for (int numRows : datasetSizes) {
        std::cout << "\n" << std::string(78, '=') << "\n";
        std::cout << "  Dataset Size: " << numRows << " students"
                  << " (" << std::max(numRows/25, 10) << " courses, "
                  << numRows * 2 << " enrollments)\n";
        std::cout << std::string(78, '=') << "\n";

        DiskStore disk(numRows);
        disk.printSchema();

        std::cout << "Running benchmarks...\n";
        std::cout << std::string(78, '-') << "\n";

        for (int bs : bufferSizes) {
            std::cout << "\nBuffer Size = " << bs << " frames\n";
            for (auto pol : policies)
                runQueries(disk, bs, pol, outputPath, numRows);
        }
    }

    std::cout << std::string(78, '-') << "\n";
    std::cout << "\n✓ Results written to: " << outputPath << "\n\n";
    std::cout << "Key insight:\n";
    std::cout << "  Larger datasets create more pages, increasing buffer pressure.\n";
    std::cout << "  Policy differences become more pronounced as dataset grows.\n";
    return 0;
}