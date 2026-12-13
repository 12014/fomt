#pragma implementation "ui_state.cc"
#include "obj_palette_collection.hh"
#include "gbaio.h"
#include "fomt_constants.hh"
#include "hardware_display_state.hh"
#include "hardware_input.hh"
#include "hardware_interrupt_guard.hh"
#include "hardware_sound.hh"
#include "thumb_register_scope.h"
#include "prelude.h"
#include "ui_state.hh"
#include "ui_graphics_sizes.hh"
#include "ui_text_window.hh"
#include "font.hh"
#include "font_draw.hh"
#include "resource_handle.hh"
#include "gbasvc.h"
#include <string.h>
#include <algorithm>
#include <new>

inline UiDmaTransferCommand::UiDmaTransferCommand(UiDmaTransferQueue & value) : queue(&value)
{
}

inline UiTextOutputUploadCommand::UiTextOutputUploadCommand(UiTextRowOutput * const & value) : output(value)
{
}


static inline void SetUiChoiceOutputPosition(UiTextRowOutput * object, u32 column, u32 row)
{
    u32 second_index = row;
    if (second_index > 2)
        second_index %= 3;
    object->cursor_row = second_index;

    u32 first_index = column;
    if (first_index > 27)
        first_index %= 28;
    object->cursor_column = first_index;
    object->pause_for_upload = 0;
}


static inline void AppendUiTextRowSprite(HardwareSpriteBufferState * buffer,
    HardwareSpriteOamSlot attributes, i32 const & x, u32 const & y, u32 palette)
{
    attributes.bits.y = y;
    HardwareSpriteHorizontalAttribute & horizontal = attributes.halfwords.horizontal;
    horizontal.x = x;
    attributes.bits.palette_bank = palette;
    u32 count = buffer->sprite_count;
    if (count < ARRAY_COUNT(buffer->sprites)) {
        HardwareSpriteOamSlot & destination = buffer->sprites[count];
        memcpy(&destination, &attributes, offsetof(HardwareSpriteOamRecord, affine_coefficient));
        buffer->sprite_count = count + 1;
    }
}


// These inline bodies must be visible to UiStatePayload. The original
// frontend emits their independent entries in reverse definition order.
#pragma interface "ui_state.cc"

inline UiTextTileCopyCommand::UiTextTileCopyCommand(u32 const * source, u32 * destination,
    u32 tile_count, bool alternate_nibbles)
    : HardwareLinkBase(), source(source), destination(destination), tile_count(tile_count),
      nibble_phase(0), alternate_nibbles(alternate_nibbles)
{
}

EC inline UiTextRow * func_080512D0(UiTextRowOutput const * object, u32 index)
{
    return object->rows[index].Get();
}

EC inline UiTextRow * func_080512C8(UiTextRowOutput const * object, u32 index)
{
    return object->rows[index].Get();
}

EC inline int GetUiTextOutputPhysicalRow(UiTextRowOutput const * object, int index)
{
    return GetUiTextPhysicalRow(object, index);
}

inline UiTextRowOutput::UiTextRowOutput(ObjPaletteCollectionEntry * palette,
    ObjTileCollection const & state)
    : palette(palette), cursor_column(0), cursor_row(0), top_row(0), pause_for_upload(0), upload_pending(0), page_has_text(0)
{
    for (int row = 0; row <= 2; ++row)
    {
        rows[row] = new UiTextRow;
        for (int column = 0; column <= 6; ++column)
        {
            UiTextRowEntry * entry = &GetUiTextEntry(*this, row, column);
            entry->state = state.Get(3);
            bool available = entry->state.HasHandle();
            if (available)
            {
                UiTextTileBuffer4x2 * const buffer = entry->pixels.Get();
                UiTextTileDimensions dimensions(4, 2);
                Clear2DGfxBuffer(dimensions.Pack(), buffer->tiles, 0);
                // Keep the successful allocation flag live across the buffer clear.
                available = true;
            }
            entry->changed = available;
        }
    }
    upload_pending = 1;
}

EC inline void UploadUiTextRows(UiTextRowOutput * object)
{
    UploadUiTextOutput(object);
}

inline void DrawUiTextRows(UiTextRowOutput * object, HardwareSpriteBufferState * sprites)
{
    i32 palette = GetObjPaletteBank(object->palette, object->palette->handle);
    if (palette >= 0) {
        for (int row = 0, y = 107; row <= 2; ++row, y += 17) {
            int index = row + object->top_row;
            if (index > 2) index -= 3;
            UiTextRow * line = object->rows[index].Get();
            for (int column = 0, x = 8; column <= 6; ++column, x += 32) {
                UiTextRowEntry & entry = line->Entry(column);
                HardwareSpriteOamSlot attributes = { { 0 } };
                attributes.bits.mosaic = 1;
                attributes.bits.shape = 1;
                attributes.bits.size = 2;
                if (entry.state.HasHandle())
                    attributes.bits.tile_index = GetObjTileIndex(&entry.state, entry.state.handle);
                else
                    attributes.bits.affine_mode = 2;
                AppendUiTextRowSprite(sprites, attributes, x, y, palette);
            }
        }
    }
}

EC inline void SetUiTextOutputCursor(UiTextRowOutput * object, u32 const arg_1,
    u32 const arg_2)
{
    SetUiChoiceOutputPosition(object, arg_1, arg_2);
}

EC inline u8 IsUiTextOutputUploadPending(UiTextRowOutput const * object)
{
    return object->upload_pending;
}

inline UiTextInputAdapter::UiTextInputAdapter(u32 const & pressed, u8 allow_resume)
    : pressed(pressed), allow_resume(allow_resume)
{
}

EC inline bool func_08050F4C(UiTextInputAdapter const * input)
{
    return HasUiTextAdvanceKeys(static_cast<u8>(input->pressed));
}

inline UiTextWindowSetupCommand::UiTextWindowSetupCommand(u32 screen, u32 tile, u32 background, u32 cursor)
    : HardwareLinkBase(), screen_block(screen), first_tile(tile),
      background_palette(background), cursor_palette(cursor)
{
}



UiStatePayload::UiStatePayload(u32 background, u32 screen, u32 palette_bank,
    u32 mode, ObjTileCollection const & shared, ObjPaletteCollection const & resources)
    : background(background), screen_block(screen), character_block(screen >> 3),
      first_tile((screen & 7) * 64 + 20), background_palette(palette_bank),
      mode(mode), state(0), window_animation_frame(0), allow_resume(1),
      palette(resources.Get()), background_state(shared.Get(2)),
      commands(), records(), records_command(records), output(&palette, shared),
      text(), output_command(&output),
      tile_copy(gUiSharedTiles,
          (BG_VRAM_TILES + character_block * (BG_CHAR_SIZE / TILE_SIZE_4BPP))[first_tile],
          gUiSharedTileByteCount / TILE_SIZE_4BPP, mode == 1),
      window(screen_block, first_tile, background_palette,
          palette.GetIndex()),
      choice_index(0), hand_cursor(gUiHandCursorArchive),
      choice_cursor(gDialogueChoiceCursorArchive),
      choice_handle(&choice_cursor, 0, 256), choice_state(shared.Get(7)),
      portrait_flags(), portrait(), portrait_palette(resources.Get()), nameplate_flags(),
      nameplate_tiles(), heart_indicator_visible(0),
      heart_indicator_archive(gUiHeartIndicatorArchive),
      heart_indicator_handle(&heart_indicator_archive, 0, 256),
      heart_indicator_palette(resources.Get()), low_flags()
{
}

