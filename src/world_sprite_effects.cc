#pragma implementation "world_sprite_effects.hh"
#include "world_sprite_effects.hh"
#include "new.hh"
#include "gbaio.h"
#include "scene_sprite.hh"
#include "hardware_dma_queue.hh"

#include <new>
#include <string.h>

namespace {

struct WorldEffectFrameLoad {
    u32 frame_words[sizeof(WorldSpriteEffectFrames) / sizeof(u32)];
    u32 group_words[sizeof(IndexedResourceGroupResult) / sizeof(u32)];
    u32 entry_words[sizeof(IndexedResourceResult) / sizeof(u32)];
};

// The legacy virtual calls take the result storage before the archive receiver.
typedef void (*ResolveEffectEntries)(IndexedResourceResult *, IndexedResourceArchive const *, u32);
typedef void (*ResolveEffectGroup)(IndexedResourceGroupResult *, IndexedResourceArchive const *, u32);

static inline WorldSpriteEffectFrames *InitializeEffectFrames(WorldSpriteEffectFrames *frame)
{
    i32 remaining_groups;
    i32 remaining_tiles;
    IndexedResourceGroupResult * group;
    ObjTileCollectionEntry *tile;
    u32 empty_handle;

    frame->tiles_allocated = 0;
    frame->tiles_upload_pending = 0;
    remaining_groups = ARRAY_COUNT(frame->groups) - 1;
    for (; remaining_groups != -1; --remaining_groups) {
        group = &frame->groups[ARRAY_COUNT(frame->groups) - 1 - remaining_groups];
        group->sprites.data = 0;
        group->sprites.count = 0;
        group->tiles.data = 0;
        group->tiles.byte_count = 0;
        group->palettes.data = 0;
        group->palettes.byte_count = 0;
        group->auxiliary.data = 0;
        group->auxiliary.count = 0;
    }

    tile = frame->tiles;
    remaining_tiles = ARRAY_COUNT(frame->tiles) - 1;
    empty_handle = 0;
    for (; remaining_tiles != -1; remaining_tiles--) {
        new (InPlace, &tile->owner) ObjTilePoolOwner();
        tile->handle = empty_handle;
        tile++;
    }
    return frame;
}

// These zero offsets keep the archive return addresses separate until
// the old compiler assigns the saved addresses to their stack slots.
#define WORLD_EFFECT_ZERO_OFFSET(value) (((u32)(u16)(u32)(value)) >> 16)

}

