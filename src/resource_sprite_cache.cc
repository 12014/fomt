#include "resource_sprite_cache.hh"
#include "allocation_failure.hh"
#include <functional>
#include <new>
#include <stdlib.h>
#include <string.h>


void RotateRedBlackTreeLeft(RedBlackTreeNode * node, RedBlackTreeNode *& root)
{
    RedBlackTreeNode * right = node->right;
    node->right = right->left;
    if (right->left != 0)
        right->left->parent = node;
    right->parent = node->parent;
    if (node == root)
        root = right;
    else if (node == node->parent->left)
        node->parent->left = right;
    else
        node->parent->right = right;
    right->left = node;
    node->parent = right;
}

void RotateRedBlackTreeRight(RedBlackTreeNode * node, RedBlackTreeNode *& root)
{
    RedBlackTreeNode * left = node->left;
    node->left = left->right;
    if (left->right != 0)
        left->right->parent = node;
    left->parent = node->parent;
    if (node == root)
        root = left;
    else if (node == node->parent->right)
        node->parent->right = left;
    else
        node->parent->left = left;
    left->right = node;
    node->parent = left;
}

void RebalanceRedBlackTreeAfterInsert(RedBlackTreeNode * node, RedBlackTreeNode *& root)
{
    node->black = false;
    while (node != root && !node->parent->black) {
        if (node->parent == node->parent->parent->left) {
            RedBlackTreeNode * uncle = node->parent->parent->right;
            if (uncle != nullptr && !uncle->black) {
                node->parent->black = true;
                uncle->black = true;
                node->parent->parent->black = false;
                node = node->parent->parent;
            } else {
                if (node == node->parent->right) {
                    node = node->parent;
                    RotateRedBlackTreeLeft(node, root);
                }
                node->parent->black = true;
                node->parent->parent->black = false;
                RotateRedBlackTreeRight(node->parent->parent, root);
            }
        } else {
            RedBlackTreeNode * uncle = node->parent->parent->left;
            if (uncle != nullptr && !uncle->black) {
                node->parent->black = true;
                uncle->black = true;
                node->parent->parent->black = false;
                node = node->parent->parent;
            } else {
                if (node == node->parent->left) {
                    node = node->parent;
                    RotateRedBlackTreeRight(node, root);
                }
                node->parent->black = true;
                node->parent->parent->black = false;
                RotateRedBlackTreeLeft(node->parent->parent, root);
            }
        }
    }
    root->black = true;
}


template <typename Key>
static inline bool ResourceSpriteCacheKeyLess(Key const & first, Key const & second)
{
    return first < second;
}

template <typename Node, typename StoredEntry, typename Entry>
static inline Node * ConstructResourceSpriteCacheNode(Entry const & entry)
{
    Node * node = static_cast<Node *>(malloc(sizeof(Node)));
    if (node == nullptr)
        node = static_cast<Node *>(RetryMemoryAllocation(sizeof(Node)));
    new (&node->entry) StoredEntry(entry);
    return node;
}

extern "C" ResourceSpriteCacheIterator InsertResourceSpriteTileNode(ResourceSpriteTileCache * cache,
    RedBlackTreeNode * position, RedBlackTreeNode * parent_base,
    ResourceSpriteTileEntry const & entry, RedBlackTreeNode * right_hint)
{
    RedBlackTreeNode * parent = parent_base;
    ResourceSpriteTileNode * node;
    if (parent == cache->header || (right_hint == nullptr
        && (position != nullptr || ResourceSpriteCacheKeyLess(entry.source,
            static_cast<ResourceSpriteTileNode *>(parent)->entry.source)))) {
        node = ConstructResourceSpriteCacheNode<ResourceSpriteTileNode, ResourceSpriteTileStoredEntry>(entry);
        parent->left = node;
        if (parent == cache->header) {
            parent->parent = node;
            cache->header->right = node;
        } else if (parent == cache->header->left) {
            cache->header->left = node;
        }
    } else {
        node = ConstructResourceSpriteCacheNode<ResourceSpriteTileNode, ResourceSpriteTileStoredEntry>(entry);
        parent->right = node;
        if (parent == cache->header->right)
            cache->header->right = node;
    }
    node->parent = parent;
    node->left = nullptr;
    node->right = nullptr;
    RebalanceRedBlackTreeAfterInsert(node, cache->header->parent);
    ++cache->count;
    return ResourceSpriteCacheIterator(node);
}


