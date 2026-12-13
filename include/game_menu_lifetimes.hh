#ifndef GAME_MENU_LIFETIMES_HH
#define GAME_MENU_LIFETIMES_HH

#include "prelude.h"
#include "hardware_context.hh"
#include "hardware_sound.hh"
#include "resource_handle.hh"
#include "ui_state.hh"
#include "utility/fixed_str.hh"
#include "game_menu_command_queue.hh"

struct GameStateSaveImage;
struct MenuGridPosition;


#include "game_menu_panels.hh"

#pragma interface "game_menu.hh"
struct GameMenuTilemapPanelOwner {
    GameMenuTilemapPanel * value;
    GameMenuTilemapPanelOwner() : value(nullptr) {}
    GameMenuTilemapPanelOwner & operator=(GameMenuTilemapPanel * input)
    {
        if (input != value)
            delete value;
        value = input;
        return *this;
    }
    GameMenuTilemapPanel * operator->() const { return value; }
    ~GameMenuTilemapPanelOwner() { delete value; }
};
struct GameMenuSpritePanelOwner {
    GameMenuSpritePanel * value;
    GameMenuSpritePanelOwner() : value(nullptr) {}
    GameMenuSpritePanelOwner & operator=(GameMenuSpritePanel * input)
    {
        if (input != value)
            delete value;
        value = input;
        return *this;
    }
    GameMenuSpritePanel * operator->() const { return value; }
    ~GameMenuSpritePanelOwner() { delete value; }
};

struct GameSceneMenuResourceState {
    u16 x;
    u16 y;
    IndexedResourceHandle handle;
    IndexedResourceSpriteParameters parameters;
    u8 visible;
    GameSceneMenuResourceState(IndexedResourceProvider * provider, u32 index, i32 delta)
        : x(0), y(0), handle(provider, index, delta), parameters(), visible(0) {}
};
#pragma interface "game_menu_lifetimes.hh"
struct GameSceneMenuCorePrefix : HardwareContext {
    GameStateSaveImage * save;
    HardwareMusicPlayerSlot music;
    IndexedResourceArchive archive;
    GameSceneMenuResourceState resource_state;
    GameMenuTilemapPanelOwner left_panel;
    GameMenuSpritePanelOwner right_panel;
    UiStateOwner ui;
    // Written by the native UI update, not initialized by this constructor.
    u32 ui_state_before_update;
    u32 ui_update_state;
protected:
    GameSceneMenuCorePrefix(GameStateSaveImage *);
public:
    void Update();
    // Native precondition: the selected panel exists and index is 0..17.
    MenuGridPosition GetCursorPosition(i32) const;
    i32 GetItemIndex(i32, i32) const;
};
// The menu owns its tilemap resources and the queued hardware commands.
struct GameSceneMenuTilemapData {
    GameSceneMenuCorePrefix * core;
    ObjTileCollectionEntry upper_arrow_tiles;
    ObjTileCollectionEntry lower_arrow_tiles;
    ObjPaletteCollectionEntry arrow_palette;
    IndexedResourceArchive archive;
    GameSceneMenuResourceState upper_arrow;
    GameSceneMenuResourceState lower_arrow;
    u32 page_index;
    GameSceneMenuCommandQueue commands;
    explicit GameSceneMenuTilemapData(GameSceneMenuCorePrefix * owner);
    ~GameSceneMenuTilemapData();
};

extern "C" void QueueMenuTilemapRect(GameSceneMenuTilemapData *, u16 * destination,
    u16 first_tile, u32 width, u32 height, u16 palette, u32 row_stride);
extern "C" void QueueMenuTilemapDecimal(GameSceneMenuTilemapData *, u32 value,
    u16 * right_tile, u16 base_tile, u16 palette, u32 row_stride);

struct GameSceneMenuCursorData {
    GameSceneMenuCorePrefix * core;
    i32 selection;
    i32 previous;
    i32 left_limit;
    i32 right_limit;
    ObjTileCollectionEntry state;
    ObjPaletteCollectionEntry resource;
    IndexedResourceArchive archive;
    GameSceneMenuResourceState sprite;
    GameSceneMenuCursorData(GameSceneMenuCorePrefix *, u32);
    // Navigation requires both panel views and a selection in 0..17.
    inline void RefreshBounds();
    i32 MoveUp();
    i32 MoveDown();
    i32 MoveLeft();
    i32 MoveRight();
    i32 SwitchPanel();
    void SetSelection(i32);

};
struct GameSceneMenuSpriteData {
    GameSceneMenuCorePrefix * core;
    IndexedResourceArchive archive;
    GameSceneMenuResourceState sprite;
    ObjTileCollectionEntry state;
    ObjPaletteCollectionEntry resource;
    u32 highlighted_slot;
    u32 highlighted_page;
    u8 highlight_visible;
    GameSceneMenuSpriteData(GameSceneMenuCorePrefix *);
    void Show(i32, u32);
    void Hide();
    u32 GetHighlightedSlot() const;
    u32 GetHighlightedPage() const;
};
#pragma interface "game_menu.hh"
struct GameSceneMenuCursorDataOwner {
    GameSceneMenuCursorData * value;
    GameSceneMenuCursorDataOwner() : value(nullptr) {}
    GameSceneMenuCursorDataOwner & operator=(GameSceneMenuCursorData * input)
    {
        if (input != value)
            delete value;
        value = input;
        return *this;
    }
    ~GameSceneMenuCursorDataOwner() { delete value; }
};
struct GameSceneMenuSpriteDataOwner {
    GameSceneMenuSpriteData * value;
    GameSceneMenuSpriteDataOwner() : value(nullptr) {}
    GameSceneMenuSpriteDataOwner & operator=(GameSceneMenuSpriteData * input)
    {
        if (input != value)
            delete value;
        value = input;
        return *this;
    }
    ~GameSceneMenuSpriteDataOwner() { delete value; }
};
struct GameSceneMenuTilemapDataOwner {
    GameSceneMenuTilemapData * value;
    GameSceneMenuTilemapDataOwner() : value(nullptr) {}
    GameSceneMenuTilemapDataOwner & operator=(GameSceneMenuTilemapData * input)
    {
        if (input != value)
            delete value;
        value = input;
        return *this;
    }
    ~GameSceneMenuTilemapDataOwner() { delete value; }
};


#pragma interface "game_menu_lifetimes.hh"
#include "game_menu_selection.hh"

#pragma interface "game_menu_lifetimes.hh"

// Keep cleanup visible to actual derived/member callers. agbcp emits the
// panel entry precedes the implicitly generated core cleanup.
inline GameMenuSpritePanel::~GameMenuSpritePanel()
{
}


#endif // GAME_MENU_LIFETIMES_HH
