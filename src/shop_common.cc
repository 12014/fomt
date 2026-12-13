#include "sprite_oam.h"
#include "thumb_register_scope.h"
#include "ui_text_window_border.hh"
#include "horse_race.hh"
#include "obj_palette_collection.hh"
// Native display updates retain the real descriptor queue's inline expansion.
#include "hardware_dma_queue.hh"
#include "shop_common.hh"
#include "shop_resource_slots.hh"
#include "gbaio.h"
#include "hardware_dma.hh"
#include "font_decimal.hh"
#include "interrupt.h"
#include "game_state_types.hh"

// Resource archives are owned by their data translation units.
extern u8 const gUiNavigationArrowArchive[];
extern u8 const gUiHandCursorArchive[];
extern u8 const gShopQuantityArrowArchive[];

ShopScreenCore::ShopScreenCore(GameStateSaveImage * image)
    : HardwareContext(),
      save(image),
      scroll_y(0),
      selected_row(0),
      previous_selected_row(-1),
      music(1),
      scroll(nullptr),
      dialog(0, 28, 0, 0, ObjTileCollection(), ObjPaletteCollection()),
      money_label_tiles(2),
      cursor_tiles(2),
      up_arrow_tiles(1),
      down_arrow_tiles(1),
      quantity_up_arrow_tiles(1),
      quantity_down_arrow_tiles(1),
      interrupt_mask(0),
      vcount(this),
      arrow_archive(gUiNavigationArrowArchive),
      cursor_archive(gUiHandCursorArchive),
      quantity_arrow_archive(gShopQuantityArrowArchive),
      up_arrow(&arrow_archive, 0),
      down_arrow(&arrow_archive, 1),
      quantity_up_arrow(&quantity_arrow_archive, 0),
      quantity_down_arrow(&quantity_arrow_archive, 1),
      cursor(&cursor_archive),
      quantity_selector(this),
      confirm_pending(0),
      confirm_ready(0),
      cancel_pending(0),
      cancel_ready(0)
{
    for (i32 slot = 0; slot < static_cast<i32>(ARRAY_COUNT(item_tiles)); ++slot) {
        item_tiles[slot].Reset(2);
        item_palettes[slot].Reset();
    }
}


ShopScreenCore::~ShopScreenCore()
{
    SetInterruptNestingMask(0, interrupt_mask);
}

void DrawShopMoney(ShopScreenCore * shop)
{
    FillHardwareDma3(0x3FF03FF,
        &BG_SCREEN_BLOCKS[31][30 * 32 + 5], 0x28);
    FillHardwareDma3(0x3FF03FF,
        &BG_SCREEN_BLOCKS[31][31 * 32 + 5], 0x28);

    u32 const balance = shop->save->money_account.balance;

#if defined(REGION_JP)
    DrawDecimalTo2x2Tilemap(balance,
        &BG_SCREEN_BLOCKS[31][30 * 32 + 25], 0xA0, 0, 0x20);
#else
    DrawDecimalTo1x2Tilemap(balance,
        &BG_SCREEN_BLOCKS[31][30 * 32 + 25], 0xA0, 0, 0x20);
#endif
}

static inline DmaTransferDescriptor const & MakeShopTransfer(DmaTransferDescriptor & transfer,
    void const * source, void * destination, u32 size)
{
    // Queue the descriptor itself, independently of the constructor return register.
    transfer.SetCopy(source, destination, size);
    return transfer;
}

static inline void InitializeShopWindow(HardwareDisplayState * display, u16 input)
{
    u16 flags = ReadHardwareDisplayHalfword(input);
    u32 zero = 0;
    // Keep the border arguments in a low register across the display write.
    asm("" : "+l"(zero));
    display->registers.control.dispcnt = flags;
    CopyHardwareDma3(gUiSharedTiles, BG_CHAR_BLOCKS[0], gUiSharedTileByteCount);
    FillHardwareDma3(0x00030003, BG_SCREEN_BLOCKS[30], 0x800);
    DrawUiTextWindowBorder(BG_SCREEN_BLOCKS[30], 0, 0, 30, 3, zero, zero);
    CopyHardwareDma3(gUiSharedPalette, BG_PLTT_BANKS[0], PLTT_SIZE_4BPP);
    FillHardwareDma3(0x03FF03FF, BG_SCREEN_BLOCKS[29], 0x800);
}