RedBlackTreeNode * PreviousRedBlackTreeNode(RedBlackTreeNode * node)
{
    if (!node->black && node->parent->parent == node)
    {
        node = node->right;
    }
    else if (node->left != 0)
    {
        RedBlackTreeNode * child = node->left;
        while (child->right != 0)
            child = child->right;
        node = child;
    }
    else
    {
        RedBlackTreeNode * parent = node->parent;
        while (node == parent->left)
        {
            node = parent;
            parent = parent->parent;
        }
        node = parent;
    }
    return node;
}


extern "C" ResourceSpriteTileInsertResult InsertResourceSpriteTile(ResourceSpriteTileCache * cache,
    ResourceSpriteTileEntry const * entry)
{
    RedBlackTreeNode * parent = cache->header;
    ResourceSpriteTileNode * position = static_cast<ResourceSpriteTileNode *>(parent->parent);
    bool less = true;
    while (position != nullptr) {
        parent = position;
        less = ResourceSpriteCacheKeyLess(entry->source, position->entry.source);
        position = less ? static_cast<ResourceSpriteTileNode *>(position->left)
            : static_cast<ResourceSpriteTileNode *>(position->right);
    }
    ResourceSpriteCacheIterator previous(parent);
    if (less) {
        ResourceSpriteCacheIterator begin(cache->header->left);
        if (previous == begin)
            return ResourceSpriteTileInsertResult(InsertResourceSpriteTileNode(cache, position, parent, *entry, nullptr), true);
        previous.node = PreviousRedBlackTreeNode(previous.node);
    }
    if (ResourceSpriteCacheKeyLess(static_cast<ResourceSpriteTileNode *>(previous.node)->entry.source, entry->source))
        return ResourceSpriteTileInsertResult(InsertResourceSpriteTileNode(cache, position, parent, *entry, nullptr), true);
    return ResourceSpriteTileInsertResult(previous, false);
}

struct ResourceSpriteTileKeyOfValue {
    IndexedResourceTileUnit const * const & operator()(ResourceSpriteTileEntry const & value) const
    {
        return value.source;
    }
    IndexedResourceTileUnit const * const & operator()(ResourceSpriteTileStoredEntry const & value) const
    {
        return value.source;
    }
};

static inline IndexedResourceTileUnit const * const & ResourceSpriteTileKey(RedBlackTreeNode * node)
{
    return ResourceSpriteTileKeyOfValue()(static_cast<ResourceSpriteTileNode *>(node)->entry);
}

