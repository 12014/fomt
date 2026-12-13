#include "new_game_name_input.hh"
#include "new.hh"
#include "obj_palette_collection.hh"

#include "hardware_context.hh"
#include "new_game_data.hh"
#include "ui_graphics_sizes.hh"
#include "allocation_failure.hh"
#include "hardware_blend.hh"
#include "hardware_dma.hh"
#include "hardware_sound.hh"
#include "gbaio.h"
#include "fomt_constants.hh"
#include "ui_text_window_border.hh"
#include <string.h>

#include <new>
#include FOMT_TEXT_INCLUDE(new_game_name_input.cc)

static inline void QueueNameInputBlend(HardwareContext * core, HardwareBlendObject & blend)
{
    HardwareLinkedList * list =
        GetHardwareCommandList(&core->state);
    list->Append(&blend);
}

static inline bool NameInputBlendIsQueued(HardwareBlendObject const & blend)
{
    return blend.previous_slot != nullptr;
}

NewGameNameInputCore::NewGameNameInputCore(char const * prompt,
    char const * initial_name)
    : HardwareContext(), music_player_1(1), music_player_2(2)
{
    NewGameNameInputCore * core = this;

    // Publish the constructed UI before these temporary resource owners leave
    // scope, preserving the native allocation, construction and cleanup order.
    void * ui_storage = ::operator new(sizeof(UiStateOwner));
    {
        ObjTileCollection shared;
        ObjPaletteCollection resources;
        UiStateOwner * ui = new (InPlace, ui_storage) UiStateOwner(0, 15, 4, 0, shared, resources);
        core->ui_state = ui;
    }
    core->prompt = prompt;
    memcpy(core->name, gText_NewGameNameEntry_Placeholder, sizeof(core->name));
    if (initial_name != nullptr) {
        for (int index = 0; index < static_cast<int>(sizeof(core->name)) && initial_name[index]; ++index)
            core->name[index] = initial_name[index];
    }
}

NewGameNameInputCore::~NewGameNameInputCore()
{
    if (ui_state != nullptr)
        delete ui_state;
}

SceneTransitionOwner RunNameInputCore(NewGameNameInputCore * core)
{
    EnableHardwareForcedBlank(core);
    ObjTileCollectionEntry tiles;
    ReleaseObjTileHandle(&tiles, tiles.handle);
    tiles.handle = AllocateObjTileHandle(&tiles, 3);
    u32 tile_index = GetObjTileIndex(&tiles, tiles.handle);
    InitializeNameInputScreen(core);
    InitializeNameInputCursorSprites(core, tile_index);
    ResetNameInputCore(core);
    RenderNameInputName(core);

    HardwareDisplayState * display =
        GetHardwareDisplayState(&core->state);
    HardwareDisplayRegisterValue control(BLDCNT_TGT1_ALL);
    display->SetBlendControl(control);
    HardwareBlendObject blend(GetHardwareDisplayState(&core->state));
    {
        i16 step = 0x889;
        blend.blend.Begin(step, 1, 1);
    }
    QueueNameInputBlend(core, blend);
    while (NameInputBlendIsQueued(blend))
        UpdateHardwareFrame(core);

    while (core->finished == 0)
    {
        UpdateHardwareInput(&core->state);
        ProcessNameInputKeys(core);
        UpdateNameInputCursorSprites(core);
        RenderNameInputName(core);
        RenderNameInputKeyboard(core);
        SubmitNameInputCursorSprites(core);
        UpdateNameInputConfirmation(core);
        UpdateHardwareFrame(core);
    }
    {
        i16 step = 0x889;
        blend.blend.End(step, 1, 1);
    }
    // Re-enqueue the same stack command for the exit blend.
    HardwareBlendObject & linked_blend = blend;
    QueueNameInputBlend(core, linked_blend);
    while (NameInputBlendIsQueued(blend))
        UpdateHardwareFrame(core);
    return SceneTransitionOwner();
}

// The retail text rasterizers inline this descriptor-append path. Keep
// its real allocation, copy construction and destruction order here.
// Other queue consumers retain their separately recovered inline body.
static inline void * AllocateTextDmaBytes(u32 bytes)
{
    void * memory = malloc(bytes);
    if (memory == nullptr)
        return RetryMemoryAllocation(bytes);
    return memory;
}

static inline DmaTransferDescriptor * AllocateTextDmaDescriptors(u32 count)
{
    return count != 0 ? static_cast<DmaTransferDescriptor *>(
        AllocateTextDmaBytes(count * sizeof(DmaTransferDescriptor))) : nullptr;
}

