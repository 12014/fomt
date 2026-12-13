#ifndef SHOP_COMMON_HH
#define SHOP_COMMON_HH

#include "hardware_context.hh"
#include "smart_ptr.hh"
#include "hardware_dma.hh"
#include "hardware_sound.hh"
#include "scroll_state.hh"
#include "ui_state.hh"
#include "ui_vcount.hh"
#include "ui_quantity_selector.hh"
#include "resource_handle.hh"
#include "obj_tile_collection_storage.hh"
#include "obj_palette_pool.hh"
#include "new_game_ui.hh"

struct GameStateSaveImage;

static inline DmaTransferDescriptor const & MakeShopTransfer(DmaTransferDescriptor & transfer,
    void const * source, void * destination, u32 size)
{
    // Pass the address of the local descriptor independently of the SetCopy return register.
    transfer.SetCopy(source, destination, size);
    return transfer;
}

// Overrides provide the icon and description directly. Other entries use a Food id.
struct ShopMealMenuEntry {
    u32 food_or_icon_id;
    u32 price;
    char const * description_override;
    u32 uses_description_override;
    i32 stamina_change;
    i32 fatigue_change;
    u32 unk_18;
};

struct ShopMealOrder {
    u32 icon_id;
    u32 unk_04;
    i32 stamina_change;
    i32 fatigue_change;
};

// Shop rows and catalog indices are plain records. Unused slots are left
// uninitialized, and insertion and erasure operate on the counted range.
template<class T, u32 Capacity>
struct ShopScreenList {
    u32 count;
    T entries[Capacity];

    ShopScreenList() : count(0) {}
    ~ShopScreenList() { destroy_ptrs(Begin(), End()); }
    u32 Size() const { return count; }
    T * Begin() { return entries; }
    T * End() { return entries + count; }
    void PushBack(T const & value)
    {
        if (count < Capacity) {
            new (End()) T(value);
            ++count;
        }
    }
    void Erase(T * position)
    {
        if (count != 0) {
            T * last = End();
            if (position + 1 != last) {
                typedef typename __type_traits<T>::has_trivial_assignment_operator Trait;
                copy_ptrs_inl(position + 1, last, position, Trait());
            }
            (last - 1)->~T();
            --count;
        }
    }
    T & operator[](u32 index)
    {
        return entries[index];
    }
};

// The native list stores forty 16-byte rows, followed by forty catalog indices.
// Rows reference native 4bpp tiles and an independent palette.
struct ShopScreenRow {
    i16 y;
    i32 x;
    void const * tiles;
    IndexedResourcePaletteBank const * palette;
};

struct ShopScreenSprite {
    explicit ShopScreenSprite(IndexedResourceProvider * provider, u32 index = 0)
        : x(0), y(0), handle(provider, index, 0x100), visible(0) {}
    i16 x;
    i16 y;
    IndexedResourceHandle handle;
    IndexedResourceSpriteParameters parameters;
    u8 visible;
};

// The cursor has a word-sized vertical position, unlike the other sprites.
// Cursor Y is initialized as its own word-sized position value.
struct ShopScreenCursorY {
    i32 value;
    ShopScreenCursorY(i32 initial) : value(initial) {}
};
struct ShopScreenCursor {
    explicit ShopScreenCursor(IndexedResourceProvider * provider)
        : x(12), y(40), handle(provider, 0, 0x100), visible(1), scroll_frames(0) {}
    i16 x;
    ShopScreenCursorY y;
    IndexedResourceHandle handle;
    IndexedResourceSpriteParameters parameters;
    u8 visible;
    i32 scroll_frames;
};

// Item palette owners are empty during construction, then reset with their tile slots.
struct ShopScreenItemPalette : ObjPaletteCollectionEntry {
    ShopScreenItemPalette() : ObjPaletteCollectionEntry(false) {}
};

#pragma interface "shop_common.hh"
struct ShopScreenCore : HardwareContext {
    explicit ShopScreenCore(GameStateSaveImage * image);
    virtual ~ShopScreenCore();

    GameStateSaveImage * save;
    i16 scroll_y;
    u32 selected_row;
    i32 previous_selected_row;
    HardwareMusicPlayerSlot music;
    SmartPtr<ScrollState> scroll;
    // Fixed native capacities, not counts of the current shop's ROM catalog.
    ShopScreenList<ShopScreenRow, 40> rows;
    ShopScreenList<u32, 40> catalog;
    UiStateOwner dialog;
    i32 previous_dialog_state;
    i32 dialog_state;
    ObjTileCollectionEntry money_label_tiles;
    ObjPaletteCollectionEntry money_label_palette;
    ObjTileCollectionEntry cursor_tiles;
    ObjPaletteCollectionEntry cursor_palette;
    ObjTileCollectionEntry up_arrow_tiles;
    ObjTileCollectionEntry down_arrow_tiles;
    ObjPaletteCollectionEntry navigation_arrow_palette;
    ObjTileCollectionEntry quantity_up_arrow_tiles;
    ObjTileCollectionEntry quantity_down_arrow_tiles;
    ObjPaletteCollectionEntry quantity_arrow_palette;
    ObjTileCollectionEntry item_tiles[9];
    ShopScreenItemPalette item_palettes[9];
    // This mask uses SetInterruptNestingMask, not InterruptGuard's API.
    u16 interrupt_mask;
    UiVCountBinding vcount;
    NewGameTextTileBuffer<2> gold_unit;
    IndexedResourceArchive arrow_archive;
    IndexedResourceArchive cursor_archive;
    IndexedResourceArchive quantity_arrow_archive;
    ShopScreenSprite up_arrow;
    ShopScreenSprite down_arrow;
    ShopScreenSprite quantity_up_arrow;
    ShopScreenSprite quantity_down_arrow;
    ShopScreenCursor cursor;
    UiPurchaseQuantitySelector quantity_selector;
    u8 confirm_pending;
    u8 confirm_ready;
    u8 cancel_pending;
    u8 cancel_ready;
};

EXTERN_C
void DrawShopMoney(ShopScreenCore * core);
void InitializeShopScreenDisplay(ShopScreenCore * core);
void UpdateShopInputState(ShopScreenCore * core, u32 row_count);
void UpdateShopScreenDisplay(ShopScreenCore * core);
void UpdateUiVCount(ShopScreenCore * core);
EXTERN_C_END

extern u16 const gShopDigitGlyphs[10];
extern char const gText_ShopCommon_GoldUnit[];
extern char const gText_ShopCommon_QuantitySuffix[];
extern char const * const gShopCommonQuantitySuffixTextRef;
extern char const gText_ShopCommon_OwnedQuantityLabel[];
extern char const * const gShopCommonOwnedQuantityLabelTextRef;

#endif // SHOP_COMMON_HH
