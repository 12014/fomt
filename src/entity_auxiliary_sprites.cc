#include "prelude.h"
#include "gbaio.h"
#pragma implementation "entity_auxiliary_sprites.hh"
#include "game_world.hh"
#include "scene_sprite.hh"
#include "hardware_dma_queue.hh"
#include "entity_auxiliary_sprites.hh"

#include <algorithm>

static inline void AssignAuxiliaryPalette(GameScenePaletteIndices & indices, u32 size, u8 const & value)
{
    // Keep the range address separate from the original palette storage.
    GameScenePaletteIndices * range = &indices;
    asm("" : "+l"(range));
    if (size > range->count) {
        u8 * first = indices.resource_indices;
        std::fill(first, range->End(), value);
        u32 const previous = range->count;
        u8 * const last = range->resource_indices + previous;
        memset(last, value, size - previous);
        range->count = size;
    } else {
        u8 * first = indices.resource_indices;
        u8 * end = first + size;
        std::fill(first, end, value);
        u8 * previous_end = range->End();
        indices.count -= previous_end - end;
    }
}

EntityAuxiliarySprites::EntityAuxiliarySprites(GameObjectBase * source)
    : world(source), indices(), resources_pending(1)
{
    AssignAuxiliaryPalette(indices, 1, source->ClaimSpritePaletteResource(15));
    IndexedResourceArchive * archive = source->GetActorAnimationArchive();
    for (u32 index = 0; index < ARRAY_COUNT(entries); ++index) {
        entries[index].group = ResolveIndexedResourceGroup(archive, index + ANIMATION_ID_2330);
        entries[index].tiles.Reset(2);
        entries[index].tile_index = entries[index].tiles.GetTileIndex();
    }
}


EntityAuxiliarySprites::~EntityAuxiliarySprites()
{
    // Match native cleanup: release the first index, then destroy all three
    // retained tile entries in reverse member-array order.
    world->ClearSpritePaletteResourceFlag(indices[0]);
}

void EntityAuxiliarySprites::PrepareResources(HardwareDmaQueue & queue)
{
    // Each retained group gets a queued OBJ tile copy, including an empty range.
    for (u32 index = 0; index < ARRAY_COUNT(entries); ++index) {
        IndexedResourceTileRange & range = entries[index].group.tiles;
        IndexedResourceTileUnit const * source = range.data;
        u32 tile_index = entries[index].tiles.GetTileIndex();
        u32 byte_count = range.data ? range.byte_count : 0;
        DmaTransferDescriptor transfer;
        transfer.SetCopy(source, OBJ_VRAM_TILES[tile_index], byte_count);
        queue.PushBack(transfer);
    }
    // All three groups use the first group's palette and retained index.
    world->SetSpritePaletteColors(entries[0].group.palettes.data->colors, indices[0], 1);
}

void EntityAuxiliarySprites::Draw(WorldSpriteDrawBuffer * buffer, i32 x, i32 y, u32 kind) const
{
    EntityAuxiliarySpriteEntry const & entry = entries[kind];
    u16 tile_offset = entry.tile_index;
    // Auxiliary groups retain a fixed depth key, independent of actor Y.
    u32 sort_key = 0x8000;
    GameObjectBase * source = world;
    GameScenePaletteIndices const & palette_indices = indices;
    // All four source priorities map to hardware OBJ priority 2.
    SubmitWorldSpriteRecords(buffer, x, y, 0xAA, sort_key, entry.group.sprites,
        source, tile_offset, palette_indices);
}
