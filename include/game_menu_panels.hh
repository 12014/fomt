#ifndef GAME_MENU_PANELS_HH
#define GAME_MENU_PANELS_HH

#include "prelude.h"
#include <stddef.h>
#include "hardware_context.hh"
#include "hardware_sound.hh"
#include "resource_handle.hh"
#include "ui_state.hh"
#include "utility/fixed_str.hh"
#include "game_menu_command_queue.hh"

// Coordinate-byte pairs retain the native four-byte record alignment.
// Each consumer selects pixel coordinates or tilemap coordinates.
struct ALIGN(4) MenuGridPosition {
    u8 const & GetX() const { return x; }
    u8 const & GetY() const { return y; }

    u8 x;
    u8 y;
};
extern MenuGridPosition const gMenuGridPositions[9];
extern MenuGridPosition const gMenuGridTilePositions[9];
// Shared native panel base. It owns queued drawing commands and a 16-tile
// glyph buffer; the virtual pointer follows the buffer at +0x210.
#pragma interface "game_menu_lifetimes.hh"
struct GameMenuPanel {
    HardwareLinkedList * link_list;
    GameSceneMenuCommandQueue commands;
    u32 unk_0C;
    u8 glyph_tiles[0x200];
    virtual ~GameMenuPanel();
    virtual void PruneCompletedCommands();
protected:
    GameMenuPanel(HardwareLinkedList *);
};

enum GameMenuItemIconId {
    GAME_MENU_ICON_BASKET       = 53,
    GAME_MENU_ICON_WRAPPED_ITEM = 352,
};

// A menu icon borrows its archive data. The first word is the quantity
// displayed as a decimal number when it exceeds one.
struct GameMenuItemIcon {
    inline IndexedResourceTileUnit const * GetTiles() const;
    inline IndexedResourcePaletteBank const * GetPalette() const;
    u32 quantity;
    IndexedResourceTileUnit const * tiles;
    IndexedResourcePaletteBank const * palette;
};

// Header icons and temporary icons are initialized on construction.
struct InitializedGameMenuItemIcon : GameMenuItemIcon {
    InitializedGameMenuItemIcon();
    InitializedGameMenuItemIcon(u8 const *, u16, u32);
};

static inline bool IsMenuItemIconEmpty(GameMenuItemIcon const * icon)
{
    return icon->tiles == nullptr || icon->palette == nullptr;
}

// Initialize only the active entries.
#pragma interface "game_menu.hh"
struct GameMenuIconList {
    inline GameMenuIconList(u32 const & size, GameMenuItemIcon const & value);
    GameMenuItemIcon & operator[](u32 index) { return storage[index]; }

    u32 count;
    GameMenuItemIcon storage[8];
    ~GameMenuIconList()
    {
        GameMenuItemIcon * last = storage + count;
        GameMenuItemIcon * item = storage;
        while (item != last) {
            item->~GameMenuItemIcon();
            ++item;
        }
    }
};

// Common field offsets for the two concrete panels when accessed through GameMenuPanel.
struct GameMenuPanelState {
    GameMenuIconList icons;
    HardwareDmaQueue * dma_queue;
    u8 show_header;
    InitializedGameMenuItemIcon header_icon;
    FixedStr<8> heading;
    u32 item_count;
};

#pragma interface "game_menu_lifetimes.hh"
struct GameMenuTilemapPanel : GameMenuPanel {
    GameMenuTilemapPanel(HardwareDmaQueue *, HardwareLinkedList *, u32 count,
        char const * heading, bool show_header);
    virtual ~GameMenuTilemapPanel();
    virtual void PruneCompletedCommands();
    void DrawFrame();
    void SetCellIcon(u32 index, IndexedResourceTileUnit const * tiles,
        IndexedResourcePaletteBank const * palette, u32 quantity) asm("SetMenuGridCellIconFromData");
    void SetCellIcon(u32 index, u8 const * archive, u16 icon, u32 quantity)
        asm("SetMenuGridCellIconFromArchive");
    void SetHeaderIcon(IndexedResourceTileUnit const * tiles,
        IndexedResourcePaletteBank const * palette, u32 quantity) asm("SetMenuGridHeaderIconFromData");
    void SetHeaderIcon(u8 const * archive, u16 icon, u32 quantity) asm("SetMenuGridHeaderIconFromArchive");
    GameMenuItemIcon * GetCellIcon(u32 index) asm("GetMenuPanelItemIcon");
    void ClearCellIcon(u32 index) asm("ClearMenuGridCellIcon");
    void SetCellQuantity(u32 index, u32 quantity) asm("SetMenuGridCellQuantity");
    void ClearHeaderIcon() asm("ClearMenuGridHeaderIcon");
    void SetHeaderQuantity(u32 quantity) asm("SetMenuGridHeaderQuantity");
    GameMenuIconList icons;
    HardwareDmaQueue * dma_queue;
    u8 show_header;
    InitializedGameMenuItemIcon header_icon;
    FixedStr<8> heading;
    u32 item_count;
};

struct GameMenuSpritePaletteSlot : ObjPaletteCollectionEntry {
    inline GameMenuSpritePaletteSlot();
};

