#include "hardware_blend.hh"
#include "scroll_menu.hh"
#include "hardware_dma_queue.hh"

#include "new_game_ui.hh"
#include "sprite_oam.h"
#include "ui_state.hh"
#include "ui_text_window_border.hh"

extern u8 const gUiNavigationArrowArchive[];

inline ScrollMenuSprite::ScrollMenuSprite(IndexedResourceProvider * provider, u32 index, i16 x, i16 y)
    : x(x), y(y), handle(provider, index, 0x100), visible(0) {}

ScrollMenu::ScrollMenu(u8 select_exit)
    : HardwareContext(), page(nullptr), archive(gUiNavigationArrowArchive),
      scroll_up(&archive, 0, 232, 24), scroll_down(&archive, 1, 232, 152),
      next_page(&archive, 2, 232, 8), previous_page(&archive, 3, 0, 8),
      allow_select_exit(select_exit)
{
    EnableHardwareForcedBlank(this);
    GetHardwareDisplayState(&this->state)->SetBackgroundFlags(1, 0x1E41);
    GetHardwareDisplayState(&this->state)->SetBackgroundFlags(2, 0x1D40);
    GetHardwareDisplayState(&this->state)->SetBackgroundFlags(3, 0x3F42);
    GetHardwareDisplayState(&this->state)->SetBackgroundFlags(0, 0x1C48);
    FillHardwareDma3(~0u, BG_SCREEN_BLOCKS[28], 4 * BG_SCREEN_SIZE);
    FillHardwareDma3(0, BG_VRAM_TILES[1023], TILE_SIZE_4BPP);
    GetHardwareDisplayState(&this->state)->SetDisplayFlags(0x1F40);
    CopyHardwareDma3(gUiSharedTiles, BG_CHAR_BLOCKS[0], gUiSharedTileByteCount);
    FillHardwareDma3(0x00030003, BG_SCREEN_BLOCKS[31], BG_SCREEN_SIZE);
    WriteHardwareDisplayRegister(GetHardwareDisplayState(&this->state)->registers.background_scroll[3][1], 0);
    DrawUiTextWindowBorder(BG_SCREEN_BLOCKS[29], 0, 29, 30, 3, 0, 0);
    WriteHardwareDisplayRegister(GetHardwareDisplayState(&this->state)->registers.background_scroll[2][1], 488);
    FillHardwareDma3(0, BG_CHAR_BLOCKS[2], TILE_SIZE_4BPP);
    FillHardwareDma3(0, BG_SCREEN_BLOCKS[28], BG_SCREEN_SIZE);
    Fill2DGfxTilemapRect(BG_SCREEN_BLOCKS[28] + 4, 1, 22, 2, 0, 32);
    WriteHardwareDisplayRegister(GetHardwareDisplayState(&this->state)->registers.background_scroll[0][1], 0xFFFC);
    u16 const * palette = gUiSharedPalette;
    CopyHardwareDma3(palette, BG_PLTT_BANKS[0], PLTT_SIZE_4BPP);
    CopyHardwareDma3(palette, OBJ_PLTT_BANKS[0], PLTT_SIZE_4BPP);

    UiSpriteGlyphBuffer glyph;
    for (i32 index = 0; index < 10; ++index) {
        glyph.DrawCharacter(0, 0, gScrollMenuDigitGlyphs[index]);
        CopyHardwareDma3(glyph.TileData(),
            BG_VRAM_TILES[0x2400 / TILE_SIZE_4BPP + index * UiSpriteGlyphBuffer::TileCount],
            sizeof(glyph.tiles));
    }
    IndexedResourceGroupResult group = previous_page.handle.GetGroupData();
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&this->state),
        group.palettes.GetData(), OBJ_PLTT_BANKS[0], group.palettes.GetByteCount());
}

static inline i16 GetScrollMenuBottomOffset(ScrollState const & scroll)
{
    i32 limit = scroll.bottom_limit;
    return limit - 160;
}

