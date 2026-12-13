#include "resource_sprite_renderer.hh"
#include "hardware_dma.hh"
#include "gbaio.h"

#include <new>
#include <functional>

static inline ResourceSpriteCacheConstIterator FindResourceTileCacheEntry(
    ResourceSpriteTileCache const & cache, IndexedResourceTileUnit const * const & source)
{
    RedBlackTreeNode const * candidate = cache.header;
    ResourceSpriteTileNode const * node = static_cast<ResourceSpriteTileNode const *>(candidate->parent);
    std::less<IndexedResourceTileUnit const *> less;
    while (node != nullptr) {
        if (!less(node->entry.source, source)) {
            candidate = node;
            node = static_cast<ResourceSpriteTileNode const *>(node->left);
        } else {
            node = static_cast<ResourceSpriteTileNode const *>(node->right);
        }
    }
    if (candidate == cache.header || less(source, static_cast<ResourceSpriteTileNode const *>(candidate)->entry.source))
        candidate = cache.header;
    return ResourceSpriteCacheConstIterator(candidate);
}

static inline ResourceSpriteCacheConstIterator FindResourcePaletteCacheEntry(
    ResourceSpritePaletteCache const & cache, IndexedResourcePaletteBank const * const & source)
{
    RedBlackTreeNode const * candidate = cache.header;
    ResourceSpritePaletteNode const * node = static_cast<ResourceSpritePaletteNode const *>(candidate->parent);
    std::less<IndexedResourcePaletteBank const *> less;
    while (node != nullptr) {
        if (!less(node->entry.source, source)) {
            candidate = node;
            node = static_cast<ResourceSpritePaletteNode const *>(node->left);
        } else {
            node = static_cast<ResourceSpritePaletteNode const *>(node->right);
        }
    }
    if (candidate == cache.header || less(source, static_cast<ResourceSpritePaletteNode const *>(candidate)->entry.source))
        candidate = cache.header;
    return ResourceSpriteCacheConstIterator(candidate);
}

ResourceSpriteRenderer::ResourceSpriteRenderer()
    : storage(new ResourceSpriteRendererStorage)
{
}

ResourceSpriteRenderer::~ResourceSpriteRenderer()
{
}

template <class Node, class Cache, class Key>
static inline void LocateCacheKey(ResourceSpriteCacheIterator * out, Cache * tree,
    Key const * const * key)
{
    RedBlackTreeNode * candidate = tree->header;
    RedBlackTreeNode * node = candidate->parent;
    std::less<Key const *> less;
    while (node) {
        if (!less(static_cast<Node *>(node)->entry.source, *key)) {
            candidate = node;
            node = node->left;
        } else {
            node = node->right;
        }
    }
    out->node = candidate;
}

template <class Node, class Cache, class Key>
static inline i32 CacheKeyAbsent(ResourceSpriteCacheIterator * entry, ResourceSpriteCacheIterator * end,
    Cache * tree, Key const * const * key)
{
    i32 missing = 0;
    end->node = tree->header;
    bool const same = (*entry == *end);
    if (same || static_cast<Node *>(entry->node)->entry.source != *key)
        missing = 1;
    return missing;
}

static inline void EraseTileEntry(ResourceSpriteTileCache * tree, ResourceSpriteCacheIterator * entry,
    ResourceSpriteCacheIterator * position, ResourceSpriteCacheIterator * result)
{
    // Stage the position in the same workspace used for insertion.
    *result = *entry;
    *position = *entry;
    RedBlackTreeNode * header = tree->header;
    RedBlackTreeNode * removed = EraseRedBlackTreeNode(entry->node, header->parent, header->left, header->right);
    if (removed)
        free(removed);
    --tree->count;
}

// The tile and palette passes reuse the lookup and insertion slots.
struct ResourceSpriteLookup {
    ResourceSpriteCacheIterator position;
    ResourceSpriteCacheIterator end;
    ResourceSpriteCacheIterator inserted;
    ResourceSpriteCacheIterator saved_position;
    union {
        ResourceSpriteTileEntry tile;
        ResourceSpritePaletteEntry palette;
    } request;
};

