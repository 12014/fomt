#include "new_game_data.hh"
#include FOMT_TEXT_INCLUDE(new_game_menu_1.cc)

// Six native rows, each with a label and its two choices. JP shares the numbered
// choices with the control row; overseas ROMs have distinct control text.
extern NewGameMenuLabelRow const gNewGameMenuLabels[6] = {
    { gText_NewGameMenu_Diary          , gText_NewGameMenu_Save          , gText_NewGameMenu_Load },
    { gText_NewGameMenu_Blank          , gText_NewGameMenu_ChoiceNumber1 , gText_NewGameMenu_ChoiceNumber2 },
#if defined(REGION_JP)
    { gText_NewGameMenu_ControlSettings, gText_NewGameMenu_ChoiceNumber1 , gText_NewGameMenu_ChoiceNumber2},
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    { gText_NewGameMenu_ControlSettings, gText_NewGameMenu_ControlOption1, gText_NewGameMenu_ControlOption2},
#endif
    { gText_NewGameMenu_ClockDisplay   , gText_NewGameMenu_Yes           , gText_NewGameMenu_No },
    { gText_NewGameMenu_FaceDisplay    , gText_NewGameMenu_Yes           , gText_NewGameMenu_No },
    { gText_NewGameMenu_NameDisplay    , gText_NewGameMenu_Yes           , gText_NewGameMenu_No },
};

#include FOMT_TEXT_INCLUDE(new_game_menu_2.cc)

#include "obj_palette_collection.hh"
#include "prelude.h"
#include "gbaio.h"
#include "new_game_menu.hh"
#include "time_of_day.hh"
#include "ui_graphics_sizes.hh"
#include "ui_text_window_border.hh"
#include "new_game_data.hh"

#include "hardware_context.hh"
#include "intro_scene.hh"
#include "game_scene.hh"
#include "hardware_blend.hh"
#include "hardware_interrupt_guard.hh"
#include "hardware_sound.hh"
#include "sram_image.hh"
#include <stddef.h>
#include <string.h>

#include <new>
#include FOMT_TEXT_INCLUDE(new_game_menu_3.cc)

#pragma interface "new_game_menu.hh"
inline NewGameLoadedSaveTransition::NewGameLoadedSaveTransition(GameStateSaveImageOwner & owner)
    : state(owner.release()) {}

static inline void QueueMenuBlend(HardwareContext * core, HardwareBlendObject & blend)
{
    HardwareLinkedList * list =
        GetHardwareCommandList(&core->state);
    list->Append(&blend);
}

static inline bool MenuBlendIsQueued(HardwareBlendObject const & blend)
{
    return blend.previous_slot != nullptr;
}

static inline void AppendSaveSummaryCharacter(FixedStr<127> & text, char const & character)
{
    text.AppendByte(character);
}

static inline FixedStr<127> & AppendSaveSummaryText(FixedStr<127> & text, char const * const & source)
{
    return text += source;
}

void FormatNewGameSaveSlotSummary(NewGameMenuCore *,
    NewGameMenuSaveSlotStatus & output, GameStateSaveImage const * snapshot)
{
    // Borrow the word-sized terminator to preserve agbcp's original byte store.
    u32 const & terminator = 0;
    output.text[0] = terminator;
    GameCalendar const & calendar = snapshot->clock.calendar;
    char number[24];
#if defined(REGION_JP)
    FormatFullWidthDecimal(calendar.GetYear(200), number, 0);
    output.text += number;
    output.text += gText_NewGameStatus_YearSuffix;
    AppendSaveSummaryText(output.text, GetCalendarSeasonLabel(calendar.date.GetSeason()));
    output.text += gText_NewGameStatus_SeasonSeparator;
    FormatFullWidthDecimal(calendar.date.GetDay() + 1, number, 0);
    output.text += number;
    output.text += gText_NewGameStatus_DaySuffix;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    FormatSignedDecimal(calendar.GetYear(200), number, 0);
    ((output.text += gText_NewGameStatus_YearSuffix) += number)
        += gText_NewGameStatus_SeasonSeparator;
    AppendSaveSummaryText(output.text, GetCalendarSeasonLabel(calendar.date.GetSeason()));
    FormatSignedDecimal(calendar.date.GetDay() + 1, number, 0);
    output.text += gText_NewGameStatus_DaySuffix;
    output.text += number;
#endif
    AppendSaveSummaryText(output.text += gText_NewGameStatus_OpenParen,
        GetCalendarWeekdayLabel(calendar.GetWeekday().value))
        += gText_NewGameStatus_CloseParen;
    AppendSaveSummaryCharacter(output.text, '\r');
    AppendSaveSummaryCharacter(output.text, '\n');
    AppendSaveSummaryText(output.text, snapshot->farm.GetName());
    output.text += gText_NewGameStatus_FarmSuffix;
    AppendSaveSummaryCharacter(output.text, '\r');
    AppendSaveSummaryCharacter(output.text, '\n');
    AppendSaveSummaryText(output.text, snapshot->farmer.GetName());
}