UiStatePayload::~UiStatePayload()
{
}

// Hardware OAM attributes 0 and 1 form one word. Attribute 2 and the
// affine coefficient form the next word when preparing a slot.
struct UiSpriteWords {
    u32 y : 8;
    u32 affine_mode : 2;
    u32 object_mode : 2;
    u32 mosaic : 1;
    u32 color_mode : 1;
    u32 shape : 2;
    u32 x : 9;
    u32 affine_index_low : 3;
    u32 horizontal_flip : 1;
    u32 vertical_flip : 1;
    u32 size : 2;
    u32 tile_index : 10;
    u32 priority : 2;
    u32 palette_bank : 4;
    u32 affine_coefficient : 16;
};

struct UiSpritePositionHalfwords {
    u16 vertical;
    u16 x : 9;
    u16 affine_index_low : 3;
    u16 horizontal_flip : 1;
    u16 vertical_flip : 1;
    u16 size : 2;
};

struct UiSpriteHalfwords {
    u16 vertical;
    u16 x : 9;
    u16 affine_index_low : 3;
    u16 horizontal_flip : 1;
    u16 vertical_flip : 1;
    u16 size : 2;
    u16 tile_index : 10;
    u16 priority : 2;
    u16 palette_bank : 4;
} __attribute__((packed, aligned(2)));

struct UiSpriteWordPair {
    u32 position_and_mode;
    u32 tile_palette_and_matrix;
};

union UiSpriteAttributes {
    UiSpriteWordPair pair;
    UiSpriteWords fields;
    HardwareSpriteOamWords words;
    u64 packed;
};

// The display shadow receives a halfword copy. Byte storage keeps the
// two-byte temporary and the halfword write when agbcp expands the copy.
#pragma interface "ui_text_commands.hh"
struct UiDisplayHalfword {
    u8 bytes[2];

    UiDisplayHalfword & operator=(UiDisplayHalfword const & other)
    {
        *reinterpret_cast<u16 *>(this) = *reinterpret_cast<u16 const *>(&other);
        return *this;
    }
} __attribute__((packed, aligned(2)));
#pragma interface "ui_state.cc"

#define UI_DISPLAY_REGISTER(type, offset) \
    (*reinterpret_cast<type *>(reinterpret_cast<u8 *>(display) + (offset)))

#define WRITE_UI_DISPLAY_REGISTER(offset, value) \
    ({ \
        UiDisplayHalfword temporary; \
        *reinterpret_cast<u16 *>(&temporary) = (value); \
        UI_DISPLAY_REGISTER(UiDisplayHalfword, offset) = temporary; \
    })

#define WRITE_UI_DISPLAY_HALFWORD(address, value) \
    ({ \
        UiDisplayHalfword temporary; \
        *reinterpret_cast<u16 *>(&temporary) = (value); \
        *reinterpret_cast<UiDisplayHalfword *>(address) = temporary; \
    })

static inline UiDmaTransferQueue * SetUiTransfer(UiDmaTransferQueue * queue,
    DmaTransferDescriptor * transfer, void const * source, u32 destination, u32 bytes)
{
    transfer->SetCopy(source, reinterpret_cast<void *>(destination), bytes);
    return queue;
}

#define APPEND_UI_TILE_DMA(source, destination, bytes) \
    ({ \
        DmaTransferDescriptor transfer; \
        UiDmaTransferQueue * queue = SetUiTransfer(&this->records, &transfer, source, destination, bytes); \
        u32 count = queue->count; \
        DmaTransferDescriptor const * copy = &transfer; \
        if (count < ARRAY_COUNT(queue->storage)) { \
            DmaTransferDescriptor * slot = queue->storage + count; \
            if (slot) \
                *slot = *copy; \
            ++queue->count; \
        } \
    })

// The palette path retains the queue's count receiver in the native register.
#define APPEND_UI_PALETTE_DMA(source, destination, bytes) \
    ({ \
        DmaTransferDescriptor transfer; \
        UiDmaTransferQueue * queue = SetUiTransfer(&this->records, &transfer, source, destination, bytes); \
        u32 count = queue->count; \
        DmaTransferDescriptor const * copy = &transfer; \
        if (count < ARRAY_COUNT(queue->storage)) { \
            DmaTransferDescriptor * slot; \
            do { \
                slot = queue->storage + count; \
            } while (0); \
            if (slot) \
                *slot = *copy; \
            ++this->records.count; \
        } \
    })

static inline i32 ReadUiPhase(UiTextStream const & text)
{
    return static_cast<i32>(text.phase);
}

static inline u8 * UiDisplayRegisterAddress(u8 * registers, u32 offset)
{
    return registers + offset;
}

static inline bool HasUiHandle(u32 handle)
{
    return static_cast<i32>((0u - handle) | handle) < 0;
}
static inline bool HasUiTileAllocation(ObjTileCollectionEntry const * entry)
{
    return HasUiHandle(entry->handle);
}
static inline bool HasUiPaletteAllocation(ObjPaletteCollectionEntry const * entry)
{
    return HasUiHandle(entry->handle);
}

enum UiWindowPhase
{
    UI_WINDOW_HIDDEN,
    UI_WINDOW_OPENING,
    UI_WINDOW_CLOSING,
    UI_WINDOW_READY,
    UI_WINDOW_PRINTING,
    UI_WINDOW_WAITING,
    UI_WINDOW_CHOICES,
};

enum UiWindowSound
{
    UI_SOUND_OPEN = 1 << 0,
    UI_SOUND_TEXT = 1 << 2,
    UI_SOUND_WAIT = 1 << 3,
    UI_SOUND_MOVE_CHOICE = 1 << 4,
    UI_SOUND_CONFIRM_CHOICE = 1 << 5,
};

enum
{
    UI_WINDOW_ANIMATION_FRAMES = 9,
    UI_WINDOW_ENABLE_BITS = (1 << 13) | (1 << 14),
    UI_WINDOW_ALL_LAYERS = 0x3F,
    UI_WINDOW_BLEND_ENABLE = (1 << 5) | (1 << 13),
    UI_PORTRAIT_TILE_BYTES = 96 * TILE_SIZE_4BPP,
    UI_NAMEPLATE_FIRST_TILE = 96,
    UI_HEART_FIRST_TILE = 120,
    UI_PANEL_TILE_BYTES = 8 * TILE_SIZE_4BPP,
};

