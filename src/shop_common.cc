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

asm_unified(
    ".text\n"
    ".include \"asm/macro.inc\"\n"
    ".include \"asm/gba.inc\"\n"
    ".align 2, 0\n"
);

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

asm_unified(
    ".align 2, 0\n"
    "thumb_func_start UpdateShopScreenDisplay\n"
    "UpdateShopScreenDisplay:\n"
    "push {r4, r5, r6, r7, lr}\n"
    "mov r7, sl\n"
    "mov r6, sb\n"
    "mov r5, r8\n"
    "push {r5, r6, r7}\n"
#if defined(REGION_JP)
    "sub sp, #0xd8\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "sub sp, #0xf8\n"
#endif
    "mov sl, r0\n"
    "movs r0, #1\n"
#if defined(REGION_JP)
    "str r0, [sp, #0xa4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r0, [sp, #0xb8]\n"
#endif
    "mov r0, sl\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r5, r0, #0\n"
    "movs r0, #0xd5\n"
    "lsls r0, r0, #2\n"
    "add r0, sl\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
    "adds r4, r0, #0\n"
    "movs r0, #0xd7\n"
    "lsls r0, r0, #2\n"
    "add r0, sl\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjPaletteBank\n"
    "str r0, [sp]\n"
    "movs r0, #0\n"
    "str r0, [sp, #4]\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0xa4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [sp, #0xb8]\n"
#endif
    "str r1, [sp, #8]\n"
    "str r0, [sp, #0xc]\n"
#if defined(REGION_JP)
    "add r6, sp, #0x5c\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r6, sp, #0x68\n"
#endif
    "adds r0, r6, #0\n"
    "movs r1, #0x10\n"
    "movs r2, #4\n"
    "adds r3, r4, #0\n"
    "bl InitializeMosaicSpriteOam\n"
    "ldrb r2, [r5]\n"
    "cmp r2, #0x7f\n"
#if defined(REGION_JP)
    "bhi .Lshop_common_17ba\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bhi .Lshop_common_17d2\n"
#endif
    "lsls r0, r2, #3\n"
    "adds r0, #4\n"
    "adds r0, r5, r0\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0x5c]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [sp, #0x68]\n"
#endif
    "str r1, [r0]\n"
    "ldrh r1, [r6, #4]\n"
    "strh r1, [r0, #4]\n"
    "adds r0, r2, #1\n"
    "strb r0, [r5]\n"
#if defined(REGION_JP)
    ".Lshop_common_17ba:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_17d2:\n"
#endif
    "movs r2, #0xd2\n"
    "lsls r2, r2, #2\n"
    "add r2, sl\n"
    "mov r8, r2\n"
    "mov r0, r8\n"
    "bl GetState__C12UiStateOwner\n"
    "movs r1, #0xd3\n"
    "lsls r1, r1, #2\n"
    "add r1, sl\n"
    "str r0, [r1]\n"
    "mov r0, sl\n"
    "bl GetHardwareCoreState\n"
    "mov sb, r0\n"
    "mov r0, sl\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r6, r0, #0\n"
    "mov r0, sl\n"
    "bl GetHardwareDisplayState\n"
    "adds r5, r0, #0\n"
    "mov r0, sl\n"
    "bl GetHardwareCommandList\n"
    "adds r4, r0, #0\n"
    "mov r0, sl\n"
    "bl GetHardwareInterruptList\n"
    "mov r1, sl\n"
    "adds r1, #0x18\n"
    "str r4, [sp]\n"
    "str r0, [sp, #4]\n"
    "str r1, [sp, #8]\n"
    "mov r0, r8\n"
    "mov r1, sb\n"
    "adds r2, r6, #0\n"
    "adds r3, r5, #0\n"
    "bl Update__C12UiStateOwnerP18HardwareInputStateP25HardwareSpriteBufferStateP20HardwareDisplayStateP18HardwareLinkedListP21HardwareInterruptListP23HardwareMusicPlayerSlot\n"
    "movs r1, #0xd4\n"
    "lsls r1, r1, #2\n"
    "add r1, sl\n"
    "str r0, [r1]\n"
    "movs r3, #0\n"
#if defined(REGION_JP)
    "str r3, [sp, #0xa4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r3, [sp, #0xb8]\n"
#endif
    "cmp r0, #3\n"
#if defined(REGION_JP)
    "bne .Lshop_common_182a\n"
    "ldr r0, .Lshop_common_1908\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_1842\n"
    "ldr r0, .Lshop_common_194c\n"
#endif
    "add r0, sl\n"
    "ldrb r0, [r0, #8]\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_182a\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_1842\n"
#endif
    "movs r4, #1\n"
#if defined(REGION_JP)
    "str r4, [sp, #0xa4]\n"
    ".Lshop_common_182a:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r4, [sp, #0xb8]\n"
    ".Lshop_common_1842:\n"
#endif
    "mov r5, sl\n"
#if defined(REGION_JP)
    "ldr r3, [r5, #0x20]\n"
    "mov r6, sp\n"
    "adds r6, #0x20\n"
    "str r6, [sp, #0xb8]\n"
    "cmp r3, #0\n"
    "bne .Lshop_common_183a\n"
    "b .Lshop_common_1b5a\n"
    ".Lshop_common_183a:\n"
    "movs r7, #0\n"
    "mov r8, r7\n"
    "adds r5, #0x20\n"
    "str r5, [sp, #0xbc]\n"
    "mov r0, sl\n"
    "movs r1, #0xc\n"
    "ldrsh r4, [r0, r1]\n"
    "adds r2, r3, #0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [r5, #0x20]\n"
    "cmp r0, #0\n"
    "bne .Lshop_common_184c\n"
    "b .Lshop_common_1d80\n"
    ".Lshop_common_184c:\n"
    "movs r4, #0\n"
    "str r0, [sp, #0xbc]\n"
    "movs r7, #0xc\n"
    "ldrsh r0, [r5, r7]\n"
    "adds r2, r0, #0\n"
    "subs r2, #8\n"
    "mov r0, sp\n"
    "adds r0, #0x28\n"
    "str r0, [sp, #0xdc]\n"
    "ldr r1, [sp, #0xbc]\n"
    "cmp r4, r1\n"
    "bhs .Lshop_common_1882\n"
    "movs r3, #0x24\n"
    "ldrsh r0, [r5, r3]\n"
    "cmp r0, r2\n"
    "bge .Lshop_common_1882\n"
#endif
    "mov r1, sl\n"
    "adds r1, #0x24\n"
#if defined(REGION_JP)
    ".Lshop_common_184e:\n"
    "movs r5, #0\n"
    "ldrsh r0, [r1, r5]\n"
    "adds r0, #8\n"
    "cmp r0, r4\n"
    "bge .Lshop_common_1862\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1870:\n"
#endif
    "adds r1, #0x10\n"
#if defined(REGION_JP)
    "movs r6, #1\n"
    "add r8, r6\n"
    "cmp r8, r2\n"
    "blo .Lshop_common_184e\n"
    ".Lshop_common_1862:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r4, #1\n"
    "ldr r5, [sp, #0xbc]\n"
    "cmp r4, r5\n"
    "bhs .Lshop_common_1882\n"
#endif
    "movs r7, #0\n"
#if defined(REGION_JP)
    "str r7, [sp, #0xa8]\n"
    "cmp r8, r3\n"
    "blo .Lshop_common_186c\n"
    "b .Lshop_common_1b5a\n"
    ".Lshop_common_186c:\n"
    "mov r0, r8\n"
    "lsls r1, r0, #4\n"
    "adds r0, r1, #4\n"
    "ldr r2, [sp, #0xbc]\n"
    "adds r5, r2, r0\n"
    "movs r4, #0\n"
    "ldrsh r2, [r5, r4]\n"
    "mov r6, sl\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldrsh r0, [r1, r7]\n"
    "cmp r0, r2\n"
    "blt .Lshop_common_1870\n"
    ".Lshop_common_1882:\n"
    "movs r0, #0\n"
    "str r0, [sp, #0xd0]\n"
    "str r0, [sp, #0x14]\n"
    "movs r0, #0x18\n"
    "bl malloc\n"
    "cmp r0, #0\n"
    "bne .Lshop_common_1898\n"
    "movs r0, #0x18\n"
    "bl RetryMemoryAllocation\n"
    ".Lshop_common_1898:\n"
    "str r0, [sp, #0x14]\n"
    "ldr r1, [sp, #0xd0]\n"
    "str r1, [sp, #0x18]\n"
    "str r1, [sp, #0x1c]\n"
    "strb r1, [r0]\n"
    "ldr r3, [sp, #0xd0]\n"
    "str r3, [r0, #4]\n"
    "ldr r0, [sp, #0x14]\n"
    "str r0, [r0, #8]\n"
    "ldr r0, [sp, #0x14]\n"
    "str r0, [r0, #0xc]\n"
    "movs r5, #0\n"
    "str r5, [sp, #0xd4]\n"
    "str r5, [sp, #0x2c]\n"
    "movs r0, #0x18\n"
    "bl malloc\n"
    "cmp r0, #0\n"
    "bne .Lshop_common_18c4\n"
    "movs r0, #0x18\n"
    "bl RetryMemoryAllocation\n"
    ".Lshop_common_18c4:\n"
    "str r0, [sp, #0x2c]\n"
    "ldr r7, [sp, #0xd4]\n"
    "ldr r1, [sp, #0xdc]\n"
    "str r7, [r1, #8]\n"
    "str r7, [sp, #0x34]\n"
    "strb r7, [r0]\n"
    "ldr r3, [sp, #0xd4]\n"
    "str r3, [r0, #4]\n"
    "ldr r0, [sp, #0x2c]\n"
    "str r0, [r0, #8]\n"
    "ldr r0, [sp, #0x2c]\n"
    "str r0, [r0, #0xc]\n"
    "mov r5, sl\n"
#endif
    "movs r7, #0xc\n"
#if defined(REGION_JP)
    "ldrsh r0, [r6, r7]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldrsh r0, [r5, r7]\n"
#endif
    "adds r0, #0x68\n"
#if defined(REGION_JP)
    "str r1, [sp, #0xcc]\n"
    "mov r1, r8\n"
    "adds r1, #1\n"
    "str r1, [sp, #0xc4]\n"
    "cmp r2, r0\n"
    "ble .Lshop_common_1890\n"
    "b .Lshop_common_1b50\n"
    ".Lshop_common_1890:\n"
    "ldr r2, [sp, #0xa8]\n"
    "lsls r4, r2, #3\n"
    "adds r0, r4, r6\n"
    "movs r3, #0xe9\n"
    "lsls r3, r3, #2\n"
    "adds r0, r0, r3\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r0, [sp, #0xc0]\n"
    "ldr r0, [sp, #0xbc]\n"
    "cmp r4, r0\n"
    "blo .Lshop_common_18ee\n"
    "b .Lshop_common_1d2a\n"
    ".Lshop_common_18ee:\n"
    "mov r1, sl\n"
    "adds r1, #0x20\n"
    "lsls r2, r4, #4\n"
    "adds r0, r2, #4\n"
    "adds r0, r1, r0\n"
    "movs r3, #0\n"
    "ldrsh r0, [r0, r3]\n"
    "str r1, [sp, #0xe0]\n"
    "str r2, [sp, #0xec]\n"
    "ldr r5, [sp, #0xc0]\n"
    "cmp r0, r5\n"
    "ble .Lshop_common_1908\n"
    "b .Lshop_common_1d2a\n"
    ".Lshop_common_1908:\n"
    "mov r7, sp\n"
    "adds r7, #0x20\n"
    "str r7, [sp, #0xcc]\n"
    "mov r0, sp\n"
    "adds r0, #0x24\n"
    "str r0, [sp, #0xd8]\n"
    "mov r1, sp\n"
    "adds r1, #0x7c\n"
    "str r1, [sp, #0xe8]\n"
    ".Lshop_common_191a:\n"
    "ldr r0, [sp, #0xec]\n"
    "adds r0, #4\n"
    "ldr r2, [sp, #0xe0]\n"
    "adds r0, r2, r0\n"
    "str r0, [sp, #0xc4]\n"
    "ldr r0, [r0, #8]\n"
    "str r0, [sp, #0x70]\n"
    "ldr r3, [sp, #0x14]\n"
    "ldr r1, [r3, #4]\n"
    "adds r4, #1\n"
    "str r4, [sp, #0xe4]\n"
    "adds r5, r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lshop_common_1956\n"
    "adds r4, r0, #0\n"
    ".Lshop_common_1938:\n"
    "movs r2, #0\n"
    "ldr r0, [r1, #0x10]\n"
    "cmp r0, r4\n"
    "bhs .Lshop_common_1942\n"
    "movs r2, #1\n"
    ".Lshop_common_1942:\n"
    "cmp r2, #0\n"
    "bne .Lshop_common_1950\n"
    "adds r3, r1, #0\n"
    "ldr r1, [r3, #8]\n"
    "b .Lshop_common_1952\n"
    ".align 2, 0\n"
    ".Lshop_common_194c: .word 0x684\n"
    ".Lshop_common_1950:\n"
    "ldr r1, [r1, #0xc]\n"
    ".Lshop_common_1952:\n"
    "cmp r1, #0\n"
    "bne .Lshop_common_1938\n"
    ".Lshop_common_1956:\n"
    "ldr r4, [sp, #0xcc]\n"
    "str r3, [r4]\n"
    "movs r2, #0\n"
    "str r5, [sp, #0x24]\n"
    "movs r1, #0\n"
    "ldr r0, [sp, #0x20]\n"
    "cmp r0, r5\n"
    "bne .Lshop_common_1968\n"
    "movs r1, #1\n"
    ".Lshop_common_1968:\n"
    "cmp r1, #0\n"
    "bne .Lshop_common_1974\n"
    "ldr r1, [sp, #0x70]\n"
    "ldr r0, [r0, #0x10]\n"
    "cmp r1, r0\n"
    "bhs .Lshop_common_197c\n"
    ".Lshop_common_1974:\n"
    "ldr r5, [sp, #0xd0]\n"
    "cmp r5, #8\n"
    "bgt .Lshop_common_197c\n"
    "movs r2, #1\n"
    ".Lshop_common_197c:\n"
    "cmp r2, #0\n"
    "bne .Lshop_common_1982\n"
    "b .Lshop_common_1ad6\n"
    ".Lshop_common_1982:\n"
    "ldr r0, [sp, #0x20]\n"
    "str r0, [sp, #0x3c]\n"
    "add r1, sp, #0x48\n"
    "ldr r0, [sp, #0x70]\n"
    "str r0, [sp, #0x48]\n"
    "ldr r7, [sp, #0xd0]\n"
    "str r7, [sp, #0x4c]\n"
    "adds r0, r1, #0\n"
    "movs r2, #8\n"
    "bl memcpy\n"
    "ldr r0, [sp, #0x48]\n"
    "str r0, [sp, #0x40]\n"
    "ldr r0, [sp, #0x4c]\n"
    "str r0, [sp, #0x44]\n"
    "ldr r0, [sp, #0x3c]\n"
    "str r0, [sp, #0x50]\n"
    "add r0, sp, #0x38\n"
    "add r1, sp, #0x10\n"
    "add r2, sp, #0x50\n"
    "add r3, sp, #0x40\n"
    "bl InsertShopResourceSlotWithHint\n"
    "add r4, sp, #0x38\n"
    "lsls r0, r7, #3\n"
    "add r0, sl\n"
    "movs r1, #0xe9\n"
    "lsls r1, r1, #2\n"
    "adds r0, r0, r1\n"
#endif
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
#if defined(REGION_JP)
    "str r0, [sp, #0xac]\n"
    "add r4, sl\n"
    "movs r6, #0xfb\n"
    "lsls r6, r6, #2\n"
    "adds r4, r4, r6\n"
    "ldr r1, [r4, #4]\n"
    "adds r0, r4, #0\n"
    "bl GetObjPaletteBank\n"
    "str r0, [sp, #0xb0]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r0, [sp, #0xc8]\n"
#endif
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "adds r6, r0, #0\n"
#if defined(REGION_JP)
    "ldr r1, [r5, #8]\n"
    "ldr r7, [sp, #0xac]\n"
    "lsls r2, r7, #5\n"
    "ldr r0, .Lshop_common_190c\n"
    "adds r2, r2, r0\n"
    "add r0, sp, #0x10\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [sp, #0x70]\n"
    "ldr r3, [sp, #0xc8]\n"
    "lsls r2, r3, #5\n"
    "ldr r5, .Lshop_common_1a00\n"
    "adds r2, r2, r5\n"
    "adds r0, r4, #0\n"
#endif
    "movs r3, #0x80\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
#if defined(REGION_JP)
    "mov r1, sp\n"
    "adds r1, #0x10\n"
    "str r1, [sp, #0xb4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov sb, r4\n"
#endif
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1910\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_1a04\n"
#endif
    "cmp r1, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_18ee\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_19f8\n"
#endif
    "adds r0, r1, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x10\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
#endif
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_18ee:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_19f8:\n"
#endif
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
#if defined(REGION_JP)
    "ldr r5, [sp, #0xb0]\n"
    "lsls r5, r5, #5\n"
    "mov r8, r5\n"
    "mov r6, sp\n"
    "adds r6, #0x74\n"
    "str r6, [sp, #0xc0]\n"
    "ldr r7, [sp, #0xa8]\n"
    "adds r7, #1\n"
    "str r7, [sp, #0xc8]\n"
    "b .Lshop_common_19ec\n"
    ".Lshop_common_1908: .word 0x684\n"
    ".Lshop_common_190c: .word 0x6010000\n"
    ".Lshop_common_1910:\n"
    "str r1, [sp, #0xd0]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_1ace\n"
    ".align 2, 0\n"
    ".Lshop_common_1a00: .word OBJ_VRAM0\n"
    ".Lshop_common_1a04:\n"
    "str r1, [sp, #0xf0]\n"
#endif
    "movs r0, #1\n"
#if defined(REGION_JP)
    "str r0, [sp, #0x68]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r0, [sp, #0x78]\n"
    "ldr r1, [r6]\n"
    "ldr r4, [sp, #0xf0]\n"
    "subs r0, r4, r1\n"
#endif
    "asrs r4, r0, #4\n"
#if defined(REGION_JP)
    "str r4, [sp, #0x64]\n"
    "add r1, sp, #0x68\n"
    "add r0, sp, #0x64\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r4, [sp, #0x74]\n"
    "add r2, sp, #0x78\n"
    "add r0, sp, #0x74\n"
#endif
    "cmp r4, #1\n"
#if defined(REGION_JP)
    "bhs .Lshop_common_1928\n"
    "adds r0, r1, #0\n"
    ".Lshop_common_1928:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bhs .Lshop_common_1a1e\n"
    "adds r0, r2, #0\n"
    ".Lshop_common_1a1e:\n"
#endif
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1946\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_1a3e\n"
#endif
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
#if defined(REGION_JP)
    "mov sb, r4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r8, r4\n"
#endif
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_194a\n"
    "mov r0, sb\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_1a3a\n"
    "mov r0, r8\n"
#endif
    "bl RetryMemoryAllocation\n"
#if defined(REGION_JP)
    "b .Lshop_common_194a\n"
    ".Lshop_common_1946:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1a3a:\n"
    "ldr r1, [r6]\n"
    "b .Lshop_common_1a42\n"
    ".Lshop_common_1a3e:\n"
#endif
    "movs r0, #0\n"
#if defined(REGION_JP)
    "mov sb, r0\n"
    ".Lshop_common_194a:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r8, r0\n"
    ".Lshop_common_1a42:\n"
#endif
    "adds r5, r0, #0\n"
#if defined(REGION_JP)
    "str r5, [sp, #0xd4]\n"
    "ldr r2, [r6]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r5, [sp, #0xf4]\n"
    "adds r2, r1, #0\n"
#endif
    "adds r3, r5, #0\n"
#if defined(REGION_JP)
    "mov r4, r8\n"
    "adds r4, #1\n"
    "str r4, [sp, #0xc4]\n"
    "ldr r5, [sp, #0xb0]\n"
    "lsls r5, r5, #5\n"
    "mov r8, r5\n"
    "mov r7, sp\n"
    "adds r7, #0x74\n"
    "str r7, [sp, #0xc0]\n"
    "ldr r0, [sp, #0xa8]\n"
    "adds r0, #1\n"
    "str r0, [sp, #0xc8]\n"
    "ldr r1, [sp, #0xd0]\n"
    "cmp r2, r1\n"
    "beq .Lshop_common_198a\n"
    ".Lshop_common_1970:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r5, [sp, #0xf0]\n"
    "cmp r2, r5\n"
    "beq .Lshop_common_1a6a\n"
    ".Lshop_common_1a50:\n"
#endif
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1980\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_1a60\n"
#endif
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_1980:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1a60:\n"
#endif
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xd0]\n"
    "cmp r2, r0\n"
    "bne .Lshop_common_1970\n"
    ".Lshop_common_198a:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xf0]\n"
    "cmp r2, r7\n"
    "bne .Lshop_common_1a50\n"
    ".Lshop_common_1a6a:\n"
