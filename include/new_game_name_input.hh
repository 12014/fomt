#ifndef NEW_GAME_NAME_INPUT_HH
#define NEW_GAME_NAME_INPUT_HH

#include "new_game_data.hh"

// Buffer 0 holds the Name label, then each page row has one buffer; the
// final buffer holds the mode/end buttons. The current writer emits two
// tile rows. These dimensions do not change the saved 12-byte name format.
#define NEW_GAME_NAME_INPUT_TILE_WIDTH 30
#define NEW_GAME_NAME_INPUT_TILE_HEIGHT 2
#define NEW_GAME_NAME_INPUT_KEYBOARD_BUFFER_COUNT (NEW_GAME_NAME_ENTRY_ROWS_PER_PAGE + 2)
// Foreground tile row shared by the two-row button strip and its OAM cursor.
#if defined(REGION_DE)
#define NEW_GAME_NAME_INPUT_BUTTON_ROW 18
#elif defined(REGION_JP) || defined(REGION_US) || defined(REGION_EU)
#define NEW_GAME_NAME_INPUT_BUTTON_ROW 17
#endif
#if defined(REGION_JP)
#define NEW_GAME_NAME_INPUT_PROMPT_WIDTH 6
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
#define NEW_GAME_NAME_INPUT_PROMPT_WIDTH 9
#endif

// 4bpp tiles contain 32 bytes. Each buffer has a u32 prefix and the core
// starts with an eight-byte bootstrap. Checks below bind these expressions
// to the real C++ types; DMA uploads exclude the buffer prefix.
#define NEW_GAME_NAME_INPUT_TILE_BYTES (NEW_GAME_NAME_INPUT_TILE_WIDTH * NEW_GAME_NAME_INPUT_TILE_HEIGHT * 32)
#define NEW_GAME_NAME_INPUT_PROMPT_TILE_BYTES (NEW_GAME_NAME_INPUT_PROMPT_WIDTH * NEW_GAME_NAME_INPUT_TILE_HEIGHT * 32)
#define NEW_GAME_NAME_INPUT_BUFFER_BYTES (4 + NEW_GAME_NAME_INPUT_TILE_BYTES)
#define NEW_GAME_NAME_INPUT_PROMPT_BUFFER_BYTES (4 + NEW_GAME_NAME_INPUT_PROMPT_TILE_BYTES)
#define NEW_GAME_NAME_INPUT_CORE_TILES_OFFSET (8 + 4)
#define NEW_GAME_NAME_INPUT_CORE_PROMPT_TILES_OFFSET (8 + (NEW_GAME_NAME_INPUT_KEYBOARD_BUFFER_COUNT + 1) * NEW_GAME_NAME_INPUT_BUFFER_BYTES + 4)
#define NEW_GAME_NAME_INPUT_CORE_MUSIC_OFFSET (8 + (NEW_GAME_NAME_INPUT_KEYBOARD_BUFFER_COUNT + 1) * NEW_GAME_NAME_INPUT_BUFFER_BYTES + NEW_GAME_NAME_INPUT_PROMPT_BUFFER_BYTES)
#define NEW_GAME_NAME_INPUT_CORE_UI_OFFSET (NEW_GAME_NAME_INPUT_CORE_MUSIC_OFFSET + 8)
#define NEW_GAME_NAME_INPUT_CORE_PROMPT_OFFSET (NEW_GAME_NAME_INPUT_CORE_UI_OFFSET + 4)
#define NEW_GAME_NAME_INPUT_CORE_PAGE_OFFSET (NEW_GAME_NAME_INPUT_CORE_PROMPT_OFFSET + 4)
// Two 12-byte sprite records and two 13-byte name buffers precede finished.
#define NEW_GAME_NAME_INPUT_CORE_REDRAW_OFFSET (NEW_GAME_NAME_INPUT_CORE_PAGE_OFFSET + 4 + 2 * 12 + 2 * 13 + 1)

#ifndef __ASSEMBLER__

#include "new_game_ui.hh"
#include "scene.hh"
#include "hardware_context.hh"
#include "hardware_sound.hh"
#include "ui_state.hh"
#include "unknown_types.hh"
#include "utility/fixed_str.hh"

typedef NewGameTextTileBuffer<NEW_GAME_NAME_INPUT_TILE_WIDTH, NEW_GAME_NAME_INPUT_TILE_HEIGHT> NewGameNameInputKeyboardBuffer;
typedef NewGameTextTileBuffer<NEW_GAME_NAME_INPUT_PROMPT_WIDTH, NEW_GAME_NAME_INPUT_TILE_HEIGHT> NewGameNameInputPromptBuffer;