// This ABI returns the packed position in one word. Use its row and column bits
// directly so the old frontend does not materialize a separate return object.
extern "C" u32 ReadPackedUiChoiceLayoutPosition(u32 layout, u32 selection)
    asm("GetUiChoiceLayoutPosition");

i32 UiStatePayload::Update(HardwareInputState * keys, HardwareSpriteBufferState * sprites,
    HardwareDisplayState * display, HardwareLinkedList * queue,
    HardwareInterruptList * events, HardwareMusicPlayerSlot * sound)
{
    UiSpriteAttributes row_template;
    u16 pressed = keys->pressed;
    u16 repeated = keys->repeated;
    UiTextInputAdapter text_input(pressed, allow_resume);

    switch (state)
    {
    case UI_WINDOW_HIDDEN:
    case UI_WINDOW_READY:
        break;
    case UI_WINDOW_OPENING:
        if (window_animation_frame >= UI_WINDOW_ANIMATION_FRAMES) {
            switch (ReadUiPhase(text)) {
            case 0:
                state = UI_WINDOW_READY;
                break;
            case 1:
                state = UI_WINDOW_PRINTING;
                break;
            case 2:
                state = UI_WINDOW_WAITING;
                break;
            }
        } else {
            ++window_animation_frame;
            if (window.IsLinked() && ({ u32 flags = low_flags.low; flags & UI_SOUND_OPEN; })
                && sound && !sound->IsUnpaused())
                sound->Start(AUDIO_SFX_KAPPA_SURPRISE);
        }
        break;
    case UI_WINDOW_CLOSING:
        if (!window_animation_frame)
            state = UI_WINDOW_HIDDEN;
        else
            --window_animation_frame;
        break;
    case UI_WINDOW_PRINTING:
    case UI_WINDOW_WAITING: {
        i32 text_phase = ::UpdateUiTextStream(&text, &output, &text_input);
        switch (text_phase) {
        case 0:
            state = UI_WINDOW_READY;
            break;
        case 1:
            state = UI_WINDOW_PRINTING;
            break;
        case 2:
            if (state != UI_WINDOW_WAITING) {
                ::InitializeIndexedResourceHandle(&choice_handle, &choice_cursor, 0);
                state = UI_WINDOW_WAITING;
            }
            break;
        }
        if (output.page_has_text) {
            if (({ u32 flags = low_flags.low; flags & UI_SOUND_TEXT; }) && sound)
                sound->StartIfChangedOrPaused(AUDIO_SEQUENCE_201);
            output.page_has_text = 0;
        }
        break;
    }
    case UI_WINDOW_CHOICES: {
        UiTextRowOutput * text_output = &output;
        // Preserve the row output base across the pending-upload byte read.
        asm("" : "+l"(text_output));
        if (!text_output->upload_pending) {
            if (pressed & A_BUTTON) {
                state = UI_WINDOW_READY;
                if (({ u32 flags = low_flags.low; flags & UI_SOUND_CONFIRM_CHOICE; }) && sound)
                    sound->Start(AUDIO_SFX_MENU_CONFIRM);
            } else {
                u32 down = (static_cast<u32>(repeated) << 24) >> 31;
                u32 up = (static_cast<u32>(repeated) << 25) >> 31;
                u32 left = (static_cast<u32>(repeated) << 26) >> 31;
                u32 right = (static_cast<u32>(repeated) << 27) >> 31;
                if ((down ^ up) != (left ^ right)) {
                    u32 old_choice = choice_index;
                    UiChoiceKeyState choice_keys = { repeated };
                    u32 new_choice = ::MoveUiChoiceSelection(choice_layout, old_choice, choice_keys);
                    choice_index = new_choice;
                    if (new_choice != old_choice
                        && ({ u32 flags = low_flags.low; flags & UI_SOUND_MOVE_CHOICE; }) && sound)
                        sound->Start(AUDIO_SFX_MENU_CURSOR);
                }
            }
        }
        break;
    }
    }

    {
        HardwareLinkedList * pending = &commands;
        u32 empty = pending->first == &pending->sentinel;
        // Keep the sentinel comparison as a separate boolean before the splice.
        asm("" : "+l"(empty));
        if (!empty)
            queue->Splice(pending);
    }

    if (state != UI_WINDOW_HIDDEN) {
        if (state == UI_WINDOW_CHOICES || (state == UI_WINDOW_WAITING && allow_resume)) {
            IndexedResourceHandle * handle = &choice_handle;
            IndexedResourceUpdateResult update = ::UpdateIndexedResourceHandle(handle);
            IndexedResourceGroupResult frame = handle->GetGroupData();

            if (update.flags.group_changed) {
                void const * pixels = frame.tiles.GetData();
                u32 tile = background_state.GetTileIndex();
                APPEND_UI_TILE_DMA(pixels, OBJ_VRAM0 + tile * TILE_SIZE_4BPP, frame.tiles.GetByteCount());
            }

            UiSpriteAttributes cursor;
            cursor.packed = *reinterpret_cast<u64 const *>(frame.sprites.data);
            if (state == UI_WINDOW_CHOICES) {
                u32 position = ReadPackedUiChoiceLayoutPosition(choice_layout, choice_index);
                u32 y = cursor.fields.y + 115;
                cursor.fields.y = y + ((position << 30) >> 30) * 17;
                {
                    u32 x = cursor.fields.x + 8;
                    x += ((position << 25) >> 27) << 3;
                    cursor.fields.x = x;
                }
            } else {
                cursor.fields.x = cursor.fields.x + 236;
                cursor.fields.y = cursor.fields.y + 160;
                if (!update.flags.entry_advanced && update.flags.group_changed
                    && ({ u32 flags = low_flags.low; flags & UI_SOUND_WAIT; }) && sound)
                    sound->Start(AUDIO_SEQUENCE_202);
            }
            cursor.fields.palette_bank = static_cast<u16>(palette.GetIndex());
            cursor.fields.tile_index = (background_state.GetTileIndex() << 22) >> 22;
            cursor.fields.mosaic = 1;
            {
                u32 count = sprites->sprite_count;
                if (count < ARRAY_COUNT(sprites->sprites)) {
                    HardwareSpriteOamSlot & slot = sprites->sprites[count];
                    memcpy(&slot, &cursor, offsetof(HardwareSpriteOamRecord, affine_coefficient));
                    sprites->sprite_count = count + 1;
                }
            }
            // Keep the reused row template stack slot allocated in the cursor block.
            asm("" : "=m"(row_template));
        }

        u16 horizontal_scroll = 0;
        u32 layer = background;
        display->registers.control.dispcnt |= (DISPCNT_BG0_ON << layer) | UI_WINDOW_ENABLE_BITS;
        {
            u32 control_offset = layer * 2;
            u32 scroll_offset = layer * 4;
            UiDisplayHalfword * background_control = reinterpret_cast<UiDisplayHalfword *>(
                UiDisplayRegisterAddress(reinterpret_cast<u8 *>(display),
                    control_offset + offsetof(HardwareDisplayRegisters, background_control)));
            WRITE_UI_DISPLAY_HALFWORD(background_control, (({
                u32 flags = *reinterpret_cast<u16 *>(background_control);
                flags & 0x73;
            }) | (BGCNT_SCREENBASE(screen_block) | character_block * 4)));
            WRITE_UI_DISPLAY_HALFWORD(UiDisplayRegisterAddress(reinterpret_cast<u8 *>(display),
                scroll_offset + offsetof(HardwareDisplayRegisters, background_scroll[0][0])), horizontal_scroll);
            WRITE_UI_DISPLAY_HALFWORD(UiDisplayRegisterAddress(reinterpret_cast<u8 *>(display),
                scroll_offset + offsetof(HardwareDisplayRegisters, background_scroll[0][1])), 0xFFB0);
        }
        WRITE_UI_DISPLAY_REGISTER(offsetof(HardwareDisplayRegisters, window_inside), UI_WINDOW_ALL_LAYERS);
        WRITE_UI_DISPLAY_REGISTER(offsetof(HardwareDisplayRegisters, window_outside), UI_WINDOW_ALL_LAYERS & ~(1 << layer));

        u32 progress = window_animation_frame;
        if (progress >= UI_WINDOW_ANIMATION_FRAMES) {
            {
                UiTextRowOutput * text_output = &output;
                ObjPaletteCollectionEntry * text_palette = text_output->palette;
                i32 palette_bank = ::GetObjPaletteBank(text_palette, text_palette->handle);
                if (palette_bank >= 0) {
                    UiSpriteAttributes sprite;
                    i32 row, column, physical_row, x, screen_y, next_row, palette_bits, next_y, sprite_y;
                    u32 handle;
                    u32 count, mosaic;
                    u8 * row_storage, * sprite_bytes;
                    row = 0;
                    screen_y = 107;
                    do {
                        palette_bits = palette_bank << 4;
                        physical_row = row + text_output->top_row;
                        if (physical_row > 2)
                            physical_row -= 3;
                        row_storage = reinterpret_cast<u8 *>(text_output->rows[physical_row].Get());
                        x = 8;
                        next_row = row + 1;
                        next_y = screen_y + 17;
                        sprite_y = next_y;
                        sprite_bytes = reinterpret_cast<u8 *>(&sprite);
                        {
                            u8 * tile_allocation = row_storage + offsetof(UiTextRowEntry, state);
                            UiTextRowEntry * entry = reinterpret_cast<UiTextRowEntry *>(row_storage);
                            column = 6;
                            do {
                                row_template.packed = 0;
                                mosaic = 0x1000;
                                row_template.pair.position_and_mode =
                                    ((((row_template.pair.position_and_mode | mosaic) & 0xFFFF3FFF) | 0x4000)
                                    & 0x3FFFFFFF) | 0x80000000;
                                handle = entry->state.handle;
                                if (static_cast<i32>((0u - handle) | handle) < 0) {
                                    u32 tile = (::GetObjTileIndex(tile_allocation, handle) << 22) >> 22;
                                    u32 field_mask = 0xFFFFFC00;
                                    row_template.pair.tile_palette_and_matrix =
                                        (row_template.pair.tile_palette_and_matrix & field_mask) | tile;
                                } else {
                                    u32 field_mask = 0xFFFFFCFF;
                                    field_mask &= row_template.pair.position_and_mode;
                                    row_template.pair.position_and_mode = field_mask | 0x200;
                                }
                                sprite.packed = row_template.packed;
                                {
                                    u32 y, field_mask;
                                    sprite_y = screen_y;
                                    y = static_cast<u8>(sprite_y);
                                    field_mask = 0xFFFFFF00;
                                    sprite.pair.position_and_mode =
                                        (sprite.pair.position_and_mode & field_mask) | y;
                                }
                                reinterpret_cast<UiSpritePositionHalfwords *>(sprite_bytes)->x = x;
                                sprite_bytes[5] = (sprite_bytes[5] & 15) | palette_bits;
                                count = sprites->sprite_count;
                                if (count < ARRAY_COUNT(sprites->sprites)) {
                                    HardwareSpriteOamSlot & slot = sprites->sprites[count];
                                    memcpy(&slot, &sprite, offsetof(HardwareSpriteOamRecord, affine_coefficient));
                                    sprites->sprite_count = count + 1;
                                }

                                tile_allocation += sizeof(UiTextRowEntry);
                                ++entry;
                                --column;
                                x += 32;
                            } while (column >= 0);
                        }
                        row = next_row;
                        // Preserve the row position's register across the inner loop.
                        do {
                            screen_y = next_y;
                        } while (0);
                        sprite_y = 0;
                    } while (row <= 2);
                }
            }

            queue->Append(&output_command);
            WRITE_UI_DISPLAY_REGISTER(offsetof(HardwareDisplayRegisters, window_horizontal[0]), 0x00F0);
            WRITE_UI_DISPLAY_REGISTER(offsetof(HardwareDisplayRegisters, window_vertical[0]), 0x68A0);

            if ((static_cast<u32>(*reinterpret_cast<u8 const *>(&portrait_flags)) << 31)
                && HasUiTileAllocation(&choice_state) && HasUiPaletteAllocation(&portrait_palette)) {
                if (heart_indicator_visible && HasUiPaletteAllocation(&heart_indicator_palette)) {
                    IndexedResourceHandle * handle = &heart_indicator_handle;
                    IndexedResourceUpdateResult update = ::UpdateIndexedResourceHandle(handle);
                    IndexedResourceGroupResult frame = handle->GetGroupData();
                    if (update.flags.group_changed) {
                        IndexedResourceTileRange const * tiles = &frame.tiles;
                        void const * pixels = tiles->data;
                        u32 bytes = tiles->GetByteCount();
                        if (bytes > UI_PANEL_TILE_BYTES)
                            bytes = UI_PANEL_TILE_BYTES;
                        u32 tile = choice_state.GetTileIndex();
                        APPEND_UI_TILE_DMA(pixels, OBJ_VRAM0 + UI_HEART_FIRST_TILE * TILE_SIZE_4BPP
                            + tile * TILE_SIZE_4BPP, bytes);

                        IndexedResourcePaletteRange const * palettes = &frame.palettes;
                        void const * colors = palettes->data;
                        bytes = palettes->GetByteCount();
                        if (bytes > PLTT_SIZE_4BPP)
                            bytes = PLTT_SIZE_4BPP;
                        i32 bank = heart_indicator_palette.GetIndex();
                        APPEND_UI_PALETTE_DMA(colors, OBJ_PLTT + bank * PLTT_SIZE_4BPP, bytes);
                    }
                    IndexedResourceSpriteParameters placement;
                    placement.x = 52;
                    placement.y = 92;
                    placement.tile_offset = choice_state.GetTileIndex() + UI_HEART_FIRST_TILE;
                    placement.palette_offset = heart_indicator_palette.GetIndex();
                    placement.mosaic = 1;
                    ::DrawIndexedResourceSprites(sprites, frame.sprites.Data(), frame.sprites.Count(), &placement);
                }

                IndexedResourceGroupResult frame = portrait.Get();
                if (static_cast<i32>(static_cast<u32>(*reinterpret_cast<u8 const *>(&portrait_flags)) << 30) < 0) {
                    IndexedResourceTileRange const * tiles = &frame.tiles;
                    void const * pixels = tiles->data;
                    u32 bytes = tiles->GetByteCount();
                    if (bytes > UI_PORTRAIT_TILE_BYTES)
                        bytes = UI_PORTRAIT_TILE_BYTES;
                    u32 tile = choice_state.GetTileIndex();
                    APPEND_UI_TILE_DMA(pixels, OBJ_VRAM0 + tile * TILE_SIZE_4BPP, bytes);

                    IndexedResourcePaletteRange const * palettes = &frame.palettes;
                    void const * colors = palettes->data;
                    bytes = palettes->GetByteCount();
                    if (bytes > PLTT_SIZE_4BPP)
                        bytes = PLTT_SIZE_4BPP;
                    i32 bank = portrait_palette.GetIndex();
                    APPEND_UI_PALETTE_DMA(colors, OBJ_PLTT + bank * PLTT_SIZE_4BPP, bytes);
                    portrait_flags.changed = false;
                }
                IndexedResourceSpriteParameters placement;
                placement.x = 40;
                placement.y = 104;
                placement.tile_offset = choice_state.GetTileIndex();
                placement.palette_offset = portrait_palette.GetIndex();
                placement.mosaic = 1;
                ::DrawIndexedResourceSprites(sprites, frame.sprites.Data(), frame.sprites.Count(), &placement);
            }

            u32 nameplate_status = *reinterpret_cast<u8 const *>(&nameplate_flags);
            if ((nameplate_status << 31) && HasUiTileAllocation(&choice_state)) {
                UI_DISPLAY_REGISTER(u16, offsetof(HardwareDisplayRegisters, window_inside)) |= UI_WINDOW_ALL_LAYERS << 8;
                UI_DISPLAY_REGISTER(u16, offsetof(HardwareDisplayRegisters, window_outside)) |=
                    (UI_WINDOW_ALL_LAYERS & ~(1 << background)) << 8;
                WRITE_UI_DISPLAY_REGISTER(offsetof(HardwareDisplayRegisters, window_horizontal[1]), 0x80F0);
                WRITE_UI_DISPLAY_REGISTER(offsetof(HardwareDisplayRegisters, window_vertical[1]), 0x5068);

                if (static_cast<i32>(nameplate_status << 30) < 0) {
                    u32 tile = choice_state.GetTileIndex();
                    u32 index = 0;
                    UiDmaTransferQueue * transfer_queue = &records;
                    u32 destination = OBJ_VRAM0 + UI_NAMEPLATE_FIRST_TILE * TILE_SIZE_4BPP + tile * TILE_SIZE_4BPP;
                    do {
                        DmaTransferDescriptor copy;
                        SetUiTransfer(&records, &copy, nameplate_tiles[index].tiles, destination, UI_PANEL_TILE_BYTES);
                        if (records.count < ARRAY_COUNT(records.storage)) {
                            DmaTransferDescriptor * slot;
                            // Keep the nameplate copy slot in the native Thumb register.
                            THUMB_REGISTER_SCOPE(5, slot = transfer_queue->storage + records.count;);
                            if (slot)
                                *slot = copy;
                            ++records.count;
                        }
                        destination += UI_PANEL_TILE_BYTES;
                        ++index;
                    } while (index < UI_NAMEPLATE_TILE_BUFFER_COUNT);
                    nameplate_flags.changed = false;
                }

                {
                    UiSpriteAttributes sprite;
                    sprite.packed = 0;
                    sprite.fields.y = 84;
                    sprite.fields.x = 136;
                    sprite.fields.shape = ST_OAM_H_RECTANGLE;
                    sprite.fields.size = ST_OAM_SIZE_2;
                    sprite.fields.tile_index = ((choice_state.GetTileIndex() + UI_NAMEPLATE_FIRST_TILE) << 22) >> 22;
                    sprite.fields.palette_bank = static_cast<u16>(palette.GetIndex());
                    sprite.fields.mosaic = 1;
                    u32 index;
                    UiSpriteHalfwords * attributes;
                    for (index = 0, attributes = reinterpret_cast<UiSpriteHalfwords *>(&sprite);
                        index < UI_NAMEPLATE_TILE_BUFFER_COUNT; ++index) {
                        u32 count = sprites->sprite_count;
                        if (count < ARRAY_COUNT(sprites->sprites)) {
                            HardwareSpriteOamWords & slot = sprites->sprites[count].words;
                            slot.position_and_mode = sprite.words.position_and_mode;
                            slot.tile_palette = sprite.words.tile_palette;
                            sprites->sprite_count = count + 1;
                        }
                        attributes->x += 32;
                        attributes->tile_index += 8;
                    }
                }
            } else {
                WRITE_UI_DISPLAY_REGISTER(offsetof(HardwareDisplayRegisters, window_horizontal[1]), 0xF0F0);
                WRITE_UI_DISPLAY_REGISTER(offsetof(HardwareDisplayRegisters, window_vertical[1]), 0xA0A0);
            }
        } else {
            i32 height = progress * 56 / UI_WINDOW_ANIMATION_FRAMES;
            i32 y = 132 - height / 2;
            i32 width = progress * 240 / UI_WINDOW_ANIMATION_FRAMES;
            i32 x = 120 - width / 2;
            WRITE_UI_DISPLAY_REGISTER(offsetof(HardwareDisplayRegisters, window_horizontal[0]), (x << 8) | (x + width));
            WRITE_UI_DISPLAY_REGISTER(offsetof(HardwareDisplayRegisters, window_vertical[0]), (y << 8) | (y + height));
            WRITE_UI_DISPLAY_REGISTER(offsetof(HardwareDisplayRegisters, window_horizontal[1]), 0xF0F0);
            WRITE_UI_DISPLAY_REGISTER(offsetof(HardwareDisplayRegisters, window_vertical[1]), 0xA0A0);
        }

        if (mode == 2) {
            UI_DISPLAY_REGISTER(u16, offsetof(HardwareDisplayRegisters, window_inside)) |= UI_WINDOW_BLEND_ENABLE;
            u32 blend = (1 << background) | (BLDCNT_TGT1_ALL << 8) | (1 << 6) | (8 << 16) | (8 << 24);
            memcpy(&display->registers.blend_control, &blend, sizeof(blend));
        } else if (mode == 1 && tile_copy.IsLinked() == 0) {
            events->Append(&tile_copy);
        }
        queue->Append(&records_command);
    } else {
        u32 layer = background;
        display->registers.control.dispcnt &= ~((DISPCNT_BG0_ON << layer) | UI_WINDOW_ENABLE_BITS);
        if (mode == 1 && tile_copy.IsLinked())
            events->Remove(&tile_copy);
    }
    return state;
}

