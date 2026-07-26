#pragma once
#include <vector>
#include <string>
#include <list>
#include <unordered_map>
#include "Page.h"

// ─────────────────────────────────────────────
//  Policy enum  –  selects the active strategy
// ─────────────────────────────────────────────
enum class ReplacementPolicy {
    LRU,
    MRU,
    CLOCK
};

inline std::string policyName(ReplacementPolicy p) {
    switch (p) {
        case ReplacementPolicy::LRU:   return "LRU";
        case ReplacementPolicy::MRU:   return "MRU";
        case ReplacementPolicy::CLOCK: return "CLOCK";
    }
    return "Unknown";
}

// ─────────────────────────────────────────────
//  Base class  –  shared eviction interface
// ─────────────────────────────────────────────
class IReplacementPolicy {
public:
    virtual ~IReplacementPolicy() = default;

    // Called when a page is accessed (hit or after load)
    virtual void onAccess(int frameIndex) = 0;

    // Return the frame index to evict; -1 if all frames are pinned
    virtual int  selectVictim(const std::vector<Frame>& frames) = 0;

    // Reset internal state (called on buffer pool reset)
    virtual void reset() = 0;
};

// ─────────────────────────────────────────────
//  LRU  –  Least Recently Used
// ─────────────────────────────────────────────
class LRUPolicy : public IReplacementPolicy {
public:
    explicit LRUPolicy(int capacity);
    void onAccess(int frameIndex)                        override;
    int  selectVictim(const std::vector<Frame>& frames)  override;
    void reset()                                         override;

private:
    int capacity_;
    std::list<int> order_;  // The doubly-linked list
    std::unordered_map<int, std::list<int>::iterator> map_; // O(1) lookup to the list node
};

// ─────────────────────────────────────────────
//  MRU  –  Most Recently Used
// ─────────────────────────────────────────────
class MRUPolicy : public IReplacementPolicy {
public:
    explicit MRUPolicy(int capacity);
    void onAccess(int frameIndex)                        override;
    int  selectVictim(const std::vector<Frame>& frames)  override;
    void reset()                                         override;

private:
    int capacity_;
    std::list<int> order_; 
    std::unordered_map<int, std::list<int>::iterator> map_;
};

// ─────────────────────────────────────────────
//  CLOCK  –  circular approximation of LRU
// ─────────────────────────────────────────────
class ClockPolicy : public IReplacementPolicy {
public:
    explicit ClockPolicy(int capacity);
    void onAccess(int frameIndex)                        override;
    int  selectVictim(const std::vector<Frame>& frames)  override;
    void reset()                                         override;

private:
    int capacity_;
    int hand_;                  // current clock hand position
};