ResourceSpriteCacheIterator ResourceSpriteTileCache::InsertWithHint(
    ResourceSpriteCacheIterator hint, ResourceSpriteTileEntry const & entry)
{
    if (hint.node == header->left) {
        if (count == 0)
            return InsertResourceSpriteTile(this, &entry).iterator;
        if (ResourceSpriteCacheKeyLess(ResourceSpriteTileKeyOfValue()(entry), ResourceSpriteTileKey(hint.node))) {
            return InsertResourceSpriteTileNode(this, hint.node, hint.node, entry, nullptr);
        } else {
            bool after_position = ResourceSpriteCacheKeyLess(ResourceSpriteTileKey(hint.node), ResourceSpriteTileKeyOfValue()(entry));
            if (!after_position)
                return hint;
            ResourceSpriteCacheIterator after(hint);
            after.node = NextRedBlackTreeNode(after.node);
            if (after.node == header)
                return InsertResourceSpriteTileNode(this, nullptr, hint.node, entry, hint.node);
            if (ResourceSpriteCacheKeyLess(ResourceSpriteTileKeyOfValue()(entry), ResourceSpriteTileKey(after.node))) {
                if (hint.node->right == nullptr)
                    return InsertResourceSpriteTileNode(this, nullptr, hint.node, entry, hint.node);
                else
                    return InsertResourceSpriteTileNode(this, after.node, after.node, entry, nullptr);
            } else {
                return InsertResourceSpriteTile(this, &entry).iterator;
            }
        }
    } else if (hint.node == header) {
        if (ResourceSpriteCacheKeyLess(ResourceSpriteTileKey(header->right), ResourceSpriteTileKeyOfValue()(entry)))
            return InsertResourceSpriteTileNode(this, nullptr, header->right, entry, header);
        else
            return InsertResourceSpriteTile(this, &entry).iterator;
    } else {
        ResourceSpriteCacheIterator before(hint);
        before.node = PreviousRedBlackTreeNode(before.node);
        bool before_position = ResourceSpriteCacheKeyLess(ResourceSpriteTileKeyOfValue()(entry), ResourceSpriteTileKey(hint.node));
        if (before_position && ResourceSpriteCacheKeyLess(ResourceSpriteTileKey(before.node), ResourceSpriteTileKeyOfValue()(entry))) {
            if (before.node->right == nullptr)
                return InsertResourceSpriteTileNode(this, nullptr, before.node, entry, before.node);
            else
                return InsertResourceSpriteTileNode(this, hint.node, hint.node, entry, nullptr);
        } else {
            ResourceSpriteCacheIterator after(hint);
            after.node = NextRedBlackTreeNode(after.node);
            bool after_position = !before_position;
            if (!before_position)
                after_position = ResourceSpriteCacheKeyLess(ResourceSpriteTileKey(hint.node), ResourceSpriteTileKeyOfValue()(entry));
            if (!before_position && after_position && (after.node == header
                || ResourceSpriteCacheKeyLess(ResourceSpriteTileKeyOfValue()(entry), ResourceSpriteTileKey(after.node)))) {
                if (hint.node->right == nullptr)
                    return InsertResourceSpriteTileNode(this, nullptr, hint.node, entry, hint.node);
                else
                    return InsertResourceSpriteTileNode(this, after.node, after.node, entry, nullptr);
            } else {
                if (before_position == after_position)
                    return hint;
                else
                    return InsertResourceSpriteTile(this, &entry).iterator;
            }
        }
    }
}

RedBlackTreeNode * EraseRedBlackTreeNode(RedBlackTreeNode * node, RedBlackTreeNode *& root,
    RedBlackTreeNode *& first, RedBlackTreeNode *& last)
{
    RedBlackTreeNode * removed = node;
    RedBlackTreeNode * child;
    RedBlackTreeNode * parent;
    if (removed->left == nullptr)
        child = removed->right;
    else if (removed->right == nullptr)
        child = removed->left;
    else {
        removed = removed->right;
        while (removed->left != nullptr)
            removed = removed->left;
        child = removed->right;
    }
    if (removed != node) {
        node->left->parent = removed;
        removed->left = node->left;
        if (removed != node->right) {
            parent = removed->parent;
            if (child != nullptr)
                child->parent = removed->parent;
            removed->parent->left = child;
            removed->right = node->right;
            node->right->parent = removed;
        } else {
            parent = removed;
        }
        if (root == node)
            root = removed;
        else if (node->parent->left == node)
            node->parent->left = removed;
        else
            node->parent->right = removed;
        removed->parent = node->parent;
        bool black = removed->black;
        removed->black = node->black;
        node->black = black;
        removed = node;
    } else {
        parent = removed->parent;
        if (child != nullptr)
            child->parent = removed->parent;
        if (root == node)
            root = child;
        else if (node->parent->left == node)
            node->parent->left = child;
        else
            node->parent->right = child;
        if (first == node) {
            if (node->right == nullptr)
                first = node->parent;
            else {
                RedBlackTreeNode * minimum = child;
                while (minimum->left != nullptr)
                    minimum = minimum->left;
                first = minimum;
            }
        }
        if (last == node) {
            if (node->left == nullptr)
                last = node->parent;
            else {
                RedBlackTreeNode * maximum = child;
                while (maximum->right != nullptr)
                    maximum = maximum->right;
                last = maximum;
            }
        }
    }
    if (removed->black != false) {
        while (child != root && (child == nullptr || child->black == true)) {
            if (child == parent->left) {
                RedBlackTreeNode * sibling = parent->right;
                if (sibling->black == false) {
                    sibling->black = true;
                    parent->black = false;
                    RotateRedBlackTreeLeft(parent, root);
                    sibling = parent->right;
                }
                if ((sibling->left == nullptr || sibling->left->black == true)
                    && (sibling->right == nullptr || sibling->right->black == true)) {
                    sibling->black = false;
                    child = parent;
                    parent = parent->parent;
                } else {
                    if (sibling->right == nullptr || sibling->right->black == true) {
                        if (sibling->left != nullptr)
                            sibling->left->black = true;
                        sibling->black = false;
                        RotateRedBlackTreeRight(sibling, root);
                        sibling = parent->right;
                    }
                    sibling->black = parent->black;
                    parent->black = true;
                    if (sibling->right != nullptr)
                        sibling->right->black = true;
                    RotateRedBlackTreeLeft(parent, root);
                    break;
                }
            } else {
                RedBlackTreeNode * sibling = parent->left;
                if (sibling->black == false) {
                    sibling->black = true;
                    parent->black = false;
                    RotateRedBlackTreeRight(parent, root);
                    sibling = parent->left;
                }
                if ((sibling->right == nullptr || sibling->right->black == true)
                    && (sibling->left == nullptr || sibling->left->black == true)) {
                    sibling->black = false;
                    child = parent;
                    parent = parent->parent;
                } else {
                    if (sibling->left == nullptr || sibling->left->black == true) {
                        if (sibling->right != nullptr)
                            sibling->right->black = true;
                        sibling->black = false;
                        RotateRedBlackTreeLeft(sibling, root);
                        sibling = parent->left;
                    }
                    sibling->black = parent->black;
                    parent->black = true;
                    if (sibling->left != nullptr)
                        sibling->left->black = true;
                    RotateRedBlackTreeRight(parent, root);
                    break;
                }
            }
        }
        if (child != nullptr)
            child->black = true;
    }
    return removed;
}