void UpdateScrollMenu(ScrollMenu * menu)
{
    i32 limit = GetScrollMenuBottomOffset(*menu->page.Get()->scroll.value);
    menu->scroll_down.visible = (menu->page.Get()->scroll_position < limit);
    menu->scroll_up.visible = (menu->page.Get()->scroll_position > 0);

    IndexedResourceSpriteParameters parameters;
    UpdateIndexedResourceHandle(&menu->previous_page.handle);
    IndexedResourceGroupResult previous = menu->previous_page.handle.GetGroupData();
    parameters = menu->previous_page.parameters;
    parameters.x = menu->previous_page.x;
    parameters.y = menu->previous_page.y;
    parameters.palette_offset = 0;
    parameters.tile_offset = 0;
    DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&menu->state),
        previous.sprites.Data(), previous.sprites.Count(), &parameters);
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&menu->state),
        previous.tiles.GetData(), OBJ_VRAM_TILES[0], previous.tiles.GetByteCount());

    UpdateIndexedResourceHandle(&menu->next_page.handle);
    IndexedResourceGroupResult next = menu->next_page.handle.GetGroupData();
    parameters = menu->next_page.parameters;
    parameters.x = menu->next_page.x;
    parameters.y = menu->next_page.y;
    parameters.palette_offset = 0;
    parameters.tile_offset = 1;
    DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&menu->state),
        next.sprites.Data(), next.sprites.Count(), &parameters);
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&menu->state),
        next.tiles.GetData(), OBJ_VRAM_TILES[1], next.tiles.GetByteCount());

    UpdateIndexedResourceHandle(&menu->scroll_up.handle);
    if (menu->scroll_up.visible) {
        IndexedResourceGroupResult group = menu->scroll_up.handle.GetGroupData();
        parameters = menu->scroll_up.parameters;
        parameters.x = menu->scroll_up.x;
        parameters.y = menu->scroll_up.y;
        parameters.palette_offset = 0;
        parameters.tile_offset = 2;
        DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&menu->state),
            group.sprites.Data(), group.sprites.Count(), &parameters);
        QueueHardwareDmaTransfer(GetHardwareDmaQueue(&menu->state),
            group.tiles.GetData(), OBJ_VRAM_TILES[2], group.tiles.GetByteCount());
    }
    UpdateIndexedResourceHandle(&menu->scroll_down.handle);
    if (menu->scroll_down.visible) {
        IndexedResourceGroupResult group = menu->scroll_down.handle.GetGroupData();
        parameters = menu->scroll_down.parameters;
        parameters.x = menu->scroll_down.x;
        parameters.y = menu->scroll_down.y;
        parameters.palette_offset = 0;
        // This zero term preserves agbcp's allocation order for the arrow addresses.
        parameters.tile_offset = 3 + (((static_cast<u32>(parameters.x) & static_cast<u32>(parameters.y)) % 8u) / 8u);
        DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&menu->state),
            group.sprites.Data(), group.sprites.Count(), &parameters);
        QueueHardwareDmaTransfer(GetHardwareDmaQueue(&menu->state),
            group.tiles.GetData(), OBJ_VRAM_TILES[3], group.tiles.GetByteCount());
    }
    menu->page.Get()->Draw();
}

static inline u32 GetRepeatedPageDirection(u32 keys)
{
    u8 const rightward = static_cast<u8>(keys) >> 4;
    u32 direction = 1;
    direction &= ~rightward;
    return direction;
}