#undef APPEND_UI_PALETTE_DMA
#undef APPEND_UI_TILE_DMA
#undef WRITE_UI_DISPLAY_HALFWORD
#undef WRITE_UI_DISPLAY_REGISTER
#undef UI_DISPLAY_REGISTER

void UiStatePayload::Open()
{
    if (state == 0) {
        output.NextPage();
        if (mode != 1)
            commands.HardwareLinkedList::Append(&tile_copy);
        commands.HardwareLinkedList::Append(&window);
        window_animation_frame = 0;
    }
    if (state < 0)
        return;
    if (state > 2)
        return;
    state = 1;
}

void UiStatePayload::OpenImmediately()
{
    Open();
    state = 3;
    window_animation_frame = 9;
}

extern "C" void BeginUiWindowClose(UiStatePayload * payload)
{
    if (payload->state != 0)
    {
        payload->state = 2;
    }
}

extern "C" void CloseUiWindowPayloadImmediately(UiStatePayload * payload)
{
    if (payload->state != 0)
    {
        payload->state = 0;
    }
}

void UiStatePayload::SetText(char const * message, u16 speed,
    ScriptTextVariableStore * variables)
{
    if (state >= 0) {
        if (state <= 2)
            OpenImmediately();
        else if (state <= 6)
            output.NextPage();
    }
    SetUiTextStreamText(&text, message, variables);
    SetUiTextStreamSpeed(&text, speed);
    state = 4;
}