void RunNewGameMenuOpeningBlend(HardwareContext * core)
{
    GetHardwareDisplayState(&core->state)->SetBlendControl(BLDCNT_TGT1_ALL);
    HardwareBlendObject blend(GetHardwareDisplayState(&core->state));
    i16 step = 0x889;
    BeginHardwareBlend(&blend.blend, step, 1, 1);
    QueueMenuBlend(core, blend);
    while (MenuBlendIsQueued(blend))
        UpdateHardwareFrame(core);
}

void RunNewGameMenuClosingBlend(HardwareContext * core)
{
    GetHardwareDisplayState(&core->state)->SetBlendControl(BLDCNT_TGT1_ALL);
    HardwareBlendObject blend(GetHardwareDisplayState(&core->state));
    i16 step = 0x889;
    EndHardwareBlend(&blend.blend, step, 1, 1);
    QueueMenuBlend(core, blend);
    while (MenuBlendIsQueued(blend))
        UpdateHardwareFrame(core);
}

void UpdateNewGameMenuUi(NewGameMenuCore * core)
{
    HardwareCoreState * const * hardware = &core->state;
    HardwareCoreState * state = GetHardwareCoreState(hardware);
    HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(hardware);
    HardwareDisplayState * display = GetHardwareDisplayState(hardware);
    HardwareLinkedList * links = GetHardwareCommandList(hardware);
    HardwareInterruptList * manager = GetHardwareInterruptList(hardware);
    UiStateOwner const * owner = &core->ui_state;
    HardwareMusicPlayerSlot * music = &core->music_player_1;
    owner->Update(&state->input, sprites, display, links, manager, music);
}

static inline void StoreMenuSpriteAttributes(HardwareSpriteBufferState * buffer,
    u32 index, NewGameMenuSpriteAttributes const & attributes)
{
    HardwareSpriteOamSlot * destination = &buffer->sprites[index & 0x7F];
    memcpy(destination, &attributes,
        offsetof(HardwareSpriteOamRecord, affine_coefficient));
}

void RenderNewGameMenuLabelTiles(NewGameMenuCore *)
{
    u16 (*screen)[32] = BG_VRAM_DATA->screen_rows[29];
    FillHardwareDma3(0, &BG_CHAR_BLOCKS[1][BG_CHAR_SIZE - TILE_SIZE_4BPP],
        TILE_SIZE_4BPP);
    FillHardwareDma3(~u32(0), screen, BG_SCREEN_SIZE);
    NewGameTextTileBuffer<30, 12> buffer;
    u32 tile = 0;
    // The first tilemap row and two trailing columns keep the cleared blank tile.
    for (u32 y = 0; y < 12; ++y) {
        for (u32 x = 0; x < 30; ++x)
            screen[y + 1][x] = tile++;
    }
    buffer.Clear();
    for (u32 row = 0; row < 6; ++row) {
        NewGameMenuLabelRow const & labels = gNewGameMenuLabels[row];
        buffer.DrawString(16, row * 16, labels.label);
        buffer.DrawString(128, row * 16, labels.left_choice);
        buffer.DrawString(192, row * 16, labels.right_choice);
    }
    CopyHardwareDma3(buffer.tiles, BG_CHAR_BLOCKS[0],
        sizeof(buffer.tiles));
}

void SubmitNewGameMenuChoiceSprite(NewGameMenuCore * core, u32 row,
    NewGameMenuSpriteAttributes attributes)
{
    attributes.bits.y += 8 + (row * 2 + 1) * 8;
    attributes.bits.x += core->choices[row] != 0 ? 192 : 128;
    if (row == 1 && core->active_row != 1)
        attributes.bits.affine_mode = 2;

    HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(
        &core->state);
    StoreMenuSpriteAttributes(buffer, row, attributes);
}