static inline DmaTransferDescriptor * CopyTextDmaDescriptors(DmaTransferDescriptor const * first,
    DmaTransferDescriptor const * last, DmaTransferDescriptor * result)
{
    DmaTransferDescriptor * current = result;
    for (; first != last; ++first, ++current)
        if (current != nullptr)
            new (current) DmaTransferDescriptor(*first);
    return current;
}

static inline DmaTransferDescriptor * FillTextDmaDescriptors(DmaTransferDescriptor * first,
    u32 count, DmaTransferDescriptor const & value)
{
    DmaTransferDescriptor * current = first;
    for (; count != 0; --count, ++current)
        if (current != nullptr)
            new (current) DmaTransferDescriptor(value);
    return current;
}

static inline void GrowTextDmaQueue(HardwareDmaQueue * queue,
    DmaTransferDescriptor * old_end, u32 count, DmaTransferDescriptor const & value)
{
    u32 old_size = old_end - queue->first;
    u32 new_size = old_size + max_ref_inl(old_size, count);
    DmaTransferDescriptor * replacement = AllocateTextDmaDescriptors(new_size);
    DmaTransferDescriptor * end = replacement;
    end = CopyTextDmaDescriptors(queue->first, old_end, end);
    if (count == 1) {
        if (end != nullptr)
            new (end) DmaTransferDescriptor(value);
        ++end;
    } else {
        end = FillTextDmaDescriptors(end, count, value);
    }
    typedef __type_traits<DmaTransferDescriptor>::has_trivial_destructor TrivialDestructor;
    DmaTransferDescriptor * old_last = queue->last;
    DmaTransferDescriptor * const old_first = queue->first;
    destroy_range_inl(old_first, old_last, TrivialDestructor());
    if (old_first != nullptr)
        free(old_first);
    DmaTransferDescriptor * capacity_end = replacement + new_size;
    queue->first = replacement;
    queue->last = end;
    queue->allocation.end = capacity_end;
}

static inline void AppendTextDmaTransfer(HardwareDmaQueue * queue,
    DmaTransferDescriptor const & value)
{
    if (queue->last != queue->allocation.end) {
        if (queue->last != nullptr)
            new (queue->last) DmaTransferDescriptor(value);
        ++queue->last;
    } else {
        GrowTextDmaQueue(queue, queue->last, 1, value);
    }
}

static u16 (* const sNameInputTilemap)[32] = BG_VRAM_DATA->screen_rows[24];

static inline void SetNameInputMapTile(u32 x, u32 y, u16 tile)
{
    sNameInputTilemap[y][x] = tile;
}

static inline void QueueNameInputTiles(HardwareDmaQueue * queue, void const * source,
    void * destination, u32 bytes)
{
    DmaTransferDescriptor transfer;
    transfer.SetCopy(source, destination, bytes);
    AppendTextDmaTransfer(queue, transfer);
}

