#include "prelude.h"
#include "new.hh"
#include "gbaio.h"
#include "thumb_register_scope.h"
#include "ui_state.hh"
#pragma implementation "ui_text_window.hh"
#include "ui_text_window.hh"

static inline void FillUiTextWindowTilemap(void * destination, u32 value)
{
    // The native window clears the first ten rows of its screen block.
    CpuFastSet(&value, destination, (CPUSET_SRC_FIXED | 0xA0));
}

static inline void UploadUiTextWindowPalette(u32 palette)
{
    CpuFastSet(gUiSharedPalette, BG_PLTT_BANKS[palette], PLTT_SIZE_4BPP / sizeof(u32));
}

bool UiTextWindowBorderCommand::Run()
{
    u16 entry = ((first_tile + 3) & 0x3FF) | (palette << 12);
    u32 value = entry | (static_cast<u32>(entry) << 16);
    FillUiTextWindowTilemap(BG_SCREEN_BLOCKS[screen_block],
        value);
    DrawUiTextWindowBorder(BG_SCREEN_BLOCKS[screen_block],
        x, 0, width, height, first_tile, palette);
    UploadUiTextWindowPalette(palette);
    return false;
}

// This is the stack-argument and return convention of the window constructor.
extern "C" UiTextWindow * ConstructUiTextWindow(UiTextWindow * window, i32 x, i32 y,
    u32 width, u32 height, u32 background, u32 screen, u32 palette, u32 mode)
    asm("__12UiTextWindowiiUiUiUiUiUiUi");

extern "C" UiTextWindow * ConstructUiTextWindow(UiTextWindow * window, i32 x, i32 y,
    u32 width, u32 height, u32 background, u32 screen, u32 palette, u32 mode)
{
    enum {
        BackgroundMask = 3,
        ScreenBlockMask = 31,
        TileIndexMask = 1023,
        PaletteMask = 15,
        ScreenBlockAddressShift = 2,
        CharacterBlockAddressShift = 7,
        FirstTileShift = 9,
        PaletteShift = 3,
        SharedTileOffset = 20,
        ConfigurationOffset = offsetof(UiTextWindow, height) + sizeof(window->height),
    };
    u32 character_configuration, tile_state;
    u32 background_and_screen, palette_configuration;
    UiTextWindow::Phase initial_phase_value = UiTextWindow::HIDDEN;
    // The frame and upload phase share a staged halfword.
    u16 initial_phase[1] = { initial_phase_value };

    window->position.x = x;
    window->position.y = y;
    window->width = width;
    window->height = height;

    {
        u32 background_index;
        u32 clear_background;
        u8 configuration;
        {
            u32 mask = BackgroundMask;
            background_index = background & mask;
            // Retain the original temporary's register allocation for the packed read.
            mask = 0;
        }
        configuration = *(reinterpret_cast<u8 *>(window) + ConfigurationOffset);
        clear_background = ~static_cast<u32>(BackgroundMask);
        background_and_screen = clear_background;
        background_and_screen &= configuration;
        background_and_screen |= background_index;
        {
            u32 screen_index = (screen & ScreenBlockMask) << ScreenBlockAddressShift;
            background_and_screen &= clear_background
                - ((ScreenBlockMask << ScreenBlockAddressShift) - BackgroundMask);
            background_and_screen |= screen_index;
        }
        *(reinterpret_cast<u8 *>(window) + ConfigurationOffset) = background_and_screen;
    }

    {
        u32 character_bits = ((screen >> 3) & BackgroundMask) << CharacterBlockAddressShift;
        {
            u32 configuration = *reinterpret_cast<u16 *>(
                reinterpret_cast<u8 *>(window) + ConfigurationOffset);
            character_configuration = ~(static_cast<u32>(BackgroundMask) << CharacterBlockAddressShift);
            character_configuration &= configuration;
            character_configuration |= character_bits;
        }
        *reinterpret_cast<u16 *>(reinterpret_cast<u8 *>(window) + ConfigurationOffset) = character_configuration;
    }

    {
        u32 screen_tile = (((screen & 7) * (BG_SCREEN_SIZE / TILE_SIZE_4BPP) + SharedTileOffset)
            & TileIndexMask) << FirstTileShift;
        tile_state = *reinterpret_cast<u32 *>(
            reinterpret_cast<u8 *>(window) + ConfigurationOffset)
            & ~(static_cast<u32>(TileIndexMask) << FirstTileShift);
        tile_state |= screen_tile;
        *reinterpret_cast<u32 *>(reinterpret_cast<u8 *>(window) + ConfigurationOffset) = tile_state;
    }

    {
        u32 mask = PaletteMask;
        u32 palette_bits = (palette & mask) << PaletteShift;
        u8 configuration = *(reinterpret_cast<u8 *>(window) + ConfigurationOffset + sizeof(u16));
        palette_configuration = ~(static_cast<u32>(PaletteMask) << PaletteShift);
        palette_configuration &= configuration;
        palette_configuration |= palette_bits;
        *(reinterpret_cast<u8 *>(window) + ConfigurationOffset + sizeof(u16)) = palette_configuration;
        // Retain the palette mask's live range through its packed field write.
        mask = 0;
    }

    window->mode = mode;
    window->phase = initial_phase_value;
    window->frame = initial_phase[0];

    new (InPlace, &window->pending_uploads) HardwareLinkedList();

    u32 character_block = (character_configuration << 23) >> 30;
    // Keep the upload tile index separate from the packed window configuration.
    u32 first_tile;
    THUMB_REGISTER_SCOPE(1, tile_state <<= 13; first_tile = tile_state >> 22);
    u32 tile_index = (character_block << 9) + first_tile;
    // Reuse the tile temporary for the shared graphics transfer count.
    tile_state = gUiSharedTileByteCount >> 5;
    u8 dither = (mode == 1);
    {
        UiTextWindowTileUploadCommand * upload = &window->upload;
        u32 const * source = gUiSharedTiles;
        u32 * destination = BG_VRAM_TILES[tile_index];
        new (InPlace, upload) UiTextWindowTileUploadCommand;
        upload->source = source;
        upload->destination = destination;
        upload->tile_count = tile_state;
        upload->dither = dither;
        upload->phase = initial_phase[0];
    }
    {
        i32 tile_x = static_cast<i16>(window->position.x) / 8;
        i32 tile_y = static_cast<i16>(window->position.y) / 8;
        u32 tile_width = window->width >> 3;
        u32 tile_height = window->height >> 3;
        {
            u8 screen_block = (background_and_screen << 25) >> 27;
            u32 palette_bank = (palette_configuration << 25) >> 28;
            new (InPlace, &window->border) UiTextWindowBorderCommand(
                tile_x, tile_y, tile_width, tile_height, screen_block & ScreenBlockMask,
                first_tile, palette_bank);
            // Keep the initial zero live through both link constructors on Thumb.
            initial_phase_value = UiTextWindow::HIDDEN;
        }
    }
    return window;
}