#endif
    "adds r5, r3, #0\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0x68]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0x78]\n"
#endif
    "cmp r0, #1\n"
#if defined(REGION_JP)
    "bne .Lshop_common_19a6\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_1a86\n"
#endif
    "cmp r5, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_19a2\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_1a82\n"
#endif
    "adds r0, r5, #0\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0xb4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r1, sb\n"
#endif
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_19a2:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1a82:\n"
#endif
    "adds r5, #0x10\n"
#if defined(REGION_JP)
    "b .Lshop_common_19c8\n"
    ".Lshop_common_19a6:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_1aa8\n"
    ".Lshop_common_1a86:\n"
#endif
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_19c6\n"
    ".Lshop_common_19ae:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_1aa6\n"
    ".Lshop_common_1a8e:\n"
#endif
    "cmp r2, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_19be\n"
    "adds r0, r2, #0\n"
    "ldr r1, [sp, #0xb4]\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lshop_common_19be:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lshop_common_19ae\n"
    ".Lshop_common_19c6:\n"
    "adds r5, r2, #0\n"
    ".Lshop_common_19c8:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lshop_common_19d8\n"
    ".Lshop_common_19d2:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lshop_common_19d2\n"
    ".Lshop_common_19d8:\n"
    "cmp r0, #0\n"
    "beq .Lshop_common_19e0\n"
    "bl free\n"
    ".Lshop_common_19e0:\n"
    "ldr r0, [sp, #0xd4]\n"
    "add r0, sb\n"
    "ldr r7, [sp, #0xd4]\n"
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lshop_common_19ec:\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "ldr r1, [sp, #0xcc]\n"
    "adds r1, #4\n"
    "ldr r2, [sp, #0xbc]\n"
    "adds r1, r2, r1\n"
    "adds r6, r0, #0\n"
    "ldr r1, [r1, #0xc]\n"
    "ldr r2, .Lshop_common_1a30\n"
    "add r2, r8\n"
    "add r0, sp, #0x10\n"
    "movs r3, #0x20\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "add r3, sp, #0x10\n"
    "mov sb, r3\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lshop_common_1a34\n"
    "cmp r1, #0\n"
    "beq .Lshop_common_1a26\n"
    "adds r0, r1, #0\n"
    "add r1, sp, #0x10\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lshop_common_1a26:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lshop_common_1af8\n"
    ".align 2, 0\n"
    ".Lshop_common_1a30: .word 0x5000200\n"
    ".Lshop_common_1a34:\n"
    "str r1, [sp, #0xd0]\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x70]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x6c]\n"
    "add r1, sp, #0x70\n"
    "add r0, sp, #0x6c\n"
    "cmp r4, #1\n"
    "bhs .Lshop_common_1a4c\n"
    "adds r0, r1, #0\n"
    ".Lshop_common_1a4c:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lshop_common_1a6a\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lshop_common_1a6e\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lshop_common_1a6e\n"
    ".Lshop_common_1a6a:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lshop_common_1a6e:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0xd4]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "ldr r4, [sp, #0xd0]\n"
    "cmp r2, r4\n"
    "beq .Lshop_common_1a96\n"
    ".Lshop_common_1a7c:\n"
    "cmp r3, #0\n"
    "beq .Lshop_common_1a8c\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lshop_common_1a8c:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r5, [sp, #0xd0]\n"
    "cmp r2, r5\n"
    "bne .Lshop_common_1a7c\n"
    ".Lshop_common_1a96:\n"
    "adds r5, r3, #0\n"
    "ldr r0, [sp, #0x70]\n"
    "cmp r0, #1\n"
    "bne .Lshop_common_1ab2\n"
    "cmp r5, #0\n"
    "beq .Lshop_common_1aae\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lshop_common_1aae:\n"
    "adds r5, #0x10\n"
    "b .Lshop_common_1ad4\n"
    ".Lshop_common_1ab2:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lshop_common_1ad2\n"
    ".Lshop_common_1aba:\n"
    "cmp r2, #0\n"
    "beq .Lshop_common_1aca\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_1a9e\n"
#endif
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_1aca:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1a9e:\n"
#endif
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_1aba\n"
    ".Lshop_common_1ad2:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_1a8e\n"
    ".Lshop_common_1aa6:\n"
#endif
    "adds r5, r2, #0\n"
#if defined(REGION_JP)
    ".Lshop_common_1ad4:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1aa8:\n"
#endif
    "ldr r2, [r6, #4]\n"
#if defined(REGION_JP)
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lshop_common_1ae4\n"
    ".Lshop_common_1ade:\n"
    "adds r1, #0x10\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [r6]\n"
    "adds r0, r1, #0\n"
#endif
    "cmp r1, r2\n"
#if defined(REGION_JP)
    "bne .Lshop_common_1ade\n"
    ".Lshop_common_1ae4:\n"
    "cmp r0, #0\n"
    "beq .Lshop_common_1aec\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_1ab8\n"
    ".Lshop_common_1ab2:\n"
    "adds r0, #0x10\n"
    "cmp r0, r2\n"
    "bne .Lshop_common_1ab2\n"
    ".Lshop_common_1ab8:\n"
    "cmp r1, #0\n"
    "beq .Lshop_common_1ac2\n"
    "adds r0, r1, #0\n"
#endif
    "bl free\n"
#if defined(REGION_JP)
    ".Lshop_common_1aec:\n"
    "ldr r0, [sp, #0xd4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1ac2:\n"
    "ldr r0, [sp, #0xf4]\n"
#endif
    "add r0, r8\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0xd4]\n"
    "str r1, [r6]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xf4]\n"
    "str r7, [r6]\n"
#endif
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
#if defined(REGION_JP)
    ".Lshop_common_1af8:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1ace:\n"
    "ldr r0, [sp, #0xd0]\n"
    "adds r0, #1\n"
    "str r0, [sp, #0xd0]\n"
    "b .Lshop_common_1aec\n"
    ".Lshop_common_1ad6:\n"
    "ldr r0, [sp, #0x20]\n"
    "ldr r0, [r0, #0x14]\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "movs r1, #0xe9\n"
    "lsls r1, r1, #2\n"
    "adds r0, r0, r1\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
    "str r0, [sp, #0xc8]\n"
    ".Lshop_common_1aec:\n"
    "ldr r2, [sp, #0xc4]\n"
    "ldr r0, [r2, #0xc]\n"
    "str r0, [sp, #0x7c]\n"
    "ldr r6, [sp, #0xd8]\n"
    "ldr r3, [sp, #0x2c]\n"
    "ldr r1, [r3, #4]\n"
    "adds r5, r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lshop_common_1b1c\n"
    "ldr r7, [sp, #0xe8]\n"
    "ldr r4, [r7]\n"
    ".Lshop_common_1b02:\n"
    "movs r2, #0\n"
    "ldr r0, [r1, #0x10]\n"
    "cmp r0, r4\n"
    "bhs .Lshop_common_1b0c\n"
    "movs r2, #1\n"
    ".Lshop_common_1b0c:\n"
    "cmp r2, #0\n"
    "bne .Lshop_common_1b16\n"
    "adds r3, r1, #0\n"
    "ldr r1, [r3, #8]\n"
    "b .Lshop_common_1b18\n"
    ".Lshop_common_1b16:\n"
    "ldr r1, [r1, #0xc]\n"
    ".Lshop_common_1b18:\n"
    "cmp r1, #0\n"
    "bne .Lshop_common_1b02\n"
    ".Lshop_common_1b1c:\n"
    "str r3, [r6]\n"
    "movs r2, #0\n"
    "str r5, [sp, #0x38]\n"
    "movs r1, #0\n"
    "ldr r0, [sp, #0x24]\n"
    "cmp r0, r5\n"
    "bne .Lshop_common_1b2c\n"
    "movs r1, #1\n"
    ".Lshop_common_1b2c:\n"
    "cmp r1, #0\n"
    "bne .Lshop_common_1b38\n"
    "ldr r1, [sp, #0x7c]\n"
    "ldr r0, [r0, #0x10]\n"
    "cmp r1, r0\n"
    "bhs .Lshop_common_1b40\n"
    ".Lshop_common_1b38:\n"
    "ldr r0, [sp, #0xd4]\n"
    "cmp r0, #8\n"
    "bgt .Lshop_common_1b40\n"
    "movs r2, #1\n"
    ".Lshop_common_1b40:\n"
    "cmp r2, #0\n"
    "bne .Lshop_common_1b46\n"
    "b .Lshop_common_1c9a\n"
    ".Lshop_common_1b46:\n"
    "ldr r0, [sp, #0x24]\n"
    "str r0, [sp, #0x40]\n"
    "add r1, sp, #0x4c\n"
    "ldr r0, [sp, #0x7c]\n"
    "str r0, [sp, #0x4c]\n"
    "ldr r2, [sp, #0xd4]\n"
    "str r2, [sp, #0x50]\n"
    "adds r0, r1, #0\n"
    "movs r2, #8\n"
    "bl memcpy\n"
    "ldr r0, [sp, #0x4c]\n"
    "str r0, [sp, #0x44]\n"
    "ldr r0, [sp, #0x50]\n"
    "str r0, [sp, #0x48]\n"
    "ldr r0, [sp, #0x40]\n"
    "str r0, [sp, #0x54]\n"
    "add r0, sp, #0x3c\n"
    "add r1, sp, #0x28\n"
    "add r2, sp, #0x54\n"
    "add r3, sp, #0x44\n"
    "bl InsertShopResourceSlotWithHint\n"
    "add r4, sp, #0x3c\n"
    "ldr r3, [sp, #0xd4]\n"
    "lsls r0, r3, #3\n"
    "add r0, sl\n"
    "movs r5, #0xfb\n"
    "lsls r5, r5, #2\n"
    "adds r0, r0, r5\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjPaletteBank\n"
    "mov sb, r0\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "adds r6, r0, #0\n"
    "ldr r1, [sp, #0x7c]\n"
    "mov r7, sb\n"
    "lsls r2, r7, #5\n"
    "ldr r0, .Lshop_common_1bc4\n"
    "adds r2, r2, r0\n"
    "adds r0, r4, #0\n"
    "movs r3, #0x20\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lshop_common_1bc8\n"
    "cmp r1, #0\n"
    "beq .Lshop_common_1bbc\n"
    "adds r0, r1, #0\n"
    "add r1, sp, #0x3c\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lshop_common_1bbc:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lshop_common_1c92\n"
    ".align 2, 0\n"
    ".Lshop_common_1bc4: .word OBJ_PLTT\n"
    ".Lshop_common_1bc8:\n"
    "str r1, [sp, #0xf0]\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x84]\n"
    "ldr r1, [r6]\n"
    "ldr r5, [sp, #0xf0]\n"
    "subs r0, r5, r1\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x80]\n"
    "add r2, sp, #0x84\n"
    "add r0, sp, #0x80\n"
    "cmp r4, #1\n"
    "bhs .Lshop_common_1be2\n"
    "adds r0, r2, #0\n"
    ".Lshop_common_1be2:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lshop_common_1c02\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lshop_common_1bfe\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    ".Lshop_common_1bfe:\n"
    "ldr r1, [r6]\n"
    "b .Lshop_common_1c06\n"
    ".Lshop_common_1c02:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lshop_common_1c06:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0xf4]\n"
    "adds r2, r1, #0\n"
    "adds r3, r5, #0\n"
    "ldr r7, [sp, #0xf0]\n"
    "cmp r2, r7\n"
    "beq .Lshop_common_1c2e\n"
    ".Lshop_common_1c14:\n"
    "cmp r3, #0\n"
    "beq .Lshop_common_1c24\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lshop_common_1c24:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0xf0]\n"
    "cmp r2, r0\n"
    "bne .Lshop_common_1c14\n"
    ".Lshop_common_1c2e:\n"
    "adds r5, r3, #0\n"
    "ldr r0, [sp, #0x84]\n"
    "cmp r0, #1\n"
    "bne .Lshop_common_1c4a\n"
    "cmp r5, #0\n"
    "beq .Lshop_common_1c46\n"
    "adds r0, r5, #0\n"
    "add r1, sp, #0x3c\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lshop_common_1c46:\n"
    "adds r5, #0x10\n"
    "b .Lshop_common_1c6c\n"
    ".Lshop_common_1c4a:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lshop_common_1c6a\n"
    ".Lshop_common_1c52:\n"
    "cmp r2, #0\n"
    "beq .Lshop_common_1c62\n"
    "adds r0, r2, #0\n"
    "add r1, sp, #0x3c\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lshop_common_1c62:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lshop_common_1c52\n"
    ".Lshop_common_1c6a:\n"
    "adds r5, r2, #0\n"
    ".Lshop_common_1c6c:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r1, [r6]\n"
    "adds r0, r1, #0\n"
    "cmp r1, r2\n"
    "beq .Lshop_common_1c7c\n"
    ".Lshop_common_1c76:\n"
    "adds r0, #0x10\n"
    "cmp r0, r2\n"
    "bne .Lshop_common_1c76\n"
    ".Lshop_common_1c7c:\n"
    "cmp r1, #0\n"
    "beq .Lshop_common_1c86\n"
    "adds r0, r1, #0\n"
    "bl free\n"
    ".Lshop_common_1c86:\n"
    "ldr r0, [sp, #0xf4]\n"
    "add r0, r8\n"
    "ldr r7, [sp, #0xf4]\n"
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lshop_common_1c92:\n"
    "ldr r0, [sp, #0xd4]\n"
    "adds r0, #1\n"
    "str r0, [sp, #0xd4]\n"
    "b .Lshop_common_1cb0\n"
    ".Lshop_common_1c9a:\n"
    "ldr r0, [sp, #0x24]\n"
    "ldr r0, [r0, #0x14]\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "movs r1, #0xfb\n"
    "lsls r1, r1, #2\n"
    "adds r0, r0, r1\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjPaletteBank\n"
    "mov sb, r0\n"
    ".Lshop_common_1cb0:\n"
    "ldr r2, [sp, #0xc8]\n"
    "cmp r2, #0\n"
    "blt .Lshop_common_1d0c\n"
    "mov r3, sb\n"
    "cmp r3, #0\n"
    "blt .Lshop_common_1d0c\n"
#endif
    "mov r0, sl\n"
    "bl GetHardwareSpriteBuffer\n"
#if defined(REGION_JP)
    "adds r4, r0, #0\n"
    "ldr r1, [sp, #0xcc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r5, r0, #0\n"
    "ldr r1, [sp, #0xec]\n"
#endif
    "adds r1, #4\n"
#if defined(REGION_JP)
    "ldr r2, [sp, #0xbc]\n"
    "adds r1, r2, r1\n"
    "movs r3, #0\n"
    "ldrsh r2, [r1, r3]\n"
    "mov r5, sl\n"
    "movs r6, #0xc\n"
    "ldrsh r0, [r5, r6]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r4, [sp, #0xe0]\n"
    "adds r1, r4, r1\n"
    "movs r7, #0\n"
    "ldrsh r2, [r1, r7]\n"
    "mov r3, sl\n"
    "movs r4, #0xc\n"
    "ldrsh r0, [r3, r4]\n"
#endif
    "subs r2, r2, r0\n"
    "ldr r1, [r1, #4]\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xb0]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r7, sb\n"
#endif
    "str r7, [sp]\n"
    "movs r0, #2\n"
    "str r0, [sp, #4]\n"
    "movs r0, #1\n"
    "str r0, [sp, #8]\n"
    "movs r0, #0\n"
    "str r0, [sp, #0xc]\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xc0]\n"
    "ldr r3, [sp, #0xac]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r4, sp, #0x88\n"
    "adds r0, r4, #0\n"
    "ldr r3, [sp, #0xc8]\n"
#endif
    "bl InitializeMosaicSpriteOam\n"
#if defined(REGION_JP)
    "ldrb r2, [r4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldrb r2, [r5]\n"
#endif
    "cmp r2, #0x7f\n"
#if defined(REGION_JP)
    "bhi .Lshop_common_1b48\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bhi .Lshop_common_1d0c\n"
#endif
    "lsls r1, r2, #3\n"
    "adds r1, #4\n"
#if defined(REGION_JP)
    "adds r1, r4, r1\n"
    "ldr r0, [sp, #0x74]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r1, r5, r1\n"
    "ldr r0, [sp, #0x88]\n"
#endif
    "str r0, [r1]\n"
#if defined(REGION_JP)
    "ldr r3, [sp, #0xc0]\n"
    "ldrh r0, [r3, #4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldrh r0, [r4, #4]\n"
#endif
    "strh r0, [r1, #4]\n"
    "adds r0, r2, #1\n"
#if defined(REGION_JP)
    "strb r0, [r4]\n"
    ".Lshop_common_1b48:\n"
    "ldr r4, [sp, #0xc8]\n"
    "str r4, [sp, #0xa8]\n"
    "mov r5, sl\n"
    "ldr r3, [r5, #0x20]\n"
    ".Lshop_common_1b50:\n"
    "ldr r6, [sp, #0xc4]\n"
    "mov r8, r6\n"
    "cmp r8, r3\n"
    "bhs .Lshop_common_1b5a\n"
    "b .Lshop_common_186c\n"
    ".Lshop_common_1b5a:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "strb r0, [r5]\n"
    ".Lshop_common_1d0c:\n"
    "ldr r4, [sp, #0xe4]\n"
    "ldr r0, [sp, #0xbc]\n"
    "cmp r4, r0\n"
    "bhs .Lshop_common_1d2a\n"
    "lsls r0, r4, #4\n"
    "adds r1, r0, #4\n"
    "ldr r2, [sp, #0xe0]\n"
    "adds r1, r2, r1\n"
    "movs r3, #0\n"
    "ldrsh r1, [r1, r3]\n"
    "str r0, [sp, #0xec]\n"
    "ldr r5, [sp, #0xc0]\n"
    "cmp r1, r5\n"
    "bgt .Lshop_common_1d2a\n"
    "b .Lshop_common_191a\n"
    ".Lshop_common_1d2a:\n"
    "ldr r0, [sp, #0x30]\n"
    "cmp r0, #0\n"
    "beq .Lshop_common_1d4c\n"
    "ldr r0, [sp, #0x2c]\n"
    "ldr r1, [r0, #4]\n"
    "ldr r0, [sp, #0xdc]\n"
    "bl EraseShopResourceSlotNodes\n"
    "ldr r0, [sp, #0x2c]\n"
    "str r0, [r0, #8]\n"
    "ldr r0, [sp, #0x2c]\n"
    "movs r1, #0\n"
    "str r1, [r0, #4]\n"
    "ldr r0, [sp, #0x2c]\n"
    "str r0, [r0, #0xc]\n"
    "ldr r7, [sp, #0xdc]\n"
    "str r1, [r7, #8]\n"
    ".Lshop_common_1d4c:\n"
    "ldr r0, [sp, #0x2c]\n"
    "cmp r0, #0\n"
    "beq .Lshop_common_1d56\n"
    "bl free\n"
    ".Lshop_common_1d56:\n"
    "ldr r0, [sp, #0x18]\n"
    "cmp r0, #0\n"
    "beq .Lshop_common_1d76\n"
    "ldr r0, [sp, #0x14]\n"
    "ldr r1, [r0, #4]\n"
    "add r0, sp, #0x10\n"
    "bl EraseShopResourceSlotNodes\n"
    "ldr r0, [sp, #0x14]\n"
    "str r0, [r0, #8]\n"
    "ldr r0, [sp, #0x14]\n"
    "movs r1, #0\n"
    "str r1, [r0, #4]\n"
    "ldr r0, [sp, #0x14]\n"
    "str r0, [r0, #0xc]\n"
    "str r1, [sp, #0x18]\n"
    ".Lshop_common_1d76:\n"
    "ldr r0, [sp, #0x14]\n"
    "cmp r0, #0\n"
    "beq .Lshop_common_1d80\n"
    "bl free\n"
    ".Lshop_common_1d80:\n"
    "add r1, sp, #0x10\n"
#endif
    "movs r2, #0\n"
    "movs r0, #0\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xb8]\n"
    "strh r0, [r7]\n"
    "strh r0, [r7, #2]\n"
    "strh r0, [r7, #4]\n"
    "strh r0, [r7, #6]\n"
    "strh r0, [r7, #8]\n"
    "str r0, [r7, #0xc]\n"
    "strb r2, [r7, #0x10]\n"
    "strb r2, [r7, #0x11]\n"
    "str r0, [r7, #0x14]\n"
    "strb r2, [r7, #0x18]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "strh r0, [r1]\n"
    "strh r0, [r1, #2]\n"
    "strh r0, [r1, #4]\n"
    "strh r0, [r1, #6]\n"
    "strh r0, [r1, #8]\n"
    "str r0, [sp, #0x1c]\n"
    "strb r2, [r1, #0x10]\n"
    "strb r2, [r1, #0x11]\n"
    "str r0, [sp, #0x24]\n"
    "strb r2, [r1, #0x18]\n"
#endif
    "mov r0, sl\n"
    "movs r3, #0xc\n"
    "ldrsh r1, [r0, r3]\n"
    "ldr r0, [r0, #0x1c]\n"
    "movs r4, #0xe\n"
    "ldrsh r0, [r0, r4]\n"
    "subs r0, #0xa0\n"
    "cmp r1, r0\n"
#if defined(REGION_JP)
    "blt .Lshop_common_1b90\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "blt .Lshop_common_1db6\n"
#endif
    "movs r0, #0xba\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "strb r2, [r0]\n"
#if defined(REGION_JP)
    "b .Lshop_common_1b9a\n"
    ".Lshop_common_1b90:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_1dc0\n"
    ".Lshop_common_1db6:\n"
#endif
    "movs r1, #0xba\n"
    "lsls r1, r1, #3\n"
    "add r1, sl\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
#if defined(REGION_JP)
    ".Lshop_common_1b9a:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1dc0:\n"
#endif
    "mov r5, sl\n"
#if defined(REGION_JP)
    "movs r6, #0xc\n"
    "ldrsh r1, [r5, r6]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r7, #0xc\n"
    "ldrsh r1, [r5, r7]\n"
#endif
    "cmp r1, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_1bae\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_1dd4\n"
#endif
    "movs r0, #0xb3\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "strb r1, [r0]\n"
#if defined(REGION_JP)
    "b .Lshop_common_1bb8\n"
    ".Lshop_common_1bae:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_1dde\n"
    ".Lshop_common_1dd4:\n"
#endif
    "movs r1, #0xb3\n"
    "lsls r1, r1, #3\n"
    "add r1, sl\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
#if defined(REGION_JP)
    ".Lshop_common_1bb8:\n"
    "ldr r3, .Lshop_common_1c08\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1dde:\n"
    "ldr r3, .Lshop_common_1e30\n"
#endif
    "add r3, sl\n"
    "ldrb r1, [r3, #8]\n"
    "cmp r1, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1c1c\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_1e44\n"
#endif
    "movs r0, #0xc1\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "movs r1, #1\n"
    "strb r1, [r0]\n"
    "movs r0, #0xc8\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "strb r1, [r0]\n"
    "ldr r0, [r3, #0x10]\n"
    "adds r0, #2\n"
    "lsls r0, r0, #3\n"
#if defined(REGION_JP)
    "ldr r1, .Lshop_common_1c0c\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, .Lshop_common_1e34\n"
#endif
    "add r1, sl\n"
    "strh r0, [r1]\n"
    "movs r2, #0xc9\n"
    "lsls r2, r2, #3\n"
    "add r2, sl\n"
    "ldr r0, [r2]\n"
    "subs r0, #8\n"
#if defined(REGION_JP)
    "ldr r1, .Lshop_common_1c10\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, .Lshop_common_1e38\n"
#endif
    "add r1, sl\n"
    "strh r0, [r1]\n"
    "ldr r0, [r3, #0x10]\n"
    "adds r0, #2\n"
    "lsls r0, r0, #3\n"
#if defined(REGION_JP)
    "ldr r1, .Lshop_common_1c14\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, .Lshop_common_1e3c\n"
#endif
    "add r1, sl\n"
    "strh r0, [r1]\n"
    "ldr r0, [r2]\n"
    "adds r0, #8\n"
#if defined(REGION_JP)
    "ldr r1, .Lshop_common_1c18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, .Lshop_common_1e40\n"
#endif
    "add r1, sl\n"
    "strh r0, [r1]\n"
#if defined(REGION_JP)
    "b .Lshop_common_1c2c\n"
    ".Lshop_common_1c08: .word 0x684\n"
    ".Lshop_common_1c0c: .word 0x5d4\n"
    ".Lshop_common_1c10: .word 0x5d6\n"
    ".Lshop_common_1c14: .word 0x60c\n"
    ".Lshop_common_1c18: .word 0x60e\n"
    ".Lshop_common_1c1c:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_1e54\n"
    ".align 2, 0\n"
    ".Lshop_common_1e30: .word 0x684\n"
    ".Lshop_common_1e34: .word 0x5d4\n"
    ".Lshop_common_1e38: .word 0x5d6\n"
    ".Lshop_common_1e3c: .word 0x60c\n"
    ".Lshop_common_1e40: .word 0x60e\n"
    ".Lshop_common_1e44:\n"
#endif
    "movs r0, #0xc1\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "strb r1, [r0]\n"
    "movs r0, #0xc8\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "strb r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_1c2c:\n"
    "ldr r0, .Lshop_common_1d28\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1e54:\n"
    "ldr r0, .Lshop_common_1f54\n"
#endif
    "add r0, sl\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_1c38\n"
    "b .Lshop_common_1dfe\n"
    ".Lshop_common_1c38:\n"
    "ldr r7, [sp, #0xa4]\n"
    "cmp r7, #0\n"
    "beq .Lshop_common_1c46\n"
    "ldr r0, .Lshop_common_1d2c\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_1e60\n"
    "b .Lshop_common_2028\n"
    ".Lshop_common_1e60:\n"
    "ldr r0, [sp, #0xb8]\n"
    "cmp r0, #0\n"
    "beq .Lshop_common_1e6e\n"
    "ldr r0, .Lshop_common_1f58\n"
#endif
    "add r0, sl\n"
    "bl UpdateIndexedResourceHandle\n"
#if defined(REGION_JP)
    ".Lshop_common_1c46:\n"
    "add r6, sp, #0x3c\n"
    "ldr r0, .Lshop_common_1d2c\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1e6e:\n"
    "add r6, sp, #0x2c\n"
    "ldr r0, .Lshop_common_1f58\n"
#endif
    "add r0, sl\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "movs r0, #0xca\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "adds r0, r6, #0\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0xb8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
#endif
    "movs r0, #0xcc\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "ldm r0!, {r2, r3, r4}\n"
    "stm r1!, {r2, r3, r4}\n"
    "ldm r0!, {r2, r5, r7}\n"
    "stm r1!, {r2, r5, r7}\n"
    "ldr r0, [r0]\n"
    "str r0, [r1]\n"
#if defined(REGION_JP)
    "ldr r0, .Lshop_common_1d30\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
    "ldr r0, .Lshop_common_1f5c\n"
#endif
    "add r0, sl\n"
    "ldrh r0, [r0]\n"
#if defined(REGION_JP)
    "ldr r3, [sp, #0xb8]\n"
    "strh r0, [r3]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "strh r0, [r1]\n"
#endif
    "movs r0, #0xc9\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
#if defined(REGION_JP)
    "ldr r0, [r0]\n"
    "strh r0, [r3, #2]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [r0]\n"
    "add r0, sp, #0x10\n"
    "strh r1, [r0, #2]\n"
#endif
    "movs r4, #1\n"
#if defined(REGION_JP)
    "movs r5, #1\n"
    "mov r8, r5\n"
    "mov r7, r8\n"
    "strh r7, [r3, #8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r3, #1\n"
    "mov sb, r3\n"
    "mov r5, sb\n"
    "strh r5, [r0, #8]\n"
#endif
    "movs r0, #0xdb\n"
    "lsls r0, r0, #2\n"
    "add r0, sl\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjPaletteBank\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0xb8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
#endif
    "strh r0, [r1, #4]\n"
    "movs r5, #0xd9\n"
    "lsls r5, r5, #2\n"
    "add r5, sl\n"
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
#if defined(REGION_JP)
    "ldr r2, [sp, #0xb8]\n"
    "strh r0, [r2, #6]\n"
    "strb r4, [r2, #0x18]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
    "strh r0, [r1, #6]\n"
    "adds r0, r1, #0\n"
    "strb r4, [r0, #0x18]\n"
#endif
    "mov r0, sl\n"
    "bl GetHardwareSpriteBuffer\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0x3c]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [sp, #0x2c]\n"
#endif
    "movs r2, #0\n"
    "cmp r1, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1cce\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_1efa\n"
#endif
    "ldrh r2, [r6, #4]\n"
#if defined(REGION_JP)
    ".Lshop_common_1cce:\n"
    "ldr r3, [sp, #0xb8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1efa:\n"
    "add r3, sp, #0x10\n"
#endif
    "bl DrawIndexedResourceSprites\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0x44]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0x34]\n"
#endif
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
    "adds r2, r0, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x44\n"
    "ldr r0, [sp, #0x44]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x34\n"
    "ldr r0, [sp, #0x34]\n"
#endif
    "movs r3, #0\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1cf4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_1f20\n"
#endif
    "ldrh r3, [r1, #4]\n"
#if defined(REGION_JP)
    ".Lshop_common_1cf4:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1f20:\n"
#endif
    "adds r6, r4, #0\n"
    "lsls r2, r2, #5\n"
#if defined(REGION_JP)
    "ldr r4, .Lshop_common_1d34\n"
    "adds r2, r2, r4\n"
    "add r0, sp, #0x10\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, .Lshop_common_1f60\n"
    "adds r2, r2, r0\n"
    "add r0, sp, #0x58\n"
#endif
    "adds r1, r7, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
#if defined(REGION_JP)
    "add r5, sp, #0x10\n"
    "mov sb, r5\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x58\n"
    "mov r8, r1\n"
#endif
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1d38\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_1f64\n"
#endif
    "cmp r1, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1d20\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_1f4c\n"
#endif
    "adds r0, r1, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x10\n"
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r1, r8\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
#endif
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_1d20:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1f4c:\n"
#endif
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
#if defined(REGION_JP)
    "b .Lshop_common_1dfe\n"
    ".Lshop_common_1d28: .word 0x67c\n"
    ".Lshop_common_1d2c: .word 0x64c\n"
    ".Lshop_common_1d30: .word 0x644\n"
    ".Lshop_common_1d34: .word 0x6010000\n"
    ".Lshop_common_1d38:\n"
    "str r1, [sp, #0xd0]\n"
    "mov r4, r8\n"
    "str r4, [sp, #0x80]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_2028\n"
    ".align 2, 0\n"
    ".Lshop_common_1f54: .word 0x67c\n"
    ".Lshop_common_1f58: .word 0x64c\n"
    ".Lshop_common_1f5c: .word 0x644\n"
    ".Lshop_common_1f60: .word OBJ_VRAM0\n"
    ".Lshop_common_1f64:\n"
    "str r1, [sp, #0xf0]\n"
    "add r1, sp, #0x94\n"
    "mov r5, sb\n"
    "str r5, [r1]\n"
#endif
    "ldr r0, [r6]\n"
#if defined(REGION_JP)
    "adds r5, r1, #0\n"
    "subs r0, r5, r0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xf0]\n"
    "subs r0, r7, r0\n"
#endif
    "asrs r4, r0, #4\n"
#if defined(REGION_JP)
    "str r4, [sp, #0x7c]\n"
    "add r1, sp, #0x80\n"
    "add r0, sp, #0x7c\n"
    "cmp r4, #1\n"
    "bhs .Lshop_common_1d52\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x90\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
    "bhs .Lshop_common_1f80\n"
#endif
    "adds r0, r1, #0\n"
#if defined(REGION_JP)
    ".Lshop_common_1d52:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1f80:\n"
#endif
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1d70\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_1f9e\n"
#endif
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
#if defined(REGION_JP)
    "mov r8, r4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov sb, r4\n"
#endif
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_1d74\n"
    "mov r0, r8\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_1fa2\n"
    "mov r0, sb\n"
#endif
    "bl RetryMemoryAllocation\n"
#if defined(REGION_JP)
    "b .Lshop_common_1d74\n"
    ".Lshop_common_1d70:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_1fa2\n"
    ".Lshop_common_1f9e:\n"
#endif
    "movs r0, #0\n"
#if defined(REGION_JP)
    "mov r8, r0\n"
    ".Lshop_common_1d74:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov sb, r0\n"
    ".Lshop_common_1fa2:\n"
#endif
    "adds r5, r0, #0\n"
#if defined(REGION_JP)
    "str r5, [sp, #0xd4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r5, [sp, #0xf4]\n"
#endif
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xd0]\n"
    "cmp r2, r7\n"
    "beq .Lshop_common_1d9c\n"
    ".Lshop_common_1d82:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_1fc0\n"
    ".Lshop_common_1fac:\n"
