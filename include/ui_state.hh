#ifndef UI_STATE_HH
#define UI_STATE_HH

#include "prelude.h"
#include "ui_text_commands.hh"
#include "scene_text_variable_lifetimes.hh"
#include "ui_portrait.hh"
#include "gbaio.h"
#include "gbasvc.h"
#include "ui_text_stream.hh"
#include "resource_handle.hh"
#include "obj_palette_collection.hh"
#include "hardware_dma.hh"
#include "utility/container_algorithms.hh"
#include "hardware_linked_list.hh"
#include "obj_tile_collection.hh"
#include "utility/fixed_str.hh"

struct HardwareInputState;
struct HardwareSpriteBufferState;
struct HardwareDisplayState;
struct ObjTileCollection;
struct ObjPaletteCollection;
struct ObjPaletteCollectionEntry;
struct HardwareMusicPlayerSlot;
struct HardwareInterruptList;
struct IndexedResourceGroupResult;

EXTERN_C
extern u8 const gUiHeartIndicatorArchive[];
EXTERN_C_END

struct UiStateOwner;

enum UiWindowSound
{
    UI_SOUND_OPEN = 1 << 0,
    UI_SOUND_BIT_1 = 1 << 1, // Toggled by menus without a corresponding sound check.
    UI_SOUND_TEXT = 1 << 2,
    UI_SOUND_WAIT = 1 << 3,
    UI_SOUND_MOVE_CHOICE = 1 << 4,
    UI_SOUND_CONFIRM_CHOICE = 1 << 5,
};

EXTERN_C
u32 ClearUiStateLowFlags(UiStateOwner const &, u32 flag_mask);
u32 SetUiStateLowFlags(UiStateOwner const &, u32 flag_mask);
EXTERN_C_END

// Eight returned parameter bytes; their individual roles are still unknown.
struct UiStateByteParameters {
    u8 * Begin() { return bytes; }
    u8 * End() { return bytes + ARRAY_COUNT(bytes); }
    u8 & operator[](u32 index) { return bytes[index]; }
    u8 bytes[8];
};

// One returned byte; its role is still unknown.
struct UiStateByteValue {
    explicit UiStateByteValue(u8 input) : value(input) {}
    u8 value;
};

struct UiStatePayload;

struct UiStateOwner
{
    UiStateOwner(u32 arg_1, u32 arg_2, u32 arg_3, u32 arg_4,
        ObjTileCollection const & shared, ObjPaletteCollection const & resources);
    ~UiStateOwner();
    i32 GetState() const;
    // Preserve the previous raw gate byte, rather than normalizing it to bool.
    u8 DisableResume() const;
    u8 EnableResume() const;
    // Zero while choosing; otherwise the stored choice index, not a pointer.
    // This is not a completion query for unrelated window phases.
    u32 GetChoiceResult() const;
    i32 Update(HardwareInputState * state, HardwareSpriteBufferState * sprites,
        HardwareDisplayState * display, HardwareLinkedList * links, HardwareInterruptList * manager,
        HardwareMusicPlayerSlot * music) const;
    // These take an archive level index, not a character ID. GameScene owns
    // the love-value to level mapping used by the script-facing operation.
    void ShowPortrait(u32 index) const;
    void ShowHeartIndicator(u32 level) const;
    void HideHeartIndicator() const;

    UiStatePayload * value;
};

struct GameSceneTalkWindowOwner {
    UiStateOwner * value;

    GameSceneTalkWindowOwner() : value(nullptr) {}
    GameSceneTalkWindowOwner(UiStateOwner * window) : value(window) {}
    inline GameSceneTalkWindowOwner(void * storage, u32 palette, u32 const & mode,
        ObjTileCollection const & tiles = ObjTileCollection(),
        ObjPaletteCollection const & palettes = ObjPaletteCollection());
    ~GameSceneTalkWindowOwner() { delete value; }
    UiStateOwner * Get() const { return value; }
    UiStateOwner * operator->() const { return value; }
    GameSceneTalkWindowOwner & operator=(UiStateOwner * next)
    {
        if (next != value)
            delete value;
        value = next;
        return *this;
    }
};

// Keep the constructor return in the talk window initializer. Placement new
// changes register reuse later in the horse race scene constructor.
extern "C" UiStateOwner * ConstructUiStateOwner(void * storage,
    u32 background, u32 screen, u32 palette, u32 mode,
    ObjTileCollection const & tiles, ObjPaletteCollection const & palettes)
    asm("__12UiStateOwnerUiUiUiUiRC17ObjTileCollectionRC20ObjPaletteCollection");