WorldSpriteEffects::WorldSpriteEffects(GameObjectBase *world, i32 map_data)
{
    WorldEffectFrameLoad load;
    WorldSpriteEffectFrames * destination;
    WorldSpriteEffectFrames * loading;
    IndexedResourceGroupResult * group;
    u16 range_bytes;
    u32 resource_index;
    bool use_snow_resources;
    void (**archive_vtable)();
    WorldSpriteEffectsState * effects;
    IndexedResourceArchive * archive;
    u32 frame_index;
    u32 group_index;
    u32 icon_index;

    u32 const frame_count = ARRAY_COUNT(effects->frames);
    i32 const last_frame = frame_count - 1;
    u32 const instance_count = ARRAY_COUNT(effects->instances);
    i32 const last_instance = instance_count - 1;
    u32 const group_count = ARRAY_COUNT(effects->frames[0].groups);
    u32 const palette_capacity = ARRAY_COUNT(effects->palettes.resource_indices);
    u32 const group_size = sizeof(load.group_words);
    i32 const scene_palette_kind = 3;
    u32 palettes_offset;
    u32 instances_offset;
    u32 palette_index;
    u8 * palette_slot;

    effects = static_cast<WorldSpriteEffectsState *>(::operator new(sizeof(*effects)));
    effects->world = world;
    palettes_offset = offsetof(WorldSpriteEffectsState, palettes);
    instances_offset = offsetof(WorldSpriteEffectsState, instances);

    switch (map_data) {
    default:
        use_snow_resources = false;
        break;
    case MAP_DATA_FARM_WINTER:
    case MAP_DATA_FOREST_WINTER:
    case MAP_DATA_MOTHERS_HILL_MIDDLE_WINTER:
        use_snow_resources = true;
        break;
    }
    effects->use_snow_resources = use_snow_resources;
    effects->tiles_upload_pending = 0;
    effects->palette_upload_pending = 0;

    WorldSpriteEffectFrames * frame_cursor = effects->frames;
    // Keep the bounds available before entering the frame initialization loop.
    u32 const entry_stride = sizeof(IndexedResourceEntry);
    u32 const group_result_offset = offsetof(WorldEffectFrameLoad, group_words);
    u32 const starting_frame = WORLD_SPRITE_EFFECT_CUT_VEGETATION;
    u32 const starting_group = 0;
    u32 const empty_range = 0;
    u32 const missing_icon = 0;
    for (i32 remaining = last_frame; remaining != -1; remaining--) {
        WorldSpriteEffectFrames * frame = frame_cursor;
        InitializeEffectFrames(frame);
        frame_cursor++;
    }

    // Take the palette address independently on each side of the archive calls.
    GameScenePaletteIndices * initial_palettes =
        reinterpret_cast<GameScenePaletteIndices *>(reinterpret_cast<u8 *>(effects) + palettes_offset);
    initial_palettes->count = 0;
    {
        i32 remaining;
        WorldSpriteEffectInstance * instance =
            reinterpret_cast<WorldSpriteEffectInstance *>(reinterpret_cast<u8 *>(effects) + instances_offset);
        remaining = last_instance;
        for (; remaining != -1; remaining--) {
            instance->active = 0;
            instance++;
        }
        archive = world->GetObjectIconArchive();
    }

    for (frame_index = starting_frame; frame_index < frame_count; frame_index++) {
        destination = &effects->frames[frame_index];
        loading = reinterpret_cast<WorldSpriteEffectFrames *>(load.frame_words);
        if (effects->use_snow_resources) {
            switch (frame_index) {
            case WORLD_SPRITE_EFFECT_CUT_VEGETATION:
                resource_index = 470;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_LUMBER:
                resource_index = 417;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_GOLDEN_LUMBER:
                resource_index = 416;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_SMALL_STONE:
                resource_index = 419;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_BRANCH:
                resource_index = 415;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_MINE_ROCK:
                resource_index = 325;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_LARGE_STONE:
                resource_index = 418;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_STUMP:
                resource_index = 420;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_LARGE_PLOT_STONE:
                resource_index = 414;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_HUGE_STONE:
                resource_index = 413;
                break;
            default:
                resource_index = missing_icon;
                break;
            }
        } else {
            switch (frame_index) {
            case WORLD_SPRITE_EFFECT_CUT_VEGETATION:
                resource_index = 470;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_LUMBER:
                resource_index = 279;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_GOLDEN_LUMBER:
                resource_index = 211;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_SMALL_STONE:
                resource_index = 429;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_BRANCH:
                resource_index = 77;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_MINE_ROCK:
                resource_index = 325;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_LARGE_STONE:
                resource_index = 392;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_STUMP:
                resource_index = 434;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_LARGE_PLOT_STONE:
                resource_index = 62;
                break;
            case WORLD_SPRITE_EFFECT_BREAK_HUGE_STONE:
                resource_index = 60;
                break;
            default:
                resource_index = missing_icon;
                break;
            }
        }

        {
            WorldSpriteEffectFrames * frame = loading;
            icon_index = resource_index;
            loading = InitializeEffectFrames(frame);
        }

        for (group_index = starting_group, group = loading->groups;
             group_index < group_count; group++, group_index++) {
            archive_vtable = *reinterpret_cast<void (***)()>(archive);
            {
                u8 *entries = reinterpret_cast<u8 *>(load.entry_words);
                // The old compiler allocates different saved addresses if these
                // zero offsets are folded before the resource calls.
                reinterpret_cast<ResolveEffectEntries>(archive_vtable[3])(reinterpret_cast<IndexedResourceResult *>(
                    entries
                    + WORLD_EFFECT_ZERO_OFFSET(group)
                    + WORLD_EFFECT_ZERO_OFFSET((u32)group + group_index)
                    + WORLD_EFFECT_ZERO_OFFSET((u32)group ^ group_index)
                    + WORLD_EFFECT_ZERO_OFFSET((u32)group - group_index)
                    + WORLD_EFFECT_ZERO_OFFSET((u32)group & group_index)
                    + WORLD_EFFECT_ZERO_OFFSET((u32)group | group_index)),
                    archive, icon_index);
            }
            {
                // Scale the index before loading the entry base from the archive result.
                IndexedResourceResult const * result =
                    reinterpret_cast<IndexedResourceResult const *>(load.entry_words);
                u32 offset = group_index * entry_stride;
                u8 const * entries = reinterpret_cast<u8 const *>(result->entries);
                u32 index = reinterpret_cast<IndexedResourceEntry const *>(entries + offset)->group_index;

                reinterpret_cast<ResolveEffectGroup>(archive_vtable[4])(reinterpret_cast<IndexedResourceGroupResult *>(reinterpret_cast<u8 *>(&load)
                    + WORLD_EFFECT_ZERO_OFFSET(index) + group_result_offset),
                    archive, index);
            }
            {
                // The archive virtual return uses this buffer for both sides
                // of the copy emitted by the original compiler.
                u32 group_offset = WORLD_EFFECT_ZERO_OFFSET(group_index);
                u32 source_offset = group_offset + group_result_offset;
                memcpy(reinterpret_cast<u8 *>(&load) + group_offset + group_result_offset,
                    reinterpret_cast<u8 *>(&load) + source_offset, group_size);
            }
            *group = *reinterpret_cast<IndexedResourceGroupResult const *>(load.group_words);

            if (group->tiles.GetData() != 0)
                range_bytes = group->tiles.byte_count;
            else
                range_bytes = 0;
            if (range_bytes == empty_range)
                break;

            if (group->palettes.GetData() != 0)
                range_bytes = group->palettes.byte_count;
            else
                range_bytes = 0;
            if (range_bytes == empty_range)
                break;
        }

        // Recover the frame base separately for assignment and destruction.
        WorldSpriteEffectFrames * loaded = reinterpret_cast<WorldSpriteEffectFrames *>(load.frame_words);
        *destination = *loaded;
        loaded->~WorldSpriteEffectFrames();
    }

    palette_index = world->ClaimSpritePaletteResource(scene_palette_kind);
    GameScenePaletteIndices * palettes =
        reinterpret_cast<GameScenePaletteIndices *>(reinterpret_cast<u8 *>(effects) + palettes_offset);
    if (palettes->count < palette_capacity) {
        palette_slot = palettes->End();
        if (palette_slot)
            *palette_slot = palette_index;
        palettes->count++;
    }
    state = effects;
}