void SubmitNewGameMenuCursorSprite(NewGameMenuCore * core, u32 row,
    NewGameMenuSpriteAttributes const initial)
{
    if (row == 1)
        row = 0;
    NewGameMenuSpriteAttributes attributes = initial;
    attributes.bits.y += 8 + (row * 2 + 1) * 8;
    attributes.bits.x += 16;

    HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(
        &core->state);
    StoreMenuSpriteAttributes(buffer, 6, attributes);
}

void UpdateNewGameMenuStatusText(NewGameMenuCore * core)
{
    char const * text = nullptr;
    switch (core->active_row) {
    case 0:
        text = core->choices[0] != 0 ? gText_NewGameStatus_ReadDiary :
            gText_NewGameStatus_WriteDiary;
        break;
    case 1: {
        bool empty = core->save_slot_status[core->choices[1]].IsEmpty();
        if (!empty)
            text = core->save_slot_status[core->choices[1]].Data();
        else
            text = gText_NewGameStatus_NoSavedData;
        break;
    }
    case 2:
        text = gText_NewGameHelp_Controls;
        break;
    case 3:
        text = gText_NewGameHelp_ClockDisplay;
        break;
    case 4:
        text = gText_NewGameHelp_FaceDisplay;
        break;
    case 5:
        text = gText_NewGameHelp_NameDisplay;
        break;
    }
    UiStateOwner const * owner = &core->ui_state;
    SetUiWindowTextAtSpeedWithVariables(owner,
        text != nullptr ? text : gText_NewGameMenu_Blank,
        0, nullptr);
}

bool TrySaveNewGameMenuSlot(NewGameMenuCore * core)
{
    if (core->current_save != nullptr) {
        u32 slot = core->choices[1];
        u32 offset = GetSramSaveSlotOffset(&core->sram, slot);
        u32 attempts = 3;
        do {
            InterruptGuard guard(INTR_FLAG_KEYPAD);
            if (WriteGameStateSaveImage(core->current_save, &core->sram, offset) == 0) {
                FormatNewGameSaveSlotSummary(core, core->save_slot_status[slot],
                    core->current_save);
                SetUiWindowTextAtSpeedWithVariables(&core->ui_state,
                    core->save_slot_status[slot].Data(), 0, nullptr);
                core->phase = NEW_GAME_MENU_NOTICE;
                core->music_player_2.Start(0xC5);
                MarkSramSaveSlotPresent(&core->sram, slot);
                SetLastUsedSramSaveSlot(&core->sram, slot);
                return true;
            }
        } while (--attempts != 0);
    }
    SetUiWindowTextAtSpeedWithVariables(&core->ui_state,
        gText_NewGameSave_SaveFailed, 0, nullptr);
    core->phase = NEW_GAME_MENU_NOTICE;
    core->music_player_2.Start(0xC7);
    return false;
}

static inline void SetMenuContinuation(SceneTransitionOwner & owner, SceneTransition * next)
{
    if (next != owner.get())
        delete owner.get();
    owner.value = next;
}

bool TryLoadNewGameMenuSlot(NewGameMenuCore * core)
{
    u32 slot = core->choices[1];
    u32 offset = GetSramSaveSlotOffset(&core->sram, slot);
    u32 status = 0;
    u32 attempts = 3;
    do {
        InterruptGuard guard(INTR_FLAG_KEYPAD);
        GameStateSaveImageOwner loaded(new GameStateSaveImage(
            core->sram, offset, status));
        if (status == 0) {
            if (core->current_save != nullptr) {
                core->current_save->~GameStateSaveImage();
                if (core->current_save != nullptr)
                    new (core->current_save) GameStateSaveImage(*loaded.get());
            } else {
                SetMenuContinuation(core->continuation, new NewGameLoadedSaveTransition(loaded));
            }
            core->music_player_2.Start(0xC5);
            SetLastUsedSramSaveSlot(&core->sram, slot);
            return true;
        }
        ::operator delete(loaded.release());
    } while (--attempts != 0);

    SetUiWindowTextAtSpeedWithVariables(&core->ui_state,
        gText_NewGameSave_LoadFailed, 0, nullptr);
    core->phase = NEW_GAME_MENU_NOTICE;
    core->music_player_2.Start(0xC7);
    return false;
}