void RunScrollMenu(ScrollMenu * menu)
{
    GetHardwareDisplayState(&menu->state)->SetBlendControl(BLDCNT_TGT1_ALL);
    HardwareBlendObject blend(GetHardwareDisplayState(&menu->state));
    blend.blend.Begin(0x889, 1, 1);
    GetHardwareCommandList(&menu->state)->Append(&blend);
    u32 exiting = 0;
    i32 position = GetScrollMenuPosition(menu) << 4;
    for (;;) {
        UpdateHardwareFrame(menu);
        UpdateHardwareInput(&menu->state);
        HardwareKeySnapshot held;
        held.value = GetHardwareHeldKeys(&menu->state);
        u32 pressed = GetHardwarePressedKeys(&menu->state);
        HardwareKeySnapshot repeated;
        repeated.value = GetHardwareRepeatedKeys(&menu->state);
        if (!blend.IsLinked()) {
            if (exiting)
                return;
            if (pressed & B_BUTTON) {
                exiting = 1;
                blend.blend.End(0x889, 1, 1);
                GetHardwareCommandList(&menu->state)->Append(&blend);
            } else if (menu->allow_select_exit && (pressed & SELECT_BUTTON)) {
                exiting = 1;
                blend.blend.End(0x889, 1, 1);
                GetHardwareCommandList(&menu->state)->Append(&blend);
            }
        }
        u32 const up = reinterpret_cast<u8 const *>(&held.value)[0] & DPAD_UP;
        u8 const * const held_bytes = reinterpret_cast<u8 const *>(&held.value);
        u8 const * const up_keys = held_bytes;
        if (up) {
            if (position > 0) {
                if (up_keys[1] & (R_BUTTON >> 8))
                    position -= 0x80;
                else if (up_keys[1] & (L_BUTTON >> 8))
                    position -= 8;
                else
                    position -= 0x40;
            }
            if (position < 0)
                position = 0;
            SetScrollMenuPosition(menu, position >> 4);
        } else if (held_bytes[0] & DPAD_DOWN) {
            i32 bottom = GetScrollMenuBottomOffset(*menu->page->scroll.value);
            if ((position >> 4) < bottom) {
                if (held_bytes[1] & (R_BUTTON >> 8))
                    position += 0x80;
                else if (held_bytes[1] & (L_BUTTON >> 8))
                    position += 8;
                else
                    position += 0x40;
            }
            if ((position >> 4) > bottom)
                position = bottom << 4;
            SetScrollMenuPosition(menu, position >> 4);
        } else {
            u32 right = repeated.value << 27;
            u32 left = repeated.value << 26;
            if ((right >> 31) != (left >> 31)) {
                menu->ChangePage(GetRepeatedPageDirection(repeated.value));
                position = GetScrollMenuPosition(menu) << 4;
            }
        }
        UpdateScrollMenu(menu);
    }
}

void ClearScrollMenuPage(ScrollMenu * menu)
{
    menu->page = nullptr;
}


void SetScrollMenuPage(ScrollMenu * menu, ScrollMenuPageOwner page)
{
    menu->page = page;
}

void SetScrollMenuPosition(ScrollMenu * context, i32 scroll_position)
{
    context->page->scroll_position = scroll_position;
}

i32 GetScrollMenuPosition(ScrollMenu const * context)
{
    return context->page->scroll_position;
}

ScrollMenuPage::ScrollMenuPage(ScrollMenu * owner, GameStateSaveImage const * save, u32 rows,
    char const * text)
    : menu(owner),
      scroll(new ScrollState(rows, GetHardwareCommandList(&owner->state),
          GetHardwareDisplayState(&owner->state),
          BG_SCREEN_BLOCKS[30])),
      save_image(save), scroll_position(0)
{
    title.Clear();
    u32 length = strlen(text);
#if defined(REGION_JP)
    title.DrawString((22 - length) * 4, 0, text);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    if ((length & 1) == 0)
        title.DrawString((22 - length) * 4, 0, text);
    else
        title.DrawString((21 - length) * 4, 0, text);
#endif
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&owner->state),
        title.TileData(), &BG_CHAR_BLOCKS[2][TILE_SIZE_4BPP], title.TileBytes());
}

ScrollMenuPage::~ScrollMenuPage()
{
}

template <typename Rows>
static inline u32 GetScrollRowCount(Rows * rows)
{
    return static_cast<u32>(rows->last - rows->first);
}