void UiStatePayload::SetChoices(char const * first, char const * second,
    char const * third, char const * fourth, char const * fifth, char const * sixth,
    ScriptTextVariableStore * variables)
{
    if (state >= 0) {
        if (state <= 2)
            OpenImmediately();
        else if (state <= 6)
            output.NextPage();
    }
    // Layouts 0..4 hold two through six choices. Four or more use two columns
    // and the shorter encoded-byte limit. Missing inner slots stay selectable.
    int layout = 4;
    u32 limit = 12;
    if (sixth == nullptr) {
        layout = 3;
        if (fifth == nullptr) {
            layout = 2;
            if (fourth == nullptr) {
                limit = 26;
                layout = 0;
                if (third != nullptr)
                    ++layout;
            }
        }
    }
    switch (layout) {
    default: layout = 0;
    case 4:
        if (sixth == nullptr || strlen(sixth) > limit)
            sixth = &gUiTextLayoutPositionTable.empty_string;
        // Fall through to validate every earlier optional slot.
    case 3:
        if (fifth == nullptr || strlen(fifth) > limit)
            fifth = &gUiTextLayoutPositionTable.empty_string;
    case 2:
        if (fourth == nullptr || strlen(fourth) > limit)
            fourth = &gUiTextLayoutPositionTable.empty_string;
    case 1:
        if (third == nullptr || strlen(third) > limit)
            third = &gUiTextLayoutPositionTable.empty_string;
    case 0:
        break;
    }
    if (second == nullptr || strlen(second) > limit)
        second = &gUiTextLayoutPositionTable.empty_string;
    if (first == nullptr || strlen(first) > limit)
        first = &gUiTextLayoutPositionTable.empty_string;
    switch (layout) {
    case 4:
        RenderUiChoiceLabel(this, GetUiChoiceLayoutPosition(layout, 6), sixth, variables);
    case 3:
        RenderUiChoiceLabel(this, GetUiChoiceLayoutPosition(layout, 5), fifth, variables);
    case 2:
        RenderUiChoiceLabel(this, GetUiChoiceLayoutPosition(layout, 4), fourth, variables);
    case 1:
        RenderUiChoiceLabel(this, GetUiChoiceLayoutPosition(layout, 3), third, variables);
    case 0:
        RenderUiChoiceLabel(this, GetUiChoiceLayoutPosition(layout, 2), second, variables);
        RenderUiChoiceLabel(this, GetUiChoiceLayoutPosition(layout, 1), first, variables);
        break;
    default:
        layout = 0;
    }
    choice_layout = layout;
    choice_index = 1;
    state = 6;
    InitializeIndexedResourceHandle(&choice_handle,
        &hand_cursor, 0);
}