enum NewGameDisplayOptionBit {
    CLOCK_DISPLAY_BIT = 1,
    PORTRAIT_DISPLAY_BIT = 2,
    NAMEPLATE_DISPLAY_BIT = 3,
};

static inline void ApplyDisplayVisibility(NewGameMenuCore * core,
    GameDisplayOptions const & display, NewGameMenuSpriteAttributes const & sprite)
{
    u8 const & options = reinterpret_cast<u8 const &>(display);
    u8 hide_clock = !((options >> CLOCK_DISPLAY_BIT) & 1);
    core->choices[3] = hide_clock;
    SubmitNewGameMenuChoiceSprite(core, 3, sprite);
    u8 hide_portrait = !((options >> PORTRAIT_DISPLAY_BIT) & 1);
    core->choices[4] = hide_portrait;
    SubmitNewGameMenuChoiceSprite(core, 4, sprite);
    u8 hide_nameplate = !((options >> NAMEPLATE_DISPLAY_BIT) & 1);
    core->choices[5] = hide_nameplate;
    SubmitNewGameMenuChoiceSprite(core, 5, sprite);
}

// The running scene and the title menu read their options from different owners.
static inline void ApplyCurrentDisplayOptions(NewGameMenuCore * core, GameDisplayOptions const & display)
{
    NewGameMenuSpriteAttributes const & sprite = core->option_attributes;
    // Keep the packed-bit test as the Thumb conditional used by the original menu.
    register u32 choice asm("r1") = 0;
    u32 raw;
    memcpy(&raw, &display, sizeof(raw));
    register u32 bit asm("r0") = raw << 31;
    asm("cmp %1, #0\n\t"
        "beq 1f\n\t"
        "mov %0, #1\n"
        "1:"
        : "+l"(choice) : "l"(bit) : "cc");
    core->choices[2] = choice;
    SubmitNewGameMenuChoiceSprite(core, 2, sprite);
    ApplyDisplayVisibility(core, display, sprite);
}

static inline void ApplySlotDisplayOptions(NewGameMenuCore * core, GameDisplayOptions const & display)
{
    NewGameMenuSpriteAttributes const & sprite = core->option_attributes;
    register u32 choice asm("r1") = 0;
    asm ("" : : "l"(choice));
    u32 raw;
    memcpy(&raw, &display, sizeof(raw));
    register u32 bit asm("r0") = raw << 31;
    asm ("" : : "l"(bit));
    if (bit != 0)
        choice = 1;
    asm ("" : : "l"(choice));
    core->choices[2] = choice;
    SubmitNewGameMenuChoiceSprite(core, 2, sprite);
    ApplyDisplayVisibility(core, display, sprite);
}

NewGameMenuCore::NewGameMenuCore(GameStateSaveImage * save, SceneTransitionOwner next)
    : HardwareContext(HardwareSpriteBufferParameters(7, 0)),
      current_save(save),
      continuation(next),
      ui_state(0, 31, 15, 0, ObjTileCollection(), ObjPaletteCollection()),
      music_player_1(1),
      music_player_2(2),
      resources(gUiHandCursorArchive),
      state_entry(2),
      option_attributes(),
      selector_resource(&resources, 0, 256),
      active_row(0),
      phase(NEW_GAME_MENU_SELECTION)
{
    IndexedResourceGroupResult group = resources.IndexedResourceArchive::GetGroupData(0);
    option_attributes.archive_record = group.sprites.Data()[0];
    option_attributes.bits.tile_index = state_entry.GetTileIndex();
    option_attributes.bits.palette_bank = resource_entry.GetIndex();
    option_attributes.bits.mosaic = 1;
    selector_attributes = option_attributes;

    for (u32 slot = 0; slot < ARRAY_COUNT(save_slot_status); ++slot) {
        u32 mask = GetSramSaveSlotMask(&sram);
        u32 flag = (1u << slot);
        bool saved = (flag & mask) != 0;
        if (saved) {
            u32 offset = GetSramSaveSlotOffset(&sram, slot);
            u32 status = 0;
            i32 remaining = 3;
            do {
                GameStateSaveImageOwner snapshot(new GameStateSaveImage(sram, offset, status));
                if (status == 0) {
                    FormatNewGameSaveSlotSummary(this, save_slot_status[slot], snapshot.get());
                    saved_display_options[slot] = snapshot.get()->display_options;
                    break;
                }
                // The SRAM constructor has already torn down the failed image.
                ::operator delete(snapshot.release());
            } while (--remaining != -1);
        }
    }

    u32 last_save_slot = GetLastUsedSramSaveSlot(&sram);
    if (current_save != nullptr) {
        choices[0] = 0;
        choices[1] = last_save_slot != 0;
        register GameStateSaveImage const * image asm("r0") = current_save;
        asm ("" : "+l"(image));
        GameDisplayOptions const & display = image->display_options;
        ApplyCurrentDisplayOptions(this, display);
    } else {
        active_row = 1;
        choices[0] = 1;
        choices[1] = last_save_slot != 0;
        // Form the indexed byte address first, then project the save-options member.
        register u32 offset asm("r0") = choices[1] * sizeof(GameDisplayOptions);
        asm("" : "+l"(offset));
        register u8 const * object asm("r4");
        asm ("add %0, %1, %2" : "=l"(object) : "l"(offset), "l"(this));
        GameDisplayOptions const & display = *reinterpret_cast<GameDisplayOptions const *>(
            object + offsetof(NewGameMenuCore, saved_display_options));
        ApplySlotDisplayOptions(this, display);
    }
}

