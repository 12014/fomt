#ifndef RESOURCE_SPRITE_CACHE_HH
#define RESOURCE_SPRITE_CACHE_HH

#include "prelude.h"
#include <stdlib.h>
#include "resource_archive.hh"
#include "red_black_tree.hh"
#include "allocation_failure.hh"
#include "obj_tile_pool.hh"
#include "obj_palette_pool.hh"

// The cache key is the source tile/palette address. The value is the pool
// allocation handle, not a ROM pointer or a hardware tile/palette index.
struct ResourceSpriteTileEntry {
    IndexedResourceTileUnit const * source;
    u32 handle;
};

struct ResourceSpritePaletteEntry {
    IndexedResourcePaletteBank const * source;
    u32 handle;
};

// Requests may change their key. A linked node keeps that key immutable.
struct ResourceSpriteTileStoredEntry {
    IndexedResourceTileUnit const * const source;
    u32 handle;
    ResourceSpriteTileStoredEntry(ResourceSpriteTileEntry const & value)
        : source(value.source), handle(value.handle) {}
};

struct ResourceSpritePaletteStoredEntry {
    IndexedResourcePaletteBank const * const source;
    u32 handle;
    ResourceSpritePaletteStoredEntry(ResourceSpritePaletteEntry const & value)
        : source(value.source), handle(value.handle) {}
};

struct ResourceSpriteTileNode : RedBlackTreeNode {
    ResourceSpriteTileStoredEntry entry;
};

struct ResourceSpritePaletteNode : RedBlackTreeNode {
    ResourceSpritePaletteStoredEntry entry;
};

template <class T>
struct ResourceSpriteCacheAllocator {
    ResourceSpriteCacheAllocator() {}
    ResourceSpriteCacheAllocator(ResourceSpriteCacheAllocator const &) {}
    template <class U>
    ResourceSpriteCacheAllocator(ResourceSpriteCacheAllocator<U> const &) {}
};

struct ResourceSpriteCacheIterator;

// Each tree owns its sentinel through a stateless node allocator.
// The final initialized word still has an unknown role.
struct ResourceSpriteTileCache {
    typedef ResourceSpriteCacheAllocator<ResourceSpriteTileStoredEntry> Allocator;
    typedef ResourceSpriteCacheAllocator<ResourceSpriteTileNode> NodeAllocator;
    inline ResourceSpriteTileCache(Allocator const & input = Allocator());
    inline ~ResourceSpriteTileCache();
    NodeAllocator allocator;
    RedBlackTreeNode * header;
    u32 count;
    u32 unk_0C;
    ResourceSpriteCacheIterator InsertWithHint(ResourceSpriteCacheIterator hint,
        ResourceSpriteTileEntry const & entry);
};

struct ResourceSpritePaletteCache {
    typedef ResourceSpriteCacheAllocator<ResourceSpritePaletteStoredEntry> Allocator;
    typedef ResourceSpriteCacheAllocator<ResourceSpritePaletteNode> NodeAllocator;
    inline ResourceSpritePaletteCache(Allocator const & input = Allocator());
    inline ~ResourceSpritePaletteCache();
    NodeAllocator allocator;
    RedBlackTreeNode * header;
    u32 count;
    u32 unk_0C;
    ResourceSpriteCacheIterator InsertWithHint(ResourceSpriteCacheIterator hint,
        ResourceSpritePaletteEntry const & entry);
};

struct ResourceSpriteCacheIterator {
    ResourceSpriteCacheIterator() {}
    explicit ResourceSpriteCacheIterator(RedBlackTreeNode * value) : node(value) {}
    ResourceSpriteCacheIterator(ResourceSpriteCacheIterator const & other) : node(other.node) {}
    inline ResourceSpriteCacheIterator & operator++();

    RedBlackTreeNode * node;
};
inline bool operator==(ResourceSpriteCacheIterator const & first, ResourceSpriteCacheIterator const & second)
{
    return first.node == second.node;
}
inline bool operator!=(ResourceSpriteCacheIterator const & first, ResourceSpriteCacheIterator const & second)
{
    return first.node != second.node;
}
struct ResourceSpriteTileInsertResult {
    ResourceSpriteTileInsertResult(ResourceSpriteCacheIterator const & position, bool success)
        : iterator(position), inserted(success) {}
    ResourceSpriteCacheIterator iterator;
    bool inserted;
};
struct ResourceSpritePaletteInsertResult {
    ResourceSpritePaletteInsertResult(ResourceSpriteCacheIterator const & position, bool success)
        : iterator(position), inserted(success) {}
    ResourceSpriteCacheIterator iterator;
    bool inserted;
};

// Read-only lookup results borrow the existing tree nodes.
struct ResourceSpriteCacheConstIterator {
    explicit ResourceSpriteCacheConstIterator(RedBlackTreeNode const * value) : node(value) {}
    RedBlackTreeNode const * node;
};
inline bool operator!=(ResourceSpriteCacheConstIterator const & first,
    ResourceSpriteCacheConstIterator const & second)
{
    return first.node != second.node;
}