#endif
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1d92\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_1fbc\n"
#endif
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_1d92:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1fbc:\n"
#endif
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xd0]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1fc0:\n"
    "ldr r0, [sp, #0xf0]\n"
#endif
    "cmp r2, r0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_1d82\n"
    ".Lshop_common_1d9c:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_1fac\n"
#endif
    "adds r5, r3, #0\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0x80]\n"
    "cmp r0, #1\n"
    "bne .Lshop_common_1db8\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [sp, #0x94]\n"
    "cmp r1, #1\n"
    "bne .Lshop_common_1fe2\n"
#endif
    "cmp r5, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1db4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_1fde\n"
#endif
    "adds r0, r5, #0\n"
#if defined(REGION_JP)
    "mov r1, sb\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r1, r8\n"
#endif
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_1db4:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1fde:\n"
#endif
    "adds r5, #0x10\n"
#if defined(REGION_JP)
    "b .Lshop_common_1dda\n"
    ".Lshop_common_1db8:\n"
    "adds r3, r0, #0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_2004\n"
    ".Lshop_common_1fe2:\n"
    "adds r3, r1, #0\n"
#endif
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1dd8\n"
    ".Lshop_common_1dc0:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2002\n"
    ".Lshop_common_1fea:\n"
#endif
    "cmp r2, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1dd0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_1ffa\n"