#undef WORLD_EFFECT_ZERO_OFFSET

WorldSpriteEffects::~WorldSpriteEffects()
{
    delete state;
}


void WorldSpriteEffects::Update()
{
    state->Update();
}

inline void WorldSpriteEffectFrames::PrepareResources(HardwareDmaQueue & queue)
{
    for (u32 index = 0; index < ARRAY_COUNT(groups); ++index) {
        IndexedResourceTileUnit const * source = groups[index].tiles.GetData();
        u32 tile_index = tiles[index].GetTileIndex();
        u32 byte_count = groups[index].tiles.GetByteCount();
        DmaTransferDescriptor transfer;
        transfer.SetCopy(source, OBJ_VRAM_TILES[tile_index], byte_count);
        queue.PushBack(transfer);
    }
    tiles_upload_pending = false;
}

inline void WorldSpriteEffectsState::Draw(WorldSpriteDrawBuffer * buffer, HardwareDmaQueue & queue)
{
    WorldSpriteEffectsState * data = this;
    GameObjectBase * world = data->world;
    if (data->tiles_upload_pending) {
        for (u32 kind = 0; kind < ARRAY_COUNT(data->frames); ++kind) {
            WorldSpriteEffectFrames & frame = data->frames[kind];
            if (frame.tiles_allocated && frame.tiles_upload_pending) {
                frame.PrepareResources(queue);
            }
        }
        data->tiles_upload_pending = false;
    }
    if (data->palette_upload_pending) {
        world->SetSpritePaletteColors(
            data->frames[data->palette_source_kind].groups[0].palettes.GetData()->colors,
            data->palettes[0], 1);
        data->palette_upload_pending = false;
    }
    i32 camera_x = world->GetCameraX();
    i32 camera_y = world->GetCameraY();
    u32 index = 0;
    GameScenePaletteIndices const & palette_indices = data->palettes;
    for (; index < ARRAY_COUNT(data->instances); ++index) {
        WorldSpriteEffectInstance & instance = data->instances[index];
        if (instance.active) {
            WorldSpriteEffectFrames & frame = data->frames[instance.kind];
            u32 frame_index = 0;
            if (instance.lifetime <= 6)
                frame_index = 1;
            i32 world_y = instance.y;
            u32 sort_key = 0x8000 - world_y;
            i32 x = instance.x - camera_x;
            i32 y = world_y - camera_y;
            IndexedResourceGroupResult & group = frame.groups[frame_index];
            ObjTileCollectionEntry const & tile = frame.tiles[frame_index];
            u32 tile_index = tile.GetTileIndex();
            SubmitWorldSpriteRecords(buffer, x, y, 0xAA, sort_key,
                group.sprites, world, tile_index, palette_indices);
        }
    }
}

