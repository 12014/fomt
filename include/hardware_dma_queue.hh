#ifndef HARDWARE_DMA_QUEUE_HH
#define HARDWARE_DMA_QUEUE_HH

// Shared inline operations for the real DMA descriptor queue. Keep allocation
// and construction headers scoped to consumers, not the general core layout.
#include "hardware_context.hh"
#include "gbaio.h"
#include "allocation_failure.hh"
#include <memory>
#include <algorithm>

inline void * HardwareDmaQueue::AllocateDmaBytes(u32 bytes)
{
    void * result = malloc(bytes);
    if (result == nullptr)
        result = RetryMemoryAllocation(bytes);
    return result;
}

inline DmaTransferDescriptor * HardwareDmaQueue::AllocateDmaDescriptors(u32 count)
{
    return count != 0
        ? static_cast<DmaTransferDescriptor *>(AllocateDmaBytes(count * sizeof(DmaTransferDescriptor)))
        : nullptr;
}

inline DmaTransferDescriptor * HardwareDmaQueue::CopyDmaDescriptors(DmaTransferDescriptor const * first,
    DmaTransferDescriptor const * last, DmaTransferDescriptor * result)
{
    DmaTransferDescriptor * current = result;
    for (; first != last; ++first, ++current)
        std::construct(current, *first);
    return current;
}

inline DmaTransferDescriptor * HardwareDmaQueue::FillDmaDescriptors(DmaTransferDescriptor * first,
    u32 count, DmaTransferDescriptor const & value)
{
    DmaTransferDescriptor * current = first;
    for (; count != 0; --count, ++current)
        std::construct(current, value);
    return current;
}

template<bool KeepBuffer>
inline void HardwareDmaQueue::Grow(DmaTransferDescriptor * old_end, u32 count,
    DmaTransferDescriptor const & value)
{
    u32 old_size = old_end - first;
    u32 new_size = old_size + std::max(old_size, count);
    DmaTransferDescriptor * replacement = AllocateDmaDescriptors(new_size);
    DmaTransferDescriptor * end = replacement;
    // Capture the active range after allocation and keep its base through destruction.
    DmaTransferDescriptor * begin = KeepBuffer ? static_cast<HardwareDmaQueue volatile *>(this)->first : first;
    end = CopyDmaDescriptors(begin, old_end, end);
    if (count == 1) {
        std::construct(end, value);
        ++end;
    } else {
        end = FillDmaDescriptors(end, count, value);
    }
    // Keeping the old range through destruction lets agbcp free the saved base directly.
    DmaTransferDescriptor * old_last = last;
    DmaTransferDescriptor * old_first = first;
    std::destroy(old_first, old_last);
    DmaTransferDescriptor * storage = KeepBuffer ? old_first : first;
    if (storage != nullptr)
        free(storage);
    // The raw allocator supplies a byte extent; retain that same boundary.
    DmaTransferDescriptor * capacity_end = reinterpret_cast<DmaTransferDescriptor *>(
        new_size * sizeof(DmaTransferDescriptor) + reinterpret_cast<uptr>(replacement));
    first = replacement;
    last = end;
    allocation.end = capacity_end;
}

template<bool KeepBuffer>
inline void HardwareDmaQueue::Append(DmaTransferDescriptor const & value)
{
    if (last != allocation.end) {
        std::construct(last, value);
        ++last;
    } else {
        Grow<KeepBuffer>(last, 1, value);
    }
}

inline void HardwareDmaQueue::PushBack(DmaTransferDescriptor const & value)
{
    Append<false>(value);
}

inline void QueueHardwareDmaTransfer(HardwareDmaQueue * queue, void const * source,
    void * destination, u32 byte_count)
{
    DmaTransferDescriptor transfer;
    transfer.SetCopy(source, destination, byte_count);
    queue->PushBack(transfer);
}

inline void QueueObjTileTransfer(HardwareDmaQueue * queue, void const * source,
    u32 first_tile, u32 tile_offset, u32 byte_count)
{
    DmaTransferDescriptor transfer;
    transfer.SetCopy(source, OBJ_VRAM_TILES[first_tile + tile_offset], byte_count);
    queue->PushBack(transfer);
}

#endif // HARDWARE_DMA_QUEUE_HH