extern "C" ResourceSpriteCacheIterator InsertResourceSpritePaletteNode(ResourceSpritePaletteCache * cache,
    RedBlackTreeNode * position, RedBlackTreeNode * parent_base,
    ResourceSpritePaletteEntry const & entry, RedBlackTreeNode * right_hint)
{
    RedBlackTreeNode * parent = parent_base;
    ResourceSpritePaletteNode * node;
    if (parent == cache->header || (right_hint == nullptr
        && (position != nullptr || ResourceSpriteCacheKeyLess(entry.source,
            static_cast<ResourceSpritePaletteNode *>(parent)->entry.source)))) {
        node = ConstructResourceSpriteCacheNode<ResourceSpritePaletteNode, ResourceSpritePaletteStoredEntry>(entry);
        parent->left = node;
        if (parent == cache->header) {
            parent->parent = node;
            cache->header->right = node;
        } else if (parent == cache->header->left) {
            cache->header->left = node;
        }
    } else {
        node = ConstructResourceSpriteCacheNode<ResourceSpritePaletteNode, ResourceSpritePaletteStoredEntry>(entry);
        parent->right = node;
        if (parent == cache->header->right)
            cache->header->right = node;
    }
    node->parent = parent;
    node->left = nullptr;
    node->right = nullptr;
    RebalanceRedBlackTreeAfterInsert(node, cache->header->parent);
    ++cache->count;
    return ResourceSpriteCacheIterator(node);
}


extern "C" ResourceSpritePaletteInsertResult InsertResourceSpritePalette(ResourceSpritePaletteCache * cache,
    ResourceSpritePaletteEntry const * entry)
{
    RedBlackTreeNode * parent = cache->header;
    ResourceSpritePaletteNode * position = static_cast<ResourceSpritePaletteNode *>(parent->parent);
    bool less = true;
    while (position != nullptr) {
        parent = position;
        less = ResourceSpriteCacheKeyLess(entry->source, position->entry.source);
        position = less ? static_cast<ResourceSpritePaletteNode *>(position->left)
            : static_cast<ResourceSpritePaletteNode *>(position->right);
    }
    ResourceSpriteCacheIterator previous(parent);
    if (less) {
        ResourceSpriteCacheIterator begin(cache->header->left);
        if (previous == begin)
            return ResourceSpritePaletteInsertResult(InsertResourceSpritePaletteNode(cache, position, parent, *entry, nullptr), true);
        previous.node = PreviousRedBlackTreeNode(previous.node);
    }
    if (ResourceSpriteCacheKeyLess(static_cast<ResourceSpritePaletteNode *>(previous.node)->entry.source, entry->source))
        return ResourceSpritePaletteInsertResult(InsertResourceSpritePaletteNode(cache, position, parent, *entry, nullptr), true);
    return ResourceSpritePaletteInsertResult(previous, false);
}

