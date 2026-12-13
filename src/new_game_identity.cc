#include "hardware_blend_owner.hh"
#include "calendar.hh"
#include "prelude.h"
#include "new_game_identity.hh"

#include "hardware_context.hh"
#include "scroll_menu_rows.hh"
#include "ui_text_window_border.hh"
#include "new_game_data.hh"
#include "hardware_blend.hh"
#include "hardware_sound.hh"
#include "fomt_constants.hh"
#include "gbaio.h"
#include "font.hh"
#include "font_decimal.hh"
#include "time_of_day_types.hh"
#include <string.h>

#include <new>
#include FOMT_TEXT_INCLUDE(new_game_identity.cc)

NewGameIdentityCore::NewGameIdentityCore(char const * player_name,
    GameDate birthday, char const * farm_name, char const * dog_name)
    : unk_1A28(2),
      ui_state(new UiStateOwner(0, 28, 4, 0, ObjTileCollection(), ObjPaletteCollection())),
      music(GetHardwareSongPlayerSlot(AUDIO_SFX_KAPPA_SURPRISE)), confirmed(0)
{
    fields[NEW_GAME_IDENTITY_PLAYER_NAME] = player_name;
    char day[16];
#if defined(REGION_JP)
    FormatFullWidthDecimal(birthday.GetDay() + 1, day, 2);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    FormatSignedDecimal(birthday.GetDay() + 1, day, 2);
#endif
    CalendarSeasonLabel season_name = GetCalendarSeasonLabel(birthday.GetSeason());
    FixedStr<15> & birthday_text = fields[NEW_GAME_IDENTITY_BIRTHDAY];
    birthday_text += season_name;
#if defined(REGION_JP)
    birthday_text += gText_NewGameIdentity_BirthMonthSuffix;
#endif
    birthday_text += day;
#if defined(REGION_JP)
    birthday_text += gText_NewGameIdentity_BirthDaySuffix;
#endif
    fields[NEW_GAME_IDENTITY_FARM_NAME] = farm_name;
    fields[NEW_GAME_IDENTITY_DOG_NAME] = dog_name;
}

NewGameIdentityCore::~NewGameIdentityCore()
{
}

SceneTransitionOwner RunNewGameIdentityCore(NewGameIdentityCore * core)
{
    BlankNewGameIdentityDisplay(core);
    ResetNewGameIdentityControl(core);
    InitializeNewGameIdentityScreen(core);

    HardwareDisplayState * display =
        GetHardwareDisplayState(&core->state);
    HardwareDisplayRegisterValue control(BLDCNT_TGT1_ALL);
    display->SetBlendControl(control);

    HardwareBlendOwner owner(new HardwareBlendObject(
        GetHardwareDisplayState(&core->state)));
    BeginHardwareBlend(&owner.object->blend, 0x889, 1, 1);
    GetHardwareCommandList(&core->state)->Append(owner.object);

    i16 phase = 0;
    bool finished = false;
    do
    {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        GetHardwareRepeatedKeys(&core->state);
        switch (phase)
        {
        case 0:
            if (!owner.IsQueued())
                phase = 1;
            break;
        case 1:
            UpdateNewGameIdentityDialog(core);
            if (core->unk_1A74 != 0)
                phase = 2;
            break;
        case 2:
            EndHardwareBlend(&owner.object->blend, 0x889, 1, 1);
            GetHardwareCommandList(&core->state)->Append(owner.object);
            phase = 3;
            break;
        case 3:
            if (!owner.IsQueued())
                finished = true;
            break;
        }
    } while (!finished);
    return SceneTransitionOwner();
}

void BlankNewGameIdentityDisplay(NewGameIdentityCore * core)
{
    EnableHardwareForcedBlank(core);
}

void ResetNewGameIdentityControl(NewGameIdentityCore * core)
{
    core->unk_1A75 = 0;
    core->unk_1A74 = 0;
}

