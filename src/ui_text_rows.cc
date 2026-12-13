// The text-output types contain the actual inline row/pixel allocations.
#include <new>
#include "ui_text_rows.hh"
#include "ui_state.hh"
#include "font.hh"
#include "resource_handle.hh"
#include "ui_graphics_sizes.hh"
#include "ui_text_window.hh"

bool UiTextTileCopyCommand::Run()
{
    UiTextTileCopyCommand * command = this;
    u32 const * source = command->source;
    u32 * destination = command->destination;
    if (command->alternate_nibbles) {
        u32 * end = destination + command->tile_count * (TILE_SIZE_4BPP / sizeof(u32));
        u32 phase = command->nibble_phase ^ 1;
        command->nibble_phase = phase;
        u32 mask = 0x0F0F0F0Fu << (phase * 4);
        u32 alternate = ~mask;
        do {
            *destination++ = *source++ & mask;
            *destination++ = *source++ & alternate;
            *destination++ = *source++ & mask;
            *destination++ = *source++ & alternate;
            *destination++ = *source++ & mask;
            *destination++ = *source++ & alternate;
            *destination++ = *source++ & mask;
            *destination++ = *source++ & alternate;
        } while (destination != end);
        return true;
    }
    CpuFastSet(source, destination, command->tile_count * (TILE_SIZE_4BPP / sizeof(u32)));
    return false;
}

bool UiTextRowOutput::Emit(u32 code)
{
    u32 column = cursor_column;
    UiTextRow * row = rows[GetUiTextPhysicalRow(this, cursor_row)].Get();
    UiTextRowEntry * entry = &row->Entry(column >> 2);
    u32 advanced = DrawUiTextEntry(entry, code, column & 3);
    if (advanced == 0)
        return false;
    if (advanced > 2)
        return false;
    u32 next = column + advanced;
    if (next > 27)
        next %= 28;
    cursor_column = next;
    if (code != 0x20 && code != 0x8140)
        page_has_text = 1;
    upload_pending = 1;
    return true;
}

void UiTextRowOutput::CarriageReturn()
{
    cursor_column = 0;
}

void UiTextRowOutput::LineFeed()
{
    if (cursor_row <= 1)
        ++cursor_row;
    else {
        if (++top_row > 2)
            top_row = 0;
        int row = GetUiTextPhysicalRow(this, 2);
        UiTextRow * row_buffer = rows[row].Get();
        for (int column = 0; column <= 6; ++column) {
            UiTextRowEntry * entry = &row_buffer->Entry(column);
            UiTextTileBuffer4x2 * pixels = entry->pixels.value;
            UiTextTileDimensions dimensions(4, 2);
            Clear2DGfxBuffer(dimensions.Pack(), pixels->tiles, 0);
            entry->changed = entry->state.handle != 0;
        }
        pause_for_upload = 1;
        upload_pending = 1;
    }
}

void UiTextRowOutput::NextPage()
{
    for (int row = 0; row <= 2; ++row) {
        for (int column = 0; column <= 6; ++column) {
            UiTextRowEntry * entry = &GetUiTextEntry(*this, row, column);
            UiTextTileBuffer4x2 * buffer = entry->pixels.value;
            UiTextTileDimensions dimensions(4, 2);
            Clear2DGfxBuffer(dimensions.Pack(), buffer->tiles, 0);
            entry->changed = HasUiSelectionState(entry->state);
        }
    }
    cursor_row = 0;
    cursor_column = 0;
    pause_for_upload = 1;
    upload_pending = 1;
    page_has_text = 0;
}

u8 UiTextRowOutput::ShouldStop()
{
    return pause_for_upload;
}

bool UiTextInputAdapter::Fast()
{
    UiTextInputAdapter const * input = this;
    return HasUiTextAdvanceKeys(static_cast<u8>(input->pressed));
}

bool UiTextInputAdapter::WaitForInput()
{
    return true;
}

bool UiTextInputAdapter::Resume()
{
    UiTextInputAdapter const * input = this;
    bool result = false;
    if (input->allow_resume) {
        if (HasUiTextAdvanceKeys(static_cast<u8>(input->pressed)))
            result = true;
    }
    return result;
}

bool UiTextWindowSetupCommand::Run()
{
    UiTextWindowSetupCommand * command = this;
    u16 tile = ((command->first_tile + 3) & 0x3FF) | (command->background_palette << 12);
    u32 fill = tile | (static_cast<u32>(tile) << 16);
    FillUiFastWords(fill, BG_SCREEN_BLOCKS[command->screen_block],
        160);
    DrawUiTextWindowBorder(BG_SCREEN_BLOCKS[command->screen_block],
        16, 0, 14, 3, command->first_tile, command->background_palette);
    DrawUiTextWindowBorder(BG_SCREEN_BLOCKS[command->screen_block],
        0, 3, 30, 7, command->first_tile, command->background_palette);
    u32 palette = command->background_palette;
    CpuFastSet(gUiSharedPalette, BG_PLTT_BANKS[palette], PLTT_SIZE_4BPP / sizeof(u32));
    CpuFastSet(IndexedResourceArchive(gUiHandCursorArchive).GetGroupData(0).palettes.data,
        OBJ_PLTT_BANKS[command->cursor_palette], PLTT_SIZE_4BPP / sizeof(u32));
    return false;
}