void UiStatePayload::SetPromptChoices(char const * prompt, char const * first,
    char const * second, char const * third, char const * fourth,
    ScriptTextVariableStore * variables)
{
    if (prompt == nullptr || strlen(prompt) > 28)
        prompt = &gUiTextLayoutPositionTable.empty_string;
    // Layouts 5..7 reserve the first row for the prompt and hold 2..4 choices.
    int layout = 7;
    u32 limit = 12;
    if (fourth == nullptr) {
        layout = 6;
        if (third == nullptr) {
            limit = 26;
            layout = 5;
        }
    }
    switch (layout) {
    default: layout = 5;
    case 7:
        if (fourth == nullptr || strlen(fourth) > limit)
            fourth = &gUiTextLayoutPositionTable.empty_string;
    case 6:
        if (third == nullptr || strlen(third) > limit)
            third = &gUiTextLayoutPositionTable.empty_string;
    case 5:
        break;
    }
    if (second == nullptr || strlen(second) > limit)
        second = &gUiTextLayoutPositionTable.empty_string;
    if (first == nullptr || strlen(first) > limit)
        first = &gUiTextLayoutPositionTable.empty_string;
    output.NextPage();
    UiTextLayoutPosition prompt_position = {0, 0, 0};
    RenderUiChoiceLabel(this, prompt_position, prompt, variables);
    switch (layout) {
    case 7:
        RenderUiChoiceLabel(this, GetUiChoiceLayoutPosition(layout, 4), fourth, variables);
    case 6:
        RenderUiChoiceLabel(this, GetUiChoiceLayoutPosition(layout, 3), third, variables);
    case 5:
        RenderUiChoiceLabel(this, GetUiChoiceLayoutPosition(layout, 2), second, variables);
        RenderUiChoiceLabel(this, GetUiChoiceLayoutPosition(layout, 1), first, variables);
        break;
    default:
        layout = 5;
    }
    choice_layout = layout;
    choice_index = 1;
    state = 6;
    InitializeIndexedResourceHandle(&choice_handle,
        &hand_cursor, 0);
}