// Reload the old range after allocation. Holding it across the allocator
// changes the copy loop emitted by agbcp.
static inline void GrowIdentityTransfers(HardwareDmaQueue * queue, DmaTransferDescriptor * position,
    u32 count, DmaTransferDescriptor const & transfer)
{
    u32 const old_size = queue->Size();
    u32 const capacity = old_size + std::max(old_size, count);
    DmaTransferDescriptor * storage = AllocateScrollRows<DmaTransferDescriptor>(capacity);
    DmaTransferDescriptor * end = storage;
    DmaTransferDescriptor * source = static_cast<HardwareDmaQueue volatile *>(queue)->first;
    end = CopyScrollRows(source, position, end);
    if (count == 1) {
        std::construct(end, transfer);
        ++end;
    } else {
        // Explicit fill and destroy cursors preserve the JP stack slots.
        // The two overseas upload loops need the STL range overloads.
#if defined(REGION_JP)
        u32 remaining = count;
        DmaTransferDescriptor * fill = end;
        for (; remaining != 0; --remaining, ++fill)
            std::construct(fill, transfer);
        end = fill;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        end = std::uninitialized_fill_n(end, count, transfer);
#endif
    }

#if defined(REGION_JP)
    DmaTransferDescriptor * old_end = queue->last;
    for (DmaTransferDescriptor * old = queue->first; old != old_end; ++old)
        std::destroy(old);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    std::destroy(queue->first, queue->last);
#endif

    if (queue->first != nullptr)
        free(queue->first);

    DmaTransferDescriptor * limit = storage + capacity;
    queue->first = storage;
    queue->last = end;
    queue->allocation.end = limit;
}

static inline void UploadIdentityTiles(HardwareDmaQueue * queue, DmaTransferDescriptor & transfer,
    u32 const * tiles, u32 offset, u32 size)
{
    transfer.SetCopy(tiles, BG_VRAM_DATA->bytes + offset, size);

    // Retain the descriptor address across the queue capacity check.
    DmaTransferDescriptor const & entry = transfer;
    if (queue->last != queue->allocation.end) {
        std::construct(queue->last, entry);
        ++queue->last;
    } else {
        GrowIdentityTransfers(queue, queue->last, 1, entry);
    }
}