struct GameMenuSpritePanel : GameMenuPanel {
    virtual ~GameMenuSpritePanel();
    void DrawFrame();
    void DrawItemIcons(HardwareSpriteBufferState * buffer);
    GameMenuSpritePanel(HardwareDmaQueue *, HardwareLinkedList *, u32 count,
        char const * heading, bool show_header);
    void SetCellIcon(u32 index, u8 const * archive, u16 icon, u32 quantity)
        asm("SetSpriteMenuCellIconFromArchive");
    GameMenuItemIcon * GetCellIcon(u32 index) asm("GetSpriteMenuCellIcon");
    void ClearCellIcon(u32 index) asm("ClearSpriteMenuCellIcon");
    void SetCellQuantity(u32 index, u32 quantity) asm("SetSpriteMenuCellQuantity");
    void SetCellIcon(u32 index, IndexedResourceTileUnit const * tiles,
        IndexedResourcePaletteBank const * palette, u32 quantity) asm("SetSpriteMenuCellIconFromData");
    void SetHeaderIcon(IndexedResourceTileUnit const * tiles,
        IndexedResourcePaletteBank const * palette, u32 quantity) asm("SetSpriteMenuHeaderIconFromData");
    void ClearHeaderIcon() asm("ClearSpriteMenuHeaderIcon");
    GameMenuIconList icons;
    HardwareDmaQueue * dma_queue;
    u8 show_header;
    InitializedGameMenuItemIcon header_icon;
    FixedStr<8> heading;
    u32 item_count;
    ObjTileCollectionEntry header_tiles;
    GameMenuSpritePaletteSlot header_palette;
    ObjTileCollectionEntry item_tiles[8];
    GameMenuSpritePaletteSlot item_palettes[8];
};


extern "C" {
void QueueMenuPanelTilemapRect(GameMenuPanel *, u16 * destination, u16 first_tile,
    u32 width, u32 height, u16 palette, u32 row_stride);
void QueueMenuPanelDecimal(GameMenuPanel *, u32 value, u16 * right_tile,
    u16 base_tile, u16 palette, u32 row_stride);
void SetMenuGridCellQuantity(GameMenuTilemapPanel *, u32 index, u32 quantity);
void SetMenuGridHeaderQuantity(GameMenuTilemapPanel *, u32 quantity);
void ClearMenuGridCellIcon(GameMenuTilemapPanel *, u32 index);
void ClearMenuGridHeaderIcon(GameMenuTilemapPanel *);
void SetSpriteMenuCellQuantity(GameMenuSpritePanel *, u32 index, u32 quantity);
void ClearSpriteMenuCellIcon(GameMenuSpritePanel *, u32 index);
void SetSpriteMenuHeaderQuantity(GameMenuSpritePanel *, u32 quantity);
void ClearSpriteMenuHeaderIcon(GameMenuSpritePanel *);
extern u8 const gActorIndexedResourceArchive[];
extern u8 const gCommonIndexedResourceArchive[];
void SetSpriteMenuCellIconFromArchive(GameMenuSpritePanel *, u32 index, u8 const * archive,
    u16 icon, u32 quantity);
void SetSpriteMenuCellIconFromData(GameMenuSpritePanel *, u32 index, IndexedResourceTileUnit const *,
    IndexedResourcePaletteBank const *, u32 quantity);
void SetSpriteMenuHeaderIconFromData(GameMenuSpritePanel *, IndexedResourceTileUnit const *,
    IndexedResourcePaletteBank const *, u32 quantity);
void SetSpriteMenuHeaderIconFromArchive(GameMenuSpritePanel *, u8 const * archive,
    u16 icon, u32 quantity);
void SetMenuGridCellIconFromArchive(GameMenuTilemapPanel *, u32 index, u8 const * archive,
    u16 icon, u32 quantity);
void SetMenuGridCellIconFromData(GameMenuTilemapPanel *, u32 index, IndexedResourceTileUnit const *,
    IndexedResourcePaletteBank const *, u32 quantity);
void SetMenuGridHeaderIconFromData(GameMenuTilemapPanel *, IndexedResourceTileUnit const *,
    IndexedResourcePaletteBank const *, u32 quantity);
void SetMenuGridHeaderIconFromArchive(GameMenuTilemapPanel *, u8 const * archive,
    u16 icon, u32 quantity);
GameMenuItemIcon * InitializeMenuItemIconFromData(GameMenuItemIcon *,
    IndexedResourceTileUnit const *, IndexedResourcePaletteBank const *, u32 quantity);
void SetMenuItemIconQuantity(GameMenuItemIcon *, u32 quantity);
u32 GetMenuItemIconQuantity(GameMenuItemIcon const *);
void LoadMenuItemIconFromArchive(GameMenuItemIcon *, u8 const * archive,
    u16 index, u32 quantity);
void SetMenuItemIconData(GameMenuItemIcon *, IndexedResourceTileUnit const *,
    IndexedResourcePaletteBank const *, u32 quantity);
void ClearMenuItemIcon(GameMenuItemIcon *);
// index must refer to one of the panel's active icon entries.
GameMenuItemIcon * GetMenuPanelItemIcon(GameMenuTilemapPanel *, u32 index);
GameMenuItemIcon * GetMenuPanelHeaderIcon(GameMenuTilemapPanel *);
GameMenuItemIcon * GetSpriteMenuCellIcon(GameMenuSpritePanel *, u32 index);
GameMenuItemIcon * GetSpriteMenuHeaderIcon(GameMenuSpritePanel *);
}

// Coordinate readers retain the native unused panel argument, without
// inventing a relationship between the left/right opaque payload types.
MenuGridPosition GetMenuGridLeftCellPosition(GameMenuPanel const *, i32);
MenuGridPosition GetMenuGridLeftHeaderPosition(GameMenuPanel const *);
MenuGridPosition GetMenuGridRightCellPosition(GameMenuPanel const *, i32);
MenuGridPosition GetMenuGridRightHeaderPosition(GameMenuPanel const *);

#endif // GAME_MENU_PANELS_HH
