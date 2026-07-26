#pragma once
#include <vector>
#include <unordered_map>
#include <memory>
#include <string>
#include "Page.h"
#include "ReplacementPolicies.h"

// ─────────────────────────────────────────────
//  Metrics  –  collected per benchmark run
// ─────────────────────────────────────────────
struct BenchmarkMetrics {
    int     bufferHits   = 0;
    int     bufferMisses = 0;
    int     diskReads    = 0;
    int     diskWrites   = 0;
    int     evictions    = 0;

    int     totalIO()    const { return diskReads + diskWrites; }
    double  hitRatio()   const {
        int total = bufferHits + bufferMisses;
        return total == 0 ? 0.0 : 100.0 * bufferHits / total;
    }
    void    print()      const;
    void    exportCSV(const std::string& filepath,
                      const std::string& policyName,
                      int bufferSize)            const;
};

// ─────────────────────────────────────────────
//  BufferManager
// ─────────────────────────────────────────────
class BufferManager {
public:
    BufferManager(int numFrames, ReplacementPolicy policy);
    ~BufferManager() = default;

    // ── Page operations ──────────────────────
    // Fetch a page into the buffer pool; returns a pointer to the frame's page.
    // The page is automatically pinned on fetch.
    Page*  fetchPage(int pageId);

    // Unpin a page so it becomes eligible for eviction.
    void   unpinPage(int pageId, bool markDirty = false);

    // Force a dirty page back to "disk" (simulated).
    void   flushPage(int pageId);

    // Flush all dirty pages.
    void   flushAll();

    // Pin a page explicitly (keeps it in pool regardless of policy).
    void   pinPage(int pageId);

    // ── Accessors ────────────────────────────
    const BenchmarkMetrics& metrics()     const { return metrics_; }
    int                     numFrames()   const { return numFrames_; }
    ReplacementPolicy       policy()      const { return policy_; }

    // Attach a real page store so loadPage() copies actual row data.
    void   setDisk(const std::vector<Page>* disk) { disk_ = disk; }

    // Reset pool and metrics (for running multiple benchmarks).
    void   reset();

    // Pretty-print current frame table.
    void   dumpState() const;

private:
    int                                   numFrames_;
    ReplacementPolicy                     policy_;
    std::vector<Frame>                    frames_;
    std::unordered_map<int, int>          pageTable_;   // pageId -> frameIndex
    std::unique_ptr<IReplacementPolicy>   replacer_;
    BenchmarkMetrics                      metrics_;
    int                                   clock_;       // logical time

    // ── Internals ────────────────────────────
    int  findFreeFrame()               const;
    int  evictFrame();
    void loadPage(int pageId, int frameIndex);
    void writeToDisk(int frameIndex);

    std::unique_ptr<IReplacementPolicy> makeReplacer(ReplacementPolicy p);

    const std::vector<Page>* disk_ = nullptr;  // optional real disk
};

// Forward declare so BufferManager can accept a real disk store
// without a circular include (TableStore.h includes Page.h).
// Call setDisk() before the first fetchPage() to enable real data loading.
// If no disk is set the engine falls back to the "PAGE_N" placeholder.