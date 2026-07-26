#include "BufferManager.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <cassert>
#include <cstring>

// ─────────────────────────────────────────────
//  BenchmarkMetrics helpers
// ─────────────────────────────────────────────
void BenchmarkMetrics::print() const {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "  Buffer Hits   : " << bufferHits   << "\n"
              << "  Buffer Misses : " << bufferMisses  << "\n"
              << "  Hit Ratio     : " << hitRatio()    << " %\n"
              << "  Disk Reads    : " << diskReads     << "\n"
              << "  Disk Writes   : " << diskWrites    << "\n"
              << "  Total Disk I/O: " << totalIO()     << "\n"
              << "  Evictions     : " << evictions     << "\n";
}

void BenchmarkMetrics::exportCSV(const std::string& filepath,
                                  const std::string& policyName,
                                  int bufferSize) const {
    // Append a row to a shared CSV so multiple runs aggregate cleanly
    std::ifstream check(filepath);
    bool needsHeader = !check.good();
    check.close();

    std::ofstream ofs(filepath, std::ios::app);
    if (needsHeader)
        ofs << "policy,buffer_size,hits,misses,hit_ratio,disk_reads,"
               "disk_writes,total_io,evictions\n";

    ofs << policyName << ","
        << bufferSize << ","
        << bufferHits << ","
        << bufferMisses << ","
        << hitRatio() << ","
        << diskReads << ","
        << diskWrites << ","
        << totalIO() << ","
        << evictions << "\n";
}

// ─────────────────────────────────────────────
//  BufferManager  –  construction
// ─────────────────────────────────────────────
BufferManager::BufferManager(int numFrames, ReplacementPolicy policy)
    : numFrames_(numFrames),
      policy_(policy),
      frames_(numFrames),
      replacer_(makeReplacer(policy)),
      clock_(0)
{}

std::unique_ptr<IReplacementPolicy>
BufferManager::makeReplacer(ReplacementPolicy p) {
    switch (p) {
        case ReplacementPolicy::LRU:   return std::make_unique<LRUPolicy>(numFrames_);
        case ReplacementPolicy::MRU:   return std::make_unique<MRUPolicy>(numFrames_);
        case ReplacementPolicy::CLOCK: return std::make_unique<ClockPolicy>(numFrames_);
    }
    throw std::invalid_argument("Unknown replacement policy");
}

// ─────────────────────────────────────────────
//  fetchPage
// ─────────────────────────────────────────────
Page* BufferManager::fetchPage(int pageId) {
    ++clock_;

    // ── HIT ──────────────────────────────────
    auto it = pageTable_.find(pageId);
    if (it != pageTable_.end()) {
        int fi = it->second;
        ++metrics_.bufferHits;
        frames_[fi].lastUsed = clock_;
        frames_[fi].refBit   = true;          // for CLOCK
        frames_[fi].pinCount++;
        frames_[fi].isPinned = true;
        replacer_->onAccess(fi);
        return &frames_[fi].page;
    }

    // ── MISS ─────────────────────────────────
    ++metrics_.bufferMisses;

    int target = findFreeFrame();
    if (target == -1) {
        target = evictFrame();
        if (target == -1)
            throw std::runtime_error("Buffer pool exhausted: all frames are pinned.");
    }

    loadPage(pageId, target);
    frames_[target].lastUsed = clock_;
    frames_[target].pinCount = 1;
    frames_[target].isPinned = true;
    frames_[target].refBit   = true;
    replacer_->onAccess(target);
    return &frames_[target].page;
}

// ─────────────────────────────────────────────
//  unpinPage
// ─────────────────────────────────────────────
void BufferManager::unpinPage(int pageId, bool markDirty) {
    auto it = pageTable_.find(pageId);
    if (it == pageTable_.end()) return;

    int fi = it->second;
    if (markDirty) frames_[fi].page.isDirty = true;
    if (frames_[fi].pinCount > 0) --frames_[fi].pinCount;
    if (frames_[fi].pinCount == 0) frames_[fi].isPinned = false;
}