static inline void StoreUiTextWindowHalfword(volatile u16 * destination, u32 value)
{
    *destination = value;
}

static inline void StoreUiTextWindowBackgroundRegister(HardwareDisplayState * display,
    u32 layer_offset, u32 register_offset, u32 value)
{
    // Calculate the indexed register offset before adding the display-shadow base.
    *reinterpret_cast<u16 *>((layer_offset + register_offset) + reinterpret_cast<uptr>(display)) = value;
}

// The original also writes the halfword to its local staging slot.
#define STAGE_UI_WINDOW_BG(staging, display, layer, reg, value) ({ \
    volatile u16 * slot = (staging); \
    u32 flags = (value); \
    StoreUiTextWindowHalfword(slot, flags); \
    StoreUiTextWindowBackgroundRegister(display, layer, reg, flags); \
    0; \
})
#define STAGE_UI_WINDOW_REG(staging, destination, value) ({ \
    volatile u16 * slot = (staging); \
    u32 flags = (value); \
    StoreUiTextWindowHalfword(slot, flags); \
    (destination) = flags; \
    0; \
})

struct UiTextWindowRegisterStaging {
    HardwareDisplayRegisterValue value;
    u8 background_configuration;
};

u32 UiTextWindow::Update(HardwareDisplayState * display, HardwareLinkedList * uploads,
    HardwareLinkedList * commands)
{
    enum { EnableWindow0 = 1 << 13, WindowAllLayers = 63, WindowBlend = 1 << 5 };
    UiTextWindowRegisterStaging staging;
    i32 layer, open_height, open_width, y, x;
    i32 upload_mode, empty;
    u32 opening_frame;
    u16 previous_y;
    u8 configuration;
    i32 background_mask;
    u16 * window_inside;

    switch (phase) {
    case HIDDEN:
        break;
    case OPENING:
        if (frame > 8)
            phase = VISIBLE;
        else
            frame++;
        break;
    case CLOSING:
        if (!frame)
            phase = HIDDEN;
        else
            frame--;
        break;
    }

    HardwareLinkedList * pending = &pending_uploads;
    empty = 0;
    if (pending->first == &pending->sentinel)
        empty = 1;
    if (!empty)
        uploads->Splice(pending);

    if (phase) {
        // Preserve the allocation of the value shared by scroll setup and height calculation.
        THUMB_REGISTER_SCOPE(4, open_height = 0);
        // This packed byte supplies both the background index and the screen block.
        configuration = *(reinterpret_cast<u8 const *>(this)
            + offsetof(UiTextWindow, height) + sizeof(height));
        layer = background;
        {
            register u32 flags asm("r0") = DISPCNT_BG0_ON << layer;
            register u32 window asm("r3") = EnableWindow0;
            // Update DISPCNT with the original halfword access and scratch registers.
            asm volatile(
                "add r1, %2, #0\n\t"
                "orr %0, r1\n\t"
                "mov r5, %1\n\t"
                "ldrh r1, [r5, %3]\n\t"
                "orr %0, r1\n\t"
                "strh %0, [r5, %3]"
                : "+l"(flags)
                : "h"(display), "l"(window), "I"(offsetof(HardwareDisplayState, registers)
                    + offsetof(HardwareDisplayRegisters, control))
                : "r1", "r5", "cc", "memory");
        }
        {
            u32 control_offset = layer * 2;
            u32 scroll_offset = layer * 4;
            STAGE_UI_WINDOW_BG(&staging.value.value, display, control_offset,
                offsetof(HardwareDisplayRegisters, background_control),
                BGCNT_CHARBASE(character_block)
                    | BGCNT_SCREENBASE(((static_cast<u32>(configuration) << 25) >> 27))
                    | BGCNT_MOSAIC);
            STAGE_UI_WINDOW_BG(&staging.value.value, display, scroll_offset,
                offsetof(HardwareDisplayRegisters, background_scroll), open_height);
            {
                UiTextWindowRegisterStaging * saved = &staging;
                u32 y_scroll = -static_cast<i32>(previous_y = position.y);
                saved->value.value = y_scroll;
                StoreUiTextWindowBackgroundRegister(display, scroll_offset,
                    offsetof(HardwareDisplayRegisters, background_scroll) + sizeof(u16), y_scroll);
                // Retain the frame register used by both open-size calculations.
                THUMB_REGISTER_SCOPE(4, opening_frame = frame);
                saved->background_configuration = configuration;
            }
        }

        if (opening_frame > 8) {
            STAGE_UI_WINDOW_REG(&staging.value.value, display->registers.window_horizontal[0],
                (position.x << 8) | (position.x + width));
            STAGE_UI_WINDOW_REG(&staging.value.value, display->registers.window_vertical[0],
                (previous_y << 8) | (previous_y + height));
        } else {
            open_height = (height * opening_frame) / 9;
            {
                i32 y_coordinate = static_cast<i16>(position.y);
                register i32 center asm("r5") = y_coordinate + (y_coordinate + height);
                // Divide both signed values by two with truncation toward zero.
                // Keep the height and center in the registers used by the original.
                asm (
                    "lsr r0, %0, #31\n\t"
                    "add %0, %0, r0\n\t"
                    "asr %0, %0, #1\n\t"
                    "mov r3, %1\n\t"
                    "lsr r0, r3, #31\n\t"
                    "add r0, %1\n\t"
                    "asr r0, r0, #1\n\t"
                    "sub %0, %0, r0"
                    : "+l"(center)
                    : "h"(open_height)
                    : "r0", "r3", "cc");
                y = center;
            }
            open_width = (width * opening_frame) / 9;
            x = (static_cast<i16>(position.x) + (static_cast<i16>(position.x) + width)) / 2
                - open_width / 2;
            STAGE_UI_WINDOW_REG(&staging.value.value, display->registers.window_horizontal[0],
                (static_cast<u32>(x) << 8) | (x + open_width));
            STAGE_UI_WINDOW_REG(&staging.value.value, display->registers.window_vertical[0],
                (static_cast<u32>(y) << 8) | (y + open_height));
        }

        {
            volatile u16 * value = &staging.value.value;
            StoreUiTextWindowHalfword(value, WindowAllLayers);
            window_inside = &display->registers.window_inside;
            *window_inside = WindowAllLayers;
        }
        {
            UiTextWindowRegisterStaging * saved = &staging;
            background_mask = saved->background_configuration;
            background_mask = 1 << ((static_cast<u32>(background_mask) << 30) >> 30);
            u32 visible_layers = WindowAllLayers & ~background_mask;
            saved->value.value = visible_layers;
            display->registers.window_outside = visible_layers;
        }
        upload_mode = mode;
        if (upload_mode == 2) {
            // Keep the inside mask in its original register through the blend write.
            THUMB_REGISTER_SCOPE(5, *window_inside |= WindowBlend);
            {
                register u32 blend asm("r4") = background_mask | (1u << 6)
                    | (BLDCNT_TGT1_ALL << 8) | (8u << 16) | (8u << 24);
                // Update BLDCNT and BLDALPHA in one aligned word write.
                asm volatile(
                    "mov r5, %1\n\t"
                    "str %0, [r5, %2]"
                    :
                    : "l"(blend), "h"(display), "I"(offsetof(HardwareDisplayState, registers)
                        + offsetof(HardwareDisplayRegisters, blend_control))
                    : "r5", "memory");
            }
        }
        if (upload_mode == 1) {
            UiTextWindowTileUploadCommand * tile_upload = &upload;
            if (!tile_upload->IsLinked()) {
                register HardwareLinkedListVTable const * vtable asm("r0");
                // Load the append dispatch table with the original scratch register.
                asm (
                    "mov r1, %1\n\t"
                    "ldr %0, [r1, %2]"
                    : "=l"(vtable)
                    : "h"(commands), "I"(offsetof(HardwareLinkedList, first) - sizeof(vtable))
                    : "r1");
                vtable->append(commands, tile_upload);
            }
        }
    } else {
        display->registers.control.dispcnt &= ~(DISPCNT_BG0_ON << background);
        UiTextWindowTileUploadCommand * tile_upload = &upload;
        if (tile_upload->IsLinked()) {
            register HardwareLinkedListVTable const * vtable asm("r0");
            // The hidden path reads the same dispatch table through a different register.
            asm (
                "mov r4, %1\n\t"
                "ldr %0, [r4, %2]"
                : "=l"(vtable)
                : "h"(commands), "I"(offsetof(HardwareLinkedList, first) - sizeof(vtable))
                : "r4");
            vtable->remove(commands, tile_upload);
        }
    }
    return phase;
}