UiTextLayoutPosition GetUiChoiceLayoutPosition(u32 layout, u32 selection)
{
    if (layout >= UI_TEXT_LAYOUT_VARIANT_COUNT)
        layout = 0;
    if (selection - 1 >= UI_TEXT_LAYOUT_SLOT_COUNT)
        selection = 1;
    return gUiTextLayoutPositionTable.positions[layout][selection - 1];
}

void RenderUiChoiceLabel(UiStatePayload * payload, UiTextLayoutPosition const & position,
    char const * text, ScriptTextVariableStore * variables)
{
    SetUiChoiceOutputPosition(&payload->output, position.column, position.row);
    SetUiTextStreamText(&payload->text, text, variables);
    u32 phase;
    do {
        UiTextInput input;
        phase = UpdateUiTextStream(&payload->text, &payload->output, &input);
    } while (phase == 1);
}

i32 MoveUiChoiceSelection(u32 layout, i32 selection, UiChoiceKeyState keys)
{
    switch (layout) {
    case 0:
    case 5:
        if (keys.value & (UiChoiceKeyState::UP | UiChoiceKeyState::DOWN)) {
            switch (selection) {
            case 1: return 2;
            case 2: return 1;
            }
        } else if (keys.value & (UiChoiceKeyState::LEFT | UiChoiceKeyState::RIGHT)) {
            return selection;
        }
        break;
    case 1:
        if (keys.value & UiChoiceKeyState::DOWN) {
            switch (selection) {
            case 1: return 2;
            case 2: return 3;
            case 3: return 1;
            }
        } else if (keys.value & UiChoiceKeyState::UP) {
            switch (selection) {
            case 1: return 3;
            case 2: return 1;
            case 3: return 2;
            }
        } else if (keys.value & (UiChoiceKeyState::LEFT | UiChoiceKeyState::RIGHT)) {
            return selection;
        }
        break;
    case 6:
        if (keys.value & UiChoiceKeyState::DOWN) {
            switch (selection) {
            case 1: return 2;
            case 2: return 1;
            case 3: return 2;
            }
        } else if (keys.value & UiChoiceKeyState::UP) {
            switch (selection) {
            case 1: return 2;
            case 2: return 1;
            case 3: return 2;
            }
        } else if (keys.value & (UiChoiceKeyState::LEFT | UiChoiceKeyState::RIGHT)) {
            switch (selection) {
            case 1: return 3;
            case 2: return 3;
            case 3: return 1;
            }
        }
        break;
    case 2:
    case 7:
        if (keys.value & UiChoiceKeyState::DOWN) {
            switch (selection) {
            case 1: return 2;
            case 2: return 1;
            case 3: return 4;
            case 4: return 3;
            }
        } else if (keys.value & UiChoiceKeyState::UP) {
            switch (selection) {
            case 1: return 2;
            case 2: return 1;
            case 3: return 4;
            case 4: return 3;
            }
        } else if (keys.value & (UiChoiceKeyState::LEFT | UiChoiceKeyState::RIGHT)) {
            switch (selection) {
            case 1: return 3;
            case 2: return 4;
            case 3: return 1;
            case 4: return 2;
            }
        }
        break;
    case 3:
        if (keys.value & UiChoiceKeyState::DOWN) {
            switch (selection) {
            case 1: return 2;
            case 2: return 3;
            case 3: return 1;
            case 4: return 5;
            case 5: return 4;
            }
        } else if (keys.value & UiChoiceKeyState::UP) {
            switch (selection) {
            case 1: return 3;
            case 2: return 1;
            case 3: return 2;
            case 4: return 5;
            case 5: return 4;
            }
        } else if (keys.value & (UiChoiceKeyState::LEFT | UiChoiceKeyState::RIGHT)) {
            switch (selection) {
            case 1: return 4;
            case 2: return 5;
            case 3: return 5;
            case 4: return 1;
            case 5: return 2;
            }
        }
        break;
    case 4:
        if (keys.value & UiChoiceKeyState::DOWN) {
            switch (selection) {
            case 1: return 2;
            case 2: return 3;
            case 3: return 1;
            case 4: return 5;
            case 5: return 6;
            case 6: return 4;
            }
        } else if (keys.value & UiChoiceKeyState::UP) {
            switch (selection) {
            case 1: return 3;
            case 2: return 1;
            case 3: return 2;
            case 4: return 6;
            case 5: return 4;
            case 6: return 5;
            }
        } else if (keys.value & (UiChoiceKeyState::LEFT | UiChoiceKeyState::RIGHT)) {
            switch (selection) {
            case 1: return 4;
            case 2: return 5;
            case 3: return 6;
            case 4: return 1;
            case 5: return 2;
            case 6: return 3;
            }
        }
        break;
    }
    return 1;
}

void UiStatePayload::ShowPortrait(u32 index)
{
    // This yields zero after agbcp lowers the original unsigned range check.
    u32 const first = (index % 2u) / 2u;
    if (index < first || index >= GetUiPortraitCount()) {
        HideUiPortrait(this);
        return;
    }
    if (portrait_flags.active) {
        if (portrait_id == index)
            return;
    } else {
        portrait_flags.active = true;
    }
    portrait.Set(index);
    portrait_id = index;
    portrait_flags.changed = true;
}

extern "C" void HideUiPortrait(UiStatePayload * payload)
{
    payload->portrait_flags.active = 0;
}

void SetUiNameplateText(UiStatePayload * payload, char const * text)
{
    u32 remaining = text != nullptr ? strlen(text) : 0;
    if (remaining - 1 > UI_NAMEPLATE_TEXT_MAX_BYTES - 1) {
        HideUiNameplate(payload);
        return;
    }
    char const * cursor = text;
    for (u32 index = 0; index < UI_NAMEPLATE_TILE_BUFFER_COUNT; ++index) {
        UiTextTileBuffer4x2 * buffer = payload->nameplate_tiles + index;
        UiTextTileDimensions clear_size(4, 2);
        Clear2DGfxBuffer(clear_size.Pack(), buffer->tiles, 0);
        if (remaining != 0) {
            char part[UI_NAMEPLATE_CHUNK_BYTE_COUNT + 1];
            char * output = part;
            do {
                *output++ = *cursor++;
                --remaining;
            } while (remaining != 0 && output != part + UI_NAMEPLATE_CHUNK_BYTE_COUNT);
            *output = '\0';
            UiTextTileDimensions draw_size(4, 2);
            DrawStringTo2DGfxBuffer(draw_size.Pack(), buffer->tiles, 0, 0, part);
        }
    }
    payload->nameplate_flags.active = 1;
    payload->nameplate_flags.changed = 1;
}

