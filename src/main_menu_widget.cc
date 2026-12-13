#include "prelude.h"
#include "ui_text_window.hh"
#include "resource_handle.hh"
#include "obj_palette_collection.hh"
#include "obj_tile_collection.hh"
#include "hardware_dma.hh"
#include <new>
#include "main_menu_widget.hh"
#include "hardware_context.hh"
#include "sprite_oam.h"
#include "hardware_sound.hh"
#include "font_draw.hh"
#include "ui_text_rows.hh"
#include "fomt_constants.hh"

MainMenuWidget::MainMenuWidget(u32 background, u32 screen, u32 palette,
    u32 mode, u32 selection)
    : ControlWidget(0, 136, 240, 24, background, screen, palette, mode),
      data(new MainMenuData()), selection(selection), refresh_pending(0),
      blink_frame(1), input_enabled(1)
{
}

MainMenuWidget::~MainMenuWidget()
{
    delete data;
}

u32 MainMenuWidget::Update(HardwareCoreState * input,
    HardwareSpriteBufferState * sprites, HardwareDisplayState * display,
    HardwareLinkedList * uploads, HardwareLinkedList * commands)
{
    return UpdateImpl(input, sprites, display, uploads, commands, nullptr);
}

u32 MainMenuWidget::Update(HardwareCoreState * input,
    HardwareSpriteBufferState * sprites, HardwareDisplayState * display,
    HardwareLinkedList * uploads, HardwareLinkedList * commands,
    HardwareMusicPlayerSlot * music)
{
    return UpdateImpl(input, sprites, display, uploads, commands, music);
}

// Archive sprites are copied as complete OAM records. Menu coordinates use
// the wrapped hardware fields, and the buffer publishes only attributes 0–2.
union MainMenuOam {
    HardwareSpriteOamEntry attributes;
    HardwareSpriteOamWords words;
    u64 packed;
};
static inline void SetMainMenuDmaCopy(HardwareDmaCopyLink * copy, void const * source, void * destination, u32 size)
{
    copy->source = source;
    copy->destination = destination;
    copy->byte_count = size;
}
static inline void AppendMainMenuSprite(HardwareSpriteBufferState * buffer, MainMenuOam const & sprite)
{
    HardwareSpriteOamWords const & source = sprite.words;
    u32 index = buffer->sprite_count;
    if (index < ARRAY_COUNT(buffer->sprites))
    {
        HardwareSpriteOamWords & destination = buffer->sprites[index].words;
        destination.position_and_mode = source.position_and_mode;
        destination.tile_palette = source.tile_palette;
        buffer->sprite_count = index + 1;
    }
}
static inline void DrawMainMenuIcon(MainMenuSpriteResource * resource, u32 x, i32 palette,
                                    HardwareSpriteBufferState * out, HardwareLinkedList * queue)
{
    bool dirty = UpdateIndexedResourceHandle(&resource->handle).flags.group_changed;
    IndexedResourceGroupResult frame = resource->handle.GetGroupData();
    if (dirty)
    {
        void const * source = frame.tiles.data;
        i32 tile = resource->tiles.GetTileIndex();
        u32 size = frame.tiles.GetByteCount();
        {
            HardwareDmaCopyLink * upload = &resource->upload;
            SetMainMenuDmaCopy(upload, source, OBJ_VRAM_TILES[tile], size);
            queue->Append(upload);
        }
    }
    MainMenuOam sprite;
    sprite.packed = *reinterpret_cast<u64 const *>(frame.sprites.data);
    sprite.attributes.x += x;
    sprite.attributes.y += 150;
    sprite.attributes.palette_bank = static_cast<u16>(palette);
    sprite.attributes.tile_index = static_cast<u16>(resource->tiles.GetTileIndex());
    sprite.attributes.mosaic = 1;
    AppendMainMenuSprite(out, sprite);
}