inline GameSceneTalkWindowOwner::GameSceneTalkWindowOwner(void * storage,
    u32 palette, u32 const & mode, ObjTileCollection const & tiles,
    ObjPaletteCollection const & palettes)
    : value(ConstructUiStateOwner(storage, 0, 31, palette, mode, tiles, palettes))
{
}

EXTERN_C

extern u8 const gUiHandCursorArchive[];
extern u8 const gDialogueChoiceCursorArchive[];

u8 IsUiTextOutputUploadPending(UiTextRowOutput const * object);
void SetUiTextOutputCursor(UiTextRowOutput * object, u32 arg_1, u32 arg_2);

// Emit the three visible rows, retaining OAM affine coefficients.
void DrawUiTextRows(UiTextRowOutput * object, HardwareSpriteBufferState * sprites);

void UploadUiTextRows(UiTextRowOutput * object);
int GetUiTextOutputPhysicalRow(UiTextRowOutput const * object, int index);
UiTextRow * func_080512C8(UiTextRowOutput const * object, u32 index);
UiTextRow * func_080512D0(UiTextRowOutput const * object, u32 index);

extern "C" void BeginUiWindowClose(UiStatePayload * payload);
extern "C" void CloseUiWindowPayloadImmediately(UiStatePayload * payload);
extern "C" void HideUiPortrait(UiStatePayload * payload);
extern "C" void HideUiNameplate(UiStatePayload * payload);
EC void CloseUiWindowImmediately(UiStateOwner const * object);
EC void SetUiWindowText(UiStateOwner const * object, char const * text);

// Existing C adapter ABI. Message adapters pass encoded text, a u16 speed
// and an optional variable store to the typed payload SetText method.
void OpenUiWindow(UiStateOwner const * object);
void OpenUiWindowImmediately(UiStateOwner const * object);
void CloseUiWindow(UiStateOwner const * object);
void SetUiWindowTextWithVariables(UiStateOwner const * object, char const * text,
    ScriptTextVariableStore * variables);
void SetUiWindowTextAtSpeed(UiStateOwner const * object, char const * text, u16 speed);
void SetUiWindowTextAtSpeedWithVariables(UiStateOwner const * object, char const * text, u16 speed,
    ScriptTextVariableStore * variables);
// Selection rows are encoded text pointers, not integer IDs. Both adapters
// receive the same substitution context as the dialogue message renderer.
void SetUiWindowChoices(UiStateOwner const * object, char const * first, char const * second,
    char const * third, char const * fourth, char const * fifth, char const * sixth,
    ScriptTextVariableStore * variables);
void SetUiWindowPromptChoices(UiStateOwner const * object, char const * prompt, char const * first,
    char const * second, char const * third, char const * fourth,
    ScriptTextVariableStore * variables);
void HideUiWindowPortrait(UiStateOwner const * object);
void SetUiWindowNameplate(UiStateOwner const * object, char const * text);
void HideUiWindowNameplate(UiStateOwner const * object);

EXTERN_C_END

static inline void ShowUiTwoChoicePrompt(UiStateOwner const * window, char const * prompt,
    char const * first, char const * second, ScriptTextVariableStore * variables)
{
    SetUiWindowPromptChoices(window, prompt, first, second, nullptr, nullptr, variables);
}

enum
{
    UI_TEXT_LAYOUT_VARIANT_COUNT = 8,
    UI_TEXT_LAYOUT_SLOT_COUNT = 6,
    UI_NAMEPLATE_TILE_BUFFER_COUNT = 3,
    UI_NAMEPLATE_CHUNK_BYTE_COUNT = 4,
    UI_NAMEPLATE_TEXT_MAX_BYTES = UI_NAMEPLATE_TILE_BUFFER_COUNT * UI_NAMEPLATE_CHUNK_BYTE_COUNT,
};

// The layout table stores one packed byte per choice. Coordinates address
// three text rows and 28 glyph columns; bit seven has no verified meaning.
struct UiTextLayoutPosition
{
    u8 row : 2;
    u8 column : 5;
    u8 unknown : 1;
} PACKED;

// Navigation receives a halfword key mask by value. The native C++ ABI
// rounds this value object to one word, rather than a scalar u16 argument.
struct UiChoiceKeyState
{
    enum
    {
        RIGHT = 0x10,
        LEFT = 0x20,
        UP = 0x40,
        DOWN = 0x80,
    };
    u16 value;
};