extern "C" void HideUiNameplate(UiStatePayload * payload)
{
    payload->nameplate_flags.active = 0;
}

void UiStatePayload::ShowHeartIndicator(u32 level)
{
    if (level >= heart_indicator_archive.GetEntryDescriptorCount()) {
        HideHeartIndicator();
        return;
    }
    heart_indicator_visible = 1;
    ResolveIndexedResourceHandle(&heart_indicator_handle, level);
}

void UiStatePayload::HideHeartIndicator()
{
    heart_indicator_visible = 0;
}

extern "C" UiStateByteParameters func_08050C70()
{
    UiStateByteParameters result;
    std::fill(result.Begin(), result.End(), static_cast<u8>(0));
    result[2] = 1;
    result[3] = 21;
    result[7] = 1;
    return result;
}

extern "C" UiStateByteValue func_08050CB0()
{
    return UiStateByteValue(3);
}


UiStateOwner::UiStateOwner(u32 arg_1, u32 arg_2, u32 arg_3, u32 arg_4,
    ObjTileCollection const & shared, ObjPaletteCollection const & resources)
{
    value = new UiStatePayload(arg_1, arg_2, arg_3, arg_4, shared, resources);
}

UiStateOwner::~UiStateOwner()
{
    delete value;
}

i32 UiStateOwner::GetState() const
{
    return value->state;
}

i32 UiStateOwner::Update(HardwareInputState * state,
    HardwareSpriteBufferState * sprites, HardwareDisplayState * display,
    HardwareLinkedList * links, HardwareInterruptList * manager, HardwareMusicPlayerSlot * music) const
{
    return value->Update(state, sprites, display, links, manager, music);
}

EC void OpenUiWindow(UiStateOwner const * object)
{
    object->value->Open();
}

EC void OpenUiWindowImmediately(UiStateOwner const * object)
{
    object->value->OpenImmediately();
}

EC void CloseUiWindow(UiStateOwner const * object)
{
    BeginUiWindowClose(object->value);
}

EC void CloseUiWindowImmediately(UiStateOwner const * object)
{
    CloseUiWindowPayloadImmediately(object->value);
}

EC void SetUiWindowText(UiStateOwner const * object, char const * text)
{
    object->value->SetText(text, 0x100, nullptr);
}

EC void SetUiWindowTextWithVariables(UiStateOwner const * object, char const * text,
    ScriptTextVariableStore * variables)
{
    object->value->SetText(text, 0x100, variables);
}

EC void SetUiWindowTextAtSpeed(UiStateOwner const * object, char const * text, u16 speed)
{
    object->value->SetText(text, speed, nullptr);
}

EC void SetUiWindowTextAtSpeedWithVariables(UiStateOwner const * object, char const * text, u16 speed,
    ScriptTextVariableStore * variables)
{
    object->value->SetText(text, speed, variables);
}

u8 UiStateOwner::DisableResume() const
{
    u8 const previous = value->allow_resume;
    value->allow_resume = 0;
    return previous;
}

u8 UiStateOwner::EnableResume() const
{
    u8 const previous = value->allow_resume;
    value->allow_resume = 1;
    return previous;
}

u32 UiStateOwner::GetChoiceResult() const
{
    if (value->state == 6)
        return 0;
    return value->choice_index;
}

EC void SetUiWindowChoices(UiStateOwner const * object, char const * first, char const * second,
    char const * third, char const * fourth, char const * fifth, char const * sixth,
    ScriptTextVariableStore * variables)
{
    object->value->SetChoices(first, second, third, fourth, fifth, sixth, variables);
}

EC void SetUiWindowPromptChoices(UiStateOwner const * object, char const * prompt, char const * first,
    char const * second, char const * third, char const * fourth,
    ScriptTextVariableStore * variables)
{
    object->value->SetPromptChoices(prompt, first, second, third, fourth, variables);
}

void UiStateOwner::ShowPortrait(u32 index) const
{
    value->ShowPortrait(index);
}

EC void HideUiWindowPortrait(UiStateOwner const * object)
{
    HideUiPortrait(object->value);
}

EC void SetUiWindowNameplate(UiStateOwner const * object, char const * text)
{
    SetUiNameplateText(object->value, text);
}

EC void HideUiWindowNameplate(UiStateOwner const * object)
{
    HideUiNameplate(object->value);
}

void UiStateOwner::ShowHeartIndicator(u32 level) const
{
    value->ShowHeartIndicator(level);
}

void UiStateOwner::HideHeartIndicator() const
{
    value->HideHeartIndicator();
}

EC u32 ClearUiStateLowFlags(UiStateOwner const & object, u32 const flag_mask)
{
    UiStatePayload * const data = object.value;
    u32 const old_flags = data->low_flags.low;
    data->low_flags.low &= ~flag_mask;
    return old_flags;
}

EC u32 SetUiStateLowFlags(UiStateOwner const & object, u32 const flag_mask)
{
    UiStatePayload * const data = object.value;
    u32 const old_flags = data->low_flags.low;
    data->low_flags.low |= flag_mask;
    return old_flags;
}

// Keep the native text/table/pointer order. Definitions follow their consumers
// so the old compiler retains accesses through the named pointer/count objects.

UiTextLayoutPositionTable const gUiTextLayoutPositionTable = {
    '\0',
    {
        { {0,  2, 0}, {1,  2, 0}, {0,  0, 0}, {0,  0, 0}, {0,  0, 0}, {0,  0, 0} },
        { {0,  2, 0}, {1,  2, 0}, {2,  2, 0}, {0,  0, 0}, {0,  0, 0}, {0,  0, 0} },
        { {0,  2, 0}, {1,  2, 0}, {0, 16, 0}, {1, 16, 0}, {0,  0, 0}, {0,  0, 0} },
        { {0,  2, 0}, {1,  2, 0}, {2,  2, 0}, {0, 16, 0}, {1, 16, 0}, {0,  0, 0} },
        { {0,  2, 0}, {1,  2, 0}, {2,  2, 0}, {0, 16, 0}, {1, 16, 0}, {2, 16, 0} },
        { {1,  2, 0}, {2,  2, 0}, {0,  0, 0}, {0,  0, 0}, {0,  0, 0}, {0,  0, 0} },
        { {1,  2, 0}, {2,  2, 0}, {1, 16, 0}, {0,  0, 0}, {0,  0, 0}, {0,  0, 0} },
        { {1,  2, 0}, {2,  2, 0}, {1, 16, 0}, {2, 16, 0}, {0,  0, 0}, {0,  0, 0} },
    },
};

u32 const * const gUiSharedTiles = gUiSharedTileData;
u32 const gUiSharedTileByteCount = UI_SHARED_TILE_BYTES;
u16 const * const gUiSharedPalette = gUiSharedPaletteData;
u32 const gUiSharedPaletteByteCount = UI_SHARED_PALETTE_BYTES;