void InitializeShopScreenDisplay(ShopScreenCore * shop)
{
    GetHardwareDisplayState(&shop->state)->SetBackgroundFlags(0, BGCNT_SCREENBASE(28) | BGCNT_MOSAIC);
    GetHardwareDisplayState(&shop->state)->SetBackgroundFlags(1,
        BGCNT_SCREENBASE(29) | BGCNT_MOSAIC | BGCNT_PRIORITY(2));
    GetHardwareDisplayState(&shop->state)->SetBackgroundFlags(2,
        BGCNT_SCREENBASE(30) | BGCNT_WRAP | BGCNT_MOSAIC | BGCNT_PRIORITY(1));
    GetHardwareDisplayState(&shop->state)->SetBackgroundFlags(3, BGCNT_SCREENBASE(31) | BGCNT_MOSAIC);
    FillHardwareDma3(0xFFFFFFFF, BG_SCREEN_BLOCKS[29], 0x800);
    FillHardwareDma3(0xFFFFFFFF, BG_SCREEN_BLOCKS[30], 0x800);
    FillHardwareDma3(0xFFFFFFFF, BG_SCREEN_BLOCKS[31], 0x800);
    FillHardwareDma3(0, BG_CHAR_BLOCKS[0], 0x8000);
    InitializeShopWindow(GetHardwareDisplayState(&shop->state),
        DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    GetHardwareDisplayState(&shop->state)->SetVerticalOffset(3, 0x1EB);

#if defined(REGION_JP)
    NewGameTextTileBuffer<2> digits;
#else
    NewGameTextTileBuffer<1> digits;
#endif
    DmaTransferDescriptor transfer;
    for (i32 i = 0; i < 10; ++i) {
        digits.DrawCharacterExt(0, 0, gShopDigitGlyphs[i], 0, 1);
        CopyHardwareDma3(digits.TileData(), BG_VRAM_TILES[0xA0 + i * digits.TileCount], sizeof(digits.tiles));
    }

    OpenUiWindow(&shop->dialog);
    Clear2DGfxBuffer(UiTextTileDimensions(2, 2).Pack(), shop->gold_unit.tiles, 0);
    char const * unit = gText_ShopCommon_GoldUnit;
    // Keep the foreground live across the size conversion.
    u32 foreground = 1;
    DrawStringTo2DGfxBufferExt(UiTextTileDimensions(2, 2).Pack(),
        shop->gold_unit.tiles, 0, 0, unit, 0, foreground);
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&shop->state);
        queue->PushBack(MakeShopTransfer(transfer,
            shop->gold_unit.tiles, BG_VRAM_TILES[32], sizeof(shop->gold_unit.tiles)));
    }
    Fill2DGfxTilemapRect(&BG_SCREEN_BLOCKS[31][30 * 32 + 26], 32, 2, 2, 0, 32);
    DrawShopMoney(shop);
    // Retain each queue across slot lookup, then bind it for the upload.
    {
        HardwareDmaQueue * dma = GetHardwareDmaQueue(&shop->state);
        u32 first = shop->money_label_tiles.GetTileIndex();
        HardwareDmaQueue * queue = dma;
        queue->PushBack(MakeShopTransfer(transfer,
            gFarmStatusCreatureIcon11Tiles, OBJ_VRAM_TILES[first], 128));
    }
    {
        HardwareDmaQueue * dma = GetHardwareDmaQueue(&shop->state);
        u32 bank = shop->money_label_palette.GetIndex();
        HardwareDmaQueue * queue = dma;
        queue->PushBack(MakeShopTransfer(transfer,
            gFarmStatusCreatureIcon11Palette, OBJ_PLTT_BANKS[bank], PLTT_SIZE_4BPP));
    }

    ScrollState * replacement = new ScrollState(100, GetHardwareInterruptList(&shop->state),
        GetHardwareDisplayState(&shop->state), BG_SCREEN_BLOCKS[29]);
    ScrollState *& slot = shop->scroll.value;
    // Bind the owner slot before moving the new scroll state into it.
    ScrollState * scroll = replacement;
    ScrollState * old = slot;
    if (scroll != old && old)
        delete old;
    slot = scroll;
    {
        u16 & status = GetHardwareDisplayState(&shop->state)->registers.status;
        // Request a VCount interrupt just above the scrolling rows.
        status = 0x20 | status;
    }
    {
        u16 & status = GetHardwareDisplayState(&shop->state)->registers.status;
        status = (23 << 8) | status;
    }
    AcknowledgeAndEnableInterrupts(INTR_FLAG_VCOUNT);
    shop->interrupt_mask = SetInterruptNestingMask(0, INTR_FLAG_VCOUNT);
    shop->up_arrow.x = 232;
    shop->up_arrow.y = 24;
    shop->down_arrow.x = 232;
    shop->down_arrow.y = 96;

    IndexedResourceGroupResult cursor = shop->cursor.handle.GetGroupData();
    {
        HardwareDmaQueue * dma = GetHardwareDmaQueue(&shop->state);
        IndexedResourcePaletteRange const & colors = cursor.palettes;
        IndexedResourcePaletteBank const * data = colors.GetData();
        u32 bank = shop->cursor_palette.GetIndex();
        u32 bytes = colors.GetByteCount();
        HardwareDmaQueue * queue = dma;
        queue->PushBack(MakeShopTransfer(transfer, data, OBJ_PLTT_BANKS[bank], bytes));
    }
    IndexedResourceGroupResult navigation_arrow = shop->up_arrow.handle.GetGroupData();
    {
        HardwareDmaQueue * dma = GetHardwareDmaQueue(&shop->state);
        IndexedResourcePaletteRange const & colors = navigation_arrow.palettes;
        IndexedResourcePaletteBank const * data = colors.GetData();
        u32 bank = shop->navigation_arrow_palette.GetIndex();
        u32 bytes = colors.GetByteCount();
        HardwareDmaQueue * queue = dma;
        queue->PushBack(MakeShopTransfer(transfer, data, OBJ_PLTT_BANKS[bank], bytes));
    }
    IndexedResourceGroupResult quantity_arrow = shop->quantity_up_arrow.handle.GetGroupData();
    {
        HardwareDmaQueue * dma = GetHardwareDmaQueue(&shop->state);
        IndexedResourcePaletteRange const & colors = quantity_arrow.palettes;
        IndexedResourcePaletteBank const * data = colors.GetData();
        u32 bank = shop->quantity_arrow_palette.GetIndex();
        u32 bytes = colors.GetByteCount();
        HardwareDmaQueue * queue = dma;
        queue->PushBack(MakeShopTransfer(transfer, data, OBJ_PLTT_BANKS[bank], bytes));
    }

    // Keep digit, text size and transfer temporaries in their original spill order.
    KeepThumbStackOrder<8>();
}