void WorldSpriteEffects::Draw(WorldSpriteDrawBuffer * buffer, HardwareDmaQueue & queue)
{
    state->Draw(buffer, queue);
}

static inline u32 GetWorldEffectTileSizeShift(u32 kind)
{
    u32 size_shift;
    switch (kind) {
    case WORLD_SPRITE_EFFECT_BREAK_GOLDEN_LUMBER:
    case WORLD_SPRITE_EFFECT_BREAK_LUMBER:
        size_shift = 2;
        break;
    case WORLD_SPRITE_EFFECT_CUT_VEGETATION:
    case WORLD_SPRITE_EFFECT_BREAK_SMALL_STONE:
    case WORLD_SPRITE_EFFECT_BREAK_BRANCH:
    case WORLD_SPRITE_EFFECT_BREAK_MINE_ROCK:
    default:
        size_shift = 3;
        break;
    case WORLD_SPRITE_EFFECT_BREAK_LARGE_STONE:
    case WORLD_SPRITE_EFFECT_BREAK_STUMP:
        size_shift = 5;
        break;
    case WORLD_SPRITE_EFFECT_BREAK_LARGE_PLOT_STONE:
        size_shift = 4;
        break;
    case WORLD_SPRITE_EFFECT_BREAK_HUGE_STONE:
        size_shift = 6;
        break;
    }
    return size_shift;
}

static inline bool ResetWorldEffectTile(ObjTileCollectionEntry * const & tile, u32 size_shift)
{
    tile->Reset(size_shift);
    return tile->HasHandle();
}

static inline void AllocateWorldEffectTiles(WorldSpriteEffectFrames & frame, u32 size_shift)
{
    u32 completed = 0;
    ObjTileCollectionEntry * tile = frame.tiles;
    do {
        if (!ResetWorldEffectTile(tile, size_shift))
            return;
        ++tile;
    } while (++completed < ARRAY_COUNT(frame.tiles));
    frame.tiles_allocated = true;
    frame.tiles_upload_pending = true;
}

static inline bool AreWorldEffectTilesAllocated(WorldSpriteEffectsState const & state, u32 kind)
{
    return (state.frames + kind)->tiles_allocated;
}

static inline u8 & PrepareWorldEffectPalette(WorldSpriteEffectsState & state, u32 kind)
{
    if (!AreWorldEffectTilesAllocated(state, kind)) {
        AllocateWorldEffectTiles(state.frames[kind], GetWorldEffectTileSizeShift(kind));
        state.tiles_upload_pending = true;
    }
    return state.palette_source_kind;
}

extern "C" void SpawnWorldSpriteEffect(WorldSpriteEffects * effects, i32 x, i32 y, u32 kind)
{
    WorldSpriteEffectsState & state = *effects->state;
    for (u32 index = 0; index < ARRAY_COUNT(state.instances); ++index) {
        WorldSpriteEffectInstance & instance = state.instances[index];
        if (instance.active)
            continue;

        instance.x = x;
        instance.y = y;
        instance.active = true;
        instance.lifetime = 12;
        instance.kind = kind;

        u8 & palette_source_kind = PrepareWorldEffectPalette(state, kind);
        state.palette_upload_pending = true;
        palette_source_kind = kind;
        break;
    }
}
