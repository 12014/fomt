#include "world_sprite_buffer.hh"

#include "iwram_sort.hh"
#include <string.h>

void WorldSpriteDrawBuffer::WriteSprites(HardwareSpriteBufferState & destination)
{
    uptr collected_oam = reinterpret_cast<uptr>(sprites);
    for (u32 priority = 0; priority < ARRAY_COUNT(priorities); ++priority) {
        WorldSpritePriorityQueue & queue = priorities[priority];
        u32 * first = queue.Begin();
        u32 * last = queue.End();
        SortUnsignedWords(first, last);

        for (u32 * key = first; key != last; ++key) {
            u32 sprite_index = *key & 0x7F;
            HardwareSpriteOamRecord const * sprite = reinterpret_cast<HardwareSpriteOamRecord const *>(
                sprite_index * sizeof(sprites[0]) + collected_oam);
            u32 index = destination.sprite_count;
            if (index < ARRAY_COUNT(destination.sprites)) {
                HardwareSpriteOamSlot * output = &destination.sprites[index];
                memcpy(output, sprite,
                       offsetof(HardwareSpriteOamRecord, affine_coefficient));
                destination.sprite_count = index + 1;
            }
        }
    }
    count = 0;
}
