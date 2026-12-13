#ifndef GAME_MENU_SELECTION_HH
#define GAME_MENU_SELECTION_HH

#include "game_menu_lifetimes.hh"
#include "smart_ptr.hh"

struct Tool;

#pragma interface "game_menu_selection.hh"

// Concrete scene cores add their own payload after this common 0x98 prefix.
struct GameSceneMenuSelectionCore : GameSceneMenuCorePrefix {
    SmartPtr<GameSceneMenuCursorData> cursor;
    SmartPtr<GameSceneMenuSpriteData> sprite;
    SmartPtr<GameSceneMenuTilemapData> tilemap;
protected:
    GameSceneMenuSelectionCore(GameStateSaveImage *);
public:
    void Update();
    bool IsCursedTool(Tool tool) const;
};

#endif // GAME_MENU_SELECTION_HH