u32 MainMenuWidget::UpdateImpl(HardwareCoreState * input, HardwareSpriteBufferState * out,
                               HardwareDisplayState * display, HardwareLinkedList * queue,
                               HardwareLinkedList * commands, HardwareMusicPlayerSlot * music)
{
    i32 phase = ControlWidget::Update(display, queue, commands);
    switch (phase)
    {
    case UiTextWindow::HIDDEN:
    case UiTextWindow::OPENING:
    case UiTextWindow::CLOSING:
        break;
    case UiTextWindow::VISIBLE:
    {
        char const * label = nullptr;
        u32 label_index;
        if (input_enabled)
        {
            u32 keys = input->input.repeated;
            u32 key_mask = keys;
            // Retain the unsigned key value for the two directional tests.
            asm("" : "+l"(key_mask));
            if (((key_mask << 26) >> 31) | ((key_mask << 27) >> 31))
            {
                if (key_mask & DPAD_LEFT)
                {
                    if (selection == 0)
                        selection = ARRAY_COUNT(gMenuEntryLabels) - 1;
                    else
                        selection--;
                }
                else if (key_mask & DPAD_RIGHT)
                {
                    if (selection == ARRAY_COUNT(gMenuEntryLabels) - 1)
                        selection = 0;
                    else
                        selection++;
                }
                if (music)
                    music->Start(AUDIO_SFX_MENU_CURSOR);
                label = gMenuEntryLabels[selection];
                blink_frame = 20;
            }
            else if ((keys & A_BUTTON) && music)
                music->Start(AUDIO_SFX_MENU_CONFIRM);
        }

        if (refresh_pending)
        {
            MainMenuData * menu = data;
            MainMenuSpriteResource * cursor = menu->cursor.value;
            IndexedResourceGroupResult frame = cursor->handle.GetGroupData();
            void const * source = frame.palettes.data;
            u32 palette_index = menu->palette.GetIndex();
            u32 size = frame.palettes.GetByteCount();
            HardwareDmaCopyLink * upload = &menu->palette_upload;
            SetMainMenuDmaCopy(upload, source, OBJ_PLTT_BANKS[palette_index], size);
            queue->Append(upload);

            label = gMenuEntryLabels[selection];
            refresh_pending = 0;
        }

        if (--blink_frame == 0)
            blink_frame = 40;
        if (blink_frame <= 19)
        {
            // The folded displacement keeps the resource address live
            // separately from the palette lookup in agbcp.
            MainMenuData * base = data;
            u32 x = selection * 16 + 16;
            uptr cursor = reinterpret_cast<uptr>(base->cursor.value);
            DrawMainMenuIcon(
                reinterpret_cast<MainMenuSpriteResource *>(cursor + (cursor >> 31 >> 1)),
                x, base->palette.GetIndex(), out, queue);
        }
        {
            MainMenuData * base = data;
            for (u32 index = 0; index < ARRAY_COUNT(base->icons); ++index)
            {
                MainMenuSpriteResource * icon = (base->icons + index)->value;
                // Retain the same address lifetime as the cursor draw.
                DrawMainMenuIcon(icon + (reinterpret_cast<uptr>(icon) >> 31 >> 1),
                    index * 16 + 16, base->palette.GetIndex(), out, queue);
            }
        }

        MainMenuData * base = data;
        if (label)
        {
            UiTextTileDimensions dimensions(12, 2);
            Clear2DGfxBuffer(dimensions.Pack(), base->label.buffer.tiles, 0);
            UiTextTileDimensions text_dimensions(12, 2);
            DrawStringTo2DGfxBuffer(text_dimensions.Pack(), base->label.buffer.tiles, 0, 0, label);
        }
        i32 palette = base->palette.GetIndex();

        // Keep the non-null test in a word register through the upload loop.
        uptr label_address = reinterpret_cast<uptr>(label);
        uptr nonzero_bits = (0 - label_address) | label_address;
        MainMenuLabelRenderer * label_renderer = &base->label;
        u32 label_changed = static_cast<u32>(nonzero_bits) >> 31;

        MainMenuOam text;
        text.packed = 0;
        text.attributes.size = ST_OAM_SIZE_2;
        text.attributes.shape = ST_OAM_H_RECTANGLE;
        text.attributes.palette_bank = static_cast<u16>(palette);
        text.attributes.y = 142;
        text.attributes.mosaic = 1;
        for (label_index = 0; label_index < ARRAY_COUNT(label_renderer->tiles); ++label_index)
        {
            u32 tile = label_renderer->tiles[label_index].GetTileIndex();
            if (label_changed)
            {
                u32 * tile_pixels = base->label.buffer.tiles;
                // The folded shift keeps the tile and descriptor strides separate.
                u32 row = 0;
                u32 tile_stride = label_index * 2 + (static_cast<u32>(static_cast<u16>(label_index)) >> 16);
                u32 descriptor_stride = label_index * 4;
                while (row < 2)
                {
                    u32 byte_count = 4 * TILE_SIZE_4BPP;
                    HardwareDmaCopyLink * upload = reinterpret_cast<HardwareDmaCopyLink *>(
                        reinterpret_cast<u8 *>(&label_renderer->uploads) +
                        ((descriptor_stride + tile_stride) * 8 + row * sizeof(HardwareDmaCopyLink)));
                    SetMainMenuDmaCopy(upload, &tile_pixels[(tile_stride + row * 6) * 16],
                                       OBJ_VRAM_TILES[tile + row * 4], byte_count);
                    queue->Append(upload);
                    ++row;
                }
            }
            text.attributes.tile_index = static_cast<u16>(tile);
            text.attributes.x = label_index * 32 + 136;
            AppendMainMenuSprite(out, text);
        }
        break;
    }
    }
    return phase;
}

void MainMenuWidget::Open()
{
    ControlWidget::Open();
    refresh_pending = 1;
    input_enabled = 1;
}

void MainMenuWidget::OpenImmediate()
{
    ControlWidget::OpenImmediate();
    refresh_pending = 1;
    input_enabled = 1;
}

u32 MainMenuWidget::GetSelection() const
{
    return selection;
}

void MainMenuWidget::DisableInput()
{
    input_enabled = 0;
}