struct ResourceSpritePaletteKeyOfValue {
    IndexedResourcePaletteBank const * const & operator()(ResourceSpritePaletteEntry const & value) const
    {
        return value.source;
    }
    IndexedResourcePaletteBank const * const & operator()(ResourceSpritePaletteStoredEntry const & value) const
    {
        return value.source;
    }
};

static inline IndexedResourcePaletteBank const * const & ResourceSpritePaletteKey(RedBlackTreeNode * node)
{
    return ResourceSpritePaletteKeyOfValue()(static_cast<ResourceSpritePaletteNode *>(node)->entry);
}

ResourceSpriteCacheIterator ResourceSpritePaletteCache::InsertWithHint(
    ResourceSpriteCacheIterator hint, ResourceSpritePaletteEntry const & entry)
{
    if (hint.node == header->left) {
        if (count == 0)
            return InsertResourceSpritePalette(this, &entry).iterator;
        if (ResourceSpriteCacheKeyLess(ResourceSpritePaletteKeyOfValue()(entry), ResourceSpritePaletteKey(hint.node))) {
            return InsertResourceSpritePaletteNode(this, hint.node, hint.node, entry, nullptr);
        } else {
            bool after_position = ResourceSpriteCacheKeyLess(ResourceSpritePaletteKey(hint.node), ResourceSpritePaletteKeyOfValue()(entry));
            if (!after_position)
                return hint;
            ResourceSpriteCacheIterator after(hint);
            after.node = NextRedBlackTreeNode(after.node);
            if (after.node == header)
                return InsertResourceSpritePaletteNode(this, nullptr, hint.node, entry, hint.node);
            if (ResourceSpriteCacheKeyLess(ResourceSpritePaletteKeyOfValue()(entry), ResourceSpritePaletteKey(after.node))) {
                if (hint.node->right == nullptr)
                    return InsertResourceSpritePaletteNode(this, nullptr, hint.node, entry, hint.node);
                else
                    return InsertResourceSpritePaletteNode(this, after.node, after.node, entry, nullptr);
            } else {
                return InsertResourceSpritePalette(this, &entry).iterator;
            }
        }
    } else if (hint.node == header) {
        if (ResourceSpriteCacheKeyLess(ResourceSpritePaletteKey(header->right), ResourceSpritePaletteKeyOfValue()(entry)))
            return InsertResourceSpritePaletteNode(this, nullptr, header->right, entry, header);
        else
            return InsertResourceSpritePalette(this, &entry).iterator;
    } else {
        ResourceSpriteCacheIterator before(hint);
        before.node = PreviousRedBlackTreeNode(before.node);
        bool before_position = ResourceSpriteCacheKeyLess(ResourceSpritePaletteKeyOfValue()(entry), ResourceSpritePaletteKey(hint.node));
        if (before_position && ResourceSpriteCacheKeyLess(ResourceSpritePaletteKey(before.node), ResourceSpritePaletteKeyOfValue()(entry))) {
            if (before.node->right == nullptr)
                return InsertResourceSpritePaletteNode(this, nullptr, before.node, entry, before.node);
            else
                return InsertResourceSpritePaletteNode(this, hint.node, hint.node, entry, nullptr);
        } else {
            ResourceSpriteCacheIterator after(hint);
            after.node = NextRedBlackTreeNode(after.node);
            bool after_position = !before_position;
            if (!before_position)
                after_position = ResourceSpriteCacheKeyLess(ResourceSpritePaletteKey(hint.node), ResourceSpritePaletteKeyOfValue()(entry));
            if (!before_position && after_position && (after.node == header
                || ResourceSpriteCacheKeyLess(ResourceSpritePaletteKeyOfValue()(entry), ResourceSpritePaletteKey(after.node)))) {
                if (hint.node->right == nullptr)
                    return InsertResourceSpritePaletteNode(this, nullptr, hint.node, entry, hint.node);
                else
                    return InsertResourceSpritePaletteNode(this, after.node, after.node, entry, nullptr);
            } else {
                if (before_position == after_position)
                    return hint;
                else
                    return InsertResourceSpritePalette(this, &entry).iterator;
            }
        }
    }
}