extern "C" void UpdateShopInputState(ShopScreenCore * shop, u32 row_count)
{
    enum {
        FirstRowY = 40,
        SecondRowY = 56,
        ThirdRowY = 72,
        FourthRowY = 88,
        AboveFirstRowY = 24,
        RowHeight = 16,
        ScrollStep = 4,
        ViewportHeight = 160,
    };

    i32 last_row_y = FirstRowY;
    switch (row_count) {
    case 0:
        last_row_y = FirstRowY;
        break;
    case 1:
        break;
    case 2:
        last_row_y = SecondRowY;
        break;
    case 3:
        last_row_y = ThirdRowY;
        break;
    default:
        last_row_y = FourthRowY;
        break;
    }

    // A new press and an acknowledged press share the final byte store.
    {
        u8 * latch = &shop->confirm_ready;
        u8 level;
        if (shop->confirm_ready == 0 || (level = shop->confirm_pending, level != 0)) {
            if (static_cast<i16>(GetHardwarePressedKeys(&shop->state)) & A_BUTTON) {
                latch = &shop->confirm_pending;
                level = 1;
                goto store_confirm;
            }
        } else {
        store_confirm:
            *latch = level;
        }
    }

    {
        u8 * latch = &shop->cancel_ready;
        u8 level;
        if (shop->cancel_ready == 0 || (level = shop->cancel_pending, level != 0)) {
            if (static_cast<i16>(GetHardwarePressedKeys(&shop->state)) & B_BUTTON) {
                latch = &shop->cancel_pending;
                level = 1;
                goto store_cancel;
            }
        } else {
        store_cancel:
            *latch = level;
        }
    }

    // Only a single held direction or shoulder button drives the list.
    u16 held_keys = GetHardwareHeldKeys(&shop->state);
    {
        i32 & scroll_frames = shop->cursor.scroll_frames;
        if (scroll_frames) {
            i32 remaining;
            if (scroll_frames > 0) {
                shop->scroll_y += ScrollStep;
                remaining = scroll_frames - 1;
            } else {
                shop->scroll_y -= ScrollStep;
                remaining = scroll_frames + 1;
            }
            scroll_frames = remaining;
            goto publish_scroll;
        }
    }

    {
        i32 move_up = 0;
        if ((static_cast<i16>(GetHardwareRepeatedKeys(&shop->state)) & DPAD_UP)
            && !(held_keys & (KEYS_MASK & ~DPAD_UP)))
            move_up = 1;

        if (move_up) {
            if (shop->confirm_pending) {
                shop->confirm_ready = 1;
                shop->confirm_pending = 0;
                return;
            }
            shop->confirm_ready = 0;
            if (shop->cancel_pending) {
                shop->cancel_ready = 1;
                shop->cancel_pending = 0;
                return;
            }
            shop->cancel_ready = 0;

            if (shop->cursor.y.value > FirstRowY) {
                switch (shop->cursor.y.value) {
                case AboveFirstRowY:
                case FirstRowY:
                    break;
                case SecondRowY:
                    shop->cursor.y.value = FirstRowY;
                    break;
                case ThirdRowY:
                    shop->cursor.y.value = SecondRowY;
                    break;
                case FourthRowY:
                    shop->cursor.y.value = ThirdRowY;
                    break;
                }
                --shop->selected_row;
                shop->music.Start(AUDIO_SFX_MENU_CURSOR);
            } else if (shop->scroll_y > 0) {
                shop->cursor.scroll_frames = -ScrollStep;
                --shop->selected_row;
                goto scroll_with_sound;
            } else {
                shop->scroll_y = 0;
            }
            goto publish_scroll;
        }
    }

    // Vertical moves share the sound and scroll tails with ongoing scrolls.
    {
        i32 move_down;
        move_down = 0;
        if ((static_cast<i16>(GetHardwareRepeatedKeys(&shop->state)) & DPAD_DOWN)
            && !(held_keys & (KEYS_MASK & ~DPAD_DOWN)))
            move_down = 1;

        if (move_down) {
            u32 confirm;
            confirm = shop->confirm_pending;
            if (confirm) {
                shop->confirm_ready = 1;
                shop->confirm_pending = 0;
                return;
            }
            shop->confirm_ready = confirm;
            {
                u32 cancel = shop->cancel_pending;
                if (cancel) {
                    shop->cancel_ready = 1;
                    shop->cancel_pending = confirm;
                    return;
                }
                shop->cancel_ready = cancel;
            }

            i16 scroll_limit;
            scroll_limit = shop->scroll.value->bottom_limit;
            i16 bottom;
            bottom = scroll_limit - ViewportHeight;
            if (shop->cursor.y.value < last_row_y) {
                switch (shop->cursor.y.value) {
                case FirstRowY:
                    shop->cursor.y.value = SecondRowY;
                    break;
                case SecondRowY:
                    shop->cursor.y.value = ThirdRowY;
                    break;
                case ThirdRowY:
                    shop->cursor.y.value = FourthRowY;
                    break;
                }
                ++shop->selected_row;
                shop->music.Start(AUDIO_SFX_MENU_CURSOR);
            } else if (shop->scroll_y >= bottom) {
                shop->scroll_y = bottom;
            } else {
                shop->cursor.scroll_frames = ScrollStep;
                ++shop->selected_row;
            scroll_with_sound:
                shop->music.Start(AUDIO_SFX_MENU_CURSOR);
            }
        publish_scroll:
            SetScrollPosition(shop->scroll.value, shop->scroll_y);
            return;
        }
    }

    {
        i32 page_right = 0;
        if ((static_cast<i16>(GetHardwareRepeatedKeys(&shop->state)) & DPAD_RIGHT)
            && !(held_keys & (KEYS_MASK & ~DPAD_RIGHT)))
            page_right = 1;

        if (page_right) {
            u32 confirm = shop->confirm_pending;
            if (confirm) {
                shop->confirm_ready = 1;
                shop->confirm_pending = 0;
                return;
            }
            shop->confirm_ready = confirm;
            {
                u32 cancel = shop->cancel_pending;
                if (cancel) {
                    shop->cancel_ready = 1;
                    shop->cancel_pending = confirm;
                    return;
                }
                shop->cancel_ready = cancel;
            }

            i16 scroll_limit = shop->scroll.value->bottom_limit;
            i16 bottom = scroll_limit - ViewportHeight;
            i32 cursor_y = shop->cursor.y.value;
            if (cursor_y < ThirdRowY) {
                switch (cursor_y) {
                case FirstRowY:
                    shop->cursor.y.value = SecondRowY;
                    break;
                case SecondRowY:
                    shop->cursor.y.value = ThirdRowY;
                    break;
                case ThirdRowY:
                    shop->cursor.y.value = FourthRowY;
                    break;
                }

                cursor_y = shop->cursor.y.value;
                if (cursor_y > last_row_y) {
                    switch (cursor_y) {
                    case AboveFirstRowY:
                    case FirstRowY:
                        break;
                    case SecondRowY:
                        shop->cursor.y.value = FirstRowY;
                        break;
                    case ThirdRowY:
                        shop->cursor.y.value = SecondRowY;
                        break;
                    case FourthRowY:
                        shop->cursor.y.value = ThirdRowY;
                        break;
                    }
                    return;
                }

                ++shop->selected_row;
                switch (cursor_y) {
                case FirstRowY:
                    shop->cursor.y.value = SecondRowY;
                    break;
                case SecondRowY:
                    shop->cursor.y.value = ThirdRowY;
                    break;
                case ThirdRowY:
                    shop->cursor.y.value = FourthRowY;
                    break;
                }
                {
                    i32 next_row_y = shop->cursor.y.value;
                    if (next_row_y > last_row_y) {
                        switch (next_row_y) {
                        case AboveFirstRowY:
                        case FirstRowY:
                            break;
                        case SecondRowY:
                            shop->cursor.y.value = FirstRowY;
                            break;
                        case ThirdRowY:
                            shop->cursor.y.value = SecondRowY;
                            break;
                        case FourthRowY:
                            shop->cursor.y.value = ThirdRowY;
                            break;
                        }
                    } else {
                        ++shop->selected_row;
                        shop->music.Start(AUDIO_SFX_MENU_CURSOR);
                    return;
                    }
                }
            } else if (cursor_y == ThirdRowY) {
                shop->cursor.y.value = FourthRowY;
                if (shop->cursor.y.value > last_row_y) {
                    shop->cursor.y.value = ThirdRowY;
                } else if (shop->scroll_y >= bottom) {
                    shop->scroll_y = bottom;
                    ++shop->selected_row;
                    shop->music.Start(AUDIO_SFX_MENU_CURSOR);
                    return;
                } else {
                    shop->cursor.scroll_frames = ScrollStep;
                    shop->selected_row += 2;
                    shop->music.Start(AUDIO_SFX_MENU_CURSOR);
                    return;
                }
            } else if (shop->scroll_y >= bottom) {
                shop->scroll_y = bottom;
                return;
            } else if (shop->scroll_y >= bottom - RowHeight) {
                shop->cursor.scroll_frames = ScrollStep;
                ++shop->selected_row;
                shop->music.Start(AUDIO_SFX_MENU_CURSOR);
                    return;
            } else {
                shop->cursor.scroll_frames = 2 * ScrollStep;
                shop->selected_row += 2;
                shop->music.Start(AUDIO_SFX_MENU_CURSOR);
                    return;
            }
            shop->music.Start(AUDIO_SFX_MENU_CURSOR);
            return;
        }
    }

    {
        i32 page_left = 0;
        if ((static_cast<i16>(GetHardwareRepeatedKeys(&shop->state)) & DPAD_LEFT)
            && !(held_keys & (KEYS_MASK & ~DPAD_LEFT)))
            page_left = 1;

        if (page_left) {
            u32 confirm = shop->confirm_pending;
            if (confirm) {
                shop->confirm_ready = 1;
                shop->confirm_pending = 0;
                return;
            }
            shop->confirm_ready = confirm;
            {
                u32 cancel = shop->cancel_pending;
                if (cancel) {
                    shop->cancel_ready = 1;
                    shop->cancel_pending = confirm;
                    return;
                }
                shop->cancel_ready = cancel;
            }

            if (shop->cursor.y.value > SecondRowY) {
                switch (shop->cursor.y.value) {
                case ThirdRowY:
                    shop->cursor.y.value = SecondRowY;
                    break;
                case FourthRowY:
                    shop->cursor.y.value = ThirdRowY;
                    break;
                }
                switch (shop->cursor.y.value) {
                case AboveFirstRowY:
                case FirstRowY:
                    break;
                case SecondRowY:
                    shop->cursor.y.value = FirstRowY;
                    break;
                case ThirdRowY:
                    shop->cursor.y.value = SecondRowY;
                    break;
                case FourthRowY:
                    shop->cursor.y.value = ThirdRowY;
                    break;
                }
                shop->selected_row -= 2;
            } else if (shop->cursor.y.value == SecondRowY) {
                shop->cursor.y.value = FirstRowY;
                if (shop->scroll_y <= 0) {
                    --shop->selected_row;
                } else {
                    shop->cursor.scroll_frames = -ScrollStep;
                    shop->selected_row -= 2;
                }
            } else if (shop->scroll_y <= 0) {
                shop->scroll_y = 0;
                return;
            } else if (shop->scroll_y <= RowHeight) {
                shop->cursor.scroll_frames = -ScrollStep;
                --shop->selected_row;
            } else {
                shop->cursor.scroll_frames = -2 * ScrollStep;
                shop->selected_row -= 2;
            }
            shop->music.Start(AUDIO_SFX_MENU_CURSOR);
            return;
        }
    }

    {
        i32 scroll_down = 0;
        i32 shoulder_keys = GetHardwareRepeatedKeys(&shop->state) >> 8;
        i32 shoulder_mask = R_BUTTON >> 8;
        shoulder_mask &= shoulder_keys;
        if (shoulder_mask && !(held_keys & (KEYS_MASK & ~R_BUTTON)))
            scroll_down = 1;

        if (scroll_down) {
            u32 confirm = shop->confirm_pending;
            if (confirm) {
                shop->confirm_ready = 1;
                shop->confirm_pending = 0;
                return;
            }
            shop->confirm_ready = confirm;
            {
                u32 cancel = shop->cancel_pending;
                if (cancel) {
                    shop->cancel_ready = 1;
                    shop->cancel_pending = confirm;
                    return;
                }
                shop->cancel_ready = cancel;
            }

            i16 scroll_limit = shop->scroll.value->bottom_limit;
            i16 bottom = scroll_limit - ViewportHeight;
            if (shop->scroll_y >= bottom) {
                shop->scroll_y = bottom;
                return;
            }

            shop->cursor.scroll_frames = ScrollStep;
            shop->music.Start(AUDIO_SFX_MENU_CURSOR);
            if (shop->cursor.y.value > FirstRowY) {
                switch (shop->cursor.y.value) {
                case AboveFirstRowY:
                case FirstRowY:
                    break;
                case SecondRowY:
                    shop->cursor.y.value = FirstRowY;
                    break;
                case ThirdRowY:
                    shop->cursor.y.value = SecondRowY;
                    break;
                case FourthRowY:
                    shop->cursor.y.value = ThirdRowY;
                    break;
                }
            } else {
                ++shop->selected_row;
            }
            return;
        }
    }

    {
        i16 scroll_up = 0;
        i32 shoulder_keys = GetHardwareRepeatedKeys(&shop->state) >> 8;
        i32 shoulder_mask = L_BUTTON >> 8;
        shoulder_mask &= shoulder_keys;
        if (shoulder_mask && !(held_keys & (KEYS_MASK & ~L_BUTTON)))
            scroll_up = 1;

        if (scroll_up) {
            u32 confirm = shop->confirm_pending;
            if (confirm) {
                shop->confirm_ready = 1;
                shop->confirm_pending = 0;
                return;
            }
            shop->confirm_ready = confirm;
            {
                u32 cancel = shop->cancel_pending;
                if (cancel) {
                    shop->cancel_ready = 1;
                    shop->cancel_pending = confirm;
                    return;
                }
                shop->cancel_ready = cancel;
            }

            if (shop->scroll_y <= 0) {
                shop->scroll_y = 0;
                return;
            }

            shop->cursor.scroll_frames = -ScrollStep;
            shop->music.Start(AUDIO_SFX_MENU_CURSOR);
            if (shop->cursor.y.value < FourthRowY) {
                switch (shop->cursor.y.value) {
                case FirstRowY:
                    shop->cursor.y.value = SecondRowY;
                    break;
                case SecondRowY:
                    shop->cursor.y.value = ThirdRowY;
                    break;
                case ThirdRowY:
                    shop->cursor.y.value = FourthRowY;
                    break;
                }
            } else {
                --shop->selected_row;
            }
            return;
        }
    }

    if (shop->confirm_pending) {
        shop->confirm_ready = 1;
        shop->confirm_pending = 0;
        return;
    }
    if (shop->cancel_pending) {
        shop->cancel_ready = 1;
        shop->cancel_pending = 0;
    }
}

