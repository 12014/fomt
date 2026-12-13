#ifndef SHOP_RESOURCE_SLOTS_HH
#define SHOP_RESOURCE_SLOTS_HH

#include "red_black_tree.hh"

#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
// UpdateShopScreenDisplay builds two temporary maps, keyed by a visible row's
// tile or palette source pointer. The value selects one of its nine OBJ slots.
// JP draws the corresponding rows directly and does not create these maps.
struct ShopResourceSlotEntry {
    void const * source;
    u32 slot;
};

struct ShopResourceSlotStoredEntry {
    void const * const source;
    u32 slot;
    ShopResourceSlotStoredEntry(ShopResourceSlotEntry const & value)
        : source(value.source), slot(value.slot) {}
};

struct ShopResourceSlotNode : RedBlackTreeNode {
    ShopResourceSlotStoredEntry entry;
};

struct ShopResourceSlotIterator;

// The separately allocated header owns root/first/last links. Only +0x0C is
// initialized among these two otherwise unidentified words.
struct ShopResourceSlotMap {
    u32 unk_00;
    RedBlackTreeNode * header;
    u32 count;
    u32 unk_0C;
    ShopResourceSlotIterator InsertWithHint(ShopResourceSlotIterator hint,
        ShopResourceSlotEntry const & entry);
};

struct ShopResourceSlotIterator {
    ShopResourceSlotIterator() {}
    explicit ShopResourceSlotIterator(RedBlackTreeNode * value) : node(value) {}
    ShopResourceSlotIterator(ShopResourceSlotIterator const & other) : node(other.node) {}
    RedBlackTreeNode * node;
};
inline bool operator==(ShopResourceSlotIterator const & first, ShopResourceSlotIterator const & second)
{
    return first.node == second.node;
}
struct ShopResourceSlotInsertResult {
    ShopResourceSlotInsertResult(ShopResourceSlotIterator const & position, bool success)
        : iterator(position), inserted(success) {}
    ShopResourceSlotIterator iterator;
    bool inserted;
};


EXTERN_C
// Release the subtree's nodes; the caller separately frees its header.
void EraseShopResourceSlotNodes(ShopResourceSlotMap * map, ShopResourceSlotNode * node);
ShopResourceSlotIterator InsertShopResourceSlotNode(ShopResourceSlotMap * map,
    RedBlackTreeNode * position, RedBlackTreeNode * parent,
    ShopResourceSlotEntry const & entry, RedBlackTreeNode * right_hint);
// Existing source pointers keep their previous slot and return inserted=false.
ShopResourceSlotInsertResult InsertShopResourceSlot(ShopResourceSlotMap * map,
    ShopResourceSlotEntry const * entry);
EXTERN_C_END
#endif

#endif // SHOP_RESOURCE_SLOTS_HH