void InitializeNewGameIdentityScreen(NewGameIdentityCore * core)
{
    enum {
        FieldCount = NEW_GAME_IDENTITY_FIELD_COUNT,
        TileRows = NEW_GAME_IDENTITY_TILE_HEIGHT,
        ValueWidth = NEW_GAME_IDENTITY_VALUE_WIDTH,
        LabelWidth = NEW_GAME_IDENTITY_LABEL_WIDTH,
        ScreenColumns = 32,
        VisibleColumns = 30,
        VisibleRows = 20,
        FirstLabelColumn = 2,
        FirstValueColumn = 16,
        TopFieldRow = 1,
        FieldRowStride = 3,
        ValueTiles = ValueWidth * TileRows,
        LabelTiles = LabelWidth * TileRows,
        FirstLabelTile = FieldCount * ValueTiles,
        FrameTileBase = VisibleColumns * VisibleRows,
        TextScreen = 24,
        FrameScreen = 31,
        RowBytes = ScreenColumns * sizeof(u16),
        FieldStrideBytes = FieldRowStride * RowBytes,
    };

    CopyHardwareDma3(gUiSharedTiles, BG_VRAM_TILES[FrameTileBase], gUiSharedTileByteCount);
    CopyHardwareDma3(gUiSharedPalette, BG_PLTT_BANKS[0], PLTT_SIZE_4BPP);

    GetHardwareDisplayState(&core->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON);
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(1,
        BGCNT_PRIORITY(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(TextScreen));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(2,
        BGCNT_PRIORITY(1) | BGCNT_SCREENBASE(FrameScreen));

    DrawUiTextWindowBorder(BG_SCREEN_BLOCKS[FrameScreen], 0, 0,
        VisibleColumns, VisibleRows, FrameTileBase, 0);

    // The original DMA clear uses a VRAM mirror.
    FillHardwareDma3(0, reinterpret_cast<void *>(VRAM + 0xFFC000), TILE_SIZE_4BPP);

    u32 index;
#if defined(REGION_JP)
    for (index = 0; index < 2 * FieldCount; ++index)
        core->buffers[index].Clear();

    for (index = 0; index < FieldCount; ++index)
        core->buffers[index].DrawString(0, 0, core->fields[index]);

    core->buffers[FieldCount + NEW_GAME_IDENTITY_PLAYER_NAME].DrawString(0, 0,
        gText_NewGameIdentity_PlayerName);
    core->buffers[FieldCount + NEW_GAME_IDENTITY_BIRTHDAY].DrawString(0, 0,
        gText_NewGameIdentity_PlayerBirthday);
    core->buffers[FieldCount + NEW_GAME_IDENTITY_FARM_NAME].DrawString(0, 0,
        gText_NewGameIdentity_FarmName);
    core->buffers[FieldCount + NEW_GAME_IDENTITY_DOG_NAME].DrawString(0, 0,
        gText_NewGameIdentity_DogName);

    {
        DmaTransferDescriptor transfer;
        for (index = 0; index < 2 * FieldCount; ++index) {
            u32 const bytes = core->buffers[index].TileBytes();
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            UploadIdentityTiles(queue, transfer, core->buffers[index].tiles,
                index * ValueTiles * TILE_SIZE_4BPP, bytes);
        }
    }

    // The dog name label supplies a full-width space for the blank tile.
    u16 const blank = FirstLabelTile + NEW_GAME_IDENTITY_DOG_NAME * LabelTiles + 2;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    for (index = 0; index < FieldCount; ++index)
        core->value_buffers[index].Clear();
    for (index = 0; index < FieldCount; ++index)
        core->label_buffers[index].Clear();

    for (index = 0; index < FieldCount; ++index)
        core->value_buffers[index].DrawString(0, 0, core->fields[index]);

    core->label_buffers[NEW_GAME_IDENTITY_PLAYER_NAME].DrawString(0, 0,
        gText_NewGameIdentity_PlayerName);
    core->label_buffers[NEW_GAME_IDENTITY_BIRTHDAY].DrawString(0, 0,
        gText_NewGameIdentity_PlayerBirthday);
    core->label_buffers[NEW_GAME_IDENTITY_FARM_NAME].DrawString(0, 0,
        gText_NewGameIdentity_FarmName);
    core->label_buffers[NEW_GAME_IDENTITY_DOG_NAME].DrawString(0, 0,
        gText_NewGameIdentity_DogName);

    u32 value_span;
    {
        DmaTransferDescriptor transfer;
        for (index = 0; index < FieldCount; ++index) {
            u32 const bytes = core->value_buffers[index].TileBytes();
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            UploadIdentityTiles(queue, transfer, core->value_buffers[index].tiles,
                index * ValueTiles * TILE_SIZE_4BPP, bytes);
            value_span = bytes * FieldCount;
        }
    }

    {
        DmaTransferDescriptor transfer;
        for (index = 0; index < FieldCount; ++index) {
            u32 const bytes = core->label_buffers[index].TileBytes();
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            UploadIdentityTiles(queue, transfer, core->label_buffers[index].tiles,
                value_span + index * LabelTiles * TILE_SIZE_4BPP, bytes);
        }
    }

    u16 const blank = FirstLabelTile + 4;
#endif

    u16 * const tilemap = BG_SCREEN_BLOCKS[TextScreen];
    u32 column;
    FillHardwareDma3(~0u, tilemap, BG_SCREEN_SIZE);
    for (index = 0; index < VisibleRows; ++index) {
        u16 * entry;
        for (column = 0, entry = tilemap + index * ScreenColumns; column < VisibleColumns; ++column)
            *entry++ = blank;
    }

    for (column = FirstLabelColumn; column < FirstLabelColumn + LabelWidth; ++column) {
        index = 0;
        u32 offset = column * sizeof(u16);
        u32 bottom = column + FirstLabelTile + LabelWidth - FirstLabelColumn;
        u32 top = column + FirstLabelTile - FirstLabelColumn;
        u16 * entry = tilemap + TopFieldRow * ScreenColumns + column;
        for (; index < FieldCount; ++index) {
            *entry = top;
            *reinterpret_cast<u16 *>(BG_SCREEN_ADDR(TextScreen) + 2 * RowBytes + offset) = bottom;
            bottom += LabelTiles;
            top += LabelTiles;
            entry += FieldRowStride * ScreenColumns;
            offset += FieldStrideBytes;
        }

        // Both shifts yield zero. Keeping both cursors live here stops agbcp
        // from moving the top row address outside the column loop.
        column += (static_cast<u16>(offset) >> 16) + (static_cast<u16>(bottom) >> 16);
    }

    for (column = FirstValueColumn; column < FirstValueColumn + ValueWidth; ++column) {
        u32 offset;
        for (index = 0, offset = column * sizeof(u16); index < FieldCount; ++index) {
            u32 lower = column + ValueWidth;
            *reinterpret_cast<u16 *>(BG_SCREEN_ADDR(TextScreen) + TopFieldRow * RowBytes
                + offset + index * FieldStrideBytes) =
                (column - FirstValueColumn) + index * ValueTiles;
            *reinterpret_cast<u16 *>(BG_SCREEN_ADDR(TextScreen) + 2 * RowBytes
                + offset + index * FieldStrideBytes) =
                (lower - FirstValueColumn) + index * ValueTiles;
        }
    }

    UiStateOwner * window = core->ui_state.Get();
    HardwareCoreState * hardware = GetHardwareCoreState(&core->state);
    HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
    HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
    HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
    HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);
    HardwareMusicPlayerSlot * music = &core->music;
    window->Update(&hardware->input, sprites, display, commands, interrupts, music);
}

