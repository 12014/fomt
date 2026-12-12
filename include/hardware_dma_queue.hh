#ifndef HARDWARE_DMA_QUEUE_HH
#define HARDWARE_DMA_QUEUE_HH

#include "hardware_dma_queue_storage.hh"
#include "gbaio.h"
#include <memory>
#include <algorithm>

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