RedBlackTreeNode * NextRedBlackTreeNode(RedBlackTreeNode * node)
{
    if (node->right != 0)
    {
        node = node->right;
        while (node->left != 0)
            node = node->left;
    }
    else
    {
        RedBlackTreeNode * parent = node->parent;
        while (node == parent->right)
        {
            node = parent;
            parent = parent->parent;
        }
        if (node->right != parent)
            node = parent;
    }
    return node;
}

void EraseResourceSpriteTileNodes(ResourceSpriteTileCache * cache, ResourceSpriteTileNode * node)
{
    while (node)
    {
        EraseResourceSpriteTileNodes(cache, (ResourceSpriteTileNode *)node->right);
        ResourceSpriteTileNode * left = (ResourceSpriteTileNode *)node->left;
        if (node) free(node);
        node = left;
    }
}

void EraseResourceSpritePaletteNodes(ResourceSpritePaletteCache * cache, ResourceSpritePaletteNode * node)
{
    while (node)
    {
        EraseResourceSpritePaletteNodes(cache, (ResourceSpritePaletteNode *)node->right);
        ResourceSpritePaletteNode * left = (ResourceSpritePaletteNode *)node->left;
        if (node) free(node);
        node = left;
    }
}

extern u8 const gResourceSpritePackedCellSizes[];