#endif
    "adds r0, r2, #0\n"
#if defined(REGION_JP)
    "mov r1, sb\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r1, r8\n"
#endif
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_1dd0:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_1ffa:\n"
#endif
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_1dc0\n"
    ".Lshop_common_1dd8:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_1fea\n"
    ".Lshop_common_2002:\n"
#endif
    "adds r5, r2, #0\n"
#if defined(REGION_JP)
    ".Lshop_common_1dda:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2004:\n"
#endif
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1dea\n"
    ".Lshop_common_1de4:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2014\n"
    ".Lshop_common_200e:\n"
#endif
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
#if defined(REGION_JP)
    "bne .Lshop_common_1de4\n"
    ".Lshop_common_1dea:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_200e\n"
    ".Lshop_common_2014:\n"
#endif
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1df2\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_201c\n"
#endif
    "bl free\n"
#if defined(REGION_JP)
    ".Lshop_common_1df2:\n"
    "ldr r0, [sp, #0xd4]\n"
    "add r0, r8\n"
    "ldr r7, [sp, #0xd4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_201c:\n"
    "ldr r0, [sp, #0xf4]\n"
    "add r0, sb\n"
    "ldr r7, [sp, #0xf4]\n"
#endif
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
#if defined(REGION_JP)
    ".Lshop_common_1dfe:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2028:\n"