#undef STAGE_UI_WINDOW_REG
#undef STAGE_UI_WINDOW_BG


void UiTextWindow::Open()
{
    u32 previous = phase;
    if (previous == HIDDEN) {
        u32 copy_mode = mode;
        if (copy_mode != 1)
            pending_uploads.Append(&upload);
        pending_uploads.Append(&border);
        frame = previous;
    }
    switch (phase) {
    case HIDDEN:
    case OPENING:
    case CLOSING:
        phase = OPENING;
        break;
    case VISIBLE:
        break;
    default:
        break;
    }
}

void UiTextWindow::OpenImmediate()
{
    Open();
    phase = VISIBLE;
    frame = 9;
}

void UiTextWindow::Close()
{
    if (phase != HIDDEN)
        phase = CLOSING;
}

void UiTextWindow::CloseImmediate()
{
    if (phase != HIDDEN)
        phase = HIDDEN;
}

void UiPosition::Set(u32 x, u32 y)
{
    this->x = x;
    this->y = y;
}

void UiPosition::Offset(u32 dx, u32 dy)
{
    x += dx;
    y += dy;
}

ControlWidget::ControlWidget(i32 x, i32 y, u32 width, u32 height,
    u32 background, u32 screen, u32 palette, u32 mode)
    : state(new UiTextWindow(x, y, width, height, background, screen, palette, mode))
{
}

ControlWidget::~ControlWidget()
{
    delete state;
}

u32 ControlWidget::GetPhase() const
{
    return state->phase;
}

u32 ControlWidget::Update(HardwareDisplayState * display,
    HardwareLinkedList * uploads, HardwareLinkedList * commands)
{
    return state->Update(display, uploads, commands);
}

void ControlWidget::Open()
{
    state->Open();
}

void ControlWidget::OpenImmediate()
{
    state->OpenImmediate();
}

void ControlWidget::Close()
{
    state->Close();
}

void ControlWidget::CloseImmediate()
{
    state->CloseImmediate();
}

i32 ControlWidget::GetX() const
{
    return static_cast<i16>(state->position.x);
}

i32 ControlWidget::GetY() const
{
    return static_cast<i16>(state->position.y);
}

void ControlWidget::SetPosition(u32 x, u32 y)
{
    state->position.Set(x, y);
}

void ControlWidget::OffsetPosition(u32 x, u32 y)
{
    state->position.Offset(x, y);
}
