#pragma once
#include <string>
#include <cstdint>

// ─────────────────────────────────────────────
//  Page  –  represents one database page on disk
// ─────────────────────────────────────────────
struct Page {
    int     pageId   = -1;       // logical page id  (-1 = invalid)
    char    data[4096]{};        // raw page data  (4 KB)
    bool    isDirty  = false;    // modified since last disk write?
};

// ─────────────────────────────────────────────
//  Frame  –  one slot inside the buffer pool
// ─────────────────────────────────────────────
struct Frame {
    Page    page;
    bool    isPinned    = false; // pinned pages cannot be evicted
    int     pinCount    = 0;     // reference count (supports nested pins)
    bool    refBit      = false; // used by the CLOCK algorithm
    int     lastUsed    = 0;     // logical timestamp (used by LRU / MRU)

    // helpers
    bool    isEmpty()   const { return page.pageId == -1; }
    void    reset();
};

inline void Frame::reset() {
    page     = Page{};
    isPinned = false;
    pinCount = 0;
    refBit   = false;
    lastUsed = 0;
}