#endif
    "movs r0, #0xb3\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_1e0c\n"
    "b .Lshop_common_1fd6\n"
    ".Lshop_common_1e0c:\n"
    "ldr r0, [sp, #0xa4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_2036\n"
    "b .Lshop_common_2200\n"
    ".Lshop_common_2036:\n"
    "ldr r0, [sp, #0xb8]\n"
#endif
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1e1c\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2046\n"
#endif
    "movs r0, #0xad\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "bl UpdateIndexedResourceHandle\n"
#if defined(REGION_JP)
    ".Lshop_common_1e1c:\n"
    "add r6, sp, #0x3c\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2046:\n"
    "add r6, sp, #0x2c\n"
#endif
    "movs r0, #0xad\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
#if defined(REGION_JP)
    "ldr r0, .Lshop_common_1efc\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, .Lshop_common_2128\n"
#endif
    "add r0, sl\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "adds r0, r6, #0\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0xb8]\n"
    "ldr r0, .Lshop_common_1f00\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
    "ldr r0, .Lshop_common_212c\n"
#endif
    "add r0, sl\n"
    "ldm r0!, {r2, r3, r4}\n"
    "stm r1!, {r2, r3, r4}\n"
    "ldm r0!, {r2, r5, r7}\n"
    "stm r1!, {r2, r5, r7}\n"
    "ldr r0, [r0]\n"
    "str r0, [r1]\n"
#if defined(REGION_JP)
    "ldr r0, .Lshop_common_1f04\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
    "ldr r0, .Lshop_common_2130\n"
#endif
    "add r0, sl\n"
    "ldrh r0, [r0]\n"
#if defined(REGION_JP)
    "ldr r3, [sp, #0xb8]\n"
    "strh r0, [r3]\n"
    "ldr r0, .Lshop_common_1f08\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "strh r0, [r1]\n"
    "ldr r0, .Lshop_common_2134\n"
#endif
    "add r0, sl\n"
    "ldrh r0, [r0]\n"
#if defined(REGION_JP)
    "strh r0, [r3, #2]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "strh r0, [r1, #2]\n"
    "adds r0, r1, #0\n"
#endif
    "movs r4, #1\n"
#if defined(REGION_JP)
    "movs r5, #1\n"
    "mov r8, r5\n"
    "mov r7, r8\n"
    "strh r7, [r3, #8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r3, #1\n"
    "mov sb, r3\n"
    "mov r5, sb\n"
    "strh r5, [r0, #8]\n"
#endif
    "movs r0, #0xe1\n"
    "lsls r0, r0, #2\n"
    "add r0, sl\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjPaletteBank\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0xb8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
#endif
    "strh r0, [r1, #4]\n"
    "movs r5, #0xdd\n"
    "lsls r5, r5, #2\n"
    "add r5, sl\n"
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
#if defined(REGION_JP)
    "ldr r2, [sp, #0xb8]\n"
    "strh r0, [r2, #6]\n"
    "strb r4, [r2, #0x18]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
    "strh r0, [r1, #6]\n"
    "adds r0, r1, #0\n"
    "strb r4, [r0, #0x18]\n"
#endif
    "mov r0, sl\n"
    "bl GetHardwareSpriteBuffer\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0x3c]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [sp, #0x2c]\n"
#endif
    "movs r2, #0\n"
    "cmp r1, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1ea0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_20ce\n"
#endif
    "ldrh r2, [r6, #4]\n"
#if defined(REGION_JP)
    ".Lshop_common_1ea0:\n"
    "ldr r3, [sp, #0xb8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_20ce:\n"
    "add r3, sp, #0x10\n"
#endif
    "bl DrawIndexedResourceSprites\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0x44]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0x34]\n"
#endif
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
    "adds r2, r0, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x44\n"
    "ldr r0, [sp, #0x44]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x34\n"
    "ldr r0, [sp, #0x34]\n"
#endif
    "movs r3, #0\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1ec6\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_20f4\n"
#endif
    "ldrh r3, [r1, #4]\n"
#if defined(REGION_JP)
    ".Lshop_common_1ec6:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_20f4:\n"
#endif
    "adds r6, r4, #0\n"
    "lsls r2, r2, #5\n"
#if defined(REGION_JP)
    "ldr r4, .Lshop_common_1f0c\n"
    "adds r2, r2, r4\n"
    "add r0, sp, #0x10\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, .Lshop_common_2138\n"
    "adds r2, r2, r0\n"
    "add r0, sp, #0x4c\n"
#endif
    "adds r1, r7, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
#if defined(REGION_JP)
    "add r5, sp, #0x10\n"
    "mov sb, r5\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x4c\n"
    "mov r8, r1\n"
#endif
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1f10\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_213c\n"
#endif
    "cmp r1, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1ef2\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2120\n"
#endif
    "adds r0, r1, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x10\n"
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r1, r8\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
#endif
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_1ef2:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2120:\n"
#endif
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
#if defined(REGION_JP)
    "b .Lshop_common_1fd6\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_2200\n"
#endif
    ".align 2, 0\n"
#if defined(REGION_JP)
    ".Lshop_common_1efc: .word 0x56c\n"
    ".Lshop_common_1f00: .word 0x57c\n"
    ".Lshop_common_1f04: .word 0x564\n"
    ".Lshop_common_1f08: .word 0x566\n"
    ".Lshop_common_1f0c: .word 0x6010000\n"
    ".Lshop_common_1f10:\n"
    "str r1, [sp, #0xd0]\n"
    "mov r4, r8\n"
    "str r4, [sp, #0x88]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2128: .word 0x56c\n"
    ".Lshop_common_212c: .word 0x57c\n"
    ".Lshop_common_2130: .word 0x564\n"
    ".Lshop_common_2134: .word 0x566\n"
    ".Lshop_common_2138: .word OBJ_VRAM0\n"
    ".Lshop_common_213c:\n"
    "str r1, [sp, #0xf0]\n"
    "add r1, sp, #0x9c\n"
    "mov r5, sb\n"
    "str r5, [r1]\n"
#endif
    "ldr r0, [r6]\n"
#if defined(REGION_JP)
    "adds r5, r1, #0\n"
    "subs r0, r5, r0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xf0]\n"
    "subs r0, r7, r0\n"
#endif
    "asrs r4, r0, #4\n"
#if defined(REGION_JP)
    "str r4, [sp, #0x84]\n"
    "add r1, sp, #0x88\n"
    "add r0, sp, #0x84\n"
    "cmp r4, #1\n"
    "bhs .Lshop_common_1f2a\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x98\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
    "bhs .Lshop_common_2158\n"
#endif
    "adds r0, r1, #0\n"
#if defined(REGION_JP)
    ".Lshop_common_1f2a:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2158:\n"
#endif
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1f48\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2176\n"
#endif
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
#if defined(REGION_JP)
    "mov r8, r4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov sb, r4\n"
#endif
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_1f4c\n"
    "mov r0, r8\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_217a\n"
    "mov r0, sb\n"
#endif
    "bl RetryMemoryAllocation\n"
#if defined(REGION_JP)
    "b .Lshop_common_1f4c\n"
    ".Lshop_common_1f48:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_217a\n"
    ".Lshop_common_2176:\n"
#endif
    "movs r0, #0\n"
#if defined(REGION_JP)
    "mov r8, r0\n"
    ".Lshop_common_1f4c:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov sb, r0\n"
    ".Lshop_common_217a:\n"
#endif
    "adds r5, r0, #0\n"
#if defined(REGION_JP)
    "str r5, [sp, #0xd4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r5, [sp, #0xf4]\n"
#endif
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xd0]\n"
    "cmp r2, r7\n"
    "beq .Lshop_common_1f74\n"
    ".Lshop_common_1f5a:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_2198\n"
    ".Lshop_common_2184:\n"