void InitializeNameInputScreen(NewGameNameInputCore * core)
{
    unsigned const width = NEW_GAME_NAME_INPUT_TILE_WIDTH;
    unsigned const row_tiles = width * NEW_GAME_NAME_INPUT_TILE_HEIGHT;
    unsigned const count = ARRAY_COUNT(core->keyboard_buffers);
#if defined(REGION_DE)
    unsigned const frame = 620;
#elif defined(REGION_JP) || defined(REGION_US) || defined(REGION_EU)
    unsigned const frame = 600;
#endif
    CopyHardwareDma3(gUiSharedTiles, BG_VRAM_TILES[frame], gUiSharedTileByteCount);
    CopyHardwareDma3(gUiSharedPalette, BG_PLTT_BANKS[0], PLTT_SIZE_4BPP);
    GetHardwareDisplayState(&core->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON);
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(1, BGCNT_PRIORITY(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(24));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(2, BGCNT_PRIORITY(2) | BGCNT_SCREENBASE(31));
    DrawUiTextWindowBorder(BG_SCREEN_BLOCKS[31], 0, 0, 30, 20, frame, 0);
    u32 x, y;
    FillHardwareDma3(~u32(0), sNameInputTilemap, BG_SCREEN_SIZE);
    for (y = 0; y < 20; ++y)
        for (x = 0; x < width; ++x)
#if defined(REGION_DE)
            sNameInputTilemap[y][x] = 28;
#elif defined(REGION_JP) || defined(REGION_US) || defined(REGION_EU)
            sNameInputTilemap[y][x] = (count - 2) * row_tiles + width + 28;
#endif
    for (x = 10; x < 16; ++x) {
        sNameInputTilemap[1][x] = x;
        sNameInputTilemap[2][x] = x + width;
    }
    // The German keyboard has one more character row and places the buttons
    // one tile row lower than the other versions.
    unsigned const button_y = NEW_GAME_NAME_INPUT_BUTTON_ROW;
    for (x = 3; x < 27; ++x) {
        SetNameInputMapTile(x, button_y, (count - 1) * row_tiles + x);
        SetNameInputMapTile(x, button_y + 1, (count - 1) * row_tiles + x + width);
    }
    for (y = 4; y < 4 + NEW_GAME_NAME_ENTRY_ROWS_PER_PAGE * 2; ++y)
        for (x = 0; x < width; ++x)
            sNameInputTilemap[y][x] = (y - 2) * width + x;
    for (x = 18; x < width; ++x) {
        SetNameInputMapTile(x, 1, count * row_tiles + x);
        SetNameInputMapTile(x, 2, count * row_tiles + x + width);
    }
#if defined(REGION_JP)
    unsigned const prompt_x = 4, name_label_x = 80;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    unsigned const prompt_x = 1, name_label_x = 88;
#endif
    if (core->prompt) {
        for (x = prompt_x; x < prompt_x + NEW_GAME_NAME_INPUT_PROMPT_WIDTH; ++x) {
            SetNameInputMapTile(x, 1, (count + 1) * row_tiles + x - prompt_x);
            SetNameInputMapTile(x, 2, (count + 1) * row_tiles + NEW_GAME_NAME_INPUT_PROMPT_WIDTH + x - prompt_x);
        }
    }
    FillHardwareDma3(0, reinterpret_cast<void *>(BG_VRAM + 0xFFC000), TILE_SIZE_4BPP);
    core->keyboard_buffers[0].Clear();
    core->keyboard_buffers[0].DrawString(name_label_x, 0, gText_NewGameNameEntry_NameLabel);
    QueueNameInputTiles(GetHardwareDmaQueue(&core->state),
        core->keyboard_buffers[0].TileData(), BG_CHAR_BLOCKS[0], core->keyboard_buffers[0].TileBytes());
    core->keyboard_page = 0;
    core->keyboard_redraw_pending = true;
    RenderNameInputKeyboard(core);
    u32 stride = sizeof(core->keyboard_buffers[0].tiles);
    core->prompt_buffer.Clear();
    if (core->prompt)
        core->prompt_buffer.DrawString(0, 0, core->prompt);
    QueueNameInputTiles(GetHardwareDmaQueue(&core->state),
        core->prompt_buffer.TileData(), BG_VRAM_DATA->bytes + (count + 1) * stride,
        core->prompt_buffer.TileBytes());
    UiStateOwner * ui = core->ui_state;
    HardwareCoreState * hw = GetHardwareCoreState(&core->state);
    HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
    HardwareDisplayState * disp = GetHardwareDisplayState(&core->state);
    HardwareLinkedList * links = GetHardwareCommandList(&core->state);
    HardwareInterruptList * irq = GetHardwareInterruptList(&core->state);
    HardwareMusicPlayerSlot *player = &core->music_player_1;
    ui->Update(&hw->input, sprites, disp, links, irq, player);
}

void InitializeNameInputCursorSprites(NewGameNameInputCore * core, u32 tile_index)
{
    FillHardwareDma3(0, &core->sprites[0].attributes,
        sizeof(core->sprites[0].attributes));
    FillHardwareDma3(0, &core->sprites[1].attributes,
        sizeof(core->sprites[1].attributes));
#if defined(REGION_JP)
    core->sprites[0].attributes.bits.size = ST_OAM_SIZE_1;
    core->sprites[1].attributes.bits.size = ST_OAM_SIZE_1;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    core->sprites[0].attributes.bits.size = ST_OAM_SIZE_0;
    core->sprites[1].attributes.bits.size = ST_OAM_SIZE_0;
    core->sprites[1].attributes.bits.shape = ST_OAM_V_RECTANGLE;
#endif
    core->sprites[0].attributes.bits.object_mode = ST_OAM_OBJ_BLEND;
    core->sprites[1].attributes.bits.object_mode = ST_OAM_OBJ_BLEND;
    core->sprites[1].attributes.bits.tile_index =
        core->sprites[0].attributes.bits.tile_index = tile_index;
    core->sprites[0].attributes.bits.palette_bank = 4;
    core->sprites[1].attributes.bits.palette_bank = 4;

    u8 row = 0;
    for (; row <= 7; ++row) {
        OBJ_VRAM_TILES[tile_index][row] = 0x88888888;
        OBJ_VRAM_TILES[tile_index + 1][row] = 0x88888888;
        OBJ_VRAM_TILES[tile_index + 2][row] = 0x88888888;
        OBJ_VRAM_TILES[tile_index + 3][row] = 0x88888888;
        OBJ_VRAM_TILES[tile_index + 4][row] = 0x88888888;
        OBJ_VRAM_TILES[tile_index + 5][row] = 0x88888888;
        OBJ_VRAM_TILES[tile_index + 6][row] = 0x88888888;
        OBJ_VRAM_TILES[tile_index + 7][row] = 0x88888888;
    }
    OBJ_PLTT_BANKS[4][8] = RGB(31, 19, 0);
    core->sprites[1].attributes.bits.x = 144;
    core->sprites[1].attributes.bits.y = 8;
    core->sprites[0].attributes.bits.x = 0;
    core->sprites[0].attributes.bits.y = 32;
    core->sprites[1].attributes.bits.priority = 2;
    core->sprites[0].attributes.bits.priority = 2;
}

void ResetNameInputCore(NewGameNameInputCore * core)
{
    core->accept_name_pending = 0;
    core->resume_editing_pending = 0;
    core->finished = 0;
    core->keyboard_redraw_pending = 0;
    core->sprites[0].row = 0;
    core->sprites[0].column = 0;
    core->keyboard_page = 0;
    core->sprites[1].column = 0;
    core->confirmation_active = 0;
}

// Refresh the editable name and queue its full two-tile-high buffer.
void RenderNameInputName(NewGameNameInputCore * core)
{
    u32 bytes = sizeof(core->name_buffer.tiles);
    NewGameNameInputKeyboardBuffer & buffer = core->name_buffer;
    buffer.ClearRect(0, 0, 96, 16, 0);
    buffer.DrawString(144, 0, core->name);
    HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
    DmaTransferDescriptor transfer;
    transfer.SetCopy(buffer.tiles,
        BG_VRAM_DATA->bytes + bytes * ARRAY_COUNT(core->keyboard_buffers), bytes);
    AppendTextDmaTransfer(queue, transfer);
}

static inline void QueueNameInputButtons(HardwareDmaQueue * queue,
    NewGameNameInputKeyboardBuffer const & buffer, u32 end_offset, u32 bytes)
{
    DmaTransferDescriptor transfer;
    transfer.SetCopy(buffer.TileData(), BG_CHAR_BLOCKS[0] + (end_offset - bytes), bytes);
    AppendTextDmaTransfer(queue, transfer);
}

static inline void QueueNameInputRow(HardwareDmaQueue * queue, void const * source, u32 offset, u32 bytes)
{
    QueueNameInputTiles(queue, source, BG_CHAR_BLOCKS[0] + offset, bytes);
}

void RenderNameInputKeyboard(NewGameNameInputCore * core)
{
    if (!core->keyboard_redraw_pending)
        return;
    u32 bytes = sizeof(core->keyboard_buffers[0].tiles);
    u32 i;
    for (i = 1; i <= NEW_GAME_NAME_ENTRY_ROWS_PER_PAGE; ++i) {
        core->keyboard_buffers[i].Clear();
        core->keyboard_buffers[i].DrawString(0, 0, gNewGameNameEntryCharacterRows.page_bytes[core->keyboard_page]
            + (i * NEW_GAME_NAME_ENTRY_ROW_WIDTH - NEW_GAME_NAME_ENTRY_ROW_WIDTH));
        QueueNameInputRow(GetHardwareDmaQueue(&core->state),
            core->keyboard_buffers[i].TileData(), i * bytes, bytes);
    }
    enum { Buttons = NEW_GAME_NAME_INPUT_KEYBOARD_BUFFER_COUNT - 1 };
    core->keyboard_buffers[Buttons].Clear();
    switch (static_cast<i32>(core->keyboard_page)) {
    case 0:
#if defined(REGION_JP)
        core->keyboard_buffers[Buttons].DrawString(24, 0, gText_NewGameNameEntry_ModeKatakana);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        core->keyboard_buffers[Buttons].DrawString(24, 0, gText_NewGameNameEntry_EndLatin);
#endif
        break;
    case 1:
#if defined(REGION_JP)
        core->keyboard_buffers[Buttons].DrawString(24, 0, gText_NewGameNameEntry_ModeSymbols);
#elif defined(REGION_DE)
        core->keyboard_buffers[Buttons].DrawString(24, 0, gText_NewGameNameEntry_EndLatin);
#elif defined(REGION_US) || defined(REGION_EU)
        core->keyboard_buffers[Buttons].DrawString(24, 0, gText_NewGameNameEntry_EndFullWidth);
#endif
        break;
    case 2:
#if defined(REGION_JP)
        core->keyboard_buffers[Buttons].DrawString(24, 0, gText_NewGameNameEntry_ModeHiragana);
#elif defined(REGION_DE)
        core->keyboard_buffers[Buttons].DrawString(24, 0, gText_NewGameNameEntry_EndLatin);
#elif defined(REGION_US) || defined(REGION_EU)
        core->keyboard_buffers[Buttons].DrawString(24, 0, gText_NewGameNameEntry_EndFullWidth);
#endif
        break;
    }
#if defined(REGION_DE)
    QueueNameInputTiles(GetHardwareDmaQueue(&core->state),
        core->keyboard_buffers[Buttons].TileData(), BG_CHAR_BLOCKS[0] + Buttons * bytes, bytes);
#elif defined(REGION_JP) || defined(REGION_US) || defined(REGION_EU)
    QueueNameInputButtons(GetHardwareDmaQueue(&core->state),
        core->keyboard_buffers[Buttons], NEW_GAME_NAME_INPUT_KEYBOARD_BUFFER_COUNT * bytes, bytes);
#endif
    core->keyboard_redraw_pending = 0;
}


void SubmitNameInputCursorSprites(NewGameNameInputCore * core)
{
    // Submit only the six OAM attribute bytes. The destination's affine
    // coefficient is owned by the sprite buffer and must remain untouched.
    if (core->confirmation_active == 0) {
        HardwareSpriteBufferState * buffer =
            GetHardwareSpriteBuffer(&core->state);
        u32 const & position_and_mode =
            core->sprites[0].attributes.words.position_and_mode;
        u32 count = buffer->sprite_count;
        if (count < ARRAY_COUNT(buffer->sprites)) {
            HardwareSpriteOamSlot & destination = buffer->sprites[count];
            destination.words.position_and_mode = position_and_mode;
            destination.words.tile_palette =
                core->sprites[0].attributes.words.tile_palette;
            buffer->sprite_count = count + 1;
        }
    }
    {
        HardwareSpriteBufferState * buffer =
            GetHardwareSpriteBuffer(&core->state);
        u32 const & position_and_mode =
            core->sprites[1].attributes.words.position_and_mode;
        u32 count = buffer->sprite_count;
        if (count < ARRAY_COUNT(buffer->sprites)) {
            HardwareSpriteOamSlot & destination = buffer->sprites[count];
            destination.words.position_and_mode = position_and_mode;
            destination.words.tile_palette =
                core->sprites[1].attributes.words.tile_palette;
            buffer->sprite_count = count + 1;
        }
    }
}

void UpdateNameInputCursorSprites(NewGameNameInputCore * core)
{
#if defined(REGION_JP)
    core->sprites[1].attributes.bits.x = core->sprites[1].column * 16 + 0x90;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    core->sprites[1].attributes.bits.x = core->sprites[1].column * 8 + 0x90;
#endif
    core->sprites[1].attributes.bits.y = 8;

    if (static_cast<i8>(core->sprites[0].row) < NEW_GAME_NAME_ENTRY_ROWS_PER_PAGE) {
        core->sprites[0].attributes.bits.x = static_cast<i8>(core->sprites[0].column) * 16;
        core->sprites[0].attributes.bits.y = static_cast<i8>(core->sprites[0].row) * 16 + 0x20;
#if defined(REGION_JP)
        core->sprites[0].attributes.bits.size = ST_OAM_SIZE_1;
        core->sprites[0].attributes.bits.shape = ST_OAM_SQUARE;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        core->sprites[0].attributes.bits.size = ST_OAM_SIZE_0;
        core->sprites[0].attributes.bits.shape = ST_OAM_V_RECTANGLE;
#endif
    } else {
        u8 group = 0;
        u8 column = core->sprites[0].column;
        while (column > 4) {
            column -= 5;
            group++;
        }
        core->sprites[0].attributes.bits.x = group * 80 + 0x18;
        core->sprites[0].attributes.bits.y = NEW_GAME_NAME_INPUT_BUTTON_ROW * 8;
        core->sprites[0].attributes.bits.size = ST_OAM_SIZE_2;
        core->sprites[0].attributes.bits.shape = ST_OAM_H_RECTANGLE;
    }
}

void MoveNameInputKeyboardCursor(NewGameNameInputCore * core)
{
    int const last_character_row = NEW_GAME_NAME_ENTRY_ROWS_PER_PAGE - 1;
    int const bottom_row = NEW_GAME_NAME_ENTRY_ROWS_PER_PAGE;
#if defined(REGION_DE)
    int const last_column = 4;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    int const last_column = 12;
#endif
    u32 input = GetHardwareRepeatedKeys(&core->state);
    u32 up = input & DPAD_UP;
    if (static_cast<u8>(up)) {
        core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
        core->sprites[0].row--;
        if (static_cast<i8>(core->sprites[0].row) < 0) {
            core->sprites[0].row = bottom_row;
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
            core->sprites[0].column = 12;
#endif
        }
        if (static_cast<i8>(core->sprites[0].row) == last_character_row) {
#if defined(REGION_JP)
            int last_column = core->keyboard_page == 2 ? 12 : 9;
#endif
            if (static_cast<i8>(core->sprites[0].column) > last_column)
                core->sprites[0].row--;
        }
    } else {
        u32 down = input & DPAD_DOWN;
        if (static_cast<u8>(down)) {
            core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
            core->sprites[0].row++;
            if (static_cast<i8>(core->sprites[0].row) > bottom_row)
                core->sprites[0].row = 0;
            if (static_cast<i8>(core->sprites[0].row) == last_character_row) {
#if defined(REGION_JP)
                int last_column = core->keyboard_page == 2 ? 12 : 9;
#endif
                if (static_cast<i8>(core->sprites[0].column) > last_column)
                    core->sprites[0].row++;
            }
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
            if (static_cast<i8>(core->sprites[0].row) == bottom_row)
                core->sprites[0].column = 12;
#endif
        } else if (input & DPAD_RIGHT) {
            core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
            if (static_cast<i8>(core->sprites[0].row) == bottom_row) {
#if defined(REGION_JP)
                if (static_cast<i8>(core->sprites[0].column) <= 4)
                    core->sprites[0].column = 7;
                else if (static_cast<i8>(core->sprites[0].column) > 9)
                    core->sprites[0].column = 2;
                else
                    core->sprites[0].column = 12;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                core->sprites[0].column = 12;
#endif
            } else {
                core->sprites[0].column++;
                if (static_cast<i8>(core->sprites[0].row) == last_character_row) {
#if defined(REGION_JP)
                    int last_column = core->keyboard_page == 2 ? 12 : 9;
#endif
#if defined(REGION_US) || defined(REGION_EU)
                    u32 column = core->sprites[0].column;
                    if (static_cast<i8>(column) > last_column)
#elif defined(REGION_JP) || defined(REGION_DE)
                    if (static_cast<i8>(core->sprites[0].column) > last_column)
#endif
                        core->sprites[0].column = 0;
                } else if (static_cast<i8>(core->sprites[0].column) > 14)
                    core->sprites[0].column = 0;
            }
        } else if (input & DPAD_LEFT) {
            core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
            if (static_cast<i8>(core->sprites[0].row) == bottom_row) {
#if defined(REGION_JP)
                if (static_cast<i8>(core->sprites[0].column) <= 4)
                    core->sprites[0].column = 12;
                else if (static_cast<i8>(core->sprites[0].column) > 9)
                    core->sprites[0].column = 7;
                else
                    core->sprites[0].column = 2;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                core->sprites[0].column = 12;
#endif
            } else {
                core->sprites[0].column--;
                if (static_cast<i8>(core->sprites[0].row) == last_character_row) {
#if defined(REGION_JP)
                    int last_column = core->keyboard_page == 2 ? 12 : 9;
#endif
                    if (static_cast<i8>(core->sprites[0].column) < 0)
                        core->sprites[0].column = last_column;
                } else if (static_cast<i8>(core->sprites[0].column) < 0)
                    core->sprites[0].column = 14;
            }
        }
    }
}

void InsertNameInputCharacter(NewGameNameInputCore * core)
{
    char character[2];
    character[0] = gNewGameNameEntryCharacterRows.bytes[
        static_cast<i8>(core->sprites[0].column) * 2
        + static_cast<i8>(core->sprites[0].row) * NEW_GAME_NAME_ENTRY_ROW_WIDTH
        + core->keyboard_page * (NEW_GAME_NAME_ENTRY_ROWS_PER_PAGE * NEW_GAME_NAME_ENTRY_ROW_WIDTH)];
#if defined(REGION_JP)
    character[1] = gNewGameNameEntryCharacterRows.bytes[
        (static_cast<i8>(core->sprites[0].column) * 2 + 1)
        + static_cast<i8>(core->sprites[0].row) * NEW_GAME_NAME_ENTRY_ROW_WIDTH
        + core->keyboard_page * (NEW_GAME_NAME_ENTRY_ROWS_PER_PAGE * NEW_GAME_NAME_ENTRY_ROW_WIDTH)];
    if (core->name[core->sprites[1].column * 2] == character[0]
            && core->name[core->sprites[1].column * 2 + 1] == character[1])
        core->sprites[1].column++;
    else {
        core->name[core->sprites[1].column * 2] = character[0];
        core->name[core->sprites[1].column * 2 + 1] = character[1];
        core->sprites[1].column++;
    }
    if (core->sprites[1].column > 5) {
        core->sprites[0].column = 12;
        core->sprites[0].row = 6;
        core->sprites[1].column = 5;
    }
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    if (core->name[core->sprites[1].column] == character[0])
        core->sprites[1].column++;
    else {
        core->name[core->sprites[1].column] = character[0];
        core->sprites[1].column++;
    }
    if (core->sprites[1].column > 11) {
        core->sprites[0].column = 12;
#if defined(REGION_DE)
        core->sprites[0].row = 7;
#elif defined(REGION_JP) || defined(REGION_US) || defined(REGION_EU)
        core->sprites[0].row = 6;
#endif
        core->sprites[1].column = 11;
    }
#endif
}

void EraseNameInputCharacter(NewGameNameInputCore * core, u8 index)
{
#if defined(REGION_JP)
    u8 byte_index = index * 2;
    for (; byte_index < 10; byte_index += 2) {
        core->name[byte_index] = core->name[byte_index + 2];
        core->name[byte_index + 1] = core->name[byte_index + 3];
    }
    core->name[10] = 0x81;
    core->name[11] = 0x51;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    for (; index < 11; index++)
        core->name[index] = core->name[index + 1];
    core->name[11] = '_';
#endif
}

bool NormalizeNameInput(NewGameNameInputCore * core)
{
    int length = 0;
    int blank_count = 0;
    strcpy(core->normalized_name, core->name);

    // Scan all fixed slots, not strlen(name). Spaces count as blank characters
    // but remain significant at the end of a nonblank name; placeholders do not.
    for (int index = 0, next = 0; index < 12; index = next) {
#if defined(REGION_JP)
        u32 high = static_cast<u8>(core->normalized_name[index]) << 8;
        u32 character = static_cast<u8>(core->normalized_name[index + 1]) | high;
        if (character == 0x8151) {
            blank_count++;
            next = index + 2;
        } else {
            if (character == 0x8140)
                blank_count++;
            length = index + 2;
            next = length;
        }
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        u32 character = static_cast<u8>(core->normalized_name[index]);
        if (character == '_') {
            blank_count++;
            next = index + 1;
        } else {
            if (character == ' ')
                blank_count++;
            length = index + 1;
            next = length;
        }
#endif
    }
#if defined(REGION_JP)
    if (blank_count == 6)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    if (blank_count == 12)
#endif
        length = 0;
    else {
#if defined(REGION_JP)
        for (int index = 0; index < length; index += 2) {
            u32 high = static_cast<u8>(core->normalized_name[index]) << 8;
            u32 character = static_cast<u8>(core->normalized_name[index + 1]) | high;
            if (character == 0x8151) {
                core->normalized_name[index] = static_cast<char>(0x81);
                core->normalized_name[index + 1] = 0x40;
            }
        }
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        for (int index = 0; index < length; index++)
            if (core->normalized_name[index] == '_')
                core->normalized_name[index] = ' ';
#endif
    }
    core->normalized_name[length] = 0;
    return length != 0;
}

void ProcessNameInputKeys(NewGameNameInputCore * core)
{
    if (core->confirmation_active != 0)
        return;
    MoveNameInputKeyboardCursor(core);
    u32 input = GetHardwareRepeatedKeys(&core->state);
    if (reinterpret_cast<u8 const *>(&input)[0] & A_BUTTON) {
        if (static_cast<i8>(core->sprites[0].row) < NEW_GAME_NAME_ENTRY_ROWS_PER_PAGE) {
            core->music_player_2.Start(AUDIO_SFX_PICK_UP_ITEM);
            InsertNameInputCharacter(core);
        } else {
            if (static_cast<i8>(core->sprites[0].column) <= 4) {
                if (core->keyboard_page == NEW_GAME_NAME_ENTRY_PAGE_COUNT - 1)
                    core->keyboard_page = 0;
                else
                    core->keyboard_page++;
                core->keyboard_redraw_pending = 1;
                core->music_player_2.Start(AUDIO_SEQUENCE_202);
            } else if (static_cast<u8>(core->sprites[0].column - 5) <= 4) {
                if (core->keyboard_page == 0)
                    core->keyboard_page = NEW_GAME_NAME_ENTRY_PAGE_COUNT - 1;
                else
                    core->keyboard_page--;
                core->keyboard_redraw_pending = 1;
                core->music_player_2.Start(AUDIO_SEQUENCE_202);
            } else {
                if (NormalizeNameInput(core)) {
                    core->confirmation_active = 1;
                    core->music_player_2.Start(AUDIO_SFX_MENU_CONFIRM);
                } else
                    core->music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
            }
        }
    } else if (reinterpret_cast<u8 const *>(&input)[0] & B_BUTTON) {
        if (core->sprites[1].column != 0) {
            core->sprites[1].column--;
            EraseNameInputCharacter(core, core->sprites[1].column);
            core->music_player_2.Start(AUDIO_SFX_THROW_ITEM);
        } else {
            u8 placeholder_count = 0;
#if defined(REGION_JP)
            for (int index = 0; index < 12; index += 2) {
                u16 character = (static_cast<u8>(core->name[index]) << 8)
                    | static_cast<u8>(core->name[index + 1]);
                if (character == 0x8151)
                    placeholder_count++;
            }
            if (placeholder_count == 6)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
            for (int index = 0; index < 12; index++)
                if (core->name[index] == '_')
                    placeholder_count++;
            if (placeholder_count == 12)
#endif
                core->music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
            else {
                EraseNameInputCharacter(core, 0);
                core->music_player_2.Start(AUDIO_SFX_THROW_ITEM);
            }
        }
#if defined(REGION_JP)
    } else if (reinterpret_cast<u8 const *>(&input)[0] & SELECT_BUTTON) {
        if (core->keyboard_page == NEW_GAME_NAME_ENTRY_PAGE_COUNT - 1)
            core->keyboard_page = 0;
        else
            core->keyboard_page++;
        core->keyboard_redraw_pending = 1;
        core->music_player_2.Start(AUDIO_SEQUENCE_202);
#endif
    } else if (reinterpret_cast<u8 const *>(&input)[0] & START_BUTTON) {
        if (static_cast<i8>(core->sprites[0].row) == NEW_GAME_NAME_ENTRY_ROWS_PER_PAGE
                && static_cast<i8>(core->sprites[0].column) > 9
                && static_cast<i8>(core->sprites[0].column) <= 14) {
            if (NormalizeNameInput(core))
                core->confirmation_active = 1;
            core->music_player_2.Start(AUDIO_SFX_MENU_CONFIRM);
        } else {
            core->sprites[0].column = 12;
            core->sprites[0].row = NEW_GAME_NAME_ENTRY_ROWS_PER_PAGE;
            core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
        }
    } else if (reinterpret_cast<u8 const *>(&input)[1] & (L_BUTTON >> 8)) {
        if (core->sprites[1].column != 0)
            core->sprites[1].column--;
        core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
    } else if (reinterpret_cast<u8 const *>(&input)[1] & (R_BUTTON >> 8)) {
#if defined(REGION_JP)
        if (core->sprites[1].column != 5)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        if (core->sprites[1].column != 11)
#endif
            core->sprites[1].column++;
        core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
    }
}

void UpdateNameInputConfirmation(NewGameNameInputCore * core)
{
    if (core->confirmation_active != 0) {
        i32 previous_state = core->ui_state->GetState();
        UiStateOwner * ui = core->ui_state;
        HardwareCoreState * state = static_cast<HardwareCoreState *>(
            GetHardwareCoreState(&core->state));
        HardwareSpriteBufferState * sprites =
            GetHardwareSpriteBuffer(&core->state);
        HardwareDisplayState * display =
            GetHardwareDisplayState(&core->state);
        HardwareLinkedList * links = GetHardwareCommandList(&core->state);
        HardwareInterruptList * manager = GetHardwareInterruptList(&core->state);
        HardwareMusicPlayerSlot * music = &core->music_player_1;
        switch (ui->Update(&state->input, sprites, display, links, manager, music)) {
        case 0:
            if (core->resume_editing_pending) {
                core->confirmation_active = 0;
                core->resume_editing_pending = 0;
            }
            if (core->accept_name_pending) {
                core->accept_name_pending = 0;
                core->finished = 1;
                strcpy(core->name, core->normalized_name);
            }
            OpenUiWindow(core->ui_state);
            break;
        case 3:
            switch (previous_state) {
            default:
                CloseUiWindow(core->ui_state);
                break;
            case 1:
                if (core->confirmation_active == 1) {
                    SetUiWindowPromptChoices(core->ui_state,
                        gText_NewGameNameEntry_Confirm, gText_NewGameNameEntry_Yes,
                        gText_NewGameNameEntry_No, nullptr, nullptr, nullptr);
                }
                break;
            case 4:
            case 5:
                break;
            case 6:
                {
                    u32 selection = core->ui_state->GetChoiceResult();
                    switch (selection) {
                    case 1:
                        core->accept_name_pending = selection;
                        break;
                    case 2:
                        core->resume_editing_pending = 1;
                        break;
                    }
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
}

NewGameNameInputScene::NewGameNameInputScene(char const * prompt,
    char const * initial_name)
{
    core = new NewGameNameInputCore(prompt, initial_name);
}

NewGameNameInputScene::~NewGameNameInputScene()
{
    delete core;
}

SceneTransitionOwner NewGameNameInputScene::Run()
{
    return RunNameInputCore(core);
}

char const * NewGameNameInputScene::GetName() const
{
    return core->name;
}

char const * GetNameInputCoreName(NewGameNameInputCore const * core)
{
    return core->name;
}