void LoadResourceSprite(ResourceSpriteRenderer * renderer, IndexedResourceGroupResult const * group)
{
    // Construct each insertion result in the shared iterator slot.
    ResourceSpriteLookup work;
    IndexedResourceTileUnit const * tile_source;
    IndexedResourcePaletteBank const * palette_source;
    ResourceSpriteRendererStorage * storage = renderer->storage.value;
    IndexedResourceTileUnit const * tiles = group->tiles.GetData();
    IndexedResourcePaletteBank const * palettes = group->palettes.GetData();
    HardwareSpriteOamRecord const * sprite = group->sprites.Data();
    HardwareSpriteOamRecord const * end = sprite + group->sprites.Count();

    while (sprite != end)
    {
        // The size field selects a power-of-two count of 32-byte OBJ tiles.
        u32 const rectangular_shifts = (1 << 0) | (2 << 4) | (3 << 8) | (5 << 12);
        u32 const square_shifts = (0 << 0) | (2 << 4) | (4 << 8) | (6 << 12);
        u32 size_shifts = (rectangular_shifts << 16) | square_shifts;
        // Read shape from the high byte of attr0 as in the native loader.
        if (reinterpret_cast<u8 const *>(sprite)[1] >> 6)
            size_shifts = rectangular_shifts;
        u32 size_shift = (size_shifts >> (sprite->size * 4)) & 15;
        tile_source = tiles + sprite->tile_index;
        LocateCacheKey<ResourceSpriteTileNode>(&work.position, &storage->tile_cache, &tile_source);
        if (CacheKeyAbsent<ResourceSpriteTileNode>(&work.position, &work.end,
                &storage->tile_cache, &tile_source))
        {
            u32 handle = AllocateObjTileHandle(&storage->tiles, size_shift);
            if (handle)
            {
                work.saved_position = work.position;
                work.request.tile.source = tile_source;
                work.request.tile.handle = handle;
                new (&work.inserted) ResourceSpriteCacheIterator(
                    storage->tile_cache.InsertWithHint(work.saved_position, work.request.tile));
                CopyHardwareDma3(tile_source,
                    OBJ_VRAM_TILES[GetObjTileIndex(&storage->tiles, handle)], TILE_SIZE_4BPP << size_shift);
            }
        }
        else if (GetObjTileSizeShift(&storage->tiles,
                     static_cast<ResourceSpriteTileNode *>(work.position.node)->entry.handle) < size_shift)
        {
            ReleaseObjTileHandle(&storage->tiles, static_cast<ResourceSpriteTileNode *>(work.position.node)->entry.handle);
            u32 replacement = AllocateObjTileHandle(&storage->tiles, size_shift);
            if (replacement)
            {
                CopyHardwareDma3(tile_source,
                    OBJ_VRAM_TILES[GetObjTileIndex(&storage->tiles, replacement)], TILE_SIZE_4BPP << size_shift);
            }
            else
            {
                EraseTileEntry(&storage->tile_cache, &work.position, &work.saved_position, &work.inserted);
            }
        }

        palette_source = palettes + sprite->palette_bank;
        LocateCacheKey<ResourceSpritePaletteNode>(&work.position, &storage->palette_cache, &palette_source);
        if (CacheKeyAbsent<ResourceSpritePaletteNode>(&work.position, &work.end,
                &storage->palette_cache, &palette_source))
        {
            ObjPalettePoolOwner * palette_pool = &storage->palettes;
            u32 handle = AllocateObjPaletteHandle(palette_pool);
            if (handle)
            {
                work.saved_position = work.position;
                work.request.palette.source = palette_source;
                work.request.palette.handle = handle;
                new (&work.inserted) ResourceSpriteCacheIterator(
                    storage->palette_cache.InsertWithHint(work.saved_position, work.request.palette));
                CopyHardwareDma3(palette_source,
                    OBJ_PLTT_BANKS[GetObjPaletteBank(palette_pool, handle)], PLTT_SIZE_4BPP);
            }
        }
        ++sprite;
    }
}

i32 FindResourceSpriteTileIndex(ResourceSpriteRenderer const * renderer,
    IndexedResourceTileUnit const * source)
{
    ResourceSpriteRendererStorage * storage = renderer->storage.value;
    IndexedResourceTileUnit const * const key = source;
    ResourceSpriteCacheConstIterator entry = FindResourceTileCacheEntry(storage->tile_cache, key);
    ResourceSpriteCacheConstIterator end(storage->tile_cache.header);
    return entry != end
        ? static_cast<i32>(GetObjTileIndex(&storage->tiles,
            static_cast<ResourceSpriteTileNode const *>(entry.node)->entry.handle)) : -1;
}

i32 FindResourceSpritePaletteBank(ResourceSpriteRenderer const * renderer,
    IndexedResourcePaletteBank const * source)
{
    ResourceSpriteRendererStorage * storage = renderer->storage.value;
    IndexedResourcePaletteBank const * const key = source;
    ResourceSpriteCacheConstIterator entry = FindResourcePaletteCacheEntry(storage->palette_cache, key);
    ResourceSpriteCacheConstIterator end(storage->palette_cache.header);
    return entry != end
        ? static_cast<i32>(GetObjPaletteBank(&storage->palettes,
            static_cast<ResourceSpritePaletteNode const *>(entry.node)->entry.handle)) : -1;
}

void DrawResourceSprite(ResourceSpriteRenderer * renderer, HardwareSpriteBufferState * buffer,
    IndexedResourceGroupResult const & group, i32 x, i32 y)
{
    DrawCachedResourceSprites(renderer->storage.value, buffer, &group, x, y);
}

// Each cell stores the width and height as shifts from eight pixels.
#define PACK_SPRITE_CELL_PAIR(width0, height0, width1, height1) \
    ((width0) | ((height0) << 2) | ((width1) << 4) | ((height1) << 6))

u8 const gResourceSpritePackedCellSizes[] = {
    // Square
    PACK_SPRITE_CELL_PAIR(0, 0, 1, 1), PACK_SPRITE_CELL_PAIR(2, 2, 3, 3),
    // Horizontal
    PACK_SPRITE_CELL_PAIR(1, 0, 2, 0), PACK_SPRITE_CELL_PAIR(2, 1, 3, 2),
    // Vertical
    PACK_SPRITE_CELL_PAIR(0, 1, 0, 2), PACK_SPRITE_CELL_PAIR(1, 2, 2, 3),
};

#undef PACK_SPRITE_CELL_PAIR