void UpdateNewGameIdentityDialog(NewGameIdentityCore * core)
{
    int state = core->ui_state.Get()->GetState();
    UiStateOwner * owner = core->ui_state.Get();
    HardwareCoreState * hardware = static_cast<HardwareCoreState *>(
        GetHardwareCoreState(&core->state));
    HardwareSpriteBufferState * sprites =
        GetHardwareSpriteBuffer(&core->state);
    HardwareDisplayState * display =
        GetHardwareDisplayState(&core->state);
    HardwareLinkedList * links = GetHardwareCommandList(&core->state);
    HardwareInterruptList * manager = GetHardwareInterruptList(&core->state);
    HardwareMusicPlayerSlot * music = &core->music;
    int action = owner->Update(&hardware->input, sprites, display, links, manager, music);

    switch (action)
    {
    case 0:
        if (core->unk_1A75 != 0)
            core->unk_1A74 = 1;
        OpenUiWindow(core->ui_state.Get());
        break;
    case 3:
        switch (state)
        {
        case 4:
        case 5:
            break;
        default:
            CloseUiWindow(core->ui_state.Get());
            break;
        case 1:
            SetUiWindowPromptChoices(core->ui_state.Get(),
                gText_NewGameIdentity_Confirm, gText_NewGameIdentity_Yes,
                gText_NewGameIdentity_No, nullptr, nullptr, nullptr);
            break;
        case 6:
            switch (core->ui_state.Get()->GetChoiceResult())
            {
            case 1:
                core->unk_1A75 = 1;
                core->confirmed = 1;
                break;
            case 2:
                core->unk_1A75 = 1;
                core->confirmed = 0;
                break;
            case 0:
            case 3:
            case 4:
            case 5:
            case 6:
                break;
            }
            break;
        }
        break;
    case 1:
    case 2:
    case 4:
    case 5:
    case 6:
        break;
    }
}

NewGameIdentityScene::NewGameIdentityScene(char const * player_name,
    GameDate birthday, char const * farm_name, char const * dog_name)
{
    core = new NewGameIdentityCore(player_name, birthday, farm_name, dog_name);
}

NewGameIdentityScene::~NewGameIdentityScene()
{
    delete core;
}

SceneTransitionOwner NewGameIdentityScene::Run()
{
    return RunNewGameIdentityCore(core);
}

u8 NewGameIdentityScene::GetConfirmed() const
{
    return core->confirmed;
}

u8 GetNewGameIdentityCoreConfirmed(NewGameIdentityCore const * core)
{
    return core->confirmed;
}
