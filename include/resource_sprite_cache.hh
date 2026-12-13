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

struct ResourceSpriteTileIterator;
struct ResourceSpritePaletteIterator;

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
    ResourceSpriteTileIterator InsertWithHint(ResourceSpriteTileIterator hint,
        ResourceSpriteTileEntry const & entry) asm("InsertResourceSpriteTileWithHint");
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
    ResourceSpritePaletteIterator InsertWithHint(ResourceSpritePaletteIterator hint,
        ResourceSpritePaletteEntry const & entry) asm("InsertResourceSpritePaletteWithHint");
};

struct ResourceSpriteTileIterator {
    inline ResourceSpriteTileIterator & operator++();
    explicit ResourceSpriteTileIterator(RedBlackTreeNode * value) : node(value) {}
    ResourceSpriteTileIterator(ResourceSpriteTileIterator const & other) : node(other.node) {}
    RedBlackTreeNode * node;
};
struct ResourceSpritePaletteIterator {
    inline ResourceSpritePaletteIterator & operator++();
    explicit ResourceSpritePaletteIterator(RedBlackTreeNode * value) : node(value) {}
    ResourceSpritePaletteIterator(ResourceSpritePaletteIterator const & other) : node(other.node) {}
    RedBlackTreeNode * node;
};
inline bool operator==(ResourceSpriteTileIterator const & first, ResourceSpriteTileIterator const & second)
{
    return first.node == second.node;
}
inline bool operator!=(ResourceSpriteTileIterator const & first, ResourceSpriteTileIterator const & second)
{
    return first.node != second.node;
}
struct ResourceSpriteTileInsertResult {
    ResourceSpriteTileInsertResult(ResourceSpriteTileIterator const & position, bool success)
        : iterator(position), inserted(success) {}
    ResourceSpriteTileIterator iterator;
    bool inserted;
};
inline bool operator==(ResourceSpritePaletteIterator const & first, ResourceSpritePaletteIterator const & second)
{
    return first.node == second.node;
}
inline bool operator!=(ResourceSpritePaletteIterator const & first, ResourceSpritePaletteIterator const & second)
{
    return first.node != second.node;
}
struct ResourceSpritePaletteInsertResult {
    ResourceSpritePaletteInsertResult(ResourceSpritePaletteIterator const & position, bool success)
        : iterator(position), inserted(success) {}
    ResourceSpritePaletteIterator iterator;
    bool inserted;
};

// Read-only lookup results borrow the existing tree nodes.
struct ResourceSpriteTileConstIterator {
    explicit ResourceSpriteTileConstIterator(RedBlackTreeNode const * value) : node(value) {}
    RedBlackTreeNode const * node;
};
inline bool operator!=(ResourceSpriteTileConstIterator const & first,
    ResourceSpriteTileConstIterator const & second)
{
    return first.node != second.node;
}
struct ResourceSpritePaletteConstIterator {
    explicit ResourceSpritePaletteConstIterator(RedBlackTreeNode const * value) : node(value) {}
    RedBlackTreeNode const * node;
};
inline bool operator!=(ResourceSpritePaletteConstIterator const & first,
    ResourceSpritePaletteConstIterator const & second)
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
// Hinted insertion is declared on its owning cache above.
ResourceSpriteTileIterator InsertResourceSpriteTileNode(
    ResourceSpriteTileCache * cache,
    RedBlackTreeNode * position, RedBlackTreeNode * parent,
    ResourceSpriteTileEntry const & entry, RedBlackTreeNode * right_hint);
ResourceSpriteTileInsertResult InsertResourceSpriteTile(ResourceSpriteTileCache * cache,
    ResourceSpriteTileEntry const * entry);
ResourceSpritePaletteIterator InsertResourceSpritePaletteNode(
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

inline ResourceSpriteTileIterator & ResourceSpriteTileIterator::operator++()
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

inline ResourceSpritePaletteIterator & ResourceSpritePaletteIterator::operator++()
{
    node = NextRedBlackTreeNode(node);
    return *this;
}

inline ResourceSpriteRendererStorage::~ResourceSpriteRendererStorage()
{
    ResourceSpriteTileCache & tile_tree = tile_cache;
    RedBlackTreeNode * const tile_header = tile_tree.header;
    ResourceSpriteTileIterator tile(tile_header->left);
    ResourceSpriteTileIterator tile_end(tile_header);
    for (; tile != tile_end; ++tile)
        ReleaseObjTileHandle(&tiles, static_cast<ResourceSpriteTileNode *>(tile.node)->entry.handle);
    ResourceSpritePaletteCache & palette_tree = palette_cache;
    RedBlackTreeNode * const palette_header = palette_tree.header;
    ResourceSpritePaletteIterator palette(palette_header->left);
    ResourceSpritePaletteIterator palette_end(palette_header);
    for (; palette != palette_end; ++palette)
        ReleaseObjPaletteHandle(&palettes, static_cast<ResourceSpritePaletteNode *>(palette.node)->entry.handle);
}

#endif // RESOURCE_SPRITE_CACHE_HH