u32 ScrollMenuPage::Draw()
{
    enum { RowStrideShift = 4 }; // Both row types occupy 16 bytes.
    DmaTransferDescriptor transfer;

    u32 index;
    HardwareDmaQueue * queue;
    HardwareSpriteBufferState * buffer;

    index = 0;
    {
        ScrollMenuSpriteRows * rows = &sprites;
        ScrollMenuSpriteRow * last = rows->last;
        u32 count;
        ScrollMenuSpriteRow * sprite_row = rows->first;
        count = last - sprite_row;
        while (count != 0 && sprite_row->y + 48 < scroll_position) {
            sprite_row++;
            index++;
        }
    }

    i32 visible = 0;
    for (; index < GetScrollRowCount(&sprites); index++) {
        ScrollMenuSpriteRows * rows = &sprites;
        {
            ScrollMenuSpriteRow * first = rows->first;
            // Keep the byte offset of the row's Y field live across both DMA uploads.
            if (*reinterpret_cast<i16 const *>(reinterpret_cast<uptr>(&first->y)
                    + (index << RowStrideShift)) > scroll_position + 160)
                continue;
        }

        i32 const tile = visible * 4 + 32;
        i32 const palette = visible + 2;
        {
            HardwareDmaQueue * destination = GetHardwareDmaQueue(&menu->state);
            ScrollMenuSpriteRow * row = rows->first + index;
            queue = destination;
            transfer.SetCopy(row->tiles, reinterpret_cast<void *>(OBJ_VRAM0 + tile * TILE_SIZE_4BPP),
                4 * TILE_SIZE_4BPP);
            queue->Append<true>(transfer);
        }
        {
            HardwareDmaQueue * destination = GetHardwareDmaQueue(&menu->state);
            ScrollMenuSpriteRow * row = rows->first + index;
            queue = destination;
            transfer.SetCopy(row->palette, reinterpret_cast<void *>(OBJ_PLTT + palette * PLTT_SIZE_4BPP),
                PLTT_SIZE_4BPP);
            queue->Append<true>(transfer);
        }

        buffer = GetHardwareSpriteBuffer(&menu->state);
        {
            ScrollMenuSpriteRow * first = rows->first;
            i32 y = *reinterpret_cast<i16 const *>(reinterpret_cast<uptr>(&first->y)
                + (index << RowStrideShift)) - scroll_position;
            HardwareSpriteOamEntry sprite = InitializeMosaicSpriteOam(
                rows->first[index].x, y, tile, palette, 1, ST_OAM_SIZE_1, ST_OAM_SQUARE);
            u32 position = buffer->sprite_count;
            if (position < ARRAY_COUNT(buffer->sprites)) {
                // Leave the affine coefficient in the destination slot untouched.
                HardwareSpriteOamWords & destination = buffer->sprites[position].words;
                HardwareSpriteOamWords const & source = reinterpret_cast<HardwareSpriteOamWords const &>(sprite);
                destination.position_and_mode = source.position_and_mode;
                destination.tile_palette = source.tile_palette;
                buffer->sprite_count = position + 1;
            }
        }
        visible++;
    }

    index = 0;
    {
        ScrollMenuTransferRows * rows = &transfers;
        ScrollMenuTransferRow * last = rows->last;
        u32 count;
        ScrollMenuTransferRow * transfer_row = rows->first;
        count = last - transfer_row;
        if (index < count) {
            while (index < count && transfer_row->y + 48 < scroll_position) {
                transfer_row++;
                index++;
            }
            for (; index < GetScrollRowCount(&transfers); index++) {
                ScrollMenuTransferRows * rows = &transfers;
                {
                    ScrollMenuTransferRow * first = rows->first;
                    if (*reinterpret_cast<i16 const *>(reinterpret_cast<uptr>(&first->y)
                            + (index << RowStrideShift)) > scroll_position + 160)
                        continue;
                }
                {
                    HardwareDmaQueue * destination = GetHardwareDmaQueue(&menu->state);
                    ScrollMenuTransferRow * row = rows->first + index;
                    queue = destination;
                    transfer.SetCopy(row->source, row->destination, row->size);
                    queue->Append<true>(transfer);
                }
            }
        }
    }
    SetScrollPosition(scroll.value, scroll_position);
    return 1;
}


void ScrollMenuPage::SetPosition(i16 position)
{
    scroll_position = position;
}

i16 ScrollMenuPage::GetMaximumScrollPosition() const
{
    i32 limit = scroll.value->bottom_limit;
    return limit - 0xA0;
}

ScrollState * ScrollMenuPage::GetScrollState() const
{
    return scroll.value;
}

ScrollMenu * ScrollMenuPage::GetMenu() const
{
    return menu;
}



// Native digit glyphs follow the actual queue API standard-library dependency.

#include FOMT_TEXT_INCLUDE(scroll_menu.cc)