static inline void AppendShopSprite(HardwareSpriteBufferState * buffer, HardwareSpriteOamEntry const & sprite)
{
    u32 index = buffer->sprite_count;
    if (index < 128) {
        // Copy attributes 0-2 as a word and a halfword, preserving the affine coefficient.
        HardwareSpriteOamWords & words = buffer->sprites[index].words;
        HardwareSpriteOamWords const & value = reinterpret_cast<HardwareSpriteOamWords const &>(sprite);
        words.position_and_mode = value.position_and_mode;
        words.tile_palette = value.tile_palette;
        buffer->sprite_count = index + 1;
    }
}

#if !defined(REGION_JP)
static inline void InitializeShopSlotMap(ShopResourceSlotMap & map)
{
    // Keep the header and allocator field addresses live across allocation.
    RedBlackTreeNode ** slot = &map.header;
    u32 * extra = &map.unk_0C;
    *slot = nullptr;
    RedBlackTreeNode * header = static_cast<RedBlackTreeNode *>(malloc(sizeof(ShopResourceSlotNode)));
    if (!header)
        header = static_cast<RedBlackTreeNode *>(RetryMemoryAllocation(sizeof(ShopResourceSlotNode)));
    map.header = header;
    map.count = 0;
    *extra = 0;
    header->black = false;
    header->parent = nullptr;
    map.header->left = map.header;
    map.header->right = map.header;
}

