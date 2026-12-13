#include "scene_sprite.hh"
#include "resource_archive.hh"
#include "world_sprite_buffer.hh"
#include <placement_new.h>

enum { BANK_CACHE_BIAS = 16 };

static inline void AppendWorldSpriteRecord(WorldSpriteDrawBuffer & buffer,
    HardwareSpriteOamRecord const & attributes, u32 sort_key)
{
    u32 const sprite_index = buffer.count;
    if (sprite_index < ARRAY_COUNT(buffer.sprites)) {
        u32 const bucket = attributes.priority;
        // Add the queue header offset separately for the ARM writeback load.
        u32 const queue_offset = bucket * sizeof(WorldSpritePriorityQueue);
        u8 * queue_base = reinterpret_cast<u8 *>(&buffer) + queue_offset;
        queue_base += offsetof(WorldSpriteDrawBuffer, priorities);
        WorldSpritePriorityQueue & queue = *reinterpret_cast<WorldSpritePriorityQueue *>(queue_base);
        u32 const used = queue.count;
        u32 const key = sprite_index | (sort_key << 7);
        if (used < ARRAY_COUNT(queue.keys)) {
            register u32 offset asm("r3") =
                offsetof(WorldSpritePriorityQueue, keys) + used * sizeof(u32);
            // Keep the entry offset separate for the indexed ARM store.
            asm ("" : "+r"(offset));
            new (reinterpret_cast<u32 *>(queue_base + offset)) u32(key);
            ++queue.count;
        }
        buffer.sprites[sprite_index] = attributes;
        buffer.count = sprite_index + 1;
    }
}

static inline u32 PackWorldSpriteCoordinates(u32 coordinates,
    i32 const & screen_x, i32 const & screen_y)
{
    u32 const flags = (coordinates & 0xf000c000u) | 0x1000u;
    u32 const y_word = static_cast<u32>(screen_y) << 24;
    u32 const x_word = static_cast<u32>(screen_x) << 23;
    return flags | ((y_word >> 24) | (x_word >> 7));
}

extern "C" SECTION(".text.iwram") u32 SubmitWorldSpriteRecords(WorldSpriteDrawBuffer * buffer, i32 x, i32 y,
    u32 priorities, u32 sort_key, IndexedResourceSpriteRange const & range,
    GameObjectBase * palette_source, u32 tile_offset,
    GameScenePaletteIndices const & palette_map)
{
    u32 palette_cache[BANK_CACHE_BIAS / sizeof(u32)];
    palette_cache[0] = 0;
    palette_cache[1] = 0;
    palette_cache[2] = 0;
    palette_cache[3] = 0;
    u8 * const banks = reinterpret_cast<u8 *>(palette_cache);
    u32 visible_count = 0;
    HardwareSpriteOamRecord const * current = range.Data();
    HardwareSpriteOamRecord const * const last = current + range.Count();
    for (; current != last; ++current) {
        HardwareSpriteOamSlot sprite;
        sprite.bits = *current;
        u32 const coordinates = sprite.words.position_and_mode;
        i32 screen_x = x + (static_cast<i32>(coordinates << 7) >> 23);
        if (screen_x > 239)
            continue;
        i32 screen_y = y + (static_cast<i32>(coordinates << 24) >> 24);
        if (screen_y > 159)
            continue;

        // Keep size and shape separate until both OAM fields have been extracted.
        u32 const size_index = coordinates >> 30;
        asm ("" : : "r"(size_index));
        u32 const shape_offset = (coordinates & 0xc000u) >> 11;
        asm ("" : : "r"(shape_offset));
        u32 const offset = shape_offset | (size_index * sizeof(HardwareSpriteDimensions));
        HardwareSpriteDimensions const dimensions =
            *reinterpret_cast<HardwareSpriteDimensions const *>(
                reinterpret_cast<u8 const *>(gHardwareSpriteDimensions) - -static_cast<i32>(offset));
        if (screen_x + dimensions.width <= 0 || screen_y + dimensions.height <= 0)
            continue;

        u32 const tile_palette = *reinterpret_cast<u32 *>(&sprite.words.tile_palette);
        u32 const palette_bits = tile_palette & (15u << 12);
        u32 const palette_index = palette_bits >> 12;
        i32 palette_bank = banks[palette_index] - BANK_CACHE_BIAS;
        if (palette_bank < 0) {
            palette_bank = palette_source->GetSpritePaletteBank(*reinterpret_cast<u8 const *>(
                reinterpret_cast<uptr>(&palette_map) - -static_cast<i32>(palette_index
                    + offsetof(GameScenePaletteIndices, resource_indices))));
            banks[palette_index] = palette_bank + BANK_CACHE_BIAS;
        }
        sprite.words.position_and_mode = PackWorldSpriteCoordinates(coordinates, screen_x, screen_y);
        u32 const base_attributes = ((tile_palette & 0x3ffu) + tile_offset)
            | (static_cast<u32>(palette_bank) << 12);
        u32 const priority = ((priorities >> ((tile_palette & 0xc00u) >> 9)) << 10) & 0xc00u;
        // This word also contains the affine coefficient in its high half.
        // The full palette result is shifted in, including the failure value.
        *reinterpret_cast<u32 *>(&sprite.words.tile_palette) = base_attributes | priority;
        AppendWorldSpriteRecord(*buffer, sprite.bits, sort_key);
        ++visible_count;
    }
    return visible_count;
}