static inline ResourceSpriteCacheConstIterator FindResourceTileCacheEntry(
    ResourceSpriteTileCache const & cache, IndexedResourceTileUnit const * const & source,
    ResourceSpriteTileCache const * & end_cache)
{
    RedBlackTreeNode const * candidate = cache.header;
    ResourceSpriteTileNode const * node = static_cast<ResourceSpriteTileNode const *>(candidate->parent);
    // Keep the receiver live for the end-iterator read after traversal.
    register ResourceSpriteTileCache const * receiver asm("r12") = &cache;
    asm ("" : "+r"(receiver) : "l"(node), "l"(candidate));
    end_cache = receiver;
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
    ResourceSpritePaletteCache const & cache, IndexedResourcePaletteBank const * const & source,
    ResourceSpritePaletteCache const * & end_cache)
{
    RedBlackTreeNode const * candidate = cache.header;
    ResourceSpritePaletteNode const * node = static_cast<ResourceSpritePaletteNode const *>(candidate->parent);
    register ResourceSpritePaletteCache const * receiver asm("r12") = &cache;
    asm ("" : "+r"(receiver) : "l"(node), "l"(candidate));
    end_cache = receiver;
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

static inline i32 ResolveCachedTileIndex(ResourceSpriteRendererStorage & storage, ResourceSpriteTileCache const & cache,
    IndexedResourceTileUnit const * const & source)
{
    ResourceSpriteTileCache const * end_cache;
    ResourceSpriteCacheConstIterator entry = FindResourceTileCacheEntry(cache, source, end_cache);
    RedBlackTreeNode * const volatile & header = end_cache->header;
    ResourceSpriteCacheConstIterator end(header);
    return entry != end
        ? static_cast<i32>(GetObjTileIndex(&storage.tiles,
            static_cast<ResourceSpriteTileNode const *>(entry.node)->entry.handle))
        : -1;
}

static inline i32 ResolveCachedPaletteBank(ResourceSpriteRendererStorage & storage, ResourceSpritePaletteCache const & cache,
    IndexedResourcePaletteBank const * const & source)
{
    ResourceSpritePaletteCache const * end_cache;
    ResourceSpriteCacheConstIterator entry = FindResourcePaletteCacheEntry(cache, source, end_cache);
    RedBlackTreeNode * const volatile & header = end_cache->header;
    ResourceSpriteCacheConstIterator end(header);
    return entry != end
        ? static_cast<i32>(GetObjPaletteBank(&storage.palettes,
            static_cast<ResourceSpritePaletteNode const *>(entry.node)->entry.handle))
        : -1;
}

void DrawCachedResourceSprites(ResourceSpriteRendererStorage * storage, HardwareSpriteBufferState * buffer,
    IndexedResourceGroupResult const * group, i32 x, i32 y)
{
    IndexedResourceTileUnit const * tiles = group->tiles.GetData();
    IndexedResourcePaletteBank const * palettes = group->palettes.GetData();
    HardwareSpriteOamRecord const * current = group->sprites.Data();
    HardwareSpriteOamRecord const * end = current + group->sprites.Count();
    for (; current != end; ++current) {
        HardwareSpriteOamRecord sprite = *current;
        i16 const local_x = sprite.x;
        i32 screen_x = local_x;
        screen_x += x;
        if (screen_x >= 240)
            continue;
        i32 screen_y = sprite.y;
        screen_y += y;
        if (screen_y >= 160)
            continue;
        u32 cell = sprite.shape * 4 + sprite.size;
        u32 sizes = gResourceSpritePackedCellSizes[cell / 2] >> ((cell & 1) * 4);
        if (screen_x + (8 << (sizes & 3)) <= 0)
            continue;
        if (screen_y + (8 << ((sizes >> 2) & 3)) <= 0)
            continue;
        IndexedResourceTileUnit const * const tile_source = tiles + sprite.tile_index;
        ResourceSpriteTileCache const & tile_cache = storage->tile_cache;
        i32 tile_index = ResolveCachedTileIndex(*storage, tile_cache, tile_source);
        if (tile_index < 0)
            continue;
        IndexedResourcePaletteBank const * const palette_source = palettes + sprite.palette_bank;
        ResourceSpritePaletteCache const & palette_cache = storage->palette_cache;
        i32 palette_bank = ResolveCachedPaletteBank(*storage, palette_cache, palette_source);
        if (palette_bank < 0)
            continue;
        sprite.y = screen_y;
        sprite.x = screen_x;
        sprite.tile_index = tile_index;
        sprite.palette_bank = palette_bank;
        u32 index = buffer->sprite_count;
        if (index < ARRAY_COUNT(buffer->sprites)) {
            HardwareSpriteOamWords & target = buffer->sprites[index].words;
            // Attribute writes leave the slot's affine coefficient intact.
            memcpy(&target, &sprite, offsetof(HardwareSpriteOamWords, affine_coefficient));
            buffer->sprite_count = index + 1;
        }
    }
}

inline ResourceSpriteTileCache::ResourceSpriteTileCache(Allocator const & input)
    : allocator(NodeAllocator(input)), header(nullptr)
{
    ResourceSpriteTileNode * node = static_cast<ResourceSpriteTileNode *>(malloc(sizeof(ResourceSpriteTileNode)));
    if (node == nullptr)
        node = static_cast<ResourceSpriteTileNode *>(RetryMemoryAllocation(sizeof(ResourceSpriteTileNode)));
    header = node;
    count = 0;
    unk_0C = 0;
    node->black = false;
    node->parent = nullptr;
    header->left = header;
    header->right = header;
}

inline ResourceSpritePaletteCache::ResourceSpritePaletteCache(Allocator const & input)
    : allocator(NodeAllocator(input)), header(nullptr)
{
    ResourceSpritePaletteNode * node = static_cast<ResourceSpritePaletteNode *>(malloc(sizeof(ResourceSpritePaletteNode)));
    if (node == nullptr)
        node = static_cast<ResourceSpritePaletteNode *>(RetryMemoryAllocation(sizeof(ResourceSpritePaletteNode)));
    header = node;
    count = 0;
    unk_0C = 0;
    node->black = false;
    node->parent = nullptr;
    header->left = header;
    header->right = header;
}

ResourceSpriteRendererStorage::ResourceSpriteRendererStorage()
    : tiles(), tile_cache(), palettes(), palette_cache()
{
}