static inline void ClearShopSlotMap(ShopResourceSlotMap & map)
{
    if (map.count) {
        EraseShopResourceSlotNodes(&map, static_cast<ShopResourceSlotNode *>(map.header->parent));
        map.header->left = map.header;
        map.header->parent = nullptr;
        map.header->right = map.header;
        map.count = 0;
    }
    if (map.header)
        free(map.header);
}

// The palette lookup returns its iterator by value and captures the sentinel before descent.
static inline ShopResourceSlotIterator FindShopPaletteSlot(ShopResourceSlotMap & map,
    void const * const & source, RedBlackTreeNode *& end)
{
    RedBlackTreeNode * result = map.header;
    RedBlackTreeNode * current = result->parent;
    end = result;
    while (current) {
        bool before = false;
        if (static_cast<ShopResourceSlotNode *>(current)->entry.source < source)
            before = true;
        if (!before) {
            result = current;
            current = current->left;
        } else {
            current = current->right;
        }
    }
    return ShopResourceSlotIterator(result);
}

// The packed temporary uses a block copy before conversion to the tree entry.
struct PACKED ShopSlotPair {
    ShopResourceSlotEntry value;
};

static inline ShopResourceSlotIterator InsertShopSlot(ShopResourceSlotMap & map,
    ShopResourceSlotIterator hint, void const * const & source, i32 const & index)
{
    ShopSlotPair entry;
    ShopSlotPair pair;
    ShopSlotPair * address = &pair;
    pair.value.source = source;
    pair.value.slot = index;
    // The original copy is in place. Keep its source and destination in the same low register.
    ShopSlotPair * copy;
    asm("" : "=l"(copy) : "0"(address));
    *copy = *address;
    entry.value.source = pair.value.source;
    entry.value.slot = pair.value.slot;
    return map.InsertWithHint(hint, entry.value);
}
#endif