// Pass the hidden return slot before loading the virtual entry, so the
// subsequent native copy materializes its own stack address.
static inline void ReadNewGameCursorGroup(IndexedResourceGroupResult * storage,
    NewGameMenuCore * core, IndexedResourceHandle * selector)
{
    IndexedResourceProvider const * provider = core->selector_resource.resource;
    typedef void (*ReadGroup)(IndexedResourceGroupResult *, IndexedResourceProvider const *, u16);
    ReadGroup const * vtable = *reinterpret_cast<ReadGroup const * const *>(provider);
    u16 const group = core->selector_resource.resolved_resource[selector->current_entry_index].group_index;

    register IndexedResourceGroupResult * output asm("r0") = storage;
    asm volatile ("" : "+l"(output) : "l"(group) : "memory");
    // The provider ABI places GetGroupData at byte offset 0x10.
    enum { GET_GROUP_DATA_ENTRY = 4 };
    vtable[GET_GROUP_DATA_ENTRY](output, provider, group);
}

// The zero high halfword keeps the input masks live until register allocation.
static inline u32 MenuKeyHighHalf(u32 value)
{
    return static_cast<u32>(static_cast<u16>(value)) >> 16;
}

SceneTransitionOwner RunNewGameMenuCore(NewGameMenuCore * core)
{
    EnableHardwareForcedBlank(core);
    u32 choice_mask = 1;
    HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
    display->SetDisplayFlags(DISPCNT_OBJ_1D_MAP | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON);
    CopyHardwareDma3(gUiSharedPalette, reinterpret_cast<void *>(BG_PLTT), gUiSharedPaletteByteCount);
    display->SetBackgroundFlags(3,
        BGCNT_PRIORITY(0) | BGCNT_CHARBASE(3) | BGCNT_MOSAIC | BGCNT_SCREENBASE(30));
    CopyHardwareDma3(gUiSharedTiles, reinterpret_cast<void *>(BG_CHAR_ADDR(3)), gUiSharedTileByteCount);
    DrawUiTextWindowBorder(reinterpret_cast<u16 *>(BG_SCREEN_ADDR(30)), 0, 0, 30, 20, 0, 0);
    display->SetBackgroundFlags(2, BGCNT_PRIORITY(0) | BGCNT_MOSAIC | BGCNT_SCREENBASE(29));

    RenderNewGameMenuLabelTiles(core);
    ClearUiStateLowFlags(core->ui_state, 0x2C);
    OpenUiWindowImmediately(&core->ui_state);
    UpdateNewGameMenuUi(core);
    u16 const background0 = display->registers.background_control[0];
    WriteHardwareDisplayHalfword(display->registers.background_control[0], background0 | BGCNT_MOSAIC);
    UpdateNewGameMenuStatusText(core);

    IndexedResourceGroupResult group = core->resources.IndexedResourceArchive::GetGroupData(0);
    CopyHardwareDma3(group.tiles.GetData(),
        reinterpret_cast<void *>(OBJ_VRAM0 + core->state_entry.GetTileIndex() * TILE_SIZE_4BPP),
        UI_HAND_CURSOR_TILE_BYTES);
    CopyHardwareDma3(group.palettes.GetData(),
        reinterpret_cast<void *>(OBJ_PLTT + core->resource_entry.GetIndex() * PLTT_SIZE_4BPP),
        PLTT_SIZE_4BPP);

    u32 row;
    for (row = 0; row <= 5; row++)
        SubmitNewGameMenuChoiceSprite(core, row, core->option_attributes);
    RunNewGameMenuOpeningBlend(core);

    NewGameMenuPhase * phase = &core->phase;
#if defined(REGION_JP)
    char const * const yes = gText_NewGameMenu_Yes_2;
    char const * const no = gText_NewGameMenu_No_2;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    char const * const yes = gText_NewGameMenu_Yes;
    char const * const no = gText_NewGameMenu_No;
#endif

    for (;;) {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        UpdateNewGameMenuUi(core);
        u32 keys = GetHardwareRepeatedKeys(&core->state);

        NewGameMenuPhase * current_phase = phase;
        switch (*current_phase) {
        case NEW_GAME_MENU_SELECTION: {
            {
                // Keep the selector in r4 across the animation update and draw.
                register IndexedResourceHandle * selector asm("r4") = &core->selector_resource;
                register i32 group_changed asm("r0");
                asm volatile ("add %1, %0, #0\n\t"
                              "bl UpdateIndexedResourceHandle\n\t"
                              "lsl %1, %1, #30"
                    : "+l"(selector), "=l"(group_changed)
                    : : "r1", "r2", "r3", "lr", "cc", "memory");
                if (group_changed < 0) {
                    u32 storage[sizeof(IndexedResourceGroupResult) / sizeof(u32)];
                    ReadNewGameCursorGroup(reinterpret_cast<IndexedResourceGroupResult *>(storage), core, selector);

                    // The native aggregate copy uses the same return slot on both sides.
                    register IndexedResourceGroupResult * source asm("r1") =
                        reinterpret_cast<IndexedResourceGroupResult *>(storage);
                    asm volatile ("add r0, %0, #0\n\t"
                                  "mov r2, %1\n\t"
                                  "bl memcpy"
                        : "+l"(source) : "I"(sizeof(IndexedResourceGroupResult))
                        : "r0", "r2", "r3", "lr", "cc", "memory");

                    IndexedResourceGroupResult const & cursor_group =
                        *reinterpret_cast<IndexedResourceGroupResult *>(storage);
                    HardwareSpriteOamRecord const & sprite = *cursor_group.sprites.Data();
                    core->selector_attributes.bits.y = *reinterpret_cast<u8 const *>(&sprite);
                    core->selector_attributes.bits.x = sprite.x;

                    // Reuse the live selector address when finding the active row.
                    asm ("" : "+l"(selector));
                    u32 const & active_row = *reinterpret_cast<u32 const *>(reinterpret_cast<uptr>(selector)
                        + offsetof(NewGameMenuCore, active_row) - offsetof(NewGameMenuCore, selector_resource));
                    SubmitNewGameMenuChoiceSprite(core, active_row, core->selector_attributes);
                    SubmitNewGameMenuCursorSprite(core, active_row,
                        core->current_save ? core->selector_attributes : core->option_attributes);
                }
            }

            u32 cancel_mask = B_BUTTON + MenuKeyHighHalf(keys >> 2);
            u8 cancel = static_cast<u8>(keys & cancel_mask);
            if (cancel) {
                if (core->current_save) {
                    if (core->active_row != 1)
                        break;
                    core->music_player_2.Start(AUDIO_SFX_MENU_CANCEL);
                    core->active_row = 0;
                    UpdateNewGameMenuStatusText(core);
                    SubmitNewGameMenuChoiceSprite(core, 1, core->option_attributes);
                    SubmitNewGameMenuChoiceSprite(core, 0, core->selector_attributes);
                    continue;
                }
                core->music_player_2.Start(AUDIO_SFX_MENU_CANCEL);
                HardwareMusicPlayerSlot(0).FadeOut(2);
                break;
            }

            choice_mask = A_BUTTON + MenuKeyHighHalf(keys >> 1);
            if (keys & A_BUTTON) {
                i32 active_row = core->active_row;
                if (active_row == 0) {
                    core->active_row = 1;
                    SubmitNewGameMenuChoiceSprite(core, 0, core->option_attributes);
                    SubmitNewGameMenuChoiceSprite(core, 1, core->selector_attributes);
                    UpdateNewGameMenuStatusText(core);
                    core->music_player_2.Start(AUDIO_SFX_MENU_CONFIRM);
                    continue;
                }
                if (active_row != 1)
                    continue;

                u8 slot = core->choices[1];
                u8 read_diary = core->choices[0];
                if (read_diary) {
                    if (core->save_slot_status[slot].IsEmpty() != choice_mask) {
                        SetUiWindowPromptChoices(&core->ui_state, gText_NewGameSave_LoadPrompt,
                            yes, no, nullptr, nullptr, nullptr);
                        *phase = static_cast<NewGameMenuPhase>(cancel_mask);
                    } else {
                        SetUiWindowTextAtSpeedWithVariables(&core->ui_state, gText_NewGameStatus_NoSavedData, 0, 0);
                        *phase = NEW_GAME_MENU_NOTICE;
                        core->music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
                    }
                    continue;
                }
                if (core->save_slot_status[slot].IsEmpty() == choice_mask) {
                    TrySaveNewGameMenuSlot(core);
                    continue;
                }
                SetUiWindowPromptChoices(&core->ui_state, gText_NewGameSave_OverwritePrompt,
                    yes, no, nullptr, nullptr, nullptr);
                *phase = NEW_GAME_MENU_SAVE_CONFIRMATION;
                continue;
            }

            u32 right_key;
            u32 left_key;
            {
                u32 horizontal_keys = keys + MenuKeyHighHalf(keys >> 3);
                right_key = horizontal_keys << 27;
                horizontal_keys <<= 26;
                left_key = horizontal_keys;
            }
            if ((right_key >> 31) != (left_key >> 31)) {
                u8 choice = core->choices[core->active_row];
                choice ^= choice_mask;
                core->choices[core->active_row] = choice;
                GameStateSaveImage * save = core->current_save;
                u32 * active_row = &core->active_row;
                if (save) {
                    switch (*active_row) {
                    case 0:
                    case 1:
                        UpdateNewGameMenuStatusText(core);
                        break;
                    case 2: {
                        GameStateSaveImage * current = core->current_save;
                        u32 enabled = (choice != 0);
                        current->display_options.control_scheme = enabled;
                        break;
                    }
                    case 3: {
                        GameStateSaveImage * current = core->current_save;
                        u32 enabled = 1;
                        if (choice)
                            enabled = 0;
                        current->display_options.show_clock = enabled;
                        break;
                    }
                    case 4: {
                        GameStateSaveImage * current = core->current_save;
                        u32 enabled = 1;
                        if (choice)
                            enabled = 0;
                        current->display_options.show_portrait = enabled;
                        break;
                    }
                    case 5: {
                        GameStateSaveImage * current = core->current_save;
                        u32 enabled = 1;
                        if (choice)
                            enabled = 0;
                        current->display_options.show_nameplate = enabled;
                        break;
                    }
                    }
                } else {
                    UpdateNewGameMenuStatusText(core);

                    u32 slot = core->choices[1];
                    u32 offset = slot * sizeof(GameDisplayOptions);
                    u32 options_offset;
                    register GameDisplayOptions const * options asm("r4");
                    // Keep the slot stride addition ahead of the member offset.
                    asm ("add %0, %2, %3\n\t"
                         "mov %1, %4\n\t"
                         "lsl %1, %1, #1\n\t"
                         "add %0, %0, %1"
                        : "=&l"(options), "=&l"(options_offset)
                        : "l"(offset), "l"(core),
                          "I"(offsetof(NewGameMenuCore, saved_display_options) / 2)
                        : "cc");

                    u8 const * flags = reinterpret_cast<u8 const *>(options);
                    {
                        // The control choice reads the packed word, while the other choices read its low byte.
                        u8 control_choice = 0;
                        if ((*reinterpret_cast<u32 const *>(flags) << 31) != 0) {
                            control_choice = 1;
                            // Keep the initializer's row counter live on this path.
                            row = 7;
                        }
                        core->choices[2] = control_choice;
                    }
                    SubmitNewGameMenuChoiceSprite(core, 2, core->option_attributes);

                    // Preserve inversion before masking each row's packed display bit.
                    {
                        u32 hidden = (*flags >> CLOCK_DISPLAY_BIT) ^ choice_mask;
                        asm volatile ("" : : "l"(hidden));
                        core->choices[3] = hidden & choice_mask;
                        SubmitNewGameMenuChoiceSprite(core, 3, core->option_attributes);
                    }
                    {
                        u32 hidden = (*flags >> PORTRAIT_DISPLAY_BIT) ^ choice_mask;
                        asm volatile ("" : : "l"(hidden));
                        core->choices[4] = hidden & choice_mask;
                        SubmitNewGameMenuChoiceSprite(core, 4, core->option_attributes);
                    }
                    {
                        u32 hidden = (*flags >> NAMEPLATE_DISPLAY_BIT) ^ choice_mask;
                        asm volatile ("" : : "l"(hidden));
                        core->choices[5] = hidden & choice_mask;
                        SubmitNewGameMenuChoiceSprite(core, 5, core->option_attributes);
                    }
                }
                SubmitNewGameMenuChoiceSprite(core, *active_row, core->selector_attributes);
            } else {
                if (!core->current_save)
                    continue;
                u32 down_key = keys << 24;
                u32 up_key = keys << 25;
                if ((down_key >> 31) == (up_key >> 31))
                    continue;

                i32 previous = core->active_row;
                i32 next = DPAD_DOWN;
                next &= keys;
                next = static_cast<u8>(next);
                u32 * active_row = &core->active_row;
                if (next) {
                    if (previous == 0)
                        next = cancel_mask + MenuKeyHighHalf(keys >> 9);
                    else
                        next = previous == 5 ? 0 : previous + 1;
                } else {
                    if (previous == 2)
                        next = 0;
                    else if (previous == 1)
                        next = 5 + MenuKeyHighHalf(keys >> 10);
                    else
                        next = previous == 0 ? 5 : previous - 1;
                }
                *active_row = next;
                SubmitNewGameMenuChoiceSprite(core, previous, core->option_attributes);
                SubmitNewGameMenuChoiceSprite(core, *active_row, core->selector_attributes);
                SubmitNewGameMenuCursorSprite(core, *active_row, core->selector_attributes);
                UpdateNewGameMenuStatusText(core);
            }
            core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
            continue;
        }
        case NEW_GAME_MENU_SAVE_CONFIRMATION: {
            UiStateOwner * window = &core->ui_state;
            i32 state = window->GetState();
            if (state != 3) {
                if (state == 6)
                    continue;
            }
            if (window->GetChoiceResult() == 1) {
                TrySaveNewGameMenuSlot(core);
                continue;
            }
            // Share the cancellation path without combining the two dialogs.
            goto cancel_confirmation;
        }
        case NEW_GAME_MENU_LOAD_CONFIRMATION: {
            UiStateOwner * window = &core->ui_state;
            i32 state = window->GetState();
            if (state != 3) {
                if (state == 6)
                    continue;
            }
            if (window->GetChoiceResult() == 1) {
                if (TryLoadNewGameMenuSlot(core)) {
                    HardwareMusicPlayerSlot(0).FadeOut(2);
                    break;
                }
                continue;
            }
        }
        cancel_confirmation:
            core->music_player_2.Start(AUDIO_SFX_MENU_CONFIRM);
            UpdateNewGameMenuStatusText(core);
            *current_phase = NEW_GAME_MENU_SELECTION;
            continue;
        case NEW_GAME_MENU_NOTICE:
            if (core->ui_state.GetState() == 5)
                continue;
            UpdateNewGameMenuStatusText(core);
            *phase = NEW_GAME_MENU_SELECTION;
            continue;
        default:
            continue;
        }
        break;
    }

    RunNewGameMenuClosingBlend(core);
    return core->continuation;
}

NewGameMenuScene::NewGameMenuScene()
{
    core = new NewGameMenuCore(nullptr, SceneTransitionOwner(new MenuIntroTransition));
}

NewGameMenuScene::NewGameMenuScene(GameStateSaveImage * save, SceneTransition *& continuation)
{
    SceneTransition * next = continuation;
    continuation = nullptr;
    core = new NewGameMenuCore(save, SceneTransitionOwner(next));
    delete continuation;
}

NewGameMenuScene::~NewGameMenuScene()
{
    delete core;
}

SceneTransitionOwner NewGameMenuScene::Run()
{
    return RunNewGameMenuCore(core);
}