EC UiTextLayoutPosition GetUiChoiceLayoutPosition(u32 layout, u32 selection);
EC void RenderUiChoiceLabel(UiStatePayload *, UiTextLayoutPosition const &,
    char const *, ScriptTextVariableStore *);
EC i32 MoveUiChoiceSelection(u32 layout, i32 selection, UiChoiceKeyState keys);
// The encoded input must contain 1..12 bytes. Invalid text only disables the
// nameplate; valid input clears three owned buffers and draws up to four bytes
// into each. The portrait and the text-window state are independent.
EC void SetUiNameplateText(UiStatePayload *, char const *);

#include "decimal_text.hh"

// The empty-string fallback precedes the packed choice positions in ROM.
// The 4-byte type alignment supplies the three trailing ROM padding bytes.
struct UiTextLayoutPositionTable
{
    char empty_string;
    UiTextLayoutPosition positions[UI_TEXT_LAYOUT_VARIANT_COUNT][UI_TEXT_LAYOUT_SLOT_COUNT];
} ALIGN(4);

extern UiTextLayoutPositionTable const gUiTextLayoutPositionTable;

// These adjacent objects are loaded independently by the native UI callers.
// Keep their physical order in ui_state.cc; each has its own real relocation.
extern u32 const gUiSharedTileData[];
extern u16 const gUiSharedPaletteData[];
extern u32 const * const gUiSharedTiles;
extern u32 const gUiSharedTileByteCount;
extern u16 const * const gUiSharedPalette;
extern u32 const gUiSharedPaletteByteCount;

struct UiResourceChangeFlags
{
    bool active : 1;
    bool changed : 1;
    u8 unknown : 6;
    UiResourceChangeFlags() : active(0), changed(0) {}
};
struct UiWindowSoundFlags
{
    unsigned enabled : 6;
    unsigned unknown : 2;
    UiWindowSoundFlags() : enabled(0x3F) {}
};
// Native member order and ownership are checked against the original complete
// constructor and destructor. Opening and destruction are recovered in C++.
struct UiStatePayload
{
    UiStatePayload(u32, u32, u32, u32, ObjTileCollection const &, ObjPaletteCollection const &);
    ~UiStatePayload();
    void Open();
    void OpenImmediately();
    void SetText(char const *, u16 speed, ScriptTextVariableStore *);
    void SetChoices(char const * first, char const * second, char const * third,
        char const * fourth, char const * fifth, char const * sixth,
        ScriptTextVariableStore *);
    void SetPromptChoices(char const * prompt, char const * first, char const * second,
        char const * third, char const * fourth,
        ScriptTextVariableStore *);
    i32 Update(HardwareInputState *, HardwareSpriteBufferState *, HardwareDisplayState *,
        HardwareLinkedList *, HardwareInterruptList *, HardwareMusicPlayerSlot *);
    void ShowPortrait(u32 index);
    void ShowHeartIndicator(u32 level);
    void HideHeartIndicator();
    unsigned background : 2;
    unsigned screen_block : 5;
    unsigned character_block : 2;
    unsigned first_tile : 10;
    unsigned background_palette : 4;
    unsigned unknown_00_23 : 9;
    u32 mode;
    i32 state;
    u8 window_animation_frame;
    u8 allow_resume;
    ObjPaletteCollectionEntry palette;
    ObjTileCollectionEntry background_state;
    HardwareLinkedList commands;
    UiDmaTransferQueue records;
    UiDmaTransferCommand records_command;
    UiTextRowOutput output;
    UiTextStream text;
    UiTextOutputUploadCommand output_command;
    UiTextTileCopyCommand tile_copy;
    UiTextWindowSetupCommand window;
    u32 choice_index;
    u32 choice_layout;
    IndexedResourceArchive hand_cursor;
    IndexedResourceArchive choice_cursor;
    IndexedResourceHandle choice_handle;
    ObjTileCollectionEntry choice_state;
    UiResourceChangeFlags portrait_flags;
    u32 portrait_id;
    UiPortraitGroupOwner portrait;
    ObjPaletteCollectionEntry portrait_palette;
    UiResourceChangeFlags nameplate_flags;
    UiTextTileBuffer4x2 nameplate_tiles[UI_NAMEPLATE_TILE_BUFFER_COUNT];
    u8 heart_indicator_visible;
    IndexedResourceArchive heart_indicator_archive;
    IndexedResourceHandle heart_indicator_handle;
    ObjPaletteCollectionEntry heart_indicator_palette;
    UiWindowSoundFlags sound_flags;
};

#endif // UI_STATE_HH