#endif
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1f6a\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2194\n"
#endif
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_1f6a:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2194:\n"
#endif
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xd0]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2198:\n"
    "ldr r0, [sp, #0xf0]\n"
#endif
    "cmp r2, r0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_1f5a\n"
    ".Lshop_common_1f74:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_2184\n"
#endif
    "adds r5, r3, #0\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0x88]\n"
    "cmp r0, #1\n"
    "bne .Lshop_common_1f90\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [sp, #0x9c]\n"
    "cmp r1, #1\n"
    "bne .Lshop_common_21ba\n"
#endif
    "cmp r5, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1f8c\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_21b6\n"
#endif
    "adds r0, r5, #0\n"
#if defined(REGION_JP)
    "mov r1, sb\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r1, r8\n"
#endif
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_1f8c:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_21b6:\n"
#endif
    "adds r5, #0x10\n"
#if defined(REGION_JP)
    "b .Lshop_common_1fb2\n"
    ".Lshop_common_1f90:\n"
    "adds r3, r0, #0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_21dc\n"
    ".Lshop_common_21ba:\n"
    "adds r3, r1, #0\n"
#endif
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1fb0\n"
    ".Lshop_common_1f98:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_21da\n"
    ".Lshop_common_21c2:\n"
#endif
    "cmp r2, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1fa8\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_21d2\n"
#endif
    "adds r0, r2, #0\n"
#if defined(REGION_JP)
    "mov r1, sb\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r1, r8\n"
#endif
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_1fa8:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_21d2:\n"
#endif
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_1f98\n"
    ".Lshop_common_1fb0:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_21c2\n"
    ".Lshop_common_21da:\n"
#endif
    "adds r5, r2, #0\n"
#if defined(REGION_JP)
    ".Lshop_common_1fb2:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_21dc:\n"
#endif
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1fc2\n"
    ".Lshop_common_1fbc:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_21ec\n"
    ".Lshop_common_21e6:\n"
#endif
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
#if defined(REGION_JP)
    "bne .Lshop_common_1fbc\n"
    ".Lshop_common_1fc2:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_21e6\n"
    ".Lshop_common_21ec:\n"
#endif
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1fca\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_21f4\n"
#endif
    "bl free\n"
#if defined(REGION_JP)
    ".Lshop_common_1fca:\n"
    "ldr r0, [sp, #0xd4]\n"
    "add r0, r8\n"
    "ldr r7, [sp, #0xd4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_21f4:\n"
    "ldr r0, [sp, #0xf4]\n"
    "add r0, sb\n"
    "ldr r7, [sp, #0xf4]\n"
#endif
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
#if defined(REGION_JP)
    ".Lshop_common_1fd6:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2200:\n"
#endif
    "movs r0, #0xba\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_1fe4\n"
    "b .Lshop_common_21b0\n"
    ".Lshop_common_1fe4:\n"
    "ldr r0, [sp, #0xa4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_220e\n"
    "b .Lshop_common_23d8\n"
    ".Lshop_common_220e:\n"
    "ldr r0, [sp, #0xb8]\n"
#endif
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_1ff4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_221e\n"
#endif
    "movs r0, #0xb4\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "bl UpdateIndexedResourceHandle\n"
#if defined(REGION_JP)
    ".Lshop_common_1ff4:\n"
    "add r6, sp, #0x3c\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_221e:\n"
    "add r6, sp, #0x2c\n"
#endif
    "movs r0, #0xb4\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
#if defined(REGION_JP)
    "ldr r0, .Lshop_common_20d4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, .Lshop_common_2300\n"
#endif
    "add r0, sl\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "adds r0, r6, #0\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0xb8]\n"
    "ldr r0, .Lshop_common_20d8\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
    "ldr r0, .Lshop_common_2304\n"
#endif
    "add r0, sl\n"
    "ldm r0!, {r2, r3, r4}\n"
    "stm r1!, {r2, r3, r4}\n"
    "ldm r0!, {r2, r5, r7}\n"
    "stm r1!, {r2, r5, r7}\n"
    "ldr r0, [r0]\n"
    "str r0, [r1]\n"
#if defined(REGION_JP)
    "ldr r0, .Lshop_common_20dc\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
    "ldr r0, .Lshop_common_2308\n"
#endif
    "add r0, sl\n"
    "ldrh r0, [r0]\n"
#if defined(REGION_JP)
    "ldr r3, [sp, #0xb8]\n"
    "strh r0, [r3]\n"
    "ldr r0, .Lshop_common_20e0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "strh r0, [r1]\n"
    "ldr r0, .Lshop_common_230c\n"
#endif
    "add r0, sl\n"
    "ldrh r0, [r0]\n"
#if defined(REGION_JP)
    "strh r0, [r3, #2]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "strh r0, [r1, #2]\n"
    "adds r0, r1, #0\n"
#endif
    "movs r4, #1\n"
#if defined(REGION_JP)
    "movs r5, #1\n"
    "mov r8, r5\n"
    "mov r7, r8\n"
    "strh r7, [r3, #8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r3, #1\n"
    "mov sb, r3\n"
    "mov r5, sb\n"
    "strh r5, [r0, #8]\n"
#endif
    "movs r0, #0xe1\n"
    "lsls r0, r0, #2\n"
    "add r0, sl\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjPaletteBank\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0xb8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
#endif
    "strh r0, [r1, #4]\n"
    "movs r5, #0xdf\n"
    "lsls r5, r5, #2\n"
    "add r5, sl\n"
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
#if defined(REGION_JP)
    "ldr r2, [sp, #0xb8]\n"
    "strh r0, [r2, #6]\n"
    "strb r4, [r2, #0x18]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
    "strh r0, [r1, #6]\n"
    "adds r0, r1, #0\n"
    "strb r4, [r0, #0x18]\n"
#endif
    "mov r0, sl\n"
    "bl GetHardwareSpriteBuffer\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0x3c]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [sp, #0x2c]\n"
#endif
    "movs r2, #0\n"
    "cmp r1, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_2078\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_22a6\n"
#endif
    "ldrh r2, [r6, #4]\n"
#if defined(REGION_JP)
    ".Lshop_common_2078:\n"
    "ldr r3, [sp, #0xb8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_22a6:\n"
    "add r3, sp, #0x10\n"
#endif
    "bl DrawIndexedResourceSprites\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0x44]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0x34]\n"
#endif
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
    "adds r2, r0, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x44\n"
    "ldr r0, [sp, #0x44]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x34\n"
    "ldr r0, [sp, #0x34]\n"
#endif
    "movs r3, #0\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_209e\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_22cc\n"
#endif
    "ldrh r3, [r1, #4]\n"
#if defined(REGION_JP)
    ".Lshop_common_209e:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_22cc:\n"
#endif
    "adds r6, r4, #0\n"
    "lsls r2, r2, #5\n"
#if defined(REGION_JP)
    "ldr r4, .Lshop_common_20e4\n"
    "adds r2, r2, r4\n"
    "add r0, sp, #0x10\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, .Lshop_common_2310\n"
    "adds r2, r2, r0\n"
    "add r0, sp, #0x4c\n"
#endif
    "adds r1, r7, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
#if defined(REGION_JP)
    "add r5, sp, #0x10\n"
    "mov sb, r5\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x4c\n"
    "mov r8, r1\n"
#endif
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_20e8\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2314\n"
#endif
    "cmp r1, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_20ca\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_22f8\n"
#endif
    "adds r0, r1, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x10\n"
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r1, r8\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
#endif
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_20ca:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_22f8:\n"
#endif
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
#if defined(REGION_JP)
    "b .Lshop_common_21b0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_23d8\n"
#endif
    ".align 2, 0\n"
#if defined(REGION_JP)
    ".Lshop_common_20d4: .word 0x5a4\n"
    ".Lshop_common_20d8: .word 0x5b4\n"
    ".Lshop_common_20dc: .word 0x59c\n"
    ".Lshop_common_20e0: .word 0x59e\n"
    ".Lshop_common_20e4: .word 0x6010000\n"
    ".Lshop_common_20e8:\n"
    "str r1, [sp, #0xd0]\n"
    "add r0, sp, #0x90\n"
    "mov r4, r8\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2300: .word 0x5a4\n"
    ".Lshop_common_2304: .word 0x5b4\n"
    ".Lshop_common_2308: .word 0x59c\n"
    ".Lshop_common_230c: .word 0x59e\n"
    ".Lshop_common_2310: .word OBJ_VRAM0\n"
    ".Lshop_common_2314:\n"
    "str r1, [sp, #0xf0]\n"
    "add r1, sp, #0xa4\n"
    "mov r5, sb\n"
    "str r5, [r1]\n"
    "ldr r0, [r6]\n"
    "ldr r7, [sp, #0xf0]\n"
    "subs r0, r7, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xa0\n"
#endif
    "str r4, [r0]\n"
#if defined(REGION_JP)
    "ldr r1, [r6]\n"
    "ldr r5, [sp, #0xd0]\n"
    "subs r1, r5, r1\n"
    "asrs r4, r1, #4\n"
    "str r4, [sp, #0x8c]\n"
    "ldr r1, [r0]\n"
    "add r2, sp, #0x8c\n"
    "cmp r4, r1\n"
    "bhs .Lshop_common_2104\n"
    "adds r2, r0, #0\n"
    ".Lshop_common_2104:\n"
    "ldr r0, [r2]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
    "bhs .Lshop_common_2330\n"
    "adds r0, r1, #0\n"
    ".Lshop_common_2330:\n"
    "ldr r0, [r0]\n"
#endif
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_2122\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_234e\n"
#endif
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
#if defined(REGION_JP)
    "mov r8, r4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov sb, r4\n"
#endif
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_2126\n"
    "mov r0, r8\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_2352\n"
    "mov r0, sb\n"
#endif
    "bl RetryMemoryAllocation\n"
#if defined(REGION_JP)
    "b .Lshop_common_2126\n"
    ".Lshop_common_2122:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_2352\n"
    ".Lshop_common_234e:\n"
#endif
    "movs r0, #0\n"
#if defined(REGION_JP)
    "mov r8, r0\n"
    ".Lshop_common_2126:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov sb, r0\n"
    ".Lshop_common_2352:\n"
#endif
    "adds r5, r0, #0\n"
#if defined(REGION_JP)
    "str r5, [sp, #0xd4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r5, [sp, #0xf4]\n"
#endif
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xd0]\n"
    "cmp r2, r7\n"
    "beq .Lshop_common_214e\n"
    ".Lshop_common_2134:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_2370\n"
    ".Lshop_common_235c:\n"
#endif
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_2144\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_236c\n"
#endif
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_2144:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_236c:\n"
#endif
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xd0]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2370:\n"
    "ldr r0, [sp, #0xf0]\n"
#endif
    "cmp r2, r0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_2134\n"
    ".Lshop_common_214e:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_235c\n"