static inline void DrawShopIndicator(ShopScreenCore * shop, IndexedResourceGroupResult const & frame,
    IndexedResourceSpriteParameters & parameters, ObjTileCollectionEntry & tiles)
{
    HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&shop->state);
    HardwareSpriteOamRecord const * records = frame.sprites.Data();
    u16 count = frame.sprites.Count();
    DrawIndexedResourceSprites(buffer, records, count, &parameters);

    HardwareDmaQueue * dma = GetHardwareDmaQueue(&shop->state);
    IndexedResourceTileUnit const * data = frame.tiles.GetData();
    u32 first = tiles.GetTileIndex();
    u32 size = frame.tiles.GetByteCount();
    HardwareDmaQueue * queue = dma;
    DmaTransferDescriptor transfer;
    queue->PushBack(MakeShopTransfer(transfer, data, OBJ_VRAM_TILES[first], size));
}

void UpdateShopScreenDisplay(ShopScreenCore * shop)
{
    i32 animate = 1;
    {
        HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&shop->state);
        u32 tile = shop->money_label_tiles.GetTileIndex();
        u32 palette = shop->money_label_palette.GetIndex();
        AppendShopSprite(sprites, InitializeMosaicSpriteOam(16, 4, tile, palette, 0, animate, 0));
    }

    UiStateOwner & dialog = shop->dialog;
    shop->previous_dialog_state = dialog.GetState();
    HardwareInputState * input = &GetHardwareCoreState(&shop->state)->input;
    HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&shop->state);
    HardwareDisplayState * display = GetHardwareDisplayState(&shop->state);
    HardwareLinkedList * commands = GetHardwareCommandList(&shop->state);
    HardwareInterruptList * interrupts = GetHardwareInterruptList(&shop->state);
    HardwareMusicPlayerSlot * music = &shop->music;
    shop->dialog_state = dialog.Update(input, sprites, display, commands, interrupts, music);

    animate = shop->dialog_state == 3 && !shop->quantity_selector.IsActive();

    if (shop->rows.count) {
        // These unused scalars preserve the spill order of the row index and source pointers in agbcp.
        u32 order0, order1, order2, order3, order4, order5;
        u32 order6, order7, order8, order9, order10;
        u32 i = 0;
#if defined(REGION_JP)
        // Keep the JP row loop spill slots in order after inlining the indicator draws.
        KeepThumbStackOrder<4>();
        do {
            if (shop->rows[i].y + 8 >= shop->scroll_y)
                break;
            ++i;
        } while (i < shop->rows.count);

        u32 slot = 0;
        for (; i < shop->rows.count; ++i) {
            ShopScreenRow & row = shop->rows[i];
            if (row.y <= shop->scroll_y + 104) {
                i32 tile = shop->item_tiles[slot].GetTileIndex();
                i32 palette = shop->item_palettes[slot].GetIndex();
                DmaTransferDescriptor transfer;
                HardwareDmaQueue * dma = GetHardwareDmaQueue(&shop->state);
                dma->Append<true>(MakeShopTransfer(transfer, row.tiles, OBJ_VRAM_TILES[tile], 128));
                HardwareDmaQueue * pal_dma = GetHardwareDmaQueue(&shop->state);
                ShopScreenRow const & palette_row = shop->rows[i];
                HardwareDmaQueue * palette_queue = pal_dma;
                palette_queue->Append<true>(MakeShopTransfer(transfer, palette_row.palette, OBJ_PLTT_BANKS[palette], PLTT_SIZE_4BPP));
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&shop->state);
                AppendShopSprite(buffer, InitializeMosaicSpriteOam(shop->rows[i].x,
                    shop->rows[i].y - shop->scroll_y, tile, palette, 2, 1, 0));
                ++slot;
            }
        }
