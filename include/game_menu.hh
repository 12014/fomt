#ifndef GAME_MENU_HH
#define GAME_MENU_HH

#include "prelude.h"
#include "hardware_context.hh"
#include "utility/fixed_str.hh"
#include "game_menu_command_queue.hh"

#include "game_menu_panels.hh"
// Target selection indices: left header 0, left cells 1..8,
// right header 9 and right cells 10..17.
struct MenuGridNavigation {
    i32 up;
    i32 down;
    i32 left;
    i32 right;
};
extern MenuGridNavigation const gMenuGridNavigation[18];

extern char const gText_ToolStatus_GemOfTruth[];
extern char const gText_ToolStatus_EnergyLabel[];
extern char const gText_ToolStatus_ValueSeparator[];
extern char const gText_ToolStatus_EnergyFatigueLineBreak[];
extern char const gText_ToolStatus_FatigueLabel[];
extern char const gText_ToolStatus_FatigueMaximum[];
extern char const gText_ToolStatus_PedometerLabel[];
extern char const gText_ToolStatus_PedometerStepsSuffix[];

extern char const gText_ToolStatus_DescriptionQuoteOpen[];
#if defined(REGION_JP)
extern char const gText_ToolStatus_DescriptionQuoteClose[];
extern char const gText_ToolStatus_RemainingSquaresPrefix[];
#endif
extern char const gText_ToolStatus_RemainingSquaresSuffix[];

extern char const gText_AnimalStatus_Dog[];
extern char const gText_AnimalStatus_Puppy[];
extern char const gText_AnimalStatus_Chicken[];
extern char const gText_AnimalStatus_Chick[];
extern char const gText_AnimalStatus_Sick[];
extern char const gText_AnimalStatus_Unhappy[];
extern char const gText_AnimalStatus_Healthy[];

extern char const gText_ItemStatus_BasketName[];
extern char const gText_ItemStatus_BasketDescription[];
#if defined(REGION_JP)
extern char const gText_ItemStatus_BasketHoldingSuffix[];
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
extern char const gText_ItemStatus_BasketHoldingPrefix[];
extern char const gText_ItemStatus_BasketHoldingSuffix[];
#endif
extern char const gText_ItemStatus_WrappedAsPresent[];
extern char const * const gItemStatusWrappedAsPresentTextRef;

extern char const gText_ItemDiscard_Confirm[];
extern char const * const gItemDiscardConfirmTextRef;
extern char const gText_ItemDiscard_CannotDiscard[];
extern char const * const gItemDiscardCannotDiscardTextRef;
extern char const gText_ItemDiscard_Cursed[];
extern char const * const gItemDiscardCursedTextRef;

struct GameStateSaveImage;
struct Tool;
struct HeldItem;
struct RucksackItem;

#include "game_menu_lifetimes.hh"
#include "game_menu_selection.hh"

// Both concrete panels place the same state immediately after their base.
// These native accessors take that base pointer, not an invented derived view.
u32 GetMenuPanelItemCount(GameMenuPanel const *);
u8 GetMenuPanelHeaderEnabled(GameMenuPanel const *);

extern "C" {
extern u8 const gMenuSelectionHighlightArchive[];
}

extern "C" u8 const gUiHandCursorArchive[];

extern "C" {
// Actual existing native entries, not generated wrappers or aliases.
void InitializeGameMenuDisplay(GameSceneMenuCorePrefix *);
void InitializeItemSelectionMenuDisplay(GameSceneMenuCorePrefix *);
char const * FormatMenuToolDescription(GameSceneMenuCorePrefix *, FixedStr<99> &,
    Tool const &, u8 held);
char const * FormatMenuHeldItemDescription(GameSceneMenuCorePrefix *, FixedStr<99> &,
    HeldItem const *);
char const * FormatMenuRucksackItemDescription(GameSceneMenuCorePrefix *, FixedStr<99> &, RucksackItem);
void UpdateMenuCursorRendering(GameSceneMenuCursorData *);
void UpdateMenuSpriteRendering(GameSceneMenuSpriteData *);
void UpdateMenuTilemapRendering(GameSceneMenuTilemapData *);
void InitializeStorageMenuPageDisplay(GameSceneMenuTilemapData *);
void SetStorageMenuPage(GameSceneMenuTilemapData *, u32 page_index);
u32 AdvanceStorageMenuPage(GameSceneMenuTilemapData *);
u32 RetreatStorageMenuPage(GameSceneMenuTilemapData *);
}

#endif // GAME_MENU_HH