#endif
    "adds r5, r3, #0\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0x90]\n"
    "cmp r0, #1\n"
    "bne .Lshop_common_216a\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [sp, #0xa4]\n"
    "cmp r1, #1\n"
    "bne .Lshop_common_2392\n"
#endif
    "cmp r5, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_2166\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_238e\n"
#endif
    "adds r0, r5, #0\n"
#if defined(REGION_JP)
    "mov r1, sb\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r1, r8\n"
#endif
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_2166:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_238e:\n"
#endif
    "adds r5, #0x10\n"
#if defined(REGION_JP)
    "b .Lshop_common_218c\n"
    ".Lshop_common_216a:\n"
    "adds r3, r0, #0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_23b4\n"
    ".Lshop_common_2392:\n"
    "adds r3, r1, #0\n"
#endif
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_218a\n"
    ".Lshop_common_2172:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_23b2\n"
    ".Lshop_common_239a:\n"
#endif
    "cmp r2, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_2182\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_23aa\n"
#endif
    "adds r0, r2, #0\n"
#if defined(REGION_JP)
    "mov r1, sb\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r1, r8\n"
#endif
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_2182:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_23aa:\n"
#endif
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_2172\n"
    ".Lshop_common_218a:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_239a\n"
    ".Lshop_common_23b2:\n"
#endif
    "adds r5, r2, #0\n"
#if defined(REGION_JP)
    ".Lshop_common_218c:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_23b4:\n"
#endif
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
#if defined(REGION_JP)
    "beq .Lshop_common_219c\n"
    ".Lshop_common_2196:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_23c4\n"
    ".Lshop_common_23be:\n"
#endif
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
#if defined(REGION_JP)
    "bne .Lshop_common_2196\n"
    ".Lshop_common_219c:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_23be\n"
    ".Lshop_common_23c4:\n"
#endif
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_21a4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_23cc\n"
#endif
    "bl free\n"
#if defined(REGION_JP)
    ".Lshop_common_21a4:\n"
    "ldr r0, [sp, #0xd4]\n"
    "add r0, r8\n"
    "ldr r7, [sp, #0xd4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_23cc:\n"
    "ldr r0, [sp, #0xf4]\n"
    "add r0, sb\n"
    "ldr r7, [sp, #0xf4]\n"
#endif
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
#if defined(REGION_JP)
    ".Lshop_common_21b0:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_23d8:\n"
#endif
    "movs r0, #0xc8\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_21be\n"
    "b .Lshop_common_2384\n"
    ".Lshop_common_21be:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_23e6\n"
    "b .Lshop_common_25b0\n"
    ".Lshop_common_23e6:\n"
#endif
    "movs r4, #0xc2\n"
    "lsls r4, r4, #3\n"
    "add r4, sl\n"
    "adds r0, r4, #0\n"
    "bl UpdateIndexedResourceHandle\n"
#if defined(REGION_JP)
    "add r5, sp, #0x3c\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r5, sp, #0x2c\n"
#endif
    "ldr r1, [r4]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r4, #0xc]\n"
#if defined(REGION_JP)
    "ldr r0, .Lshop_common_22a8\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, .Lshop_common_24d4\n"
#endif
    "add r0, sl\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "adds r0, r5, #0\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0xb8]\n"
    "ldr r0, .Lshop_common_22ac\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
    "ldr r0, .Lshop_common_24d8\n"
#endif
    "add r0, sl\n"
    "ldm r0!, {r2, r3, r4}\n"
    "stm r1!, {r2, r3, r4}\n"
#if defined(REGION_JP)
    "ldm r0!, {r2, r6, r7}\n"
    "stm r1!, {r2, r6, r7}\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldm r0!, {r2, r3, r7}\n"
    "stm r1!, {r2, r3, r7}\n"
#endif
    "ldr r0, [r0]\n"
    "str r0, [r1]\n"
#if defined(REGION_JP)
    "ldr r0, .Lshop_common_22b0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
    "ldr r0, .Lshop_common_24dc\n"
#endif
    "add r0, sl\n"
    "ldrh r0, [r0]\n"
#if defined(REGION_JP)
    "movs r1, #0\n"
    "ldr r3, [sp, #0xb8]\n"
    "strh r0, [r3]\n"
    "ldr r0, .Lshop_common_22b4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r2, #0\n"
    "strh r0, [r1]\n"
    "ldr r0, .Lshop_common_24e0\n"
#endif
    "add r0, sl\n"
    "ldrh r0, [r0]\n"