#else
        u32 count = shop->rows.count;
        ShopResourceSlotMap tiles;
        // Leave two iterator slots between the maps for the tile lookup.
        {
            ShopResourceSlotIterator position, end;
        }
        ShopResourceSlotMap palettes;
        // Both insertions and their DMA descriptors reuse this range in the original frame.
        {
            ShopResourceSlotEntry entries[4];
        }

        i32 top = shop->scroll_y - 8;
        while (i < count && shop->rows[i].y < top)
            ++i;

        i32 tile_count = 0;
        InitializeShopSlotMap(tiles);
        i32 palette_count = 0;
        InitializeShopSlotMap(palettes);
        i32 bottom = shop->scroll_y + 104;
        for (; i < count && shop->rows[i].y <= bottom; ++i) {
            ShopScreenRow & row = shop->rows[i];
            i32 tile;
            void const * source = row.tiles;
            RedBlackTreeNode * header;
            ShopResourceSlotIterator it;
            // Keep the tile key and output iterator addressable across the tree walk.
            void const * const * key = &source;
            ShopResourceSlotIterator * position = &it;
            RedBlackTreeNode * lower = tiles.header;
            RedBlackTreeNode * current = lower->parent;
            while (current) {
                bool before = false;
                if (static_cast<ShopResourceSlotNode *>(current)->entry.source < *key)
                    before = true;
                if (!before) {
                    lower = current;
                    current = current->left;
                } else {
                    current = current->right;
                }
            }
            header = tiles.header;
            position->node = lower;
            {
                bool insert = false;
                ShopResourceSlotIterator end(header);
                if ((it == end || source < static_cast<ShopResourceSlotNode *>(it.node)->entry.source)
                    && tile_count < 9)
                    insert = true;
                if (insert) {
                    InsertShopSlot(tiles, it, source, tile_count);
                    tile = shop->item_tiles[tile_count].GetTileIndex();
                    DmaTransferDescriptor transfer;
                    HardwareDmaQueue * dma = GetHardwareDmaQueue(&shop->state);
                    dma->PushBack(MakeShopTransfer(transfer, source, OBJ_VRAM_TILES[tile], 128));
                    ++tile_count;
                } else {
                    u32 slot = static_cast<ShopResourceSlotNode *>(it.node)->entry.slot;
                    tile = shop->item_tiles[slot].GetTileIndex();
                }
            }
            i32 palette;
            {
                void const * source = row.palette;
                RedBlackTreeNode * header;
                ShopResourceSlotIterator it = FindShopPaletteSlot(palettes, source, header);
                bool insert = false;
                ShopResourceSlotIterator end(header);
                if ((it == end || source < static_cast<ShopResourceSlotNode *>(it.node)->entry.source)
                    && palette_count < 9)
                    insert = true;
                if (insert) {
                    InsertShopSlot(palettes, it, source, palette_count);
                    palette = shop->item_palettes[palette_count].GetIndex();
                    DmaTransferDescriptor transfer;
                    HardwareDmaQueue * dma = GetHardwareDmaQueue(&shop->state);
                    dma->PushBack(MakeShopTransfer(transfer, source, OBJ_PLTT_BANKS[palette], PLTT_SIZE_4BPP));
                    ++palette_count;
                } else {
                    u32 slot = static_cast<ShopResourceSlotNode *>(it.node)->entry.slot;
                    palette = shop->item_palettes[slot].GetIndex();
                }
            }
            if (tile >= 0 && palette >= 0) {
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&shop->state);
                AppendShopSprite(buffer, InitializeMosaicSpriteOam(shop->rows[i].x,
                    shop->rows[i].y - shop->scroll_y, tile, palette, 2, 1, 0));
            }
        }

        ClearShopSlotMap(palettes);
        ClearShopSlotMap(tiles);