// ─────────────────────────────────────────────
//  pinPage  (explicit external pin)
// ─────────────────────────────────────────────
void BufferManager::pinPage(int pageId) {
    auto it = pageTable_.find(pageId);
    if (it == pageTable_.end()) return;
    frames_[it->second].isPinned = true;
    frames_[it->second].pinCount++;
}

// ─────────────────────────────────────────────
//  flushPage
// ─────────────────────────────────────────────
void BufferManager::flushPage(int pageId) {
    auto it = pageTable_.find(pageId);
    if (it == pageTable_.end()) return;
    writeToDisk(it->second);
}

void BufferManager::flushAll() {
    for (int i = 0; i < numFrames_; ++i)
        if (!frames_[i].isEmpty() && frames_[i].page.isDirty)
            writeToDisk(i);
}

// ─────────────────────────────────────────────
//  reset
// ─────────────────────────────────────────────
void BufferManager::reset() {
    for (auto& f : frames_) f.reset();
    pageTable_.clear();
    metrics_  = BenchmarkMetrics{};
    clock_    = 0;
    replacer_->reset();
}

// ─────────────────────────────────────────────
//  dumpState  –  debug output
// ─────────────────────────────────────────────
void BufferManager::dumpState() const {
    std::cout << "┌─────────────────────────────────────────────┐\n";
    std::cout << "│  Buffer Pool State  (" << policyName(policy_)
              << ", " << numFrames_ << " frames)      │\n";
    std::cout << "├──────┬──────────┬────────┬────────┬─────────┤\n";
    std::cout << "│Frame │  PageID  │ Pinned │  Dirty │ RefBit  │\n";
    std::cout << "├──────┼──────────┼────────┼────────┼─────────┤\n";
    for (int i = 0; i < numFrames_; ++i) {
        const Frame& f = frames_[i];
        std::cout << "│ " << std::setw(4) << i
                  << " │ " << std::setw(8) << (f.isEmpty() ? -1 : f.page.pageId)
                  << " │ " << std::setw(6) << (f.isPinned ? "YES" : "no")
                  << " │ " << std::setw(6) << (f.page.isDirty ? "YES" : "no")
                  << " │ " << std::setw(7) << (f.refBit ? "1" : "0")
                  << " │\n";
    }
    std::cout << "└──────┴──────────┴────────┴────────┴─────────┘\n";
}

// ─────────────────────────────────────────────
//  Private helpers
// ─────────────────────────────────────────────
int BufferManager::findFreeFrame() const {
    for (int i = 0; i < numFrames_; ++i)
        if (frames_[i].isEmpty()) return i;
    return -1;
}

int BufferManager::evictFrame() {
    int victim = replacer_->selectVictim(frames_);
    if (victim == -1) return -1;

    if (frames_[victim].page.isDirty)
        writeToDisk(victim);

    pageTable_.erase(frames_[victim].page.pageId);
    frames_[victim].reset();
    ++metrics_.evictions;
    return victim;
}

void BufferManager::loadPage(int pageId, int frameIndex) {
    Frame& f      = frames_[frameIndex];
    f.page.pageId = pageId;
    f.page.isDirty = false;

    if (disk_ && pageId >= 0 && pageId < static_cast<int>(disk_->size())) {
        // Load real page data from the DiskStore
        std::memcpy(f.page.data, (*disk_)[pageId].data, sizeof(f.page.data));
    } else {
        // Fallback: fill with "PAGE_<id>" placeholder
        std::string marker = "PAGE_" + std::to_string(pageId);
        marker.resize(sizeof(f.page.data), '\0');
        std::copy(marker.begin(), marker.end(), f.page.data);
    }

    pageTable_[pageId] = frameIndex;
    ++metrics_.diskReads;
}

void BufferManager::writeToDisk(int frameIndex) {
    // Simulated disk write
    frames_[frameIndex].page.isDirty = false;
    ++metrics_.diskWrites;
}