// Each name-input sprite has four control bytes before its native OAM record.
// Sprite 0 uses bytes 0/1 for keyboard column/row; sprite 1 uses byte 0 for
// the name-slot caret. The remaining bytes retain their unknown meanings.
// The initializer clears only the OAM record.
struct NewGameNameInputSpriteState {
    u8 column;
    u8 row;
    u8 unk_02[2];
    HardwareSpriteOamSlot attributes;
};


struct NewGameNameInputCore;

// The reusable keyboard and its core have ordinary C++ lifetimes.
// Keyboard raster and screen setup still use their existing native entries.
#pragma interface "new_game_name_input.hh"

struct NewGameNameInputScene : AScene {
    NewGameNameInputScene(char const * prompt, char const * initial_name);
    virtual ~NewGameNameInputScene();
    virtual SceneTransitionOwner Run();
    char const * GetName() const;
    NewGameNameInputCore * core;
};

// The keyboard scene owns eight two-tile-high, 30-tile-wide text buffers
// (nine in DE), followed by the current name and optional prompt buffers.
// Construction and the drawing/upload consumers confirm this physical order.
// Remaining control fields keep their unknown names; name is RAM storage.
struct NewGameNameInputCore : HardwareContext {
    NewGameNameInputCore(char const * prompt, char const * initial_name);
    virtual ~NewGameNameInputCore();
    NewGameNameInputKeyboardBuffer keyboard_buffers[NEW_GAME_NAME_INPUT_KEYBOARD_BUFFER_COUNT];
    NewGameNameInputKeyboardBuffer name_buffer;
    NewGameNameInputPromptBuffer prompt_buffer;
    // The native UI borrows these two adjacent slots, starting with player 1.
    HardwareMusicPlayerSlot music_player_1;
    HardwareMusicPlayerSlot music_player_2;
    UiStateOwner * ui_state;
    char const * prompt;
    u32 keyboard_page;
    NewGameNameInputSpriteState sprites[2];
    char name[13];
    // Confirmation uses this separate, terminated copy; editing keeps name intact.
    char normalized_name[13];
    u8 finished;
    u8 keyboard_redraw_pending;
    // The choice is applied after the dialogue has closed.
    u8 resume_editing_pending;
    u8 accept_name_pending;
    u8 unk_after_choice_flags[2];
    u32 confirmation_active;
};





EXTERN_C

// Running and edit operations use the regional layout above.
SceneTransitionOwner RunNameInputCore(NewGameNameInputCore * core);
void InitializeNameInputScreen(NewGameNameInputCore * core);
void InitializeNameInputCursorSprites(NewGameNameInputCore * core, u32 tile_index);
// Reset only the native control fields; sprite OAM and input text are untouched.
void ResetNameInputCore(NewGameNameInputCore * core);
// Clear the name field, render its fixed-width RAM name and queue the tiles.
void RenderNameInputName(NewGameNameInputCore * core);
void RenderNameInputKeyboard(NewGameNameInputCore * core);
void SubmitNameInputCursorSprites(NewGameNameInputCore * core);
// Position both cursors and select the keyboard-cell or bottom-button shape.
void UpdateNameInputCursorSprites(NewGameNameInputCore * core);
// Move the keyboard selection with wrapping and last-row/bottom-button rules.
void MoveNameInputKeyboardCursor(NewGameNameInputCore * core);
// Insert the selected keyboard character and advance the fixed name-slot caret.
void InsertNameInputCharacter(NewGameNameInputCore * core);
// Shift the remaining fixed name slots left and restore the final placeholder.
// JP has six two-byte slots; overseas versions have twelve one-byte slots.
void EraseNameInputCharacter(NewGameNameInputCore * core, u8 index);
// Trim trailing placeholders and replace interior placeholders with spaces.
// Reject names made entirely of placeholders and spaces, without changing name.
bool NormalizeNameInput(NewGameNameInputCore * core);
void ProcessNameInputKeys(NewGameNameInputCore * core);
void UpdateNameInputConfirmation(NewGameNameInputCore * core);
char const * GetNameInputCoreName(NewGameNameInputCore const * core);

EXTERN_C_END

extern NewGameNameEntryCharacterTable const gNewGameNameEntryCharacterRows;
extern char const gText_NewGameNameEntry_Placeholder[] ALIGN(4);
extern char const gText_NewGameNameEntry_NameLabel[];
extern char const gText_NewGameNameEntry_ModeKatakana[];
extern char const gText_NewGameNameEntry_ModeSymbols[];
extern char const gText_NewGameNameEntry_ModeHiragana[];
extern char const gText_NewGameNameEntry_Confirm[];
extern char const gText_NewGameNameEntry_Yes[];
extern char const gText_NewGameNameEntry_No[];

#endif // !__ASSEMBLER__


#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
extern char const gText_NewGameNameEntry_EndLatin[];
#endif
#if defined(REGION_US) || defined(REGION_EU)
extern char const gText_NewGameNameEntry_EndFullWidth[];
#endif

#endif // NEW_GAME_NAME_INPUT_HH
