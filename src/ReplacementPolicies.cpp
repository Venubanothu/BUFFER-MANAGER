#include "ReplacementPolicies.h"
#include <algorithm>
#include <stdexcept>
#include <limits>

// ═══════════════════════════════════════════════
//  LRU
// ═══════════════════════════════════════════════
LRUPolicy::LRUPolicy(int capacity) : capacity_(capacity) {}

void LRUPolicy::onAccess(int frameIndex) {
    // 1. Check if the frame is already in our list
    auto mapIt = map_.find(frameIndex);
    if (mapIt != map_.end()) {
        // 2. It exists! Erase it instantly in O(1) time
        order_.erase(mapIt->second); 
    }
    
    // 3. Push to the back (marking it as Most Recently Used)
    order_.push_back(frameIndex);
    
    // 4. Save the exact location (iterator) back into the map
    map_[frameIndex] = std::prev(order_.end());
}

int LRUPolicy::selectVictim(const std::vector<Frame>& frames) {
    // Walk front-to-back (oldest first)
    for (auto it = order_.begin(); it != order_.end(); ++it) {
        int idx = *it;
        
        // If it's a valid frame and NOT pinned
        if (idx < static_cast<int>(frames.size()) && !frames[idx].isPinned) {
            map_.erase(idx);   // Remove from hash map
            order_.erase(it);  // Remove from linked list
            return idx;        // Return the victim frame
        }
    }
    return -1;   // all frames are pinned
}
void LRUPolicy::reset() {
    order_.clear();
    map_.clear();
}

// ═══════════════════════════════════════════════
//  MRU
// ═══════════════════════════════════════════════
MRUPolicy::MRUPolicy(int capacity) : capacity_(capacity) {}

void MRUPolicy::onAccess(int frameIndex) {
    // 1. If it exists, remove its old position
    auto mapIt = map_.find(frameIndex);
    if (mapIt != map_.end()) {
        order_.erase(mapIt->second); 
    }
    
    // 2. Push to the FRONT (marking it as Most Recently Used)
    order_.push_front(frameIndex);
    
    // 3. Save the new iterator location
    map_[frameIndex] = order_.begin();
}

int MRUPolicy::selectVictim(const std::vector<Frame>& frames) {
    // Walk from the front to the back. 
    // Since the most recently used items are at the front, this perfectly simulates MRU.
    for (auto it = order_.begin(); it != order_.end(); ++it) {
        int idx = *it;
        
        if (idx < static_cast<int>(frames.size()) && !frames[idx].isPinned) {
            map_.erase(idx);   // Remove from map
            order_.erase(it);  // Remove from list
            return idx;        // Return victim
        }
    }
    return -1;
}

void MRUPolicy::reset() {
    order_.clear();
    map_.clear();
}

// ═══════════════════════════════════════════════
//  CLOCK
// ═══════════════════════════════════════════════
ClockPolicy::ClockPolicy(int capacity) : capacity_(capacity), hand_(0) {}

void ClockPolicy::onAccess(int frameIndex) {
    // Setting reference bit is done by BufferManager via Frame::refBit directly,
    // but we also track it here as a hook point.
    (void)frameIndex;
}

int ClockPolicy::selectVictim(const std::vector<Frame>& frames) {
    int scanned = 0;
    while (scanned < 2 * capacity_) {
        Frame& f = const_cast<Frame&>(frames[hand_]);

        if (!f.isPinned) {
            if (!f.refBit) {
                int victim = hand_;
                hand_ = (hand_ + 1) % capacity_;
                return victim;
            }
            // Give a second chance
            f.refBit = false;
        }

        hand_ = (hand_ + 1) % capacity_;
        ++scanned;
    }
    return -1;   // all frames pinned
}

void ClockPolicy::reset() {
    hand_ = 0;
}