#endif
    }

    IndexedResourceSpriteParameters parameters;
    if (shop->scroll_y >= shop->scroll.value->bottom_limit - 160)
        shop->down_arrow.visible = 0;
    else
        shop->down_arrow.visible = 1;
    if (shop->scroll_y == 0)
        shop->up_arrow.visible = 0;
    else
        shop->up_arrow.visible = 1;
    UiPurchaseQuantitySelector & selector = shop->quantity_selector;
    if (selector.IsActive()) {
        shop->quantity_up_arrow.visible = 1;
        shop->quantity_down_arrow.visible = 1;
        shop->quantity_up_arrow.x = (selector.column + 2) * 8;
        shop->quantity_up_arrow.y = shop->cursor.y.value - 8;
        shop->quantity_down_arrow.x = (selector.column + 2) * 8;
        shop->quantity_down_arrow.y = shop->cursor.y.value + 8;
    } else {
        shop->quantity_up_arrow.visible = 0;
        shop->quantity_down_arrow.visible = 0;
    }

    if (shop->cursor.visible) {
        if (animate)
            UpdateIndexedResourceHandle(&shop->cursor.handle);
        IndexedResourceGroupResult frame = shop->cursor.handle.GetGroupData();
        parameters = shop->cursor.parameters;
        parameters.x = shop->cursor.x;
        // Narrow the word-sized cursor coordinate only when writing the sprite parameters.
        i32 cursor_y = shop->cursor.y.value;
        parameters.y = cursor_y;
        parameters.priority = 1;
        parameters.palette_offset = shop->cursor_palette.GetIndex();
        parameters.tile_offset = shop->cursor_tiles.GetTileIndex();
        parameters.mosaic = 1;
        DrawShopIndicator(shop, frame, parameters, shop->cursor_tiles);
    }

    if (shop->up_arrow.visible) {
        if (animate)
            UpdateIndexedResourceHandle(&shop->up_arrow.handle);
        IndexedResourceGroupResult frame = shop->up_arrow.handle.GetGroupData();
        parameters = shop->up_arrow.parameters;
        parameters.x = shop->up_arrow.x;
        parameters.y = shop->up_arrow.y;
        parameters.priority = 1;
        parameters.palette_offset = shop->navigation_arrow_palette.GetIndex();
        parameters.tile_offset = shop->up_arrow_tiles.GetTileIndex();
        parameters.mosaic = 1;
        DrawShopIndicator(shop, frame, parameters, shop->up_arrow_tiles);
    }

    if (shop->down_arrow.visible) {
        if (animate)
            UpdateIndexedResourceHandle(&shop->down_arrow.handle);
        IndexedResourceGroupResult frame = shop->down_arrow.handle.GetGroupData();
        parameters = shop->down_arrow.parameters;
        parameters.x = shop->down_arrow.x;
        parameters.y = shop->down_arrow.y;
        parameters.priority = 1;
        parameters.palette_offset = shop->navigation_arrow_palette.GetIndex();
        parameters.tile_offset = shop->down_arrow_tiles.GetTileIndex();
        parameters.mosaic = 1;
        DrawShopIndicator(shop, frame, parameters, shop->down_arrow_tiles);
    }

    if (shop->quantity_down_arrow.visible) {
        UpdateIndexedResourceHandle(&shop->quantity_down_arrow.handle);
        IndexedResourceGroupResult frame = shop->quantity_down_arrow.handle.GetGroupData();
        parameters = shop->quantity_down_arrow.parameters;
        parameters.x = shop->quantity_down_arrow.x;
        parameters.y = shop->quantity_down_arrow.y;
        parameters.priority = 0;
        parameters.palette_offset = shop->quantity_arrow_palette.GetIndex();
        parameters.tile_offset = shop->quantity_down_arrow_tiles.GetTileIndex();
        parameters.mosaic = 1;
        DrawShopIndicator(shop, frame, parameters, shop->quantity_down_arrow_tiles);
    }

    if (shop->quantity_up_arrow.visible) {
        UpdateIndexedResourceHandle(&shop->quantity_up_arrow.handle);
        IndexedResourceGroupResult frame = shop->quantity_up_arrow.handle.GetGroupData();
        parameters = shop->quantity_up_arrow.parameters;
        parameters.x = shop->quantity_up_arrow.x;
        parameters.y = shop->quantity_up_arrow.y;
        parameters.priority = 0;
        parameters.palette_offset = shop->quantity_arrow_palette.GetIndex();
        parameters.tile_offset = shop->quantity_up_arrow_tiles.GetTileIndex();
        parameters.mosaic = 1;
        DrawShopIndicator(shop, frame, parameters, shop->quantity_up_arrow_tiles);
    }
}


static inline void SetUiVCountCompare(u16 line)
{
    // Preserve the status bits, then install the next comparison line.
    REG_DISPSTAT &= 0xFF;
    REG_DISPSTAT |= line << 8;
}

extern "C" void UpdateUiVCount(ShopScreenCore * core)
{
    // The original handler reads only the low byte of VCOUNT.
    switch (REG(u8, &REG_VCOUNT)) {
    case 23:
        while ((REG_DISPSTAT & DISPSTAT_HBLANK) == 0) {}
        REG_BG2CNT = BGCNT_PRIORITY(3) | BGCNT_MOSAIC | BGCNT_SCREENBASE(30) | BGCNT_WRAP;
        SetUiVCountCompare(159);
        break;
    case 159:
        REG_BG2CNT = BGCNT_PRIORITY(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(30) | BGCNT_WRAP;
        SetUiVCountCompare(23);
        break;
    }
}

#if defined(REGION_JP)
u16 const gShopDigitGlyphs[10] = {
        0x824F, 0x8250, 0x8251, 0x8252, 0x8253,
        0x8254, 0x8255, 0x8256, 0x8257, 0x8258,
    };
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
u16 const gShopDigitGlyphs[10] = {
        0x0030, 0x0031, 0x0032, 0x0033, 0x0034,
        0x0035, 0x0036, 0x0037, 0x0038, 0x0039,
    };
#endif

#include FOMT_TEXT_INCLUDE(shop_common_1.cc)

char const * const gShopCommonQuantitySuffixTextRef =
    gText_ShopCommon_QuantitySuffix;

#include FOMT_TEXT_INCLUDE(shop_common_2.cc)

char const * const gShopCommonOwnedQuantityLabelTextRef =
    gText_ShopCommon_OwnedQuantityLabel;