#if defined(REGION_JP)
    "strh r0, [r3, #2]\n"
    "strh r1, [r3, #8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "strh r0, [r1, #2]\n"
    "adds r0, r1, #0\n"
    "strh r2, [r0, #8]\n"
#endif
    "movs r0, #0xe7\n"
    "lsls r0, r0, #2\n"
    "add r0, sl\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjPaletteBank\n"
#if defined(REGION_JP)
    "ldr r4, [sp, #0xb8]\n"
    "strh r0, [r4, #4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
    "strh r0, [r1, #4]\n"
#endif
    "movs r4, #0xe5\n"
    "lsls r4, r4, #2\n"
    "add r4, sl\n"
    "ldr r1, [r4, #4]\n"
    "adds r0, r4, #0\n"
    "bl GetObjTileIndex\n"
#if defined(REGION_JP)
    "ldr r6, [sp, #0xb8]\n"
    "strh r0, [r6, #6]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
    "strh r0, [r1, #6]\n"
    "adds r0, r1, #0\n"
#endif
    "movs r7, #1\n"
#if defined(REGION_JP)
    "mov r8, r7\n"
    "mov r0, r8\n"
    "strb r0, [r6, #0x18]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov sb, r7\n"
    "mov r1, sb\n"
    "strb r1, [r0, #0x18]\n"
#endif
    "mov r0, sl\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r3, r0, #0\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0x3c]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0x2c]\n"
#endif
    "adds r1, r0, #0\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_224c\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2478\n"
#endif
    "ldrh r2, [r5, #4]\n"
#if defined(REGION_JP)
    ".Lshop_common_224c:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2478:\n"
#endif
    "adds r0, r3, #0\n"
#if defined(REGION_JP)
    "ldr r3, [sp, #0xb8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r3, sp, #0x10\n"
#endif
    "bl DrawIndexedResourceSprites\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "adds r5, r0, #0\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0x44]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0x34]\n"
#endif
    "ldr r1, [r4, #4]\n"
    "adds r0, r4, #0\n"
    "bl GetObjTileIndex\n"
    "adds r2, r0, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x44\n"
    "ldr r0, [sp, #0x44]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x34\n"
    "ldr r0, [sp, #0x34]\n"
#endif
    "movs r3, #0\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_2274\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_24a0\n"
#endif
    "ldrh r3, [r1, #4]\n"
#if defined(REGION_JP)
    ".Lshop_common_2274:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_24a0:\n"
#endif
    "adds r6, r5, #0\n"
    "lsls r2, r2, #5\n"
#if defined(REGION_JP)
    "ldr r1, .Lshop_common_22b8\n"
    "adds r2, r2, r1\n"
    "add r0, sp, #0x10\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r4, .Lshop_common_24e4\n"
    "adds r2, r2, r4\n"
    "add r0, sp, #0x4c\n"
#endif
    "adds r1, r7, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
#if defined(REGION_JP)
    "add r2, sp, #0x10\n"
    "mov sb, r2\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r5, sp, #0x4c\n"
    "mov r8, r5\n"
#endif
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_22bc\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_24e8\n"
#endif
    "cmp r1, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_22a0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_24cc\n"
#endif
    "adds r0, r1, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x10\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r1, r8\n"
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
#endif
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_22a0:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_24cc:\n"
#endif
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
#if defined(REGION_JP)
    "b .Lshop_common_2384\n"
    ".Lshop_common_22a8: .word 0x614\n"
    ".Lshop_common_22ac: .word 0x624\n"
    ".Lshop_common_22b0: .word 0x60c\n"
    ".Lshop_common_22b4: .word 0x60e\n"
    ".Lshop_common_22b8: .word 0x6010000\n"
    ".Lshop_common_22bc:\n"
    "str r1, [sp, #0xd0]\n"
    "add r1, sp, #0x98\n"
    "mov r7, r8\n"
    "str r7, [r1]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_25b0\n"
    ".align 2, 0\n"
    ".Lshop_common_24d4: .word 0x614\n"
    ".Lshop_common_24d8: .word 0x624\n"
    ".Lshop_common_24dc: .word 0x60c\n"
    ".Lshop_common_24e0: .word 0x60e\n"
    ".Lshop_common_24e4: .word OBJ_VRAM0\n"
    ".Lshop_common_24e8:\n"
    "str r1, [sp, #0xf0]\n"
    "add r1, sp, #0xac\n"
    "mov r4, sb\n"
    "str r4, [r1]\n"
#endif
    "ldr r0, [r6]\n"
#if defined(REGION_JP)
    "ldr r2, [sp, #0xd0]\n"
    "subs r0, r2, r0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r5, [sp, #0xf0]\n"
    "subs r0, r5, r0\n"
#endif
    "asrs r4, r0, #4\n"
#if defined(REGION_JP)
    "add r0, sp, #0x94\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0xa8\n"
#endif
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
#if defined(REGION_JP)
    "bhs .Lshop_common_22d8\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bhs .Lshop_common_2504\n"
#endif
    "adds r0, r1, #0\n"
#if defined(REGION_JP)
    ".Lshop_common_22d8:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2504:\n"
#endif
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_22f6\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2522\n"
#endif
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
#if defined(REGION_JP)
    "mov r8, r4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov sb, r4\n"
#endif
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_22fa\n"
    "mov r0, r8\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_2526\n"
    "mov r0, sb\n"
#endif
    "bl RetryMemoryAllocation\n"
#if defined(REGION_JP)
    "b .Lshop_common_22fa\n"
    ".Lshop_common_22f6:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_2526\n"
    ".Lshop_common_2522:\n"
#endif
    "movs r0, #0\n"
#if defined(REGION_JP)
    "mov r8, r0\n"
    ".Lshop_common_22fa:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov sb, r0\n"
    ".Lshop_common_2526:\n"
#endif
    "adds r5, r0, #0\n"
#if defined(REGION_JP)
    "str r5, [sp, #0xd4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r5, [sp, #0xf4]\n"
#endif
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
#if defined(REGION_JP)
    "ldr r4, [sp, #0xd0]\n"
    "cmp r2, r4\n"
    "beq .Lshop_common_2322\n"
    ".Lshop_common_2308:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xf0]\n"
    "cmp r2, r7\n"
    "beq .Lshop_common_254e\n"
    ".Lshop_common_2534:\n"
#endif
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_2318\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2544\n"
#endif
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_2318:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2544:\n"
#endif
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
#if defined(REGION_JP)
    "ldr r5, [sp, #0xd0]\n"
    "cmp r2, r5\n"
    "bne .Lshop_common_2308\n"
    ".Lshop_common_2322:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xf0]\n"
    "cmp r2, r0\n"
    "bne .Lshop_common_2534\n"
    ".Lshop_common_254e:\n"
#endif
    "adds r5, r3, #0\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0x98]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [sp, #0xac]\n"
#endif
    "cmp r1, #1\n"
#if defined(REGION_JP)
    "bne .Lshop_common_233e\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_256a\n"
#endif
    "cmp r5, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_233a\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2566\n"
#endif
    "adds r0, r5, #0\n"
#if defined(REGION_JP)
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r1, r8\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
#endif
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_233a:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2566:\n"
#endif
    "adds r5, #0x10\n"
#if defined(REGION_JP)
    "b .Lshop_common_2360\n"
    ".Lshop_common_233e:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_258c\n"
    ".Lshop_common_256a:\n"
#endif
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_235e\n"
    ".Lshop_common_2346:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_258a\n"
    ".Lshop_common_2572:\n"
#endif
    "cmp r2, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_2356\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2582\n"
#endif
    "adds r0, r2, #0\n"
#if defined(REGION_JP)
    "mov r1, sb\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r1, r8\n"
#endif
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_2356:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2582:\n"
#endif
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_2346\n"
    ".Lshop_common_235e:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_2572\n"
    ".Lshop_common_258a:\n"
#endif
    "adds r5, r2, #0\n"
#if defined(REGION_JP)
    ".Lshop_common_2360:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_258c:\n"
#endif
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
#if defined(REGION_JP)
    "beq .Lshop_common_2370\n"
    ".Lshop_common_236a:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_259c\n"
    ".Lshop_common_2596:\n"
#endif
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
#if defined(REGION_JP)
    "bne .Lshop_common_236a\n"
    ".Lshop_common_2370:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_2596\n"
    ".Lshop_common_259c:\n"
#endif
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_2378\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_25a4\n"
#endif
    "bl free\n"
#if defined(REGION_JP)
    ".Lshop_common_2378:\n"
    "ldr r0, [sp, #0xd4]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0xd4]\n"
    "str r1, [r6]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_25a4:\n"
    "ldr r0, [sp, #0xf4]\n"
    "add r0, sb\n"
    "ldr r7, [sp, #0xf4]\n"
    "str r7, [r6]\n"
#endif
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
#if defined(REGION_JP)
    ".Lshop_common_2384:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_25b0:\n"
#endif
    "movs r0, #0xc1\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_2392\n"
    "b .Lshop_common_2558\n"
    ".Lshop_common_2392:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_25be\n"
    "b .Lshop_common_278c\n"
    ".Lshop_common_25be:\n"
#endif
    "movs r4, #0xbb\n"
    "lsls r4, r4, #3\n"
    "add r4, sl\n"
    "adds r0, r4, #0\n"
    "bl UpdateIndexedResourceHandle\n"
#if defined(REGION_JP)
    "add r6, sp, #0x3c\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r5, sp, #0x2c\n"
#endif
    "ldr r1, [r4]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r4, #0xc]\n"
#if defined(REGION_JP)
    "ldr r0, .Lshop_common_2478\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, .Lshop_common_26ac\n"
#endif
    "add r0, sl\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
#if defined(REGION_JP)
    "adds r0, r6, #0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r0, r5, #0\n"
#endif
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
#if defined(REGION_JP)
    "ldr r4, [sp, #0xb8]\n"
    "adds r1, r4, #0\n"
    "ldr r0, .Lshop_common_247c\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
    "ldr r0, .Lshop_common_26b0\n"
#endif
    "add r0, sl\n"
#if defined(REGION_JP)
    "ldm r0!, {r2, r3, r5}\n"
    "stm r1!, {r2, r3, r5}\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldm r0!, {r2, r3, r4}\n"
    "stm r1!, {r2, r3, r4}\n"
#endif
    "ldm r0!, {r2, r3, r7}\n"
    "stm r1!, {r2, r3, r7}\n"
    "ldr r0, [r0]\n"
    "str r0, [r1]\n"
#if defined(REGION_JP)
    "ldr r0, .Lshop_common_2480\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
    "ldr r0, .Lshop_common_26b4\n"
#endif
    "add r0, sl\n"
    "ldrh r0, [r0]\n"
#if defined(REGION_JP)
    "movs r1, #0\n"
    "strh r0, [r4]\n"
    "ldr r0, .Lshop_common_2484\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r2, #0\n"
    "strh r0, [r1]\n"
    "ldr r0, .Lshop_common_26b8\n"
#endif
    "add r0, sl\n"
    "ldrh r0, [r0]\n"
#if defined(REGION_JP)
    "strh r0, [r4, #2]\n"
    "strh r1, [r4, #8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "strh r0, [r1, #2]\n"
    "adds r0, r1, #0\n"
    "strh r2, [r0, #8]\n"
#endif
    "movs r0, #0xe7\n"
    "lsls r0, r0, #2\n"
    "add r0, sl\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjPaletteBank\n"
#if defined(REGION_JP)
    "strh r0, [r4, #4]\n"
    "movs r5, #0xe3\n"
    "lsls r5, r5, #2\n"
    "add r5, sl\n"
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
    "strh r0, [r1, #4]\n"
    "movs r4, #0xe3\n"
    "lsls r4, r4, #2\n"
    "add r4, sl\n"
    "ldr r1, [r4, #4]\n"
    "adds r0, r4, #0\n"
#endif
    "bl GetObjTileIndex\n"
#if defined(REGION_JP)
    "strh r0, [r4, #6]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x10\n"
    "strh r0, [r1, #6]\n"
    "adds r0, r1, #0\n"
#endif
    "movs r7, #1\n"
#if defined(REGION_JP)
    "mov r8, r7\n"
    "mov r0, r8\n"
    "strb r0, [r4, #0x18]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov sb, r7\n"
    "mov r1, sb\n"
    "strb r1, [r0, #0x18]\n"
#endif
    "mov r0, sl\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r3, r0, #0\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0x3c]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0x2c]\n"
#endif
    "adds r1, r0, #0\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_241c\n"
    "ldrh r2, [r6, #4]\n"
    ".Lshop_common_241c:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2650\n"
    "ldrh r2, [r5, #4]\n"
    ".Lshop_common_2650:\n"
#endif
    "adds r0, r3, #0\n"
#if defined(REGION_JP)
    "ldr r3, [sp, #0xb8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r3, sp, #0x10\n"
#endif
    "bl DrawIndexedResourceSprites\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
#if defined(REGION_JP)
    "adds r4, r0, #0\n"
    "ldr r7, [sp, #0x44]\n"
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r5, r0, #0\n"
    "ldr r7, [sp, #0x34]\n"
    "ldr r1, [r4, #4]\n"
    "adds r0, r4, #0\n"
#endif
    "bl GetObjTileIndex\n"
    "adds r2, r0, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x44\n"
    "ldr r0, [sp, #0x44]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x34\n"
    "ldr r0, [sp, #0x34]\n"
#endif
    "movs r3, #0\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_2444\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2678\n"
#endif
    "ldrh r3, [r1, #4]\n"
#if defined(REGION_JP)
    ".Lshop_common_2444:\n"
    "adds r6, r4, #0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2678:\n"
    "adds r6, r5, #0\n"
#endif
    "lsls r2, r2, #5\n"
#if defined(REGION_JP)
    "ldr r1, .Lshop_common_2488\n"
    "adds r2, r2, r1\n"
    "add r0, sp, #0x10\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r4, .Lshop_common_26bc\n"
    "adds r2, r2, r4\n"
    "add r0, sp, #0x4c\n"
#endif
    "adds r1, r7, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
#if defined(REGION_JP)
    "add r2, sp, #0x10\n"
    "mov sb, r2\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r5, sp, #0x4c\n"
    "mov r8, r5\n"
#endif
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_248c\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_26c0\n"
#endif
    "cmp r1, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_2470\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_26a4\n"
#endif
    "adds r0, r1, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x10\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r1, r8\n"
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
#endif
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_2470:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_26a4:\n"
#endif
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
#if defined(REGION_JP)
    "b .Lshop_common_2558\n"
    ".Lshop_common_2478: .word 0x5dc\n"
    ".Lshop_common_247c: .word 0x5ec\n"
    ".Lshop_common_2480: .word 0x5d4\n"
    ".Lshop_common_2484: .word 0x5d6\n"
    ".Lshop_common_2488: .word 0x6010000\n"
    ".Lshop_common_248c:\n"
    "str r1, [sp, #0xd0]\n"
    "add r1, sp, #0xa0\n"
    "mov r7, r8\n"
    "str r7, [r1]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_278c\n"
    ".align 2, 0\n"
    ".Lshop_common_26ac: .word 0x5dc\n"
    ".Lshop_common_26b0: .word 0x5ec\n"
    ".Lshop_common_26b4: .word 0x5d4\n"
    ".Lshop_common_26b8: .word 0x5d6\n"
    ".Lshop_common_26bc: .word OBJ_VRAM0\n"
    ".Lshop_common_26c0:\n"
    "str r1, [sp, #0xf0]\n"
    "add r1, sp, #0xb4\n"
    "mov r4, sb\n"
    "str r4, [r1]\n"
#endif
    "ldr r0, [r6]\n"
#if defined(REGION_JP)
    "ldr r2, [sp, #0xd0]\n"
    "subs r0, r2, r0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r5, [sp, #0xf0]\n"
    "subs r0, r5, r0\n"
#endif
    "asrs r4, r0, #4\n"
#if defined(REGION_JP)
    "add r0, sp, #0x9c\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0xb0\n"
#endif
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "mov sl, r1\n"
    "cmp r4, r2\n"
#if defined(REGION_JP)
    "bhs .Lshop_common_24aa\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bhs .Lshop_common_26de\n"
#endif
    "mov r0, sl\n"
#if defined(REGION_JP)
    ".Lshop_common_24aa:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_26de:\n"
#endif
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_24c8\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_26fc\n"
#endif
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
#if defined(REGION_JP)
    "mov r8, r4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov sb, r4\n"
#endif
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_24cc\n"
    "mov r0, r8\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_2700\n"
    "mov r0, sb\n"
#endif
    "bl RetryMemoryAllocation\n"
#if defined(REGION_JP)
    "b .Lshop_common_24cc\n"
    ".Lshop_common_24c8:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_2700\n"
    ".Lshop_common_26fc:\n"
#endif
    "movs r0, #0\n"
#if defined(REGION_JP)
    "mov r8, r0\n"
    ".Lshop_common_24cc:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov sb, r0\n"
    ".Lshop_common_2700:\n"
#endif
    "adds r5, r0, #0\n"
#if defined(REGION_JP)
    "str r5, [sp, #0xd4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r5, [sp, #0xf4]\n"
#endif
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
#if defined(REGION_JP)
    "ldr r4, [sp, #0xd0]\n"
    "cmp r2, r4\n"
    "beq .Lshop_common_24f4\n"
    ".Lshop_common_24da:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xf0]\n"
    "cmp r2, r7\n"
    "beq .Lshop_common_2728\n"
    ".Lshop_common_270e:\n"
#endif
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_24ea\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_271e\n"
#endif
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_24ea:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_271e:\n"
#endif
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
#if defined(REGION_JP)
    "ldr r5, [sp, #0xd0]\n"
    "cmp r2, r5\n"
    "bne .Lshop_common_24da\n"
    ".Lshop_common_24f4:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xf0]\n"
    "cmp r2, r0\n"
    "bne .Lshop_common_270e\n"
    ".Lshop_common_2728:\n"
#endif
    "adds r5, r3, #0\n"
#if defined(REGION_JP)
    "mov r7, sl\n"
    "ldr r1, [r7]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r2, sl\n"
    "ldr r1, [r2]\n"
#endif
    "cmp r1, #1\n"
#if defined(REGION_JP)
    "bne .Lshop_common_2512\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_2746\n"
#endif
    "cmp r5, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_250e\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2742\n"
#endif
    "adds r0, r5, #0\n"
#if defined(REGION_JP)
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r1, r8\n"
    "ldm r1!, {r3, r4, r7}\n"
    "stm r0!, {r3, r4, r7}\n"
#endif
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_250e:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2742:\n"
#endif
    "adds r5, #0x10\n"
#if defined(REGION_JP)
    "b .Lshop_common_2534\n"
    ".Lshop_common_2512:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Lshop_common_2768\n"
    ".Lshop_common_2746:\n"
#endif
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_2532\n"
    ".Lshop_common_251a:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2766\n"
    ".Lshop_common_274e:\n"
#endif
    "cmp r2, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_252a\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_275e\n"
#endif
    "adds r0, r2, #0\n"
#if defined(REGION_JP)
    "mov r1, sb\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "mov r1, r8\n"
#endif
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
#if defined(REGION_JP)
    ".Lshop_common_252a:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_275e:\n"
#endif
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
#if defined(REGION_JP)
    "bne .Lshop_common_251a\n"
    ".Lshop_common_2532:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_274e\n"
    ".Lshop_common_2766:\n"
#endif
    "adds r5, r2, #0\n"
#if defined(REGION_JP)
    ".Lshop_common_2534:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2768:\n"
#endif
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
#if defined(REGION_JP)
    "beq .Lshop_common_2544\n"
    ".Lshop_common_253e:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2778\n"
    ".Lshop_common_2772:\n"
#endif
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
#if defined(REGION_JP)
    "bne .Lshop_common_253e\n"
    ".Lshop_common_2544:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bne .Lshop_common_2772\n"
    ".Lshop_common_2778:\n"
#endif
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Lshop_common_254c\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Lshop_common_2780\n"
#endif
    "bl free\n"
#if defined(REGION_JP)
    ".Lshop_common_254c:\n"
    "ldr r0, [sp, #0xd4]\n"
    "add r0, r8\n"
    "ldr r7, [sp, #0xd4]\n"
    "str r7, [r6]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_2780:\n"
    "ldr r0, [sp, #0xf4]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0xf4]\n"
    "str r1, [r6]\n"
#endif
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
#if defined(REGION_JP)
    ".Lshop_common_2558:\n"
    "add sp, #0xd8\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lshop_common_278c:\n"
    "add sp, #0xf8\n"
#endif
    "pop {r3, r4, r5}\n"
    "mov r8, r3\n"
    "mov sb, r4\n"
    "mov sl, r5\n"
    "pop {r4, r5, r6, r7}\n"
    "pop {r0}\n"
    "bx r0\n"
);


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