struct ResourceSpriteRendererStorage {
    ResourceSpriteRendererStorage();
    inline ~ResourceSpriteRendererStorage();
    ObjTilePoolOwner tiles;
    ResourceSpriteTileCache tile_cache;
    ObjPalettePoolOwner palettes;
    ResourceSpritePaletteCache palette_cache;
};

EXTERN_C

// These shared tree operations are emitted in the cache runtime's continuous
// native range. Other map containers use the same node prefix and entry points.
void RotateRedBlackTreeLeft(RedBlackTreeNode * node, RedBlackTreeNode *& root);
void RotateRedBlackTreeRight(RedBlackTreeNode * node, RedBlackTreeNode *& root);
void RebalanceRedBlackTreeAfterInsert(RedBlackTreeNode * node, RedBlackTreeNode *& root);
RedBlackTreeNode * PreviousRedBlackTreeNode(RedBlackTreeNode * node);
RedBlackTreeNode * NextRedBlackTreeNode(RedBlackTreeNode * node);
// Returns the detached node; callers release its allocation separately.
RedBlackTreeNode * EraseRedBlackTreeNode(RedBlackTreeNode * node, RedBlackTreeNode *& root,
    RedBlackTreeNode *& first, RedBlackTreeNode *& last);

// Iterator copy construction uses the native hidden return storage in r0.
ResourceSpriteCacheIterator InsertResourceSpriteTileNode(
    ResourceSpriteTileCache * cache,
    RedBlackTreeNode * position, RedBlackTreeNode * parent,
    ResourceSpriteTileEntry const & entry, RedBlackTreeNode * right_hint);
ResourceSpriteTileInsertResult InsertResourceSpriteTile(ResourceSpriteTileCache * cache,
    ResourceSpriteTileEntry const * entry);
ResourceSpriteCacheIterator InsertResourceSpritePaletteNode(
    ResourceSpritePaletteCache * cache,
    RedBlackTreeNode * position, RedBlackTreeNode * parent,
    ResourceSpritePaletteEntry const & entry, RedBlackTreeNode * right_hint);
ResourceSpritePaletteInsertResult InsertResourceSpritePalette(ResourceSpritePaletteCache * cache,
    ResourceSpritePaletteEntry const * entry);
void EraseResourceSpriteTileNodes(ResourceSpriteTileCache * cache, ResourceSpriteTileNode * node);
void EraseResourceSpritePaletteNodes(ResourceSpritePaletteCache * cache, ResourceSpritePaletteNode * node);
void DrawCachedResourceSprites(ResourceSpriteRendererStorage * storage, HardwareSpriteBufferState * buffer,
    IndexedResourceGroupResult const * group, i32 x, i32 y);

EXTERN_C_END

inline ResourceSpriteTileCache::~ResourceSpriteTileCache()
{
    if (count != 0) {
        EraseResourceSpriteTileNodes(this, static_cast<ResourceSpriteTileNode *>(header->parent));
        header->left = header;
        header->parent = nullptr;
        header->right = header;
        count = 0;
    }
    if (header != nullptr)
        free(header);
}

inline ResourceSpriteCacheIterator & ResourceSpriteCacheIterator::operator++()
{
    node = NextRedBlackTreeNode(node);
    return *this;
}

inline ResourceSpritePaletteCache::~ResourceSpritePaletteCache()
{
    if (count != 0) {
        EraseResourceSpritePaletteNodes(this, static_cast<ResourceSpritePaletteNode *>(header->parent));
        header->left = header;
        header->parent = nullptr;
        header->right = header;
        count = 0;
    }
    if (header != nullptr)
        free(header);
}

inline ResourceSpriteRendererStorage::~ResourceSpriteRendererStorage()
{
    ResourceSpriteTileCache & tile_tree = tile_cache;
    RedBlackTreeNode * const tile_header = tile_tree.header;
    ResourceSpriteCacheIterator tile(tile_header->left);
    ResourceSpriteCacheIterator tile_end(tile_header);
    for (; tile != tile_end; ++tile)
        ReleaseObjTileHandle(&tiles, static_cast<ResourceSpriteTileNode *>(tile.node)->entry.handle);
    ResourceSpritePaletteCache & palette_tree = palette_cache;
    RedBlackTreeNode * const palette_header = palette_tree.header;
    ResourceSpriteCacheIterator palette(palette_header->left);
    ResourceSpriteCacheIterator palette_end(palette_header);
    for (; palette != palette_end; ++palette)
        ReleaseObjPaletteHandle(&palettes, static_cast<ResourceSpritePaletteNode *>(palette.node)->entry.handle);
}

#endif // RESOURCE_SPRITE_CACHE_HH
