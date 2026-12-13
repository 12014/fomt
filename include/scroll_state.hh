#ifndef SCROLL_STATE_HH
#define SCROLL_STATE_HH

#include "prelude.h"
#include "hardware_linked_list.hh"
#include "utility/container_algorithms.hh"
#include <stdlib.h>

struct HardwareDisplayState;

// One CPU-side tilemap row: 32 halfword entries, matching a BG screen block.
struct ScrollBufferRow {
    u16 tiles[32];
    u16 & operator[](u32 column) { return tiles[column]; }
};

struct ScrollBufferRowAllocator {
    ScrollBufferRowAllocator() {}
    ScrollBufferRowAllocator(ScrollBufferRowAllocator const &) {}
    inline ScrollBufferRow * Allocate(u32 count) const;
    void Deallocate(ScrollBufferRow * memory) const { free(memory); }
};

struct ScrollBufferRowAllocation : ScrollBufferRowAllocator {
    ScrollBufferRow * end;
    explicit ScrollBufferRowAllocation(ScrollBufferRowAllocator const & value)
        : ScrollBufferRowAllocator(value), end(nullptr) {}
};

// Allocate first; construct the live rows only after storage is available.
struct ScrollBufferRowStorage {
    inline ScrollBufferRowStorage(u32 count, ScrollBufferRowAllocator const & allocator);
    ScrollBufferRow * first;
    ScrollBufferRow * last;
    ScrollBufferRowAllocation allocation;
    ~ScrollBufferRowStorage()
    {
        if (first != nullptr) allocation.Deallocate(first);
    }
};

struct ScrollBufferRows : ScrollBufferRowStorage {
    explicit inline ScrollBufferRows(u32 count);
    ScrollBufferRow * Begin() { return first; }
    ScrollBufferRow & operator[](u32 index) { return *(Begin() + index); }
    ~ScrollBufferRows() { destroy_ptrs(first, last); }
private:
    ScrollBufferRows();
};

#include "scroll_buffer_upload.hh"

// CPU-side tilemap rows and their queued display upload.
struct ScrollState {
    ScrollState(u32 count, HardwareLinkedList * commands,
        HardwareDisplayState * display, u16 * destination);
    HardwareLinkedList * commands;
    i16 height;
    i16 last_rendered_position;
    i16 hardware_position;
    i16 scroll_offset;
    i16 position;
    i16 bottom_limit;
    u16 * destination;
    HardwareDisplayState * display;
    ScrollBufferRows rows;
    ScrollBufferUploadCommand upload;
};

EXTERN_C

void UploadScrollBufferRows(ScrollState * state, i32 first, i32 last);
void SetScrollPosition(ScrollState * state, i16 position);
void ResetScrollPosition(ScrollState * state, i32 position);
void ClearScrollBuffer(ScrollState * state);
void SetScrollBottomLimit(ScrollState * state, i16 limit);

EXTERN_C_END

#endif // SCROLL_STATE_HH
