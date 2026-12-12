#include "scene_minigames.hh"
#include "obj_palette_collection.hh"
#include "prelude.h"
#include "scene_watering_minigame.hh"
#include "hardware_input.hh"
// The UI scene allocates its concrete minigame core.
#include <new>
#include <string.h>
#include <stddef.h>
#include "gbaio.h"
#include "compression.hh"
#include "hardware_dma.hh"
#include "decimal_text.hh"
#include "hardware_dma_queue.hh"
#include "hardware_display_state.hh"
#include "hardware_context.hh"
#include "thumb_register_scope.h"

extern u8 const gActorIndexedResourceArchive[];
extern HarvestSpriteInstructionPortraitOrder const gWateringInstructionPortraitOrder;

asm_unified(
    ".text\n"
    ".include \"asm/macro.inc\"\n"
);

HarvestSpriteWateringCore::HarvestSpriteWateringCore(HarvestSpriteWateringSetup const & setup)
    : HardwareContext(),
      ui_state(new UiStateOwner(0, 24, 0, 0, ObjTileCollection(), ObjPaletteCollection())),
      start_banner_archive(new IndexedResourceArchive(gMinigameStartBannerArchive)),
      pause_banner_archive(new IndexedResourceArchive(gMinigamePauseBannerArchive)),
      golden_swirl_archive(new IndexedResourceArchive(gMinigameGoldenSwirlArchive)),
      actor_archive(new IndexedResourceArchive(gActorIndexedResourceArchive)),
      soil_tile_archive(new IndexedResourceArchive(gWateringMinigameSoilTileArchive)),
      seedling_archive(new IndexedResourceArchive(gWateringMinigameSeedlingArchive)),
      emotion_bubble_archive(new IndexedResourceArchive(gCharacterEmotionBubbleArchive)),
      clear_banner_archive(new IndexedResourceArchive(gMinigameClearBannerArchive)),
      miss_banner_archive(new IndexedResourceArchive(gMinigameMissBannerArchive)),
      blend(new HardwareBlendObject(GetHardwareDisplayState(&this->state))),
      sprite_550_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_578_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_5A0_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      actor_shadow_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_5F0_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprites_618_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprites_6A0_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_728_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      result_banner_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_798_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_7C0_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_7E8_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      music_player_0(0),
      music_player_1(1),
      music_player_2(2),
      music_player_3(3),
      music_player_4(4),
      score(0),
      sprite_variant(setup.sprite_variant),
      experience(setup.experience)
{
}


asm_unified(
    ".text\n"
    ".include \"asm/gba.inc\"\n"
);

bool HarvestSpriteWateringCore::Succeeded()
{
    return succeeded;
}

extern "C" void LoadWateringMinigameGraphics(HarvestSpriteWateringCore * core);
extern "C" void InitializeWateringMinigameDisplay(HarvestSpriteWateringCore * core);
extern "C" void DrawWateringMinigameFrame(HarvestSpriteWateringCore * core);
extern "C" void RunWateringMinigameInstructions(HarvestSpriteWateringCore * core);
extern "C" void ShowWateringMinigameTargetScore(HarvestSpriteWateringCore * core);
extern "C" void RunWateringMinigameDemonstration(HarvestSpriteWateringCore * core);
extern "C" void RunWateringMinigameRound(HarvestSpriteWateringCore * core);
extern "C" void RunWateringMinigameTimeUp(HarvestSpriteWateringCore * core);
extern "C" void ShowWateringMinigameResults(HarvestSpriteWateringCore * core);

SceneTransitionOwner HarvestSpriteWateringCore::Run()
{
    PrepareDisplay();
    HardwareDisplayState * display = GetHardwareDisplayState(&this->state);
    HardwareDisplayRegisterValue control(BLDCNT_TGT1_ALL);
    display->SetBlendControl(control);
    blend.object->Begin(0x889, 1, 1);
    GetHardwareCommandList(&this->state)->Append(blend.object);
    ConfigureDifficulty();
    ResetState();
    LoadWateringMinigameGraphics(this);
    InitializeWateringMinigameDisplay(this);
    music_player_0.Start(AUDIO_BGM_HARVEST_SPRITE_MINIGAME);
    while (phase != 7) {
        UpdateHardwareFrame(this);
        switch (phase) {
        case 0:
            RunWateringMinigameInstructions(this);
            break;
        case 1:
            ShowWateringMinigameTargetScore(this);
            break;
        case 2:
            RunWateringMinigameDemonstration(this);
            break;
        case 3:
            FinishRound();
            break;
        case 4:
            RunWateringMinigameRound(this);
            break;
        case 5:
            RunWateringMinigameTimeUp(this);
            break;
        case 6:
            ShowWateringMinigameResults(this);
            break;
        }
    }
    if (!blend.object->IsLinked()) {
        {
            HardwareBlendObject & fade = *blend.object;
            i16 step = 0x889;
            fade.blend.End(step, 1, 1);
        }
        GetHardwareCommandList(&this->state)->Append(blend.object);
    }
    while (blend.IsQueued()) {
        GameSceneTalkWindowOwner const & window_owner = ui_state;
        HardwareMusicPlayerSlot & music = music_player_1;
        UpdateHardwareFrame(this);
        UiStateOwner * window = window_owner.Get();
        HardwareInputState * input = &GetHardwareCoreState(&this->state)->input;
        HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&this->state);
        HardwareDisplayState * display = GetHardwareDisplayState(&this->state);
        HardwareLinkedList * commands = GetHardwareCommandList(&this->state);
        HardwareInterruptList * interrupts = GetHardwareInterruptList(&this->state);
        window->Update(input, sprites, display, commands, interrupts, &music);
        DrawWateringMinigameFrame(this);
    }
    return SceneTransitionOwner();
}

void HarvestSpriteWateringCore::PrepareDisplay()
{
    EnableHardwareForcedBlank(this);
}

EC void ResetWateringMinigameTiles(HarvestSpriteWateringCore * core)
{
    core->tiles.timer.Reset(3);
    core->tiles.round_banner.Reset(6);
    core->tiles.cell_effect.Reset(3);
    core->tiles.seedlings.Reset(2);
    core->tiles.soil.Reset(2);
    core->tiles.golden_swirl.Reset(5);
    core->tiles.emotion_bubble.Reset(2);
    core->tiles.player.Reset(3);
    core->tiles.actor_shadow.Reset(2);
    core->tiles.result_banner.Reset(6);
    core->tiles.result_score.Reset(5);
    core->tiles.result_actor.Reset(3);
}


extern "C" void LoadWateringMinigameGraphics(HarvestSpriteWateringCore * core)
{
    FillHardwareDma3(0, &BG_CHAR_BLOCKS[1][BG_CHAR_SIZE - TILE_SIZE_4BPP], TILE_SIZE_4BPP);
    FillHardwareDma3(0xFFFFFFFF, BG_SCREEN_BLOCKS[30], BG_SCREEN_SIZE);
    FillHardwareDma3(0xFFFFFFFF, BG_SCREEN_BLOCKS[31], BG_SCREEN_SIZE);
    Unpack(gWateringMinigameBg2TilemapLz, BG_SCREEN_BLOCKS[31]);
    Unpack(gWateringMinigameBg1TilemapLz, BG_SCREEN_BLOCKS[30]);
    Unpack(gWateringMinigameBgTilesLz, BG_CHAR_BLOCKS[0]);
    CopyHardwareDma3(gWateringMinigameBgPalettes, BG_PLTT_BANKS[1], BG_PLTT_SIZE);
    GetHardwareDisplayState(&core->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON);
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(1,
        BGCNT_PRIORITY(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(30));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(2,
        BGCNT_PRIORITY(2) | BGCNT_MOSAIC | BGCNT_SCREENBASE(31));
}

static inline void SetWateringDisplayOwner(WateringMinigameHandleOwner & owner,
    IndexedResourceHandle * handle)
{
    if (handle != owner.value)
        delete owner.value;
    owner.value = handle;
}

static inline void SetWateringDisplayOwner(WateringMinigameParametersOwner & owner,
    IndexedResourceSpriteParameters * parameters)
{
    if (parameters != owner.value)
        delete owner.value;
    owner.value = parameters;
}

// Index from the scene base before applying the offset of the soil or seedling grid.
static inline WateringMinigameParametersOwner * WateringGridSlot(
    HarvestSpriteWateringCore * core, i32 index, u32 offset)
{
    u8 * storage = reinterpret_cast<u8 *>(
        index * sizeof(WateringMinigameParametersOwner) + reinterpret_cast<uptr>(core));
    storage += offset;
    return reinterpret_cast<WateringMinigameParametersOwner *>(storage);
}

extern "C" void InitializeWateringMinigameDisplay(HarvestSpriteWateringCore * core)
{
    const u32 seedling_grid = offsetof(HarvestSpriteWateringCore, sprites_6A0_parameters);
    const u32 soil_grid = offsetof(HarvestSpriteWateringCore, sprites_618_parameters);
    i32 row, column, index;

    CopyHardwareDma3(gUiSharedPalette, reinterpret_cast<void *>(OBJ_PLTT + 11 * PLTT_SIZE_4BPP),
        PLTT_SIZE_4BPP);
    ResetWateringMinigameTiles(core);

    volatile u16 * timer_palette =
        reinterpret_cast<volatile u16 *>(OBJ_PLTT + 2 * PLTT_SIZE_4BPP + 5 * sizeof(u16));
    *timer_palette++ = *reinterpret_cast<volatile u16 *>(OBJ_PLTT + 11 * PLTT_SIZE_4BPP + sizeof(u16));
    *timer_palette++ = *reinterpret_cast<volatile u16 *>(OBJ_PLTT + 11 * PLTT_SIZE_4BPP + 2 * sizeof(u16));
    *timer_palette++ = RGB(31, 0, 0);
    *timer_palette = RGB(30, 26, 25);
    FillHardwareDma3(0, &core->timer_sprite, sizeof(core->timer_sprite));

#if defined(REGION_JP)
    char countdown_text[7];
    FormatFullWidthDecimal(core->seconds_remaining, countdown_text, 0);
    const u32 timer_x = 200;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    char countdown_text[4];
    FormatSignedDecimal(core->seconds_remaining, countdown_text, 0);
    const u32 timer_x = 208;
#endif
    timer_palette = reinterpret_cast<volatile u16 *>(OBJ_PLTT + 2 * PLTT_SIZE_4BPP);
    *timer_palette++ = RGB(0, 31, 0);
    *timer_palette++ = RGB(3, 24, 0);
    *timer_palette++ = RGB(21, 24, 19);
    *timer_palette++ = RGB(31, 31, 31);
    *timer_palette = RGB(24, 23, 20);

    core->timer_tiles.Clear();
    core->timer_tiles.DrawStringExt(0, 0, countdown_text, 0, 1);
    QueueObjTileTransfer(GetHardwareDmaQueue(&core->state), core->timer_tiles.TileData(),
        core->tiles.timer.GetTileIndex(), 0, core->timer_tiles.TileBytes());
    core->timer_sprite = InitializeMosaicSpriteOam(timer_x, 8,
        core->tiles.timer.GetTileIndex(), 2, 0, ST_OAM_SIZE_2, ST_OAM_H_RECTANGLE);

    SetWateringDisplayOwner(core->sprite_550_handle,
        new IndexedResourceHandle(core->start_banner_archive.value, 0, 256));
    SetWateringDisplayOwner(core->sprite_550_parameters, new IndexedResourceSpriteParameters);
    ResolveIndexedResourceHandle(core->sprite_550_handle.value, 0);
    core->sprite_550_parameters.value->x = 64;
    core->sprite_550_parameters.value->y = 64;
    IndexedResourceSpriteParameters * const start_banner = core->sprite_550_parameters.value;
    start_banner->tile_offset = core->tiles.round_banner.GetTileIndex();
    core->sprite_550_parameters.value->palette_offset = 3;
    core->sprite_550_parameters.value->mosaic = 1;
    core->sprite_550_group = core->sprite_550_handle.value->GetGroupData();
    QueueObjTileTransfer(GetHardwareDmaQueue(&core->state),
        core->sprite_550_group.tiles.GetData(), core->tiles.round_banner.GetTileIndex(),
        0, core->sprite_550_group.tiles.GetByteCount());
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
        core->sprite_550_group.palettes.GetData(), reinterpret_cast<void *>(OBJ_PLTT + 3 * PLTT_SIZE_4BPP),
        core->sprite_550_group.palettes.GetByteCount());

    SetWateringDisplayOwner(core->sprite_578_handle,
        new IndexedResourceHandle(core->golden_swirl_archive.value, 0, 256));
    SetWateringDisplayOwner(core->sprite_578_parameters, new IndexedResourceSpriteParameters);
    ResolveIndexedResourceHandle(core->sprite_578_handle.value, 0);
    core->sprite_578_parameters.value->x = 192;
    core->sprite_578_parameters.value->y = 0;
    IndexedResourceSpriteParameters * const swirl = core->sprite_578_parameters.value;
    swirl->tile_offset = core->tiles.golden_swirl.GetTileIndex();
    core->sprite_578_parameters.value->palette_offset = 7;
    core->sprite_578_parameters.value->priority = 1;
    core->sprite_578_parameters.value->mosaic = 1;
    core->sprite_578_group = core->sprite_578_handle.value->GetGroupData();
    QueueObjTileTransfer(GetHardwareDmaQueue(&core->state),
        core->sprite_578_group.tiles.GetData(), core->tiles.golden_swirl.GetTileIndex(),
        0, core->sprite_578_group.tiles.GetByteCount());
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
        core->sprite_578_group.palettes.GetData(), reinterpret_cast<void *>(OBJ_PLTT + 7 * PLTT_SIZE_4BPP),
        core->sprite_578_group.palettes.GetByteCount());

    SetWateringDisplayOwner(core->sprite_728_handle,
        new IndexedResourceHandle(core->emotion_bubble_archive.value, 0, 256));
    SetWateringDisplayOwner(core->sprite_728_parameters, new IndexedResourceSpriteParameters);
    ResolveIndexedResourceHandle(core->sprite_728_handle.value, 6);
    IndexedResourceSpriteParameters * const field_marker = core->sprite_728_parameters.value;
    field_marker->tile_offset = core->tiles.emotion_bubble.GetTileIndex();
    core->sprite_728_parameters.value->palette_offset = 8;
    core->sprite_728_parameters.value->mosaic = 1;
    core->sprite_728_group = core->sprite_728_handle.value->GetGroupData();
    QueueObjTileTransfer(GetHardwareDmaQueue(&core->state),
        core->sprite_728_group.tiles.GetData(), core->tiles.emotion_bubble.GetTileIndex(),
        0, core->sprite_728_group.tiles.GetByteCount());
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
        core->sprite_728_group.palettes.GetData(), reinterpret_cast<void *>(OBJ_PLTT + 8 * PLTT_SIZE_4BPP),
        core->sprite_728_group.palettes.GetByteCount());

    SetWateringDisplayOwner(core->sprite_5A0_handle,
        new IndexedResourceHandle(core->actor_archive.value, 0, 256));
    IndexedResourceSpriteParameters * actor = new IndexedResourceSpriteParameters;
    SetWateringDisplayOwner(core->sprite_5A0_parameters, actor);
    actor->x = core->sprite_x;
    actor->y = core->sprite_y;
    actor->tile_offset = core->tiles.player.GetTileIndex();
    core->sprite_5A0_parameters.value->palette_offset = 12;
    core->sprite_5A0_parameters.value->priority = 1;
    core->sprite_5A0_parameters.value->mosaic = 1;

    SetWateringDisplayOwner(core->actor_shadow_handle,
        new IndexedResourceHandle(core->actor_archive.value, 0, 256));
    SetWateringDisplayOwner(core->actor_shadow_parameters, new IndexedResourceSpriteParameters);
    ResolveIndexedResourceHandle(core->actor_shadow_handle.value, 2330);
    IndexedResourceSpriteParameters * const actor_effect = core->actor_shadow_parameters.value;
    actor_effect->tile_offset = core->tiles.actor_shadow.GetTileIndex();
    core->actor_shadow_parameters.value->palette_offset = 10;
    core->actor_shadow_parameters.value->priority = 1;
    core->actor_shadow_parameters.value->mosaic = 1;
    core->actor_shadow_group = core->actor_shadow_handle.value->GetGroupData();
    QueueObjTileTransfer(GetHardwareDmaQueue(&core->state),
        core->actor_shadow_group.tiles.GetData(), core->tiles.actor_shadow.GetTileIndex(),
        0, core->actor_shadow_group.tiles.GetByteCount());
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
        core->actor_shadow_group.palettes.GetData(), reinterpret_cast<void *>(OBJ_PLTT + 10 * PLTT_SIZE_4BPP),
        core->actor_shadow_group.palettes.GetByteCount());

    SetWateringDisplayOwner(core->sprite_5F0_handle,
        new IndexedResourceHandle(core->actor_archive.value, 0, 256));
    SetWateringDisplayOwner(core->sprite_5F0_parameters, new IndexedResourceSpriteParameters);
    const u32 first_sprite_animation = 1068;
    const u32 animations_per_sprite = 84;
    ResolveIndexedResourceHandle(core->sprite_5F0_handle.value,
        first_sprite_animation + core->sprite_variant * animations_per_sprite);
    core->sprite_5F0_parameters.value->x = core->sprite_x;
    core->sprite_5F0_parameters.value->y = core->sprite_y;
    IndexedResourceSpriteParameters * const selected_sprite = core->sprite_5F0_parameters.value;
    selected_sprite->tile_offset = core->tiles.cell_effect.GetTileIndex();
    core->sprite_5F0_parameters.value->palette_offset = 4;
    core->sprite_5F0_parameters.value->priority = 1;
    core->sprite_5F0_parameters.value->mosaic = 1;

    IndexedResourceHandle * foreground_cells = new IndexedResourceHandle(core->seedling_archive.value, 0, 256);
    SetWateringDisplayOwner(core->sprites_6A0_handle, foreground_cells);
    ResolveIndexedResourceHandle(foreground_cells, 0);
    for (row = 0; row < HarvestSpriteWateringCore::GRID_WIDTH; ++row) {
        ObjTileCollectionEntry const * row_tiles;
        for (column = 0; column < HarvestSpriteWateringCore::GRID_WIDTH; ++column) {
            index = row * HarvestSpriteWateringCore::GRID_WIDTH + column;
            {
                IndexedResourceSpriteParameters * parameters = new IndexedResourceSpriteParameters;
                SetWateringDisplayOwner(*WateringGridSlot(core, index, seedling_grid), parameters);
            }
            WateringGridSlot(core, index, seedling_grid)->value->x = 80 + column * 16;
            WateringGridSlot(core, index, seedling_grid)->value->y = 40 + row * 16;
            {
                IndexedResourceSpriteParameters * cell = WateringGridSlot(core, index, seedling_grid)->value;
                row_tiles = &core->tiles.seedlings;
                cell->tile_offset = row_tiles->GetTileIndex();
            }
            WateringGridSlot(core, index, seedling_grid)->value->palette_offset = 5;
            WateringGridSlot(core, index, seedling_grid)->value->priority = 1;
            WateringGridSlot(core, index, seedling_grid)->value->mosaic = 1;
        }
        core->sprites_6A0_group = core->sprites_6A0_handle.value->GetGroupData();
        QueueObjTileTransfer(GetHardwareDmaQueue(&core->state),
            core->sprites_6A0_group.tiles.GetData(), row_tiles->GetTileIndex(),
            0, core->sprites_6A0_group.tiles.GetByteCount());
        QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
            core->sprites_6A0_group.palettes.GetData(), reinterpret_cast<void *>(OBJ_PLTT + 5 * PLTT_SIZE_4BPP),
            core->sprites_6A0_group.palettes.GetByteCount());
    }

    IndexedResourceHandle * background_cells = new IndexedResourceHandle(core->soil_tile_archive.value, 0, 256);
    SetWateringDisplayOwner(core->sprites_618_handle, background_cells);
    ResolveIndexedResourceHandle(background_cells, 0);
    for (row = 0; row < HarvestSpriteWateringCore::GRID_WIDTH; ++row) {
        ObjTileCollectionEntry const * row_tiles;
        for (column = 0; column < HarvestSpriteWateringCore::GRID_WIDTH; ++column) {
            index = row * HarvestSpriteWateringCore::GRID_WIDTH + column;
            {
                IndexedResourceSpriteParameters * parameters = new IndexedResourceSpriteParameters;
                SetWateringDisplayOwner(*WateringGridSlot(core, index, soil_grid), parameters);
            }
            WateringGridSlot(core, index, soil_grid)->value->x = 80 + column * 16;
            WateringGridSlot(core, index, soil_grid)->value->y = 40 + row * 16;
            {
                IndexedResourceSpriteParameters * cell = WateringGridSlot(core, index, soil_grid)->value;
                row_tiles = &core->tiles.soil;
                cell->tile_offset = row_tiles->GetTileIndex();
            }
            WateringGridSlot(core, index, soil_grid)->value->palette_offset = 6;
            WateringGridSlot(core, index, soil_grid)->value->priority = 1;
            WateringGridSlot(core, index, soil_grid)->value->mosaic = 1;
        }
        core->sprites_618_group = core->sprites_618_handle.value->GetGroupData();
        QueueObjTileTransfer(GetHardwareDmaQueue(&core->state),
            core->sprites_618_group.tiles.GetData(), row_tiles->GetTileIndex(),
            0, core->sprites_618_group.tiles.GetByteCount());
        QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
            core->sprites_618_group.palettes.GetData(), reinterpret_cast<void *>(OBJ_PLTT + 6 * PLTT_SIZE_4BPP),
            core->sprites_618_group.palettes.GetByteCount());
    }

    // Keep the three DMA descriptor addresses in their original spill slots.
    KeepThumbStackOrder<61>();
}

extern "C" u16 GetWateringSpriteResourceIndex(HarvestSpriteWateringCore * core);

static inline void SubmitWateringFrameOam(HardwareSpriteBufferState * buffer,
    HardwareSpriteOamEntry const & sprite)
{
    u32 count = buffer->sprite_count;
    if (count < ARRAY_COUNT(buffer->sprites)) {
        HardwareSpriteOamWords & destination = buffer->sprites[count].words;
        HardwareSpriteOamWords const & words = reinterpret_cast<HardwareSpriteOamWords const &>(sprite);
        destination.position_and_mode = words.position_and_mode;
        destination.tile_palette = words.tile_palette;
        buffer->sprite_count = count + 1;
    }
}

static inline DmaTransferDescriptor * SetWateringFrameTransfer(DmaTransferDescriptor * transfer,
    void const * source, void * destination, u32 bytes)
{
    transfer->SetCopy(source, destination, bytes);
    return transfer;
}

static inline void UploadWateringFrameTiles(HardwareDmaQueue * queue,
    IndexedResourceTileUnit const * source, u32 tile, u32 bytes)
{
    DmaTransferDescriptor transfer;
    HardwareDmaQueue * destination = queue;
    destination->PushBack(*SetWateringFrameTransfer(&transfer, source, OBJ_VRAM_TILES[tile], bytes));
}

static inline void UploadWateringFramePalette(HardwareDmaQueue * queue,
    IndexedResourcePaletteRange const & range, void * address)
{
    DmaTransferDescriptor transfer;
    HardwareDmaQueue * destination;
    IndexedResourcePaletteBank const * data = range.data;
    IndexedResourcePaletteBank const * palette;
    palette = data;
    {
        u32 bytes = 0;
        if (palette != nullptr)
            bytes = range.byte_count;
        destination = queue;
        {
            DmaTransferDescriptor * descriptor =
                SetWateringFrameTransfer(&transfer, palette, address, bytes);
            destination->PushBack(*descriptor);
        }
    }
}

// Borrow the range after obtaining the buffer, and use it for both loads.
#define SUBMIT_WATERING_SPRITES(sprite_range, parameters) { \
    HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state); \
    IndexedResourceSpriteRange const * range; \
    range = &(sprite_range); \
    HardwareSpriteOamRecord const * data = range->data; \
    HardwareSpriteOamRecord const * sprites = data; \
    u16 count = 0; \
    if (sprites != nullptr) \
        count = range->count; \
    DrawIndexedResourceSprites(buffer, sprites, count, (parameters)); \
}

#define UPLOAD_WATERING_FRAME(group, tile, palette) { \
    { \
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state); \
        IndexedResourceTileRange const & tiles = (group).tiles; \
        IndexedResourceTileUnit const * data = tiles.data; \
        u32 index = (tile).GetTileIndex(); \
        UploadWateringFrameTiles(queue, data, index, tiles.GetByteCount()); \
    } \
    UploadWateringFramePalette(GetHardwareDmaQueue(&core->state), (group).palettes, OBJ_PLTT_BANKS[(palette)]); \
}

extern "C" void DrawWateringMinigameFrame(HarvestSpriteWateringCore * core)
{
    enum {
        EmotionPalette = 8,
        CellEffectPalette = 4,
        PlayerPalette = 12,
    };

    if (core->show_score_summary) {
        SUBMIT_WATERING_SPRITES(core->sprite_798_group.sprites, core->sprite_798_parameters.value)
        SUBMIT_WATERING_SPRITES(core->sprite_7C0_group.sprites, core->sprite_7C0_parameters.value)
        SUBMIT_WATERING_SPRITES(core->sprite_7E8_group.sprites, core->sprite_7E8_parameters.value)
        HardwareSpriteOamEntry const * sprite = core->result_sprites;
        i32 remaining = ARRAY_COUNT(core->result_sprites) - 1;
        do {
            SubmitWateringFrameOam(GetHardwareSpriteBuffer(&core->state), *sprite);
            ++sprite;
            --remaining;
        } while (remaining >= 0);
    }

    {
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        HardwareSpriteOamWords const * timer =
            reinterpret_cast<HardwareSpriteOamWords const *>(&core->timer_sprite);
        u32 count = buffer->sprite_count;
        if (count < ARRAY_COUNT(buffer->sprites)) {
            HardwareSpriteOamWords & destination = buffer->sprites[count].words;
            destination.position_and_mode = timer->position_and_mode;
            // Preserve the timer palette halfword load separately from the position word.
            enum { TimerPalette = offsetof(HarvestSpriteWateringCore, timer_sprite)
                                 + offsetof(HardwareSpriteOamWords, tile_palette) };
            u8 const * scene = reinterpret_cast<u8 const *>(core);
            destination.tile_palette = *reinterpret_cast<u16 const *>(scene + TimerPalette);
            buffer->sprite_count = count + 1;
        }
    }

    u32 phase = core->phase;
    if ((phase == 4 && core->animations_paused == 1) || (phase == 3 && core->unk_8A0 != 2))
        SUBMIT_WATERING_SPRITES(core->sprite_550_group.sprites, core->sprite_550_parameters.value)
    SUBMIT_WATERING_SPRITES(core->sprite_578_group.sprites, core->sprite_578_parameters.value)
    if (core->show_result_banner)
        SUBMIT_WATERING_SPRITES(core->result_banner_group.sprites, core->result_banner_parameters.value)

    if (core->motion_state == HarvestSpriteWateringCore::MOTION_WATER_MISS) {
        core->sprite_728_parameters.value->x = core->sprite_x - 8;
        core->sprite_728_parameters.value->y = core->sprite_y - 32;
        {
            WateringMinigameHandleOwner * handle = &core->sprite_728_handle;
            IndexedResourceUpdateResult update = UpdateIndexedResourceHandle(handle->value);
            if (update.flags.group_changed) {
                if (update.flags.wrapped)
                    handle->value->SetScrollDelta(0);
                core->sprite_728_group = handle->value->GetGroupData();
                UPLOAD_WATERING_FRAME(core->sprite_728_group, core->tiles.emotion_bubble, EmotionPalette)
            }
        }
        SUBMIT_WATERING_SPRITES(core->sprite_728_group.sprites, core->sprite_728_parameters.value)
    }

    if (core->unk_8C5) {
        u32 effect_phase = core->phase;
        if (effect_phase != 2 && effect_phase != 0) {
            core->sprite_5F0_parameters.value->x = core->sprite_x;
            core->sprite_5F0_parameters.value->y = core->sprite_y + 15;
        } else {
            core->sprite_5F0_parameters.value->x = core->cell_effect_x;
            core->sprite_5F0_parameters.value->y = core->cell_effect_y;
        }
        {
            WateringMinigameHandleOwner * handle = &core->sprite_5F0_handle;
            if (UpdateIndexedResourceHandle(handle->value).flags.group_changed) {
                core->sprite_5F0_group = handle->value->GetGroupData();
                UPLOAD_WATERING_FRAME(core->sprite_5F0_group, core->tiles.cell_effect, CellEffectPalette)
            }
        }
        SUBMIT_WATERING_SPRITES(core->sprite_5F0_group.sprites, core->sprite_5F0_parameters.value)
    }

    core->sprite_5A0_parameters.value->x = core->sprite_x;
    core->sprite_5A0_parameters.value->y = core->sprite_y;
    if (core->direction_changed) {
        IndexedResourceHandle * handle = core->sprite_5A0_handle.value;
        u16 index = GetWateringSpriteResourceIndex(core);
        ResolveIndexedResourceHandle(handle, index);
        core->direction_changed = 0;
    }
    {
        WateringMinigameHandleOwner * handle = &core->sprite_5A0_handle;
        if (UpdateIndexedResourceHandle(handle->value).flags.group_changed) {
            core->sprite_5A0_group = handle->value->GetGroupData();
            UPLOAD_WATERING_FRAME(core->sprite_5A0_group, core->tiles.player, PlayerPalette)
        }
    }
    SUBMIT_WATERING_SPRITES(core->sprite_5A0_group.sprites, core->sprite_5A0_parameters.value)

    {
        WateringMinigameParametersOwner const * cell = core->sprites_6A0_parameters;
        u8 const * sparkling = reinterpret_cast<u8 const *>(&core->cell_animations)
            + offsetof(WateringMinigameCellAnimationState, sparkling);
        i32 remaining = ARRAY_COUNT(core->cell_animations) - 1;
        do {
            if (*sparkling)
                SUBMIT_WATERING_SPRITES(core->sprites_6A0_group.sprites, cell->value)
            ++cell;
            sparkling += sizeof(WateringMinigameCellAnimationState);
            // Keep the countdown in the original low register around each draw.
            THUMB_REGISTER_SCOPE(2, --remaining);
        } while (remaining >= 0);
    }
    if (core->unk_96C) {
        core->actor_shadow_parameters.value->x = core->sprite_x;
        core->actor_shadow_parameters.value->y = core->sprite_y;
        SUBMIT_WATERING_SPRITES(core->actor_shadow_group.sprites, core->actor_shadow_parameters.value)
    }
    {
        WateringMinigameParametersOwner const * cell = core->sprites_618_parameters;
        WateringMinigameCellAnimationState const * animation = core->cell_animations;
        i32 remaining = ARRAY_COUNT(core->cell_animations) - 1;
        do {
            if (animation->watered)
                SUBMIT_WATERING_SPRITES(core->sprites_618_group.sprites, cell->value)
            ++cell;
            ++animation;
            // Keep the countdown in the original low register around each draw.
            THUMB_REGISTER_SCOPE(2, --remaining);
        } while (remaining >= 0);
    }
}

#undef UPLOAD_WATERING_FRAME
#undef SUBMIT_WATERING_SPRITES

WateringMinigameDifficulty const gWateringMinigameDifficulties[8] ALIGN(4) = {
    { 60,  3, 120 },
    { 60,  4, 120 },
    { 50,  5,  90 },
    { 50,  6,  90 },
    { 40,  7,  60 },
    { 40,  8,  60 },
    { 30,  9,  30 },
    { 30, 10,  30 },
};

extern "C" void UpdateWateringCountdown(HarvestSpriteWateringCore * core, i32 frame)
{
    if (frame == 60) {
        --core->seconds_remaining;
        if (core->seconds_remaining == 9)
            core->music_player_0.SetTempo(384);
#if defined(REGION_JP)
        char text[7]; // Three full-width digits and a terminator cover every u8 value.
        FormatFullWidthDecimal(core->seconds_remaining, text, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        char text[4];
        FormatSignedDecimal(core->seconds_remaining, text, 0);
#endif
        if (core->seconds_remaining <= 9) {
#if defined(REGION_JP)
            char const zero[] = "０";
            text[2] = text[0];
            text[3] = text[1];
            text[0] = zero[0];
            text[1] = zero[1];
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
            char const zero[] = "0";
            text[1] = text[0];
            text[0] = zero[0];
#endif
        }
        core->timer_tiles.Clear();
        if (core->seconds_remaining > 9) {
            core->timer_tiles.DrawStringExt(0, 0, text, 0, 1);
        } else {
            core->timer_tiles.DrawStringExt(0, 0, text, 0, 3);
        }
        QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
            core->timer_tiles.tiles, OBJ_VRAM_TILES[core->tiles.timer.GetTileIndex()],
            core->timer_tiles.TileBytes());
        if (core->seconds_remaining == 0) {
            core->watered_count = 0;
            core->phase = 5;
            core->music_player_0.SetTempo(256);
            core->music_player_2.Start(AUDIO_SFX_MINIGAME_TIME_UP);
        }
    }
}


void HarvestSpriteWateringCore::ConfigureDifficulty()
{
    HarvestSpriteInstructionPortraitOrder order = gWateringInstructionPortraitOrder;
    instruction_portrait_index = order.by_sprite_variant[sprite_variant];
    if (experience <= 2)
        difficulty_index = 0;
    else if (experience >= 3 && experience <= 5)
        difficulty_index = 1;
    else if (experience >= 6 && experience <= 8)
        difficulty_index = 2;
    else if (experience >= 9 && experience <= 10)
        difficulty_index = 3;
    else if (experience >= 11 && experience <= 13)
        difficulty_index = 4;
    else if (experience >= 14 && experience <= 16)
        difficulty_index = 5;
    else if (experience >= 17 && experience <= 19)
        difficulty_index = 6;
    else
        difficulty_index = 7;
    target_score = gWateringMinigameDifficulties[difficulty_index].plant_count * 3;
}


void HarvestSpriteWateringCore::ResetState()
{
    motion_state = 2;
    direction_changed = 1;
    unk_8C5 = 0;
    phase = 0;
    animations_paused = 0;
    unk_8A0 = 0;
    result_phase = 0;
    unk_8AC = 0;
    input_enabled = 1;
    watering_order_broken = 0;
    succeeded = 0;
    show_score_summary = 0;
    unk_96C = 1;
    show_result_banner = 0;
    ordered_watering_count = 0;
    watering_attempt_count = 0;
    total_watering_attempt_count = 0;
    mistake_count = 0;
    miss_frame = 0;
    watering_frame = 0;
    sprite_x = 120;
    sprite_y = 152;
    cursor_row = 0;
    cursor_column = 0;
    cell_offset_y = 0;
    cell_offset_x = 0;
    seconds_remaining = 25;
    cell_effect_y = 0;
    cell_effect_x = 0;
    watered_count = 0;
}

asm_unified(
    "thumb_func_start RunWateringMinigameInstructions\n"
    "RunWateringMinigameInstructions:\n"
    "push {r4, r5, r6, r7, lr}\n"
    "mov r7, sl\n"
    "mov r6, sb\n"
    "mov r5, r8\n"
    "push {r5, r6, r7}\n"
    "sub sp, #0xa8\n"
    "adds r7, r0, #0\n"
    "movs r0, #0\n"
    "str r0, [sp, #0x80]\n"
    "movs r1, #0\n"
    "str r1, [sp, #0x84]\n"
    "movs r2, #0\n"
    "str r2, [sp, #0x88]\n"
    "movs r3, #0\n"
    "str r3, [sp, #0x8c]\n"
    "movs r4, #0\n"
    "str r4, [sp, #0x90]\n"
    "movs r6, #0\n"
    "str r6, [sp, #0x94]\n"
    "str r0, [sp, #0x98]\n"
    "str r1, [sp, #0x9c]\n"
    "str r2, [sp, #0xa0]\n"
    "ldr r3, .Lwatering_11_00b0\n"
    "adds r0, r7, r3\n"
    "movs r1, #0x18\n"
    ".Lwatering_11_0032:\n"
    "strb r2, [r0]\n"
    "strb r2, [r0, #1]\n"
    "adds r0, #4\n"
    "subs r1, #1\n"
    "cmp r1, #0\n"
    "bge .Lwatering_11_0032\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDisplayState\n"
    "add r2, sp, #0xc\n"
    "movs r4, #0xba\n"
    "lsls r4, r4, #5\n"
    "adds r1, r4, #0\n"
    "strh r1, [r2]\n"
    "strh r1, [r0]\n"
    "ldr r6, .Lwatering_11_00b4\n"
    "ldr r0, [r6, r7]\n"
    "mov sl, r0\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareCoreState\n"
    "mov sb, r0\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "str r0, [sp, #0xa4]\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDisplayState\n"
    "adds r5, r0, #0\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareCommandList\n"
    "adds r4, r0, #0\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareInterruptList\n"
    "ldr r2, .Lwatering_11_00b8\n"
    "adds r1, r7, r2\n"
    "str r4, [sp]\n"
    "str r0, [sp, #4]\n"
    "str r1, [sp, #8]\n"
    "mov r0, sl\n"
    "mov r1, sb\n"
    "ldr r2, [sp, #0xa4]\n"
    "adds r3, r5, #0\n"
    "bl Update__C12UiStateOwnerP18HardwareInputStateP25HardwareSpriteBufferStateP20HardwareDisplayStateP18HardwareLinkedListP21HardwareInterruptListP23HardwareMusicPlayerSlot\n"
    "ldr r4, [r6, r7]\n"
    "adds r0, r7, #0\n"
    "bl GetWateringInstructionPortrait\n"
    "adds r1, r0, #0\n"
    "lsls r1, r1, #0x10\n"
    "lsrs r1, r1, #0x10\n"
    "adds r0, r4, #0\n"
    "bl ShowPortrait__C12UiStateOwnerUi\n"
    "ldr r3, .Lwatering_11_00bc\n"
    "adds r0, r7, r3\n"
    "bl .Lwatering_11_1440\n"
#if defined(REGION_JP)
    "movs r0, r0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_00b0: .word 0x904\n"
    ".Lwatering_11_00b4: .word 0x51c\n"
    ".Lwatering_11_00b8: .word 0x814\n"
    ".Lwatering_11_00bc: .word 0x89c\n"
    ".Lwatering_11_00c0:\n"
    "adds r0, r7, #0\n"
    "bl UpdateHardwareFrame\n"
    "adds r0, r7, #0\n"
    "bl UpdateHardwareInput\n"
    "ldr r6, .Lwatering_11_0128\n"
    "adds r4, r7, r6\n"
    "ldr r0, [r4]\n"
    "bl GetState__C12UiStateOwner\n"
    "adds r6, r0, #0\n"
    "ldr r4, [r4]\n"
    "mov sb, r4\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareCoreState\n"
    "mov r8, r0\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "mov sl, r0\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDisplayState\n"
    "adds r5, r0, #0\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareCommandList\n"
    "adds r4, r0, #0\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareInterruptList\n"
    "ldr r2, .Lwatering_11_012c\n"
    "adds r1, r7, r2\n"
    "str r4, [sp]\n"
    "str r0, [sp, #4]\n"
    "str r1, [sp, #8]\n"
    "mov r0, sb\n"
    "mov r1, r8\n"
    "mov r2, sl\n"
    "adds r3, r5, #0\n"
    "bl Update__C12UiStateOwnerP18HardwareInputStateP25HardwareSpriteBufferStateP20HardwareDisplayStateP18HardwareLinkedListP21HardwareInterruptListP23HardwareMusicPlayerSlot\n"
    "cmp r0, #6\n"
    "bls .Lwatering_11_011e\n"
    "b .Lwatering_11_0424\n"
    ".Lwatering_11_011e:\n"
    "lsls r0, r0, #2\n"
    "ldr r1, .Lwatering_11_0130\n"
    "adds r0, r0, r1\n"
    "ldr r0, [r0]\n"
    "mov pc, r0\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_0128: .word 0x51c\n"
    ".Lwatering_11_012c: .word 0x814\n"
    ".Lwatering_11_0130: .word .Lwatering_11_0134\n"
#if defined(REGION_JP)
    ".Lwatering_11_0134: .word .Lwatering_11_0150\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lwatering_11_0134:\n"
    ".word .Lwatering_11_0150\n"
#endif
    ".word .Lwatering_11_0424\n"
    ".word .Lwatering_11_0424\n"
    ".word .Lwatering_11_029c\n"
    ".word .Lwatering_11_0424\n"
    ".word .Lwatering_11_0424\n"
    ".word .Lwatering_11_0424\n"
    ".Lwatering_11_0150:\n"
    "ldr r3, [sp, #0x80]\n"
    "cmp r3, #8\n"
    "bne .Lwatering_11_0164\n"
    "ldr r4, .Lwatering_11_0160\n"
    "adds r1, r7, r4\n"
    "movs r0, #1\n"
    "str r0, [r1]\n"
    "b .Lwatering_11_0424\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_0160: .word 0x89c\n"
    ".Lwatering_11_0164:\n"
    "ldr r6, [sp, #0x80]\n"
    "cmp r6, #5\n"
    "bne .Lwatering_11_0228\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x9c]\n"
    "ldr r1, [sp, #0xa0]\n"
    "cmp r1, #0\n"
    "bne .Lwatering_11_0176\n"
    "b .Lwatering_11_0424\n"
    ".Lwatering_11_0176:\n"
    "ldr r2, .Lwatering_11_0218\n"
    "adds r0, r7, r2\n"
    "ldr r0, [r0]\n"
    "bl OpenUiWindow\n"
    "movs r3, #6\n"
    "str r3, [sp, #0x80]\n"
    "movs r4, #0\n"
    "str r4, [sp, #0x84]\n"
    "adds r0, r7, #0\n"
    "bl ResetState__25HarvestSpriteWateringCore\n"
    "movs r2, #0\n"
    "ldr r6, .Lwatering_11_021c\n"
    "adds r0, r7, r6\n"
    "movs r1, #0x18\n"
    ".Lwatering_11_0196:\n"
    "strb r2, [r0]\n"
    "strb r2, [r0, #1]\n"
    "adds r0, #4\n"
    "subs r1, #1\n"
    "cmp r1, #0\n"
    "bge .Lwatering_11_0196\n"
    "ldr r0, .Lwatering_11_0220\n"
    "adds r4, r7, r0\n"
    "ldr r2, [r4]\n"
    "ldr r1, [r2]\n"
    "rsbs r0, r1, #0\n"
    "orrs r0, r1\n"
    "cmp r0, #0\n"
    "blt .Lwatering_11_01d0\n"
    "ldr r1, .Lwatering_11_0224\n"
    "adds r0, r2, #0\n"
    "adds r0, #0xc\n"
    "movs r2, #1\n"
    "movs r3, #1\n"
    "bl EndHardwareBlend\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareCommandList\n"
    "ldr r2, [r0, #8]\n"
    "ldr r1, [r4]\n"
    "ldr r2, [r2, #0x10]\n"
    "bl _call_via_r2\n"
    ".Lwatering_11_01d0:\n"
    "ldr r0, [r4]\n"
    "ldr r0, [r0]\n"
    "rsbs r2, r0, #0\n"
    "orrs r2, r0\n"
    "cmp r2, #0\n"
    "bge .Lwatering_11_01f2\n"
    "ldr r1, .Lwatering_11_0220\n"
    "adds r4, r7, r1\n"
    ".Lwatering_11_01e0:\n"
    "adds r0, r7, #0\n"
    "bl UpdateHardwareFrame\n"
    "ldr r0, [r4]\n"
    "ldr r0, [r0]\n"
    "rsbs r2, r0, #0\n"
    "orrs r2, r0\n"
    "cmp r2, #0\n"
    "blt .Lwatering_11_01e0\n"
    ".Lwatering_11_01f2:\n"
    "ldr r2, .Lwatering_11_0220\n"
    "adds r4, r7, r2\n"
    "ldr r0, [r4]\n"
    "ldr r1, .Lwatering_11_0224\n"
    "adds r0, #0xc\n"
    "movs r2, #1\n"
    "movs r3, #1\n"
    "bl BeginHardwareBlend\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareCommandList\n"
    "ldr r2, [r0, #8]\n"
    "ldr r1, [r4]\n"
    "ldr r2, [r2, #0x10]\n"
    "bl _call_via_r2\n"
    "b .Lwatering_11_0424\n"
    ".align 2, 0\n"
    ".Lwatering_11_0218: .word 0x51c\n"
    ".Lwatering_11_021c: .word 0x904\n"
    ".Lwatering_11_0220: .word 0x544\n"
    ".Lwatering_11_0224: .word 0x889\n"
    ".Lwatering_11_0228:\n"
    "ldr r3, [sp, #0x80]\n"
    "cmp r3, #4\n"
    "bne .Lwatering_11_024c\n"
    "movs r4, #1\n"
    "str r4, [sp, #0x94]\n"
    "ldr r6, [sp, #0x98]\n"
    "cmp r6, #0\n"
    "bne .Lwatering_11_023a\n"
    "b .Lwatering_11_0424\n"
    ".Lwatering_11_023a:\n"
    "ldr r1, .Lwatering_11_0248\n"
    "adds r0, r7, r1\n"
    "ldr r0, [r0]\n"
    "bl OpenUiWindow\n"
    "movs r2, #5\n"
    "b .Lwatering_11_026a\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_0248: .word 0x51c\n"
    ".Lwatering_11_024c:\n"
    "ldr r4, [sp, #0x80]\n"
    "cmp r4, #3\n"
    "bne .Lwatering_11_0278\n"
    "movs r6, #1\n"
    "str r6, [sp, #0x8c]\n"
    "ldr r0, [sp, #0x90]\n"
    "cmp r0, #0\n"
    "bne .Lwatering_11_025e\n"
    "b .Lwatering_11_0424\n"
    ".Lwatering_11_025e:\n"
    "ldr r1, .Lwatering_11_0274\n"
    "adds r0, r7, r1\n"
    "ldr r0, [r0]\n"
    "bl OpenUiWindow\n"
    "movs r2, #4\n"
    ".Lwatering_11_026a:\n"
    "str r2, [sp, #0x80]\n"
    "movs r3, #0\n"
    "str r3, [sp, #0x84]\n"
    "b .Lwatering_11_0424\n"
    ".align 2, 0\n"
    ".Lwatering_11_0274: .word 0x51c\n"
    ".Lwatering_11_0278:\n"
    "ldr r4, .Lwatering_11_0298\n"
    "adds r0, r7, r4\n"
    "ldr r0, [r0]\n"
    "bl OpenUiWindow\n"
    "ldr r6, [sp, #0x80]\n"
    "cmp r6, #0\n"
    "bne .Lwatering_11_028a\n"
    "b .Lwatering_11_0424\n"
    ".Lwatering_11_028a:\n"
    "cmp r6, #6\n"
    "bne .Lwatering_11_0290\n"
    "b .Lwatering_11_0424\n"
    ".Lwatering_11_0290:\n"
    "adds r6, #1\n"
    "str r6, [sp, #0x80]\n"
    "b .Lwatering_11_0424\n"
    ".align 2, 0\n"
    ".Lwatering_11_0298: .word 0x51c\n"
    ".Lwatering_11_029c:\n"
    "cmp r6, #5\n"
    "bgt .Lwatering_11_02ac\n"
    "cmp r6, #4\n"
    "blt .Lwatering_11_02a6\n"
    "b .Lwatering_11_0424\n"
    ".Lwatering_11_02a6:\n"
    "cmp r6, #1\n"
    "beq .Lwatering_11_02c4\n"
    "b .Lwatering_11_02b2\n"
    ".Lwatering_11_02ac:\n"
    "cmp r6, #6\n"
    "bne .Lwatering_11_02b2\n"
    "b .Lwatering_11_03c4\n"
    ".Lwatering_11_02b2:\n"
    "ldr r1, .Lwatering_11_02c0\n"
    "adds r0, r7, r1\n"
    "ldr r0, [r0]\n"
    "bl CloseUiWindow\n"
    "b .Lwatering_11_0424\n"
    ".align 2, 0\n"
    ".Lwatering_11_02c0: .word 0x51c\n"
    ".Lwatering_11_02c4:\n"
    "ldr r2, [sp, #0x80]\n"
    "cmp r2, #8\n"
    "bls .Lwatering_11_02cc\n"
    "b .Lwatering_11_0424\n"
    ".Lwatering_11_02cc:\n"
    "lsls r0, r2, #2\n"
    "ldr r1, .Lwatering_11_02d8\n"
    "adds r0, r0, r1\n"
    "ldr r0, [r0]\n"
    "mov pc, r0\n"
    ".align 2, 0\n"
    ".Lwatering_11_02d8: .word .Lwatering_11_02dc\n"
#if defined(REGION_JP)
    ".Lwatering_11_02dc: .word .Lwatering_11_0300\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lwatering_11_02dc:\n"
    ".word .Lwatering_11_0300\n"
#endif
    ".word .Lwatering_11_0424\n"
    ".word .Lwatering_11_0320\n"
    ".word .Lwatering_11_0338\n"
    ".word .Lwatering_11_0350\n"
    ".word .Lwatering_11_0368\n"
    ".word .Lwatering_11_0380\n"
    ".word .Lwatering_11_0424\n"
    ".word .Lwatering_11_03ac\n"
    ".Lwatering_11_0300:\n"
    "ldr r3, .Lwatering_11_0310\n"
    "adds r0, r7, r3\n"
    "ldr r0, [r0]\n"
    "ldr r1, .Lwatering_11_0314\n"
    "ldr r2, .Lwatering_11_0318\n"
    "ldr r3, .Lwatering_11_031c\n"
    "b .Lwatering_11_038c\n"
    ".align 2, 0\n"
    ".Lwatering_11_0310: .word 0x51c\n"
    ".Lwatering_11_0314: .word gText_HarvestSpriteMiniGame_Watering_ExplanationQuestion\n"
    ".Lwatering_11_0318: .word gText_HarvestSpriteMiniGame_Watering_Yes\n"
    ".Lwatering_11_031c: .word gText_HarvestSpriteMiniGame_Watering_No\n"
    ".Lwatering_11_0320:\n"
    "ldr r4, .Lwatering_11_0330\n"
    "adds r0, r7, r4\n"
    "ldr r0, [r0]\n"
    "ldr r1, .Lwatering_11_0334\n"
    "bl SetUiWindowText\n"
    "b .Lwatering_11_0424\n"
    ".align 2, 0\n"
    ".Lwatering_11_0330: .word 0x51c\n"
    ".Lwatering_11_0334: .word gText_HarvestSpriteMiniGame_Watering_Introduction\n"
    ".Lwatering_11_0338:\n"
    "ldr r6, .Lwatering_11_0348\n"
    "adds r0, r7, r6\n"
    "ldr r0, [r0]\n"
    "ldr r1, .Lwatering_11_034c\n"
    "bl SetUiWindowText\n"
    "b .Lwatering_11_0424\n"
    ".align 2, 0\n"
    ".Lwatering_11_0348: .word 0x51c\n"
    ".Lwatering_11_034c: .word gText_HarvestSpriteMiniGame_Watering_Instructions\n"
    ".Lwatering_11_0350:\n"
    "ldr r1, .Lwatering_11_0360\n"
    "adds r0, r7, r1\n"
    "ldr r0, [r0]\n"
    "ldr r1, .Lwatering_11_0364\n"
    "bl SetUiWindowText\n"
    "b .Lwatering_11_0424\n"
    ".align 2, 0\n"
    ".Lwatering_11_0360: .word 0x51c\n"
    ".Lwatering_11_0364: .word gText_HarvestSpriteMiniGame_Watering_SuccessInstructions\n"
    ".Lwatering_11_0368:\n"
    "ldr r2, .Lwatering_11_0378\n"
    "adds r0, r7, r2\n"
    "ldr r0, [r0]\n"
    "ldr r1, .Lwatering_11_037c\n"
    "bl SetUiWindowText\n"
    "b .Lwatering_11_0424\n"
    ".align 2, 0\n"
    ".Lwatering_11_0378: .word 0x51c\n"
    ".Lwatering_11_037c: .word gText_HarvestSpriteMiniGame_Watering_MistakeWarning\n"
    ".Lwatering_11_0380:\n"
    "ldr r3, .Lwatering_11_039c\n"
    "adds r0, r7, r3\n"
    "ldr r0, [r0]\n"
    "ldr r1, .Lwatering_11_03a0\n"
    "ldr r2, .Lwatering_11_03a4\n"
    "ldr r3, .Lwatering_11_03a8\n"
    ".Lwatering_11_038c:\n"
    "movs r4, #0\n"
    "str r4, [sp]\n"
    "str r4, [sp, #4]\n"
    "str r4, [sp, #8]\n"
    "bl SetUiWindowPromptChoices\n"
    "b .Lwatering_11_0424\n"
    ".align 2, 0\n"
    ".Lwatering_11_039c: .word 0x51c\n"
    ".Lwatering_11_03a0: .word gText_HarvestSpriteMiniGame_Watering_UnderstandQuestion\n"
    ".Lwatering_11_03a4: .word gText_HarvestSpriteMiniGame_Watering_UnderstandYes\n"
    ".Lwatering_11_03a8: .word gText_HarvestSpriteMiniGame_Watering_UnderstandAgain\n"
    ".Lwatering_11_03ac:\n"
    "ldr r4, .Lwatering_11_03bc\n"
    "adds r0, r7, r4\n"
    "ldr r0, [r0]\n"
    "ldr r1, .Lwatering_11_03c0\n"
    "bl SetUiWindowText\n"
    "b .Lwatering_11_0424\n"
    ".align 2, 0\n"
    ".Lwatering_11_03bc: .word 0x51c\n"
    ".Lwatering_11_03c0: .word gText_HarvestSpriteMiniGame_Watering_Start\n"
    ".Lwatering_11_03c4:\n"
    "ldr r6, .Lwatering_11_03d8\n"
    "adds r0, r7, r6\n"
    "ldr r0, [r0]\n"
    "bl GetChoiceResult__C12UiStateOwner\n"
    "cmp r0, #1\n"
    "beq .Lwatering_11_03dc\n"
    "cmp r0, #2\n"
    "beq .Lwatering_11_03f4\n"
    "b .Lwatering_11_0424\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_03d8: .word 0x51c\n"
    ".Lwatering_11_03dc:\n"
    "ldr r0, [sp, #0x80]\n"
    "cmp r0, #0\n"
    "bne .Lwatering_11_03e8\n"
    "movs r1, #1\n"
    "str r1, [sp, #0x80]\n"
    "b .Lwatering_11_0424\n"
    ".Lwatering_11_03e8:\n"
    "ldr r2, [sp, #0x80]\n"
    "cmp r2, #6\n"
    "bne .Lwatering_11_0424\n"
    "movs r3, #7\n"
    "str r3, [sp, #0x80]\n"
    "b .Lwatering_11_0424\n"
    ".Lwatering_11_03f4:\n"
    "ldr r4, [sp, #0x80]\n"
    "cmp r4, #0\n"
    "bne .Lwatering_11_0400\n"
    "movs r6, #7\n"
    "str r6, [sp, #0x80]\n"
    "b .Lwatering_11_0424\n"
    ".Lwatering_11_0400:\n"
    "ldr r0, [sp, #0x80]\n"
    "cmp r0, #6\n"
    "bne .Lwatering_11_0424\n"
    "movs r1, #1\n"
    "str r1, [sp, #0x80]\n"
    "movs r2, #0\n"
    "str r2, [sp, #0x84]\n"
    "movs r3, #0\n"
    "str r3, [sp, #0x8c]\n"
    "movs r4, #0\n"
    "str r4, [sp, #0x90]\n"
    "movs r6, #0\n"
    "str r6, [sp, #0x94]\n"
    "movs r0, #0\n"
    "str r0, [sp, #0x98]\n"
    "movs r1, #0\n"
    "str r1, [sp, #0x9c]\n"
    "str r2, [sp, #0xa0]\n"
    ".Lwatering_11_0424:\n"
    "ldr r3, [sp, #0x80]\n"
    "cmp r3, #4\n"
    "bne .Lwatering_11_042c\n"
    "b .Lwatering_11_08e8\n"
    ".Lwatering_11_042c:\n"
    "cmp r3, #4\n"
    "bgt .Lwatering_11_0438\n"
    "cmp r3, #3\n"
    "beq .Lwatering_11_0446\n"
    "bl .Lwatering_11_1436\n"
    ".Lwatering_11_0438:\n"
    "ldr r4, [sp, #0x80]\n"
    "cmp r4, #5\n"
    "bne .Lwatering_11_0442\n"
    "bl .Lwatering_11_0ddc\n"
    ".Lwatering_11_0442:\n"
    "bl .Lwatering_11_1436\n"
    ".Lwatering_11_0446:\n"
    "ldr r6, [sp, #0x8c]\n"
    "cmp r6, #0\n"
    "bne .Lwatering_11_0450\n"
    "bl .Lwatering_11_1436\n"
    ".Lwatering_11_0450:\n"
    "ldr r0, [sp, #0x84]\n"
    "cmp r0, #0\n"
    "bne .Lwatering_11_04a4\n"
    "ldr r2, .Lwatering_11_0494\n"
    "adds r1, r7, r2\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "ldr r3, .Lwatering_11_0498\n"
    "adds r0, r7, r3\n"
    "movs r1, #0xbe\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "add r0, sp, #0x10\n"
    "adds r1, r7, #0\n"
    "movs r2, #1\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x10]\n"
    "adds r0, #8\n"
    "ldr r4, .Lwatering_11_049c\n"
    "adds r1, r7, r4\n"
    "strb r0, [r1]\n"
    "add r0, sp, #0x14\n"
    "adds r1, r7, #0\n"
    "movs r2, #1\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x14]\n"
    "lsrs r0, r0, #8\n"
    "adds r0, #0x18\n"
    "ldr r6, .Lwatering_11_04a0\n"
    "adds r1, r7, r6\n"
    "bl .Lwatering_11_0e24\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_0494: .word 0x8c5\n"
    ".Lwatering_11_0498: .word 0x818\n"
    ".Lwatering_11_049c: .word 0x97d\n"
    ".Lwatering_11_04a0: .word 0x97e\n"
    ".Lwatering_11_04a4:\n"
    "ldr r0, [sp, #0x84]\n"
    "cmp r0, #0x14\n"
    "bne .Lwatering_11_04b8\n"
    "ldr r2, .Lwatering_11_04b4\n"
    "adds r1, r7, r2\n"
    "bl .Lwatering_11_0e46\n"
#if defined(REGION_JP)
    "movs r0, r0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_04b4: .word 0x908\n"
    ".Lwatering_11_04b8:\n"
    "ldr r3, [sp, #0x84]\n"
    "cmp r3, #0x1e\n"
    "bne .Lwatering_11_0510\n"
    "ldr r4, .Lwatering_11_0500\n"
    "adds r1, r7, r4\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "add r0, sp, #0x18\n"
    "adds r1, r7, #0\n"
    "movs r2, #0x17\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x18]\n"
    "adds r0, #8\n"
    "ldr r6, .Lwatering_11_0504\n"
    "adds r1, r7, r6\n"
    "strb r0, [r1]\n"
    "add r0, sp, #0x1c\n"
    "adds r1, r7, #0\n"
    "movs r2, #0x17\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x1c]\n"
    "lsrs r0, r0, #8\n"
    "adds r0, #0x18\n"
    "ldr r2, .Lwatering_11_0508\n"
    "adds r1, r7, r2\n"
    "strb r0, [r1]\n"
    "ldr r3, .Lwatering_11_050c\n"
    "adds r0, r7, r3\n"
    ".Lwatering_11_04f4:\n"
    "movs r1, #0xbe\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "movs r5, #0x1f\n"
    "bl .Lwatering_11_1434\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_0500: .word 0x8c5\n"
    ".Lwatering_11_0504: .word 0x97d\n"
    ".Lwatering_11_0508: .word 0x97e\n"
    ".Lwatering_11_050c: .word 0x818\n"
    ".Lwatering_11_0510:\n"
    "ldr r4, [sp, #0x84]\n"
    "cmp r4, #0x32\n"
    "bne .Lwatering_11_0520\n"
    "movs r6, #0x96\n"
    "lsls r6, r6, #4\n"
    "adds r1, r7, r6\n"
    "bl .Lwatering_11_0eb8\n"
    ".Lwatering_11_0520:\n"
    "ldr r0, [sp, #0x84]\n"
    "cmp r0, #0x3c\n"
    "bne .Lwatering_11_0610\n"
    "ldr r1, .Lwatering_11_05f8\n"
    "adds r0, r7, r1\n"
    "movs r1, #0\n"
    "strb r1, [r0]\n"
    "ldr r2, .Lwatering_11_05fc\n"
    "adds r0, r7, r2\n"
    "strb r1, [r0]\n"
    "movs r3, #0x96\n"
    "lsls r3, r3, #4\n"
    "adds r0, r7, r3\n"
    "strb r1, [r0]\n"
    "ldr r6, .Lwatering_11_0600\n"
    "adds r4, r7, r6\n"
    "ldr r2, [r4]\n"
    "ldr r1, [r2]\n"
    "rsbs r0, r1, #0\n"
    "orrs r0, r1\n"
    "cmp r0, #0\n"
    "blt .Lwatering_11_056a\n"
    "ldr r1, .Lwatering_11_0604\n"
    "adds r0, r2, #0\n"
    "adds r0, #0xc\n"
    "movs r2, #1\n"
    "movs r3, #1\n"
    "bl EndHardwareBlend\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareCommandList\n"
    "ldr r2, [r0, #8]\n"
    "ldr r1, [r4]\n"
    "ldr r2, [r2, #0x10]\n"
    "bl _call_via_r2\n"
    ".Lwatering_11_056a:\n"
    "ldr r0, [r4]\n"
    "ldr r0, [r0]\n"
    "rsbs r2, r0, #0\n"
    "orrs r2, r0\n"
    "movs r5, #0x3d\n"
    "cmp r2, #0\n"
    "bge .Lwatering_11_0594\n"
    ".Lwatering_11_0578:\n"
    "adds r0, r7, #0\n"
    "bl UpdateHardwareFrame\n"
    "adds r0, r7, #0\n"
    "bl DrawWateringMinigameFrame\n"
    "ldr r1, .Lwatering_11_0600\n"
    "adds r0, r7, r1\n"
    "ldr r0, [r0]\n"
    "ldr r0, [r0]\n"
    "rsbs r2, r0, #0\n"
    "orrs r2, r0\n"
    "cmp r2, #0\n"
    "blt .Lwatering_11_0578\n"
    ".Lwatering_11_0594:\n"
    "ldr r2, .Lwatering_11_0600\n"
    "adds r4, r7, r2\n"
    "ldr r0, [r4]\n"
    "ldr r1, .Lwatering_11_0604\n"
    "adds r0, #0xc\n"
    "movs r2, #1\n"
    "movs r3, #1\n"
    "bl BeginHardwareBlend\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareCommandList\n"
    "ldr r2, [r0, #8]\n"
    "ldr r1, [r4]\n"
    "ldr r2, [r2, #0x10]\n"
    "bl _call_via_r2\n"
    "ldr r3, .Lwatering_11_0608\n"
    "adds r1, r7, r3\n"
    "movs r0, #0x78\n"
    "strb r0, [r1]\n"
    "ldr r6, .Lwatering_11_060c\n"
    "adds r1, r7, r6\n"
    "movs r0, #0x51\n"
    "strb r0, [r1]\n"
    "ldr r0, [r4]\n"
    "ldr r0, [r0]\n"
    "rsbs r1, r0, #0\n"
    "orrs r1, r0\n"
    "cmp r1, #0\n"
    "blt .Lwatering_11_05d6\n"
    "bl .Lwatering_11_1434\n"
    ".Lwatering_11_05d6:\n"
    "adds r0, r7, #0\n"
    "bl UpdateHardwareFrame\n"
    "adds r0, r7, #0\n"
    "bl DrawWateringMinigameFrame\n"
    "ldr r1, .Lwatering_11_0600\n"
    "adds r0, r7, r1\n"
    "ldr r0, [r0]\n"
    "ldr r0, [r0]\n"
    "rsbs r1, r0, #0\n"
    "orrs r1, r0\n"
    "cmp r1, #0\n"
    "blt .Lwatering_11_05d6\n"
    "bl .Lwatering_11_1434\n"
#if defined(REGION_JP)
    "movs r0, r0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_05f8: .word 0x8c5\n"
    ".Lwatering_11_05fc: .word 0x908\n"
    ".Lwatering_11_0600: .word 0x544\n"
    ".Lwatering_11_0604: .word 0x889\n"
    ".Lwatering_11_0608: .word 0x8b4\n"
    ".Lwatering_11_060c: .word 0x8b5\n"
    ".Lwatering_11_0610:\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "ldr r2, [sp, #0x84]\n"
    "cmp r2, #0x3c\n"
    "bgt .Lwatering_11_061e\n"
    "bl .Lwatering_11_1434\n"
    ".Lwatering_11_061e:\n"
    "ldr r3, .Lwatering_11_0638\n"
    "adds r0, r7, r3\n"
    "ldr r0, [r0]\n"
    "cmp r0, #8\n"
    "bls .Lwatering_11_062c\n"
    "bl .Lwatering_11_1434\n"
    ".Lwatering_11_062c:\n"
    "lsls r0, r0, #2\n"
    "ldr r1, .Lwatering_11_063c\n"
    "adds r0, r0, r1\n"
    "ldr r0, [r0]\n"
    "mov pc, r0\n"
    ".align 2, 0\n"
    ".Lwatering_11_0638: .word 0x8bc\n"
    ".Lwatering_11_063c: .word .Lwatering_11_0640\n"
#if defined(REGION_JP)
    ".Lwatering_11_0640: .word .Lwatering_11_0664\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lwatering_11_0640:\n"
    ".word .Lwatering_11_0664\n"
#endif
    ".word .Lwatering_11_1434\n"
    ".word .Lwatering_11_06d8\n"
    ".word .Lwatering_11_06f0\n"
    ".word .Lwatering_11_076c\n"
    ".word .Lwatering_11_07a4\n"
    ".word .Lwatering_11_07d8\n"
    ".word .Lwatering_11_0810\n"
    ".word .Lwatering_11_0848\n"
    ".Lwatering_11_0664:\n"
    "movs r4, #0x8c\n"
    "lsls r4, r4, #4\n"
    "adds r1, r7, r4\n"
    "movs r0, #2\n"
    "str r0, [r1]\n"
    "ldr r6, .Lwatering_11_06c4\n"
    "adds r1, r7, r6\n"
    "movs r0, #8\n"
    "str r0, [r1]\n"
    "ldr r1, .Lwatering_11_06c8\n"
    "adds r0, r7, r1\n"
    "movs r2, #1\n"
    "strb r2, [r0]\n"
    "ldr r3, .Lwatering_11_06cc\n"
    "adds r1, r7, r3\n"
    "ldrb r0, [r1]\n"
    "subs r0, #0xa\n"
    "strb r0, [r1]\n"
    "adds r4, #5\n"
    "adds r0, r7, r4\n"
    "strb r2, [r0]\n"
    "subs r6, #0xa4\n"
    "adds r0, r7, r6\n"
    "movs r1, #0xbe\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "add r0, sp, #0x20\n"
    "adds r1, r7, #0\n"
    "movs r2, #1\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x20]\n"
    "adds r0, #8\n"
    "ldr r2, .Lwatering_11_06d0\n"
    "adds r1, r7, r2\n"
    "strb r0, [r1]\n"
    "add r0, sp, #0x24\n"
    "adds r1, r7, #0\n"
    "movs r2, #1\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x24]\n"
    "lsrs r0, r0, #8\n"
    "adds r0, #0x18\n"
    "ldr r3, .Lwatering_11_06d4\n"
    "adds r1, r7, r3\n"
    "bl .Lwatering_11_1322\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_06c4: .word 0x8bc\n"
    ".Lwatering_11_06c8: .word 0x8c4\n"
    ".Lwatering_11_06cc: .word 0x8b5\n"
    ".Lwatering_11_06d0: .word 0x97d\n"
    ".Lwatering_11_06d4: .word 0x97e\n"
    ".Lwatering_11_06d8:\n"
    "ldr r4, .Lwatering_11_06e8\n"
    "adds r1, r7, r4\n"
    "movs r0, #5\n"
    "str r0, [r1]\n"
    "ldr r6, .Lwatering_11_06ec\n"
    "adds r1, r7, r6\n"
    "bl .Lwatering_11_1320\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_06e8: .word 0x8bc\n"
    ".Lwatering_11_06ec: .word 0x8c4\n"
    ".Lwatering_11_06f0:\n"
    "movs r0, #0x8c\n"
    "lsls r0, r0, #4\n"
    "adds r1, r7, r0\n"
    "movs r0, #6\n"
    "str r0, [r1]\n"
    "ldr r2, .Lwatering_11_0750\n"
    "adds r1, r7, r2\n"
    "movs r0, #8\n"
    "str r0, [r1]\n"
    "ldr r3, .Lwatering_11_0754\n"
    "adds r0, r7, r3\n"
    "movs r2, #1\n"
    "strb r2, [r0]\n"
    "ldr r4, .Lwatering_11_0758\n"
    "adds r1, r7, r4\n"
    "ldrb r0, [r1]\n"
    "subs r0, #0xa\n"
    "strb r0, [r1]\n"
    "ldr r6, .Lwatering_11_075c\n"
    "adds r0, r7, r6\n"
    "strb r2, [r0]\n"
    "ldr r1, .Lwatering_11_0760\n"
    "adds r0, r7, r1\n"
    "movs r1, #0xbe\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "add r0, sp, #0x28\n"
    "adds r1, r7, #0\n"
    "movs r2, #0x17\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x28]\n"
    "adds r0, #8\n"
    "ldr r2, .Lwatering_11_0764\n"
    "adds r1, r7, r2\n"
    "strb r0, [r1]\n"
    "add r0, sp, #0x2c\n"
    "adds r1, r7, #0\n"
    "movs r2, #0x17\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x2c]\n"
    "lsrs r0, r0, #8\n"
    "adds r0, #0x18\n"
    "ldr r3, .Lwatering_11_0768\n"
    "adds r1, r7, r3\n"
    "bl .Lwatering_11_1322\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_0750: .word 0x8bc\n"
    ".Lwatering_11_0754: .word 0x8c4\n"
    ".Lwatering_11_0758: .word 0x8b5\n"
    ".Lwatering_11_075c: .word 0x8c5\n"
    ".Lwatering_11_0760: .word 0x818\n"
    ".Lwatering_11_0764: .word 0x97d\n"
    ".Lwatering_11_0768: .word 0x97e\n"
    ".Lwatering_11_076c:\n"
    "ldr r4, .Lwatering_11_0798\n"
    "adds r1, r7, r4\n"
    "ldrb r0, [r1]\n"
    "subs r0, #1\n"
    "movs r2, #0\n"
    "strb r0, [r1]\n"
    "lsls r0, r0, #0x18\n"
    "lsrs r0, r0, #0x18\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r0, #0x68\n"
    "beq .Lwatering_11_0788\n"
    "bl .Lwatering_11_1434\n"
    ".Lwatering_11_0788:\n"
    "ldr r6, .Lwatering_11_079c\n"
    "adds r0, r7, r6\n"
    "str r2, [r0]\n"
    "ldr r0, .Lwatering_11_07a0\n"
    "adds r1, r7, r0\n"
    "bl .Lwatering_11_1340\n"
#if defined(REGION_JP)
    "movs r0, r0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_0798: .word 0x8b4\n"
    ".Lwatering_11_079c: .word 0x8bc\n"
    ".Lwatering_11_07a0: .word 0x8c4\n"
    ".Lwatering_11_07a4:\n"
    "ldr r2, .Lwatering_11_07cc\n"
    "adds r1, r7, r2\n"
    "ldrb r0, [r1]\n"
    "adds r0, #1\n"
    "strb r0, [r1]\n"
    "lsls r0, r0, #0x18\n"
    "lsrs r0, r0, #0x18\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r0, #0x88\n"
    "beq .Lwatering_11_07be\n"
    "bl .Lwatering_11_1434\n"
    ".Lwatering_11_07be:\n"
    "ldr r3, .Lwatering_11_07d0\n"
    "adds r1, r7, r3\n"
    "movs r0, #7\n"
    "str r0, [r1]\n"
    "ldr r4, .Lwatering_11_07d4\n"
    "bl .Lwatering_11_133e\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_07cc: .word 0x8b4\n"
    ".Lwatering_11_07d0: .word 0x8bc\n"
    ".Lwatering_11_07d4: .word 0x8c4\n"
    ".Lwatering_11_07d8:\n"
    "ldr r6, .Lwatering_11_0804\n"
    "adds r1, r7, r6\n"
    "ldrb r0, [r1]\n"
    "subs r0, #1\n"
    "strb r0, [r1]\n"
    "lsls r0, r0, #0x18\n"
    "lsrs r0, r0, #0x18\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r0, #0x31\n"
    "beq .Lwatering_11_07f2\n"
    "bl .Lwatering_11_1434\n"
    ".Lwatering_11_07f2:\n"
    "ldr r0, .Lwatering_11_0808\n"
    "adds r1, r7, r0\n"
    "movs r0, #4\n"
    "str r0, [r1]\n"
    "ldr r2, .Lwatering_11_080c\n"
    "adds r1, r7, r2\n"
    "bl .Lwatering_11_1340\n"
#if defined(REGION_JP)
    "movs r0, r0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_0804: .word 0x8b5\n"
    ".Lwatering_11_0808: .word 0x8bc\n"
    ".Lwatering_11_080c: .word 0x8c4\n"
    ".Lwatering_11_0810:\n"
    "ldr r3, .Lwatering_11_083c\n"
    "adds r1, r7, r3\n"
    "ldrb r0, [r1]\n"
    "adds r0, #1\n"
    "strb r0, [r1]\n"
    "lsls r0, r0, #0x18\n"
    "lsrs r0, r0, #0x18\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r0, #0x71\n"
    "beq .Lwatering_11_082a\n"
    "bl .Lwatering_11_1434\n"
    ".Lwatering_11_082a:\n"
    "ldr r4, .Lwatering_11_0840\n"
    "adds r1, r7, r4\n"
    "movs r0, #3\n"
    "str r0, [r1]\n"
    "ldr r6, .Lwatering_11_0844\n"
    "adds r1, r7, r6\n"
    "bl .Lwatering_11_1340\n"
#if defined(REGION_JP)
    "movs r0, r0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_083c: .word 0x8b5\n"
    ".Lwatering_11_0840: .word 0x8bc\n"
    ".Lwatering_11_0844: .word 0x8c4\n"
    ".Lwatering_11_0848:\n"
    "ldr r0, [sp, #0x88]\n"
    "adds r0, #1\n"
    "str r0, [sp, #0x88]\n"
    "cmp r0, #0x14\n"
    "bne .Lwatering_11_0880\n"
    "movs r1, #0x8c\n"
    "lsls r1, r1, #4\n"
    "adds r0, r7, r1\n"
    "ldr r0, [r0]\n"
    "cmp r0, #6\n"
    "bne .Lwatering_11_0868\n"
    "movs r2, #0x96\n"
    "lsls r2, r2, #4\n"
    "adds r1, r7, r2\n"
    "bl .Lwatering_11_1320\n"
    ".Lwatering_11_0868:\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r0, #2\n"
    "beq .Lwatering_11_0874\n"
    "bl .Lwatering_11_1434\n"
    ".Lwatering_11_0874:\n"
    "ldr r3, .Lwatering_11_087c\n"
    "adds r1, r7, r3\n"
    "bl .Lwatering_11_1340\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_087c: .word 0x908\n"
    ".Lwatering_11_0880:\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "ldr r4, [sp, #0x88]\n"
    "cmp r4, #0x3c\n"
    "beq .Lwatering_11_088e\n"
    "bl .Lwatering_11_1434\n"
    ".Lwatering_11_088e:\n"
    "movs r6, #0\n"
    "str r6, [sp, #0x88]\n"
    "ldr r1, .Lwatering_11_08dc\n"
    "adds r0, r7, r1\n"
    "strb r6, [r0]\n"
    "ldr r3, .Lwatering_11_08e0\n"
    "adds r4, r7, r3\n"
    "movs r6, #0x8c\n"
    "lsls r6, r6, #4\n"
    "adds r1, r7, r6\n"
    "ldr r0, [r1]\n"
    "str r0, [r4]\n"
    "ldr r0, .Lwatering_11_08e4\n"
    "adds r3, r7, r0\n"
    "movs r0, #1\n"
    "strb r0, [r3]\n"
    "subs r6, #0xb\n"
    "adds r2, r7, r6\n"
    "ldrb r0, [r2]\n"
    "adds r0, #0xa\n"
    "strb r0, [r2]\n"
    "ldr r1, [r1]\n"
    "cmp r1, #2\n"
    "beq .Lwatering_11_08c2\n"
    "bl .Lwatering_11_1434\n"
    ".Lwatering_11_08c2:\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x90]\n"
    "adds r6, #0x53\n"
    "add r0, sp, #0x88\n"
    "ldrb r0, [r0]\n"
    "strb r0, [r6, r7]\n"
    "adds r6, #0x58\n"
    "add r0, sp, #0x88\n"
    "ldrb r0, [r0]\n"
    "strb r0, [r6, r7]\n"
    "str r1, [r4]\n"
    "add r1, sp, #0x90\n"
    "b .Lwatering_11_0dbe\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_08dc: .word 0x8c5\n"
    ".Lwatering_11_08e0: .word 0x8bc\n"
    ".Lwatering_11_08e4: .word 0x8c4\n"
    ".Lwatering_11_08e8:\n"
    "ldr r4, [sp, #0x94]\n"
    "cmp r4, #0\n"
    "bne .Lwatering_11_08f2\n"
    "bl .Lwatering_11_1436\n"
    ".Lwatering_11_08f2:\n"
    "ldr r6, [sp, #0x84]\n"
    "cmp r6, #0\n"
    "bne .Lwatering_11_094c\n"
    "ldr r0, .Lwatering_11_093c\n"
    "adds r1, r7, r0\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "add r0, sp, #0x30\n"
    "adds r1, r7, #0\n"
    "movs r2, #3\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x30]\n"
    "adds r0, #8\n"
    "ldr r2, .Lwatering_11_0940\n"
    "adds r1, r7, r2\n"
    "strb r0, [r1]\n"
    "add r0, sp, #0x34\n"
    "adds r1, r7, #0\n"
    "movs r2, #3\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x34]\n"
    "lsrs r0, r0, #8\n"
    "adds r0, #0x18\n"
    "ldr r3, .Lwatering_11_0944\n"
    "adds r1, r7, r3\n"
    "strb r0, [r1]\n"
    "ldr r4, .Lwatering_11_0948\n"
    "adds r0, r7, r4\n"
    "movs r1, #0xbe\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "movs r5, #1\n"
    "bl .Lwatering_11_1434\n"
#if defined(REGION_JP)
    "movs r0, r0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_093c: .word 0x8c5\n"
    ".Lwatering_11_0940: .word 0x97d\n"
    ".Lwatering_11_0944: .word 0x97e\n"
    ".Lwatering_11_0948: .word 0x818\n"
    ".Lwatering_11_094c:\n"
    "ldr r6, [sp, #0x84]\n"
    "cmp r6, #0x14\n"
    "bne .Lwatering_11_095a\n"
    "movs r0, #0x91\n"
    "lsls r0, r0, #4\n"
    "adds r1, r7, r0\n"
    "b .Lwatering_11_0e46\n"
    ".Lwatering_11_095a:\n"
    "ldr r1, [sp, #0x84]\n"
    "cmp r1, #0x1e\n"
    "bne .Lwatering_11_09a8\n"
    "ldr r2, .Lwatering_11_0998\n"
    "adds r1, r7, r2\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "add r0, sp, #0x38\n"
    "adds r1, r7, #0\n"
    "movs r2, #0x14\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x38]\n"
    "adds r0, #8\n"
    "ldr r3, .Lwatering_11_099c\n"
    "adds r1, r7, r3\n"
    "strb r0, [r1]\n"
    "add r0, sp, #0x3c\n"
    "adds r1, r7, #0\n"
    "movs r2, #0x14\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x3c]\n"
    "lsrs r0, r0, #8\n"
    "adds r0, #0x18\n"
    "ldr r4, .Lwatering_11_09a0\n"
    "adds r1, r7, r4\n"
    "strb r0, [r1]\n"
    "ldr r6, .Lwatering_11_09a4\n"
    "adds r0, r7, r6\n"
    "b .Lwatering_11_04f4\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_0998: .word 0x8c5\n"
    ".Lwatering_11_099c: .word 0x97d\n"
    ".Lwatering_11_09a0: .word 0x97e\n"
    ".Lwatering_11_09a4: .word 0x818\n"
    ".Lwatering_11_09a8:\n"
    "ldr r0, [sp, #0x84]\n"
    "cmp r0, #0x32\n"
    "bne .Lwatering_11_09b8\n"
    "ldr r2, .Lwatering_11_09b4\n"
    "b .Lwatering_11_0eb6\n"
    ".align 2, 0\n"
    ".Lwatering_11_09b4: .word 0x954\n"
    ".Lwatering_11_09b8:\n"
    "ldr r3, [sp, #0x84]\n"
    "cmp r3, #0x3c\n"
    "bne .Lwatering_11_0aa8\n"
    "ldr r4, .Lwatering_11_0a90\n"
    "adds r0, r7, r4\n"
    "movs r1, #0\n"
    "strb r1, [r0]\n"
    "movs r6, #0x91\n"
    "lsls r6, r6, #4\n"
    "adds r0, r7, r6\n"
    "strb r1, [r0]\n"
    "ldr r2, .Lwatering_11_0a94\n"
    "adds r0, r7, r2\n"
    "strb r1, [r0]\n"
    "ldr r3, .Lwatering_11_0a98\n"
    "adds r4, r7, r3\n"
    "ldr r2, [r4]\n"
    "ldr r1, [r2]\n"
    "rsbs r0, r1, #0\n"
    "orrs r0, r1\n"
    "cmp r0, #0\n"
    "blt .Lwatering_11_0a02\n"
    "ldr r1, .Lwatering_11_0a9c\n"
    "adds r0, r2, #0\n"
    "adds r0, #0xc\n"
    "movs r2, #1\n"
    "movs r3, #1\n"
    "bl EndHardwareBlend\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareCommandList\n"
    "ldr r2, [r0, #8]\n"
    "ldr r1, [r4]\n"
    "ldr r2, [r2, #0x10]\n"
    "bl _call_via_r2\n"
    ".Lwatering_11_0a02:\n"
    "ldr r0, [r4]\n"
    "ldr r0, [r0]\n"
    "rsbs r2, r0, #0\n"
    "orrs r2, r0\n"
    "movs r5, #0x3d\n"
    "cmp r2, #0\n"
    "bge .Lwatering_11_0a2c\n"
    ".Lwatering_11_0a10:\n"
    "adds r0, r7, #0\n"
    "bl UpdateHardwareFrame\n"
    "adds r0, r7, #0\n"
    "bl DrawWateringMinigameFrame\n"
    "ldr r4, .Lwatering_11_0a98\n"
    "adds r0, r7, r4\n"
    "ldr r0, [r0]\n"
    "ldr r0, [r0]\n"
    "rsbs r2, r0, #0\n"
    "orrs r2, r0\n"
    "cmp r2, #0\n"
    "blt .Lwatering_11_0a10\n"
    ".Lwatering_11_0a2c:\n"
    "ldr r6, .Lwatering_11_0a98\n"
    "adds r4, r7, r6\n"
    "ldr r0, [r4]\n"
    "ldr r1, .Lwatering_11_0a9c\n"
    "adds r0, #0xc\n"
    "movs r2, #1\n"
    "movs r3, #1\n"
    "bl BeginHardwareBlend\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareCommandList\n"
    "ldr r2, [r0, #8]\n"
    "ldr r1, [r4]\n"
    "ldr r2, [r2, #0x10]\n"
    "bl _call_via_r2\n"
    "ldr r0, .Lwatering_11_0aa0\n"
    "adds r1, r7, r0\n"
    "movs r0, #0x78\n"
    "strb r0, [r1]\n"
    "ldr r2, .Lwatering_11_0aa4\n"
    "adds r1, r7, r2\n"
    "movs r0, #0x51\n"
    "strb r0, [r1]\n"
    "ldr r0, [r4]\n"
    "ldr r0, [r0]\n"
    "rsbs r1, r0, #0\n"
    "orrs r1, r0\n"
    "cmp r1, #0\n"
    "blt .Lwatering_11_0a6e\n"
    "bl .Lwatering_11_1434\n"
    ".Lwatering_11_0a6e:\n"
    "adds r0, r7, #0\n"
    "bl UpdateHardwareFrame\n"
    "adds r0, r7, #0\n"
    "bl DrawWateringMinigameFrame\n"
    "ldr r3, .Lwatering_11_0a98\n"
    "adds r0, r7, r3\n"
    "ldr r0, [r0]\n"
    "ldr r0, [r0]\n"
    "rsbs r1, r0, #0\n"
    "orrs r1, r0\n"
    "cmp r1, #0\n"
    "blt .Lwatering_11_0a6e\n"
    "bl .Lwatering_11_1434\n"
#if defined(REGION_JP)
    "movs r0, r0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_0a90: .word 0x8c5\n"
    ".Lwatering_11_0a94: .word 0x954\n"
    ".Lwatering_11_0a98: .word 0x544\n"
    ".Lwatering_11_0a9c: .word 0x889\n"
    ".Lwatering_11_0aa0: .word 0x8b4\n"
    ".Lwatering_11_0aa4: .word 0x8b5\n"
    ".Lwatering_11_0aa8:\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "ldr r4, [sp, #0x84]\n"
    "cmp r4, #0x3c\n"
    "bgt .Lwatering_11_0ab6\n"
    "bl .Lwatering_11_1434\n"
    ".Lwatering_11_0ab6:\n"
    "ldr r6, .Lwatering_11_0ad0\n"
    "adds r0, r7, r6\n"
    "ldr r0, [r0]\n"
    "cmp r0, #8\n"
    "bls .Lwatering_11_0ac4\n"
    "bl .Lwatering_11_1434\n"
    ".Lwatering_11_0ac4:\n"
    "lsls r0, r0, #2\n"
    "ldr r1, .Lwatering_11_0ad4\n"
    "adds r0, r0, r1\n"
    "ldr r0, [r0]\n"
    "mov pc, r0\n"
    ".align 2, 0\n"
    ".Lwatering_11_0ad0: .word 0x8bc\n"
    ".Lwatering_11_0ad4: .word .Lwatering_11_0ad8\n"
#if defined(REGION_JP)
    ".Lwatering_11_0ad8: .word .Lwatering_11_0afc\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lwatering_11_0ad8:\n"
    ".word .Lwatering_11_0afc\n"
#endif
    ".word .Lwatering_11_1434\n"
    ".word .Lwatering_11_0b80\n"
    ".word .Lwatering_11_0b98\n"
    ".word .Lwatering_11_0c1c\n"
    ".word .Lwatering_11_0c50\n"
    ".word .Lwatering_11_0c84\n"
    ".word .Lwatering_11_0cb4\n"
    ".word .Lwatering_11_0ce8\n"
    ".Lwatering_11_0afc:\n"
    "movs r0, #0x8c\n"
    "lsls r0, r0, #4\n"
    "adds r1, r7, r0\n"
    "movs r0, #4\n"
    "str r0, [r1]\n"
    "ldr r2, .Lwatering_11_0b68\n"
    "adds r1, r7, r2\n"
    "movs r0, #8\n"
    "str r0, [r1]\n"
    "ldr r3, .Lwatering_11_0b6c\n"
    "adds r0, r7, r3\n"
    "movs r2, #1\n"
    "strb r2, [r0]\n"
    "ldr r4, .Lwatering_11_0b70\n"
    "adds r1, r7, r4\n"
    "ldrb r0, [r1]\n"
    "subs r0, #0xa\n"
    "strb r0, [r1]\n"
    "ldr r6, .Lwatering_11_0b74\n"
    "adds r0, r7, r6\n"
    "strb r2, [r0]\n"
    "add r0, sp, #0x40\n"
    "adds r1, r7, #0\n"
    "movs r2, #3\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x40]\n"
    "adds r0, #8\n"
    "ldr r2, .Lwatering_11_0b78\n"
    "adds r1, r7, r2\n"
    "strb r0, [r1]\n"
    "add r0, sp, #0x44\n"
    "adds r1, r7, #0\n"
    "movs r2, #3\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x44]\n"
    "lsrs r0, r0, #8\n"
    "adds r0, #0x18\n"
    "ldr r3, .Lwatering_11_0b7c\n"
    "adds r1, r7, r3\n"
    "strb r0, [r1]\n"
    "subs r4, #0x95\n"
    "adds r0, r7, r4\n"
    "movs r1, #0xbc\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "subs r6, #0xad\n"
    "adds r0, r7, r6\n"
    "movs r1, #0xbe\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "bl .Lwatering_11_1324\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_0b68: .word 0x8bc\n"
    ".Lwatering_11_0b6c: .word 0x8c4\n"
    ".Lwatering_11_0b70: .word 0x8b5\n"
    ".Lwatering_11_0b74: .word 0x8c5\n"
    ".Lwatering_11_0b78: .word 0x97d\n"
    ".Lwatering_11_0b7c: .word 0x97e\n"
    ".Lwatering_11_0b80:\n"
    "ldr r0, .Lwatering_11_0b90\n"
    "adds r1, r7, r0\n"
    "movs r0, #5\n"
    "str r0, [r1]\n"
    "ldr r2, .Lwatering_11_0b94\n"
    "adds r1, r7, r2\n"
    "b .Lwatering_11_1320\n"
    ".align 2, 0\n"
    ".Lwatering_11_0b90: .word 0x8bc\n"
    ".Lwatering_11_0b94: .word 0x8c4\n"
    ".Lwatering_11_0b98:\n"
    "movs r3, #0x8c\n"
    "lsls r3, r3, #4\n"
    "adds r1, r7, r3\n"
    "movs r0, #2\n"
    "str r0, [r1]\n"
    "ldr r4, .Lwatering_11_0c04\n"
    "adds r1, r7, r4\n"
    "movs r0, #8\n"
    "str r0, [r1]\n"
    "ldr r6, .Lwatering_11_0c08\n"
    "adds r0, r7, r6\n"
    "movs r2, #1\n"
    "strb r2, [r0]\n"
    "ldr r0, .Lwatering_11_0c0c\n"
    "adds r1, r7, r0\n"
    "ldrb r0, [r1]\n"
    "subs r0, #0xa\n"
    "strb r0, [r1]\n"
    "ldr r1, .Lwatering_11_0c10\n"
    "adds r0, r7, r1\n"
    "strb r2, [r0]\n"
    "add r0, sp, #0x48\n"
    "adds r1, r7, #0\n"
    "movs r2, #0x14\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x48]\n"
    "adds r0, #8\n"
    "ldr r2, .Lwatering_11_0c14\n"
    "adds r1, r7, r2\n"
    "strb r0, [r1]\n"
    "add r0, sp, #0x4c\n"
    "adds r1, r7, #0\n"
    "movs r2, #0x14\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x4c]\n"
    "lsrs r0, r0, #8\n"
    "adds r0, #0x18\n"
    "ldr r3, .Lwatering_11_0c18\n"
    "adds r1, r7, r3\n"
    "strb r0, [r1]\n"
    "subs r4, #0x9c\n"
    "adds r0, r7, r4\n"
    "movs r1, #0xbc\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "subs r6, #0xac\n"
    "adds r0, r7, r6\n"
    "movs r1, #0xbe\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "b .Lwatering_11_1324\n"
    ".align 2, 0\n"
    ".Lwatering_11_0c04: .word 0x8bc\n"
    ".Lwatering_11_0c08: .word 0x8c4\n"
    ".Lwatering_11_0c0c: .word 0x8b5\n"
    ".Lwatering_11_0c10: .word 0x8c5\n"
    ".Lwatering_11_0c14: .word 0x97d\n"
    ".Lwatering_11_0c18: .word 0x97e\n"
    ".Lwatering_11_0c1c:\n"
    "ldr r0, .Lwatering_11_0c44\n"
    "adds r1, r7, r0\n"
    "ldrb r0, [r1]\n"
    "subs r0, #1\n"
    "strb r0, [r1]\n"
    "lsls r0, r0, #0x18\n"
    "lsrs r0, r0, #0x18\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r0, #0x58\n"
    "beq .Lwatering_11_0c36\n"
    "bl .Lwatering_11_1434\n"
    ".Lwatering_11_0c36:\n"
    "ldr r2, .Lwatering_11_0c48\n"
    "adds r1, r7, r2\n"
    "movs r0, #7\n"
    "str r0, [r1]\n"
    "ldr r3, .Lwatering_11_0c4c\n"
    "adds r1, r7, r3\n"
    "b .Lwatering_11_1340\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_0c44: .word 0x8b4\n"
    ".Lwatering_11_0c48: .word 0x8bc\n"
    ".Lwatering_11_0c4c: .word 0x8c4\n"
    ".Lwatering_11_0c50:\n"
    "ldr r4, .Lwatering_11_0c78\n"
    "adds r1, r7, r4\n"
    "ldrb r0, [r1]\n"
    "adds r0, #1\n"
    "strb r0, [r1]\n"
    "lsls r0, r0, #0x18\n"
    "lsrs r0, r0, #0x18\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r0, #0x88\n"
    "beq .Lwatering_11_0c6a\n"
    "bl .Lwatering_11_1434\n"
    ".Lwatering_11_0c6a:\n"
    "ldr r6, .Lwatering_11_0c7c\n"
    "adds r1, r7, r6\n"
    "movs r0, #6\n"
    "str r0, [r1]\n"
    "ldr r0, .Lwatering_11_0c80\n"
    "adds r1, r7, r0\n"
    "b .Lwatering_11_1340\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_0c78: .word 0x8b4\n"
    ".Lwatering_11_0c7c: .word 0x8bc\n"
    ".Lwatering_11_0c80: .word 0x8c4\n"
    ".Lwatering_11_0c84:\n"
    "ldr r2, .Lwatering_11_0ca8\n"
    "adds r1, r7, r2\n"
    "ldrb r0, [r1]\n"
    "subs r0, #1\n"
    "movs r2, #0\n"
    "strb r0, [r1]\n"
    "lsls r0, r0, #0x18\n"
    "lsrs r0, r0, #0x18\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r0, #0x31\n"
    "beq .Lwatering_11_0c9e\n"
    "b .Lwatering_11_1434\n"
    ".Lwatering_11_0c9e:\n"
    "ldr r3, .Lwatering_11_0cac\n"
    "adds r0, r7, r3\n"
    "str r2, [r0]\n"
    "ldr r4, .Lwatering_11_0cb0\n"
    "b .Lwatering_11_133e\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_0ca8: .word 0x8b5\n"
    ".Lwatering_11_0cac: .word 0x8bc\n"
    ".Lwatering_11_0cb0: .word 0x8c4\n"
    ".Lwatering_11_0cb4:\n"
    "ldr r6, .Lwatering_11_0cdc\n"
    "adds r1, r7, r6\n"
    "ldrb r0, [r1]\n"
    "adds r0, #1\n"
    "strb r0, [r1]\n"
    "lsls r0, r0, #0x18\n"
    "lsrs r0, r0, #0x18\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r0, #0x71\n"
    "beq .Lwatering_11_0ccc\n"
    "b .Lwatering_11_1434\n"
    ".Lwatering_11_0ccc:\n"
    "ldr r0, .Lwatering_11_0ce0\n"
    "adds r1, r7, r0\n"
    "movs r0, #3\n"
    "str r0, [r1]\n"
    "ldr r2, .Lwatering_11_0ce4\n"
    "adds r1, r7, r2\n"
    "b .Lwatering_11_1340\n"
    ".align 2, 0\n"
    ".Lwatering_11_0cdc: .word 0x8b5\n"
    ".Lwatering_11_0ce0: .word 0x8bc\n"
    ".Lwatering_11_0ce4: .word 0x8c4\n"
    ".Lwatering_11_0ce8:\n"
    "ldr r3, [sp, #0x88]\n"
    "adds r3, #1\n"
    "str r3, [sp, #0x88]\n"
    "cmp r3, #0x14\n"
    "bne .Lwatering_11_0d1c\n"
    "movs r4, #0x8c\n"
    "lsls r4, r4, #4\n"
    "adds r0, r7, r4\n"
    "ldr r0, [r0]\n"
    "cmp r0, #4\n"
    "bne .Lwatering_11_0d06\n"
    "movs r6, #0x91\n"
    "lsls r6, r6, #4\n"
    "adds r1, r7, r6\n"
    "b .Lwatering_11_1320\n"
    ".Lwatering_11_0d06:\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r0, #2\n"
    "beq .Lwatering_11_0d10\n"
    "b .Lwatering_11_1434\n"
    ".Lwatering_11_0d10:\n"
    "ldr r0, .Lwatering_11_0d18\n"
    "adds r1, r7, r0\n"
    "b .Lwatering_11_1340\n"
    ".align 2, 0\n"
    ".Lwatering_11_0d18: .word 0x954\n"
    ".Lwatering_11_0d1c:\n"
    "ldr r1, [sp, #0x88]\n"
    "cmp r1, #0x32\n"
    "bne .Lwatering_11_0d58\n"
    "movs r2, #0x82\n"
    "lsls r2, r2, #4\n"
    "adds r0, r7, r2\n"
    "movs r1, #0x6c\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "movs r3, #0x8c\n"
    "lsls r3, r3, #4\n"
    "adds r0, r7, r3\n"
    "ldr r0, [r0]\n"
    "cmp r0, #4\n"
    "bne .Lwatering_11_0d44\n"
    "ldr r4, .Lwatering_11_0d40\n"
    "adds r1, r7, r4\n"
    "b .Lwatering_11_1320\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_0d40: .word 0x911\n"
    ".Lwatering_11_0d44:\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r0, #2\n"
    "beq .Lwatering_11_0d4e\n"
    "b .Lwatering_11_1434\n"
    ".Lwatering_11_0d4e:\n"
    "ldr r6, .Lwatering_11_0d54\n"
    "adds r1, r7, r6\n"
    "b .Lwatering_11_1340\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_0d54: .word 0x955\n"
    ".Lwatering_11_0d58:\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "ldr r0, [sp, #0x88]\n"
    "cmp r0, #0x3c\n"
    "beq .Lwatering_11_0d64\n"
    "b .Lwatering_11_1434\n"
    ".Lwatering_11_0d64:\n"
    "movs r1, #0\n"
    "str r1, [sp, #0x88]\n"
    "ldr r2, .Lwatering_11_0dd0\n"
    "adds r0, r7, r2\n"
    "strb r1, [r0]\n"
    "ldr r6, .Lwatering_11_0dd4\n"
    "adds r4, r7, r6\n"
    "movs r0, #0x8c\n"
    "lsls r0, r0, #4\n"
    "adds r1, r7, r0\n"
    "ldr r0, [r1]\n"
    "str r0, [r4]\n"
    "subs r2, #1\n"
    "adds r3, r7, r2\n"
    "movs r0, #1\n"
    "strb r0, [r3]\n"
    "subs r6, #7\n"
    "adds r2, r7, r6\n"
    "ldrb r0, [r2]\n"
    "adds r0, #0xa\n"
    "strb r0, [r2]\n"
    "ldr r1, [r1]\n"
    "cmp r1, #2\n"
    "beq .Lwatering_11_0d96\n"
    "b .Lwatering_11_1434\n"
    ".Lwatering_11_0d96:\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x98]\n"
    "adds r6, #0x5b\n"
    "add r0, sp, #0x88\n"
    "ldrb r0, [r0]\n"
    "strb r0, [r6, r7]\n"
    "adds r6, #0x44\n"
    "add r0, sp, #0x88\n"
    "ldrb r0, [r0]\n"
    "strb r0, [r6, r7]\n"
    "subs r6, #0x43\n"
    "add r0, sp, #0x88\n"
    "ldrb r0, [r0]\n"
    "strb r0, [r6, r7]\n"
    "adds r6, #0x44\n"
    "add r0, sp, #0x88\n"
    "ldrb r0, [r0]\n"
    "strb r0, [r6, r7]\n"
    "str r1, [r4]\n"
    "add r1, sp, #0x98\n"
    ".Lwatering_11_0dbe:\n"
    "ldrb r1, [r1]\n"
    "strb r1, [r3]\n"
    ".Lwatering_11_0dc2:\n"
    "ldr r3, .Lwatering_11_0dd8\n"
    "adds r1, r7, r3\n"
    "movs r0, #0x78\n"
    "strb r0, [r1]\n"
    "movs r0, #0x98\n"
    "strb r0, [r2]\n"
    "b .Lwatering_11_1434\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_0dd0: .word 0x8c5\n"
    ".Lwatering_11_0dd4: .word 0x8bc\n"
    ".Lwatering_11_0dd8: .word 0x8b4\n"
    ".Lwatering_11_0ddc:\n"
    "ldr r4, [sp, #0x9c]\n"
    "cmp r4, #0\n"
    "bne .Lwatering_11_0de4\n"
    "b .Lwatering_11_1436\n"
    ".Lwatering_11_0de4:\n"
    "ldr r6, [sp, #0x84]\n"
    "cmp r6, #0\n"
    "bne .Lwatering_11_0e3c\n"
    "ldr r0, .Lwatering_11_0e2c\n"
    "adds r1, r7, r0\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "ldr r1, .Lwatering_11_0e30\n"
    "adds r0, r7, r1\n"
    "movs r1, #0xbe\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "add r0, sp, #0x50\n"
    "adds r1, r7, #0\n"
    "movs r2, #5\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x50]\n"
    "adds r0, #8\n"
    "ldr r2, .Lwatering_11_0e34\n"
    "adds r1, r7, r2\n"
    "strb r0, [r1]\n"
    "add r0, sp, #0x54\n"
    "adds r1, r7, #0\n"
    "movs r2, #5\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x54]\n"
    "lsrs r0, r0, #8\n"
    "adds r0, #0x18\n"
    "ldr r3, .Lwatering_11_0e38\n"
    "adds r1, r7, r3\n"
    ".Lwatering_11_0e24:\n"
    "strb r0, [r1]\n"
    "movs r5, #1\n"
    "b .Lwatering_11_1434\n"
    ".align 2, 0\n"
    ".Lwatering_11_0e2c: .word 0x8c5\n"
    ".Lwatering_11_0e30: .word 0x818\n"
    ".Lwatering_11_0e34: .word 0x97d\n"
    ".Lwatering_11_0e38: .word 0x97e\n"
    ".Lwatering_11_0e3c:\n"
    "ldr r4, [sp, #0x84]\n"
    "cmp r4, #0x14\n"
    "bne .Lwatering_11_0e54\n"
    "ldr r6, .Lwatering_11_0e50\n"
    "adds r1, r7, r6\n"
    ".Lwatering_11_0e46:\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "movs r5, #0x15\n"
    "b .Lwatering_11_1434\n"
    ".align 2, 0\n"
    ".Lwatering_11_0e50: .word 0x918\n"
    ".Lwatering_11_0e54:\n"
    "ldr r0, [sp, #0x84]\n"
    "cmp r0, #0x1e\n"
    "bne .Lwatering_11_0eac\n"
    "ldr r2, .Lwatering_11_0e9c\n"
    "adds r1, r7, r2\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "ldr r3, .Lwatering_11_0ea0\n"
    "adds r0, r7, r3\n"
    "movs r1, #0xbe\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "add r0, sp, #0x58\n"
    "adds r1, r7, #0\n"
    "movs r2, #0x17\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x58]\n"
    "adds r0, #8\n"
    "ldr r4, .Lwatering_11_0ea4\n"
    "adds r1, r7, r4\n"
    "strb r0, [r1]\n"
    "add r0, sp, #0x5c\n"
    "adds r1, r7, #0\n"
    "movs r2, #0x17\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x5c]\n"
    "lsrs r0, r0, #8\n"
    "adds r0, #0x18\n"
    "ldr r6, .Lwatering_11_0ea8\n"
    "adds r1, r7, r6\n"
    "strb r0, [r1]\n"
    "movs r5, #0x1f\n"
    "b .Lwatering_11_1434\n"
    ".align 2, 0\n"
    ".Lwatering_11_0e9c: .word 0x8c5\n"
    ".Lwatering_11_0ea0: .word 0x818\n"
    ".Lwatering_11_0ea4: .word 0x97d\n"
    ".Lwatering_11_0ea8: .word 0x97e\n"
    ".Lwatering_11_0eac:\n"
    "ldr r0, [sp, #0x84]\n"
    "cmp r0, #0x32\n"
    "bne .Lwatering_11_0ec0\n"
    "movs r2, #0x96\n"
    "lsls r2, r2, #4\n"
    ".Lwatering_11_0eb6:\n"
    "adds r1, r7, r2\n"
    ".Lwatering_11_0eb8:\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "movs r5, #0x33\n"
    "b .Lwatering_11_1434\n"
    ".Lwatering_11_0ec0:\n"
    "ldr r3, [sp, #0x84]\n"
    "cmp r3, #0x3c\n"
    "bne .Lwatering_11_0f18\n"
    "ldr r4, .Lwatering_11_0f08\n"
    "adds r1, r7, r4\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "ldr r6, .Lwatering_11_0f0c\n"
    "adds r0, r7, r6\n"
    "movs r1, #0xbe\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "add r0, sp, #0x60\n"
    "adds r1, r7, #0\n"
    "movs r2, #0xd\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x60]\n"
    "adds r0, #8\n"
    "ldr r2, .Lwatering_11_0f10\n"
    "adds r1, r7, r2\n"
    "strb r0, [r1]\n"
    "add r0, sp, #0x64\n"
    "adds r1, r7, #0\n"
    "movs r2, #0xd\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x64]\n"
    "lsrs r0, r0, #8\n"
    "adds r0, #0x18\n"
    "ldr r3, .Lwatering_11_0f14\n"
    "adds r1, r7, r3\n"
    "strb r0, [r1]\n"
    "movs r5, #0x3d\n"
    "b .Lwatering_11_1434\n"
    ".align 2, 0\n"
    ".Lwatering_11_0f08: .word 0x8c5\n"
    ".Lwatering_11_0f0c: .word 0x818\n"
    ".Lwatering_11_0f10: .word 0x97d\n"
    ".Lwatering_11_0f14: .word 0x97e\n"
    ".Lwatering_11_0f18:\n"
    "ldr r4, [sp, #0x84]\n"
    "cmp r4, #0x50\n"
    "bne .Lwatering_11_0f30\n"
    "ldr r6, .Lwatering_11_0f2c\n"
    "adds r1, r7, r6\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "movs r5, #0x51\n"
    "b .Lwatering_11_1434\n"
    ".align 2, 0\n"
    ".Lwatering_11_0f2c: .word 0x938\n"
    ".Lwatering_11_0f30:\n"
    "ldr r0, [sp, #0x84]\n"
    "cmp r0, #0x5a\n"
    "bne .Lwatering_11_1024\n"
    "ldr r1, .Lwatering_11_1008\n"
    "adds r0, r7, r1\n"
    "movs r1, #0\n"
    "strb r1, [r0]\n"
    "ldr r2, .Lwatering_11_100c\n"
    "adds r0, r7, r2\n"
    "strb r1, [r0]\n"
    "ldr r3, .Lwatering_11_1010\n"
    "adds r0, r7, r3\n"
    "strb r1, [r0]\n"
    "movs r4, #0x96\n"
    "lsls r4, r4, #4\n"
    "adds r0, r7, r4\n"
    "strb r1, [r0]\n"
    "ldr r6, .Lwatering_11_1014\n"
    "adds r4, r7, r6\n"
    "ldr r2, [r4]\n"
    "ldr r1, [r2]\n"
    "rsbs r0, r1, #0\n"
    "orrs r0, r1\n"
    "cmp r0, #0\n"
    "blt .Lwatering_11_0f80\n"
    "ldr r1, .Lwatering_11_1018\n"
    "adds r0, r2, #0\n"
    "adds r0, #0xc\n"
    "movs r2, #1\n"
    "movs r3, #1\n"
    "bl EndHardwareBlend\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareCommandList\n"
    "ldr r2, [r0, #8]\n"
    "ldr r1, [r4]\n"
    "ldr r2, [r2, #0x10]\n"
    "bl _call_via_r2\n"
    ".Lwatering_11_0f80:\n"
    "ldr r0, [r4]\n"
    "ldr r0, [r0]\n"
    "rsbs r2, r0, #0\n"
    "orrs r2, r0\n"
    "movs r5, #0x5b\n"
    "cmp r2, #0\n"
    "bge .Lwatering_11_0faa\n"
    ".Lwatering_11_0f8e:\n"
    "adds r0, r7, #0\n"
    "bl UpdateHardwareFrame\n"
    "adds r0, r7, #0\n"
    "bl DrawWateringMinigameFrame\n"
    "ldr r1, .Lwatering_11_1014\n"
    "adds r0, r7, r1\n"
    "ldr r0, [r0]\n"
    "ldr r0, [r0]\n"
    "rsbs r2, r0, #0\n"
    "orrs r2, r0\n"
    "cmp r2, #0\n"
    "blt .Lwatering_11_0f8e\n"
    ".Lwatering_11_0faa:\n"
    "ldr r2, .Lwatering_11_1014\n"
    "adds r4, r7, r2\n"
    "ldr r0, [r4]\n"
    "ldr r1, .Lwatering_11_1018\n"
    "adds r0, #0xc\n"
    "movs r2, #1\n"
    "movs r3, #1\n"
    "bl BeginHardwareBlend\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareCommandList\n"
    "ldr r2, [r0, #8]\n"
    "ldr r1, [r4]\n"
    "ldr r2, [r2, #0x10]\n"
    "bl _call_via_r2\n"
    "ldr r3, .Lwatering_11_101c\n"
    "adds r1, r7, r3\n"
    "movs r0, #0x78\n"
    "strb r0, [r1]\n"
    "ldr r6, .Lwatering_11_1020\n"
    "adds r1, r7, r6\n"
    "movs r0, #0x51\n"
    "strb r0, [r1]\n"
    "ldr r0, [r4]\n"
    "ldr r0, [r0]\n"
    "rsbs r1, r0, #0\n"
    "orrs r1, r0\n"
    "cmp r1, #0\n"
    "blt .Lwatering_11_0fea\n"
    "b .Lwatering_11_1434\n"
    ".Lwatering_11_0fea:\n"
    "adds r0, r7, #0\n"
    "bl UpdateHardwareFrame\n"
    "adds r0, r7, #0\n"
    "bl DrawWateringMinigameFrame\n"
    "ldr r1, .Lwatering_11_1014\n"
    "adds r0, r7, r1\n"
    "ldr r0, [r0]\n"
    "ldr r0, [r0]\n"
    "rsbs r1, r0, #0\n"
    "orrs r1, r0\n"
    "cmp r1, #0\n"
    "blt .Lwatering_11_0fea\n"
    "b .Lwatering_11_1434\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_1008: .word 0x8c5\n"
    ".Lwatering_11_100c: .word 0x918\n"
    ".Lwatering_11_1010: .word 0x938\n"
    ".Lwatering_11_1014: .word 0x544\n"
    ".Lwatering_11_1018: .word 0x889\n"
    ".Lwatering_11_101c: .word 0x8b4\n"
    ".Lwatering_11_1020: .word 0x8b5\n"
    ".Lwatering_11_1024:\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "ldr r2, [sp, #0x84]\n"
    "cmp r2, #0x5a\n"
    "bgt .Lwatering_11_1030\n"
    "b .Lwatering_11_1434\n"
    ".Lwatering_11_1030:\n"
    "ldr r3, .Lwatering_11_1048\n"
    "adds r0, r7, r3\n"
    "ldr r0, [r0]\n"
    "cmp r0, #9\n"
    "bls .Lwatering_11_103c\n"
    "b .Lwatering_11_1434\n"
    ".Lwatering_11_103c:\n"
    "lsls r0, r0, #2\n"
    "ldr r1, .Lwatering_11_104c\n"
    "adds r0, r0, r1\n"
    "ldr r0, [r0]\n"
    "mov pc, r0\n"
    ".align 2, 0\n"
    ".Lwatering_11_1048: .word 0x8bc\n"
    ".Lwatering_11_104c: .word .Lwatering_11_1050\n"
#if defined(REGION_JP)
    ".Lwatering_11_1050: .word .Lwatering_11_1434\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Lwatering_11_1050:\n"
    ".word .Lwatering_11_1434\n"
#endif
    ".word .Lwatering_11_1078\n"
    ".word .Lwatering_11_10a8\n"
    ".word .Lwatering_11_1434\n"
    ".word .Lwatering_11_10bc\n"
    ".word .Lwatering_11_1150\n"
    ".word .Lwatering_11_1214\n"
    ".word .Lwatering_11_12c4\n"
    ".word .Lwatering_11_12f4\n"
    ".word .Lwatering_11_13f8\n"
    ".Lwatering_11_1078:\n"
    "movs r4, #0x8c\n"
    "lsls r4, r4, #4\n"
    "adds r1, r7, r4\n"
    "movs r0, #6\n"
    "str r0, [r1]\n"
    "ldr r6, .Lwatering_11_10a0\n"
    "adds r1, r7, r6\n"
    "movs r0, #9\n"
    "str r0, [r1]\n"
    "ldr r0, .Lwatering_11_10a4\n"
    "adds r1, r7, r0\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "movs r1, #0x82\n"
    "lsls r1, r1, #4\n"
    "adds r0, r7, r1\n"
    "movs r1, #0xc7\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "b .Lwatering_11_1324\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_10a0: .word 0x8bc\n"
    ".Lwatering_11_10a4: .word 0x8c4\n"
    ".Lwatering_11_10a8:\n"
    "ldr r2, .Lwatering_11_10b4\n"
    "adds r1, r7, r2\n"
    "movs r0, #6\n"
    "str r0, [r1]\n"
    "ldr r3, .Lwatering_11_10b8\n"
    "b .Lwatering_11_131e\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_10b4: .word 0x8bc\n"
    ".Lwatering_11_10b8: .word 0x8c4\n"
    ".Lwatering_11_10bc:\n"
    "ldr r4, .Lwatering_11_113c\n"
    "adds r1, r7, r4\n"
    "ldrb r0, [r1]\n"
    "subs r0, #1\n"
    "strb r0, [r1]\n"
    "lsls r0, r0, #0x18\n"
    "lsrs r0, r0, #0x18\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r0, #0x58\n"
    "beq .Lwatering_11_10d4\n"
    "b .Lwatering_11_1434\n"
    ".Lwatering_11_10d4:\n"
    "movs r6, #0x8c\n"
    "lsls r6, r6, #4\n"
    "adds r1, r7, r6\n"
    "movs r0, #7\n"
    "str r0, [r1]\n"
    "ldr r0, .Lwatering_11_1140\n"
    "adds r1, r7, r0\n"
    "movs r0, #8\n"
    "str r0, [r1]\n"
    "ldr r1, .Lwatering_11_1144\n"
    "adds r0, r7, r1\n"
    "movs r2, #1\n"
    "strb r2, [r0]\n"
    "ldr r3, .Lwatering_11_1148\n"
    "adds r1, r7, r3\n"
    "ldrb r0, [r1]\n"
    "subs r0, #0xa\n"
    "strb r0, [r1]\n"
    "adds r4, #0x11\n"
    "adds r0, r7, r4\n"
    "strb r2, [r0]\n"
    "add r0, sp, #0x68\n"
    "adds r1, r7, #0\n"
    "movs r2, #5\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x68]\n"
    "adds r0, #8\n"
    "adds r6, #0xbd\n"
    "adds r1, r7, r6\n"
    "strb r0, [r1]\n"
    "add r0, sp, #0x6c\n"
    "adds r1, r7, #0\n"
    "movs r2, #5\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x6c]\n"
    "lsrs r0, r0, #8\n"
    "adds r0, #0x18\n"
    "ldr r2, .Lwatering_11_114c\n"
    "adds r1, r7, r2\n"
    "strb r0, [r1]\n"
    "movs r3, #0x82\n"
    "lsls r3, r3, #4\n"
    "adds r0, r7, r3\n"
    "movs r1, #0xbc\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "subs r4, #0xad\n"
    "adds r0, r7, r4\n"
    "b .Lwatering_11_12a8\n"
    ".align 2, 0\n"
    ".Lwatering_11_113c: .word 0x8b4\n"
    ".Lwatering_11_1140: .word 0x8bc\n"
    ".Lwatering_11_1144: .word 0x8c4\n"
    ".Lwatering_11_1148: .word 0x8b5\n"
    ".Lwatering_11_114c: .word 0x97e\n"
    ".Lwatering_11_1150:\n"
    "ldr r6, .Lwatering_11_1188\n"
    "adds r1, r7, r6\n"
    "ldrb r0, [r1]\n"
    "adds r0, #1\n"
    "strb r0, [r1]\n"
    "lsls r0, r0, #0x18\n"
    "lsrs r0, r0, #0x18\n"
    "cmp r0, #0x68\n"
    "bne .Lwatering_11_1190\n"
    "movs r0, #0x8c\n"
    "lsls r0, r0, #4\n"
    "adds r2, r7, r0\n"
    "ldr r3, .Lwatering_11_118c\n"
    "adds r1, r7, r3\n"
    "ldr r0, [r1]\n"
    "str r0, [r2]\n"
    "movs r0, #9\n"
    "str r0, [r1]\n"
    "movs r4, #0x82\n"
    "lsls r4, r4, #4\n"
    "adds r0, r7, r4\n"
    "movs r1, #0xc7\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "adds r6, #0x10\n"
    "adds r1, r7, r6\n"
    "b .Lwatering_11_1320\n"
    ".align 2, 0\n"
    ".Lwatering_11_1188: .word 0x8b4\n"
    ".Lwatering_11_118c: .word 0x8bc\n"
    ".Lwatering_11_1190:\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r0, #0x88\n"
    "beq .Lwatering_11_119a\n"
    "b .Lwatering_11_1434\n"
    ".Lwatering_11_119a:\n"
    "movs r1, #0x8c\n"
    "lsls r1, r1, #4\n"
    "adds r0, r7, r1\n"
    "movs r2, #1\n"
    "str r2, [r0]\n"
    "ldr r3, .Lwatering_11_11fc\n"
    "adds r1, r7, r3\n"
    "movs r0, #8\n"
    "str r0, [r1]\n"
    "ldr r4, .Lwatering_11_1200\n"
    "adds r0, r7, r4\n"
    "strb r2, [r0]\n"
    "ldr r6, .Lwatering_11_1204\n"
    "adds r1, r7, r6\n"
    "ldrb r0, [r1]\n"
    "subs r0, #0xa\n"
    "strb r0, [r1]\n"
    "ldr r1, .Lwatering_11_1208\n"
    "adds r0, r7, r1\n"
    "strb r2, [r0]\n"
    "add r0, sp, #0x70\n"
    "adds r1, r7, #0\n"
    "movs r2, #0x17\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x70]\n"
    "adds r0, #8\n"
    "ldr r2, .Lwatering_11_120c\n"
    "adds r1, r7, r2\n"
    "strb r0, [r1]\n"
    "add r0, sp, #0x74\n"
    "adds r1, r7, #0\n"
    "movs r2, #0x17\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x74]\n"
    "lsrs r0, r0, #8\n"
    "adds r0, #0x18\n"
    "ldr r3, .Lwatering_11_1210\n"
    "adds r1, r7, r3\n"
    "strb r0, [r1]\n"
    "subs r4, #0xa4\n"
    "adds r0, r7, r4\n"
    "movs r1, #0xbc\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "subs r6, #0x9d\n"
    "adds r0, r7, r6\n"
    "b .Lwatering_11_12a8\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_11fc: .word 0x8bc\n"
    ".Lwatering_11_1200: .word 0x8c4\n"
    ".Lwatering_11_1204: .word 0x8b5\n"
    ".Lwatering_11_1208: .word 0x8c5\n"
    ".Lwatering_11_120c: .word 0x97d\n"
    ".Lwatering_11_1210: .word 0x97e\n"
    ".Lwatering_11_1214:\n"
    "ldr r0, .Lwatering_11_1234\n"
    "adds r2, r7, r0\n"
    "ldrb r0, [r2]\n"
    "subs r0, #1\n"
    "strb r0, [r2]\n"
    "lsls r0, r0, #0x18\n"
    "lsrs r0, r0, #0x18\n"
    "cmp r0, #0x41\n"
    "bne .Lwatering_11_1240\n"
    "ldr r2, .Lwatering_11_1238\n"
    "adds r1, r7, r2\n"
    "movs r0, #4\n"
    "str r0, [r1]\n"
    "ldr r3, .Lwatering_11_123c\n"
    "b .Lwatering_11_131e\n"
    ".align 2, 0\n"
    ".Lwatering_11_1234: .word 0x8b5\n"
    ".Lwatering_11_1238: .word 0x8bc\n"
    ".Lwatering_11_123c: .word 0x8c4\n"
    ".Lwatering_11_1240:\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r0, #0x51\n"
    "beq .Lwatering_11_124a\n"
    "b .Lwatering_11_1434\n"
    ".Lwatering_11_124a:\n"
    "movs r4, #0x8c\n"
    "lsls r4, r4, #4\n"
    "adds r1, r7, r4\n"
    "movs r0, #2\n"
    "str r0, [r1]\n"
    "ldr r6, .Lwatering_11_12b0\n"
    "adds r1, r7, r6\n"
    "movs r0, #8\n"
    "str r0, [r1]\n"
    "ldr r1, .Lwatering_11_12b4\n"
    "adds r0, r7, r1\n"
    "movs r1, #1\n"
    "strb r1, [r0]\n"
    "ldrb r0, [r2]\n"
    "subs r0, #0xa\n"
    "strb r0, [r2]\n"
    "ldr r2, .Lwatering_11_12b8\n"
    "adds r0, r7, r2\n"
    "strb r1, [r0]\n"
    "add r0, sp, #0x78\n"
    "adds r1, r7, #0\n"
    "movs r2, #0xd\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x78]\n"
    "adds r0, #8\n"
    "ldr r3, .Lwatering_11_12bc\n"
    "adds r1, r7, r3\n"
    "strb r0, [r1]\n"
    "add r0, sp, #0x7c\n"
    "adds r1, r7, #0\n"
    "movs r2, #0xd\n"
    "bl GetCellPosition__25HarvestSpriteWateringCoreUc\n"
    "ldr r0, [sp, #0x7c]\n"
    "lsrs r0, r0, #8\n"
    "adds r0, #0x18\n"
    "adds r4, #0xbe\n"
    "adds r1, r7, r4\n"
    "strb r0, [r1]\n"
    "subs r6, #0x9c\n"
    "adds r0, r7, r6\n"
    "movs r1, #0xbc\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "ldr r1, .Lwatering_11_12c0\n"
    "adds r0, r7, r1\n"
    ".Lwatering_11_12a8:\n"
    "movs r1, #0xbe\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "b .Lwatering_11_1434\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_12b0: .word 0x8bc\n"
    ".Lwatering_11_12b4: .word 0x8c4\n"
    ".Lwatering_11_12b8: .word 0x8c5\n"
    ".Lwatering_11_12bc: .word 0x97d\n"
    ".Lwatering_11_12c0: .word 0x818\n"
    ".Lwatering_11_12c4:\n"
    "ldr r2, .Lwatering_11_12e8\n"
    "adds r1, r7, r2\n"
    "ldrb r0, [r1]\n"
    "adds r0, #1\n"
    "strb r0, [r1]\n"
    "lsls r0, r0, #0x18\n"
    "lsrs r0, r0, #0x18\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r0, #0x71\n"
    "beq .Lwatering_11_12dc\n"
    "b .Lwatering_11_1434\n"
    ".Lwatering_11_12dc:\n"
    "ldr r3, .Lwatering_11_12ec\n"
    "adds r1, r7, r3\n"
    "movs r0, #5\n"
    "str r0, [r1]\n"
    "ldr r4, .Lwatering_11_12f0\n"
    "b .Lwatering_11_133e\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_12e8: .word 0x8b5\n"
    ".Lwatering_11_12ec: .word 0x8bc\n"
    ".Lwatering_11_12f0: .word 0x8c4\n"
    ".Lwatering_11_12f4:\n"
    "ldr r6, [sp, #0x88]\n"
    "adds r6, #1\n"
    "str r6, [sp, #0x88]\n"
    "cmp r6, #0x14\n"
    "bne .Lwatering_11_1346\n"
    "ldr r1, .Lwatering_11_1310\n"
    "adds r0, r7, r1\n"
    "ldrb r0, [r0]\n"
    "adds r0, #0xa\n"
    "cmp r0, #0x41\n"
    "bne .Lwatering_11_1318\n"
    "ldr r2, .Lwatering_11_1314\n"
    "adds r1, r7, r2\n"
    "b .Lwatering_11_1320\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_1310: .word 0x8b5\n"
    ".Lwatering_11_1314: .word 0x918\n"
    ".Lwatering_11_1318:\n"
    "cmp r0, #0x51\n"
    "bne .Lwatering_11_1330\n"
    "ldr r3, .Lwatering_11_132c\n"
    ".Lwatering_11_131e:\n"
    "adds r1, r7, r3\n"
    ".Lwatering_11_1320:\n"
    "movs r0, #1\n"
    ".Lwatering_11_1322:\n"
    "strb r0, [r1]\n"
    ".Lwatering_11_1324:\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "b .Lwatering_11_1434\n"
    ".align 2, 0\n"
    ".Lwatering_11_132c: .word 0x938\n"
    ".Lwatering_11_1330:\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r0, #0x71\n"
    "beq .Lwatering_11_133a\n"
    "b .Lwatering_11_1434\n"
    ".Lwatering_11_133a:\n"
    "movs r4, #0x96\n"
    "lsls r4, r4, #4\n"
    ".Lwatering_11_133e:\n"
    "adds r1, r7, r4\n"
    ".Lwatering_11_1340:\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "b .Lwatering_11_1434\n"
    ".Lwatering_11_1346:\n"
    "ldr r6, [sp, #0x88]\n"
    "cmp r6, #0x32\n"
    "bne .Lwatering_11_1378\n"
    "ldr r1, .Lwatering_11_1370\n"
    "adds r0, r7, r1\n"
    "ldrb r0, [r0]\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r0, #0x37\n"
    "bne .Lwatering_11_1434\n"
    "ldr r2, .Lwatering_11_1374\n"
    "adds r0, r7, r2\n"
    "movs r1, #1\n"
    "strb r1, [r0]\n"
    "movs r3, #0x82\n"
    "lsls r3, r3, #4\n"
    "adds r0, r7, r3\n"
    "movs r1, #0x6c\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "b .Lwatering_11_1434\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_1370: .word 0x8b5\n"
    ".Lwatering_11_1374: .word 0x919\n"
    ".Lwatering_11_1378:\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "ldr r4, [sp, #0x88]\n"
    "cmp r4, #0x3c\n"
    "bne .Lwatering_11_1434\n"
    "movs r6, #0\n"
    "str r6, [sp, #0x88]\n"
    "ldr r1, .Lwatering_11_13ec\n"
    "adds r0, r7, r1\n"
    "strb r6, [r0]\n"
    "ldr r4, .Lwatering_11_13f0\n"
    "adds r3, r7, r4\n"
    "movs r6, #0x8c\n"
    "lsls r6, r6, #4\n"
    "adds r0, r7, r6\n"
    "ldr r0, [r0]\n"
    "str r0, [r3]\n"
    "ldr r0, .Lwatering_11_13f4\n"
    "adds r1, r7, r0\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "subs r4, #7\n"
    "adds r2, r7, r4\n"
    "ldrb r0, [r2]\n"
    "adds r0, #0xa\n"
    "strb r0, [r2]\n"
    "lsls r0, r0, #0x18\n"
    "lsrs r0, r0, #0x18\n"
    "cmp r0, #0x51\n"
    "bne .Lwatering_11_1434\n"
    "movs r6, #1\n"
    "str r6, [sp, #0xa0]\n"
    "adds r4, #0x63\n"
    "adds r0, r7, r4\n"
    "add r6, sp, #0x88\n"
    "ldrb r6, [r6]\n"
    "strb r6, [r0]\n"
    "adds r4, #0x20\n"
    "adds r0, r7, r4\n"
    "add r6, sp, #0x88\n"
    "ldrb r6, [r6]\n"
    "strb r6, [r0]\n"
    "adds r4, #0x28\n"
    "adds r0, r7, r4\n"
    "add r6, sp, #0x88\n"
    "ldrb r6, [r6]\n"
    "strb r6, [r0]\n"
    "subs r4, #0x27\n"
    "adds r0, r7, r4\n"
    "add r6, sp, #0x88\n"
    "ldrb r6, [r6]\n"
    "strb r6, [r0]\n"
    "movs r0, #2\n"
    "str r0, [r3]\n"
    "add r0, sp, #0xa0\n"
    "ldrb r0, [r0]\n"
    "strb r0, [r1]\n"
    "b .Lwatering_11_0dc2\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Lwatering_11_13ec: .word 0x8c5\n"
    ".Lwatering_11_13f0: .word 0x8bc\n"
    ".Lwatering_11_13f4: .word 0x8c4\n"
    ".Lwatering_11_13f8:\n"
    "ldr r4, [sp, #0x88]\n"
    "adds r4, #1\n"
    "str r4, [sp, #0x88]\n"
    "ldr r5, [sp, #0x84]\n"
    "adds r5, #1\n"
    "cmp r4, #0x3c\n"
    "bne .Lwatering_11_1434\n"
    "ldr r6, .Lwatering_11_145c\n"
    "adds r1, r7, r6\n"
    "movs r2, #0x8c\n"
    "lsls r2, r2, #4\n"
    "adds r0, r7, r2\n"
    "ldr r0, [r0]\n"
    "str r0, [r1]\n"
    "ldr r3, .Lwatering_11_1460\n"
    "adds r1, r7, r3\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "movs r4, #0\n"
    "str r4, [sp, #0x88]\n"
    "movs r6, #0xe5\n"
    "lsls r6, r6, #3\n"
    "adds r2, r7, r6\n"
    "ldr r1, [r2]\n"
    "adds r0, #0xff\n"
    "strh r0, [r1, #0x10]\n"
    "ldr r0, [r2]\n"
    "movs r1, #6\n"
    "bl ResolveIndexedResourceHandle\n"
    ".Lwatering_11_1434:\n"
    "str r5, [sp, #0x84]\n"
    ".Lwatering_11_1436:\n"
    "adds r0, r7, #0\n"
    "bl DrawWateringMinigameFrame\n"
    "ldr r1, .Lwatering_11_1464\n"
    "adds r0, r7, r1\n"
    ".Lwatering_11_1440:\n"
    "ldr r0, [r0]\n"
    "cmp r0, #0\n"
    "bne .Lwatering_11_144a\n"
    "bl .Lwatering_11_00c0\n"
    ".Lwatering_11_144a:\n"
    "add sp, #0xa8\n"
    "pop {r3, r4, r5}\n"
    "mov r8, r3\n"
    "mov sb, r4\n"
    "mov sl, r5\n"
    "pop {r4, r5, r6, r7}\n"
    "pop {r0}\n"
    "bx r0\n"
    ".align 2, 0\n"
    ".Lwatering_11_145c: .word 0x8bc\n"
    ".Lwatering_11_1460: .word 0x8c4\n"
    ".Lwatering_11_1464: .word 0x89c\n"
    "\n"
    "\n"
);

extern "C" void CopyWateringScorePrefix(void *, void const *, u32) asm("memcpy");

extern "C" void ShowWateringMinigameTargetScore(HarvestSpriteWateringCore * core)
{
#if defined(REGION_JP)
    enum {
        DigitCapacity = 8,
        PrefixBytes = 10, PrefixCapacity = 12,
        SuffixBytes = 18, SuffixCapacity = 20,
    };
#elif defined(REGION_US) || defined(REGION_EU)
    enum {
        DigitCapacity = 4,
        PrefixBytes = 6, PrefixCapacity = 8,
        LeadBytes = 15, LeadCapacity = 16,
        SuffixBytes = 10, SuffixCapacity = 12,
    };
#elif defined(REGION_DE)
    enum {
        DigitCapacity = 4,
        PrefixBytes = 8, PrefixCapacity = 8,
        SuffixBytes = 16, SuffixCapacity = 16,
    };
#endif

    char digits[DigitCapacity];
    char prefix_copy[PrefixCapacity];
#if defined(REGION_US) || defined(REGION_EU)
    char lead_copy[LeadCapacity];
#endif
    char suffix_copy[SuffixCapacity];
    char message[36] ALIGN(4);
    u16 display_flags;

#if defined(REGION_JP)
    FormatFullWidthDecimal(core->target_score, digits, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    FormatSignedDecimal(core->target_score, digits, 0);
#endif

#if defined(REGION_JP) || defined(REGION_DE)
    // The score follows the translated prefix directly in JP and DE.
    {
        // Form the stack-buffer arguments before loading the text symbols.
        register char * prefix_buffer asm("r0") = prefix_copy;
        asm("" : "+l"(prefix_buffer));
        register char const * prefix asm("r4") = gText_HarvestSpriteMiniGame_Watering_ScorePrefix;
        asm("" : : "l"(prefix));
        CopyWateringScorePrefix(prefix_buffer, prefix, PrefixBytes);
        register char * suffix_buffer asm("r0") = suffix_copy;
        asm("" : "+l"(suffix_buffer));
        char const * suffix = gText_HarvestSpriteMiniGame_Watering_ScoreResultSuffix;
        asm("" : : "l"(suffix));
        CopyWateringScorePrefix(suffix_buffer, suffix, SuffixBytes);
        // Both original copies use word pairs and a trailing halfword in JP.
        char * destination = message;
        asm(
            "add r1, %0, #0\n"
            "add r0, %1, #0\n"
            "ldmia r0!, {r2, r3}\n"
            "stmia r1!, {r2, r3}\n"
#if defined(REGION_JP)
            "ldrh r0, [r0]\n"
            "strh r0, [r1]\n"
#endif
            "add r0, %0, #0\n"
            "ldmia %1!, {r1, r2}\n"
            "stmia r0!, {r1, r2}\n"
#if defined(REGION_JP)
            "ldrh r1, [%1]\n"
            "strh r1, [r0]\n"
#endif
            : "+l"(destination), "+l"(prefix)
            :
            : "r0", "r1", "r2", "r3", "cc", "memory");
        strcat(destination, digits);
        strcat(destination, suffix);
    }
#elif defined(REGION_US) || defined(REGION_EU)
    // The original copies the six-byte command prefix through the library.
    CopyWateringScorePrefix(prefix_copy, gText_HarvestSpriteMiniGame_Watering_ScorePrefix, PrefixBytes);
    memcpy(lead_copy, gText_HarvestSpriteMiniGame_Watering_ScoreResultPrefix, LeadBytes);
    memcpy(suffix_copy, gText_HarvestSpriteMiniGame_Watering_ScoreResultSuffix, SuffixBytes);

    char const * score_prefix = gText_HarvestSpriteMiniGame_Watering_ScorePrefix;
    char * building_message = message;
    asm("" : "+l"(building_message));
    u32 const control = *reinterpret_cast<u32 const *>(score_prefix);
    *reinterpret_cast<volatile u32 *>(message) = control;
    u16 const tail = *reinterpret_cast<u16 const *>(score_prefix + sizeof(control));
    *reinterpret_cast<volatile u16 *>(building_message + 4) = tail;
    *reinterpret_cast<volatile u32 *>(message) = control;
    *reinterpret_cast<volatile u16 *>(building_message + 4) = tail;
    strcat(building_message, gText_HarvestSpriteMiniGame_Watering_ScoreResultPrefix);
    strcat(building_message, digits);
    strcat(building_message, gText_HarvestSpriteMiniGame_Watering_ScoreResultSuffix);
#endif

#if defined(REGION_JP) || defined(REGION_DE)
    // Keep the frame counter zero separate from the cell reset value.
    register i32 first_tick asm("r3") = 0;
    asm("" : "+l"(first_tick));
    i32 elapsed_frames = first_tick;
#elif defined(REGION_US) || defined(REGION_EU)
    i32 elapsed_frames = 0;
#endif
    u16 * flags = &display_flags;
    i32 clear = 0;
#if defined(REGION_JP) || defined(REGION_DE)
    asm("" : "+l"(clear));
#endif
    WateringMinigameCellAnimationState * cell = core->cell_animations;
    for (i32 index = ARRAY_COUNT(core->cell_animations) - 1; index >= 0; --index)
    {
        cell->watered = clear;
        cell->sparkling = clear;
        ++cell;
    }
    i32 pending_score = 1;
    {
        u16 * shadow = &GetHardwareDisplayState(&core->state)->registers.control.dispcnt;
        enum {
            DisplayFlags = DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON
                         | DISPCNT_BG2_ON | DISPCNT_OBJ_ON,
        };
#if defined(REGION_JP) || defined(REGION_DE)
        // Preserve the Thumb immediate expansion used with the two halfword writes.
        register u16 value asm("r1");
        asm("mov r3, %1\n\tlsl r3, r3, #5\n\tadd %0, r3, #0"
            : "=l"(value) : "I"(DisplayFlags >> 5) : "r3", "cc");
#elif defined(REGION_US) || defined(REGION_EU)
        u16 const value = DisplayFlags;
#endif
        *flags = value;
        *shadow = value;
    }

    HideUiWindowPortrait(core->ui_state.Get());
    {
        UiStateOwner * window = core->ui_state.Get();
        HardwareCoreState * hardware = GetHardwareCoreState(&core->state);
        HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
        HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
        HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
        HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);
        HardwareMusicPlayerSlot * music = &core->music_player_1;
        window->Update(&hardware->input, sprites, display, commands, interrupts, music);
    }

#if defined(REGION_JP) || defined(REGION_DE)
    i32 phase;
    // The first frame and subsequent frames share the draw and phase check.
    goto draw_frame;
    do
    {
        {
            UpdateHardwareFrame(core);
            i32 previous_state;
            GameSceneTalkWindowOwner * owner;
            {
                // Keep the owner slot address in the original register across both window calls.
                register u32 owner_offset asm("r0") = offsetof(HarvestSpriteWateringCore, ui_state);
                register GameSceneTalkWindowOwner * window_owner asm("r4");
                asm("add %0, %1, %2" : "=l"(window_owner) : "l"(core), "l"(owner_offset));
                owner = window_owner;
                previous_state = owner->Get()->GetState();
            }
            {
                UiStateOwner * window = owner->Get();
                HardwareCoreState * hardware = GetHardwareCoreState(&core->state);
                HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
                HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
                HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
                HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);
                HardwareMusicPlayerSlot * music = &core->music_player_1;
                u32 next_state = window->Update(&hardware->input, sprites, display, commands, interrupts, music);
                switch (next_state)
                {
                case 0:
                {
                    register i32 score_pending asm("r3") = pending_score;
                    asm("" : "+l"(score_pending));
                    if (score_pending == 0)
                        core->phase = 2;
                    else
                        OpenUiWindow(core->ui_state.Get());
                    break;
                }
                case 3:
                    if (previous_state == 1)
                    {
                        // Retain the same owner slot across both calls using the native scratch register.
                        register u32 owner_offset asm("r3") = offsetof(HarvestSpriteWateringCore, ui_state);
                        register GameSceneTalkWindowOwner * window_owner asm("r4");
                        asm("add %0, %1, %2" : "=l"(window_owner) : "l"(core), "l"(owner_offset));
                        SetUiWindowText(window_owner->Get(), message);
                        window_owner->Get()->DisableResume();
                        pending_score = 0;
                    }
                    // Fall through to the window timeout.
                case 1:
                case 2:
                case 4:
                case 5:
                case 6:
                {
                    // Retain the native load, increment and save of the frame count.
                    register i32 current_frame asm("r1");
                    asm("ldr %0, %1\n\tadd %0, #1\n\tstr %0, %1"
                        : "=&l"(current_frame), "+m"(elapsed_frames) : : "cc");
                    if (current_frame > 120)
                    {
                        // Use the timeout scratch register for the owner slot.
                        register u32 owner_offset asm("r2") = offsetof(HarvestSpriteWateringCore, ui_state);
                        register GameSceneTalkWindowOwner * window_owner asm("r4");
                        asm("add %0, %1, %2" : "=l"(window_owner) : "l"(core), "l"(owner_offset));
                        window_owner->Get()->EnableResume();
                        CloseUiWindow(window_owner->Get());
                    }
                    break;
                }
                }
            }
        }
draw_frame:
        DrawWateringMinigameFrame(core);
        {
            // Preserve the scratch register used for the phase field load.
            register u32 phase_offset asm("r3") = offsetof(HarvestSpriteWateringCore, phase);
            register i32 current_phase asm("r0");
            asm("add %0, %1, %2\n\tldr %0, [%0]"
                : "=l"(current_phase) : "l"(core), "l"(phase_offset) : "memory", "cc");
            phase = current_phase;
        }
    } while (phase == 1);
#elif defined(REGION_US) || defined(REGION_EU)
    DrawWateringMinigameFrame(core);

    if (core->phase == 1) do
    {
        UpdateHardwareFrame(core);
        i32 previous_state = core->ui_state.Get()->GetState();
        {
            UiStateOwner * window = core->ui_state.Get();
            HardwareCoreState * hardware = GetHardwareCoreState(&core->state);
            HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
            HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
            HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
            HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);
            HardwareMusicPlayerSlot * music = &core->music_player_1;
            u32 next_state = window->Update(&hardware->input, sprites, display, commands, interrupts, music);
            switch (next_state)
            {
            case 0:
                if (pending_score == 0)
                    core->phase = 2;
                else
                    OpenUiWindow(core->ui_state.Get());
                break;
            case 3:
                if (previous_state == 1)
                {
                    SetUiWindowText(core->ui_state.Get(), message);
                    core->ui_state.Get()->DisableResume();
                    pending_score = 0;
                }
                // Fall through to the window timeout.
            case 1:
            case 2:
            case 4:
            case 5:
            case 6:
                if (++elapsed_frames > 120)
                {
                    core->ui_state.Get()->EnableResume();
                    CloseUiWindow(core->ui_state.Get());
                }
                break;
            }
        }
        DrawWateringMinigameFrame(core);
    } while (core->phase == 1);
#endif
}

extern "C" void ReadWateringDemoCellPosition(u32 *, HarvestSpriteWateringCore *, u8)
    asm("GetCellPosition__25HarvestSpriteWateringCoreUc");

extern "C" void RunWateringMinigameDemonstration(HarvestSpriteWateringCore * core)
{
    enum {
        BOARD_CELL_COUNT = HarvestSpriteWateringCore::GRID_WIDTH * HarvestSpriteWateringCore::GRID_WIDTH,
        CELL_INDEX_OFFSET = offsetof(HarvestSpriteWateringCore, plants)
            + offsetof(WateringMinigamePlant, cell_index),
    };

    u8 reserved_cells[BOARD_CELL_COUNT];
    u16 display_flags;
    // The native ABI writes a full word for the two-byte coordinate result.
    u32 horizontal_cell, vertical_cell;

    core->sprite_x = 120;
    core->sprite_y = 152;
    core->motion_state = 2;
    core->direction_changed = 1;
    i32 reveal_frame = 0;
    i32 wait_frame = 0;
    WateringMinigameDifficulty const * difficulty;
    {
        WateringMinigameDifficulty const * difficulties = gWateringMinigameDifficulties;
        u32 difficulty_index = core->difficulty_index;
        difficulty = difficulties + difficulty_index;
    }
    i32 const reveal_interval = difficulty->unk_00;
    i32 const plant_count = difficulty->plant_count;
    i32 const finish_wait = static_cast<u8>(difficulty->unk_02);
    u16 * flags = &display_flags;

    i32 index;
    for (index = 0; index < BOARD_CELL_COUNT; ++index)
    {
        core->cell_animations[index].watered = 0;
        core->cell_animations[index].sparkling = 0;
    }
    i32 const last_plant = plant_count - 1;
    for (index = 0; index < HarvestSpriteWateringCore::NUM_PLANT_SLOTS; ++index)
    {
        core->plants[index].end_of_list = 0;
        core->plants[index].watered = 0;
    }
    for (index = 0; index < BOARD_CELL_COUNT; ++index)
        reserved_cells[index] = 0;

    {
        index = 0;
        if (index < plant_count)
        {
            // The random draw walks the cell bytes with the plant-record stride.
            u8 * cell = reinterpret_cast<u8 *>(&core->plants)
                + offsetof(WateringMinigamePlant, cell_index);
            do
            {
                u16 range = BOARD_CELL_COUNT - index;
                *cell = (static_cast<u32>(static_cast<u16>(rand())) * range) >> 16;
                cell += sizeof(WateringMinigamePlant);
                ++index;
            } while (index < plant_count);
        }
    }
    reserved_cells[core->plants[0].cell_index] = 1;
    i32 next;
    for (index = 0; index < last_plant; index = next)
    {
        // Keep the next record's index live separately through the search.
        THUMB_REGISTER_SCOPE(4, next = index + 1);
        u8 * plant = reinterpret_cast<u8 *>(core) + next * sizeof(WateringMinigamePlant);
        i32 remaining = plant[CELL_INDEX_OFFSET];
        plant[CELL_INDEX_OFFSET] = 255;
        while (remaining >= 0)
        {
            ++plant[CELL_INDEX_OFFSET];
            if (!reserved_cells[plant[CELL_INDEX_OFFSET]])
                --remaining;
        }
        {
            u8 * chosen;
            // Preserve the selected cell's separate address after the scan.
            THUMB_REGISTER_SCOPE(4, chosen = reinterpret_cast<u8 *>(core) + next * sizeof(WateringMinigamePlant));
            reserved_cells[chosen[CELL_INDEX_OFFSET]] = 1;
        }
    }
    if (plant_count < HarvestSpriteWateringCore::NUM_PLANT_SLOTS)
        core->plants[plant_count].end_of_list = 1;

    {
        u16 * shadow = &GetHardwareDisplayState(&core->state)->registers.control.dispcnt;
        u16 const visible_layers = DISPCNT_OBJ_1D_MAP | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON;
        *flags = visible_layers;
        *shadow = visible_layers;
    }
    DrawWateringMinigameFrame(core);

    i32 plant_index = 0;
    while (core->phase == 2)
    {
        UpdateHardwareFrame(core);
        i32 demonstration_state = core->unk_8A0;
        switch (demonstration_state)
        {
        case 0:
            if (reveal_frame == 0)
            {
                if (core->plants[plant_index].end_of_list)
                {
                    core->unk_8A0 = 1;
                    break;
                }
                core->unk_8C5 = 1;
                core->music_player_2.Start(AUDIO_SFX_HARVEST_GODDESS_APPEARS);
                ReadWateringDemoCellPosition(&horizontal_cell, core, core->plants[plant_index].cell_index);
                {
                    u8 const x = horizontal_cell + 8;
                    core->cell_effect_x = x;
                }
                ReadWateringDemoCellPosition(&vertical_cell, core, core->plants[plant_index].cell_index);
                {
                    u8 const y = (vertical_cell >> 8) + 24;
                    core->cell_effect_y = y;
                }
            }
            else if (reveal_frame == 20)
            {
                core->cell_animations[core->plants[plant_index].cell_index].watered = 1;
            }
            else if (reveal_frame == reveal_interval)
            {
                reveal_frame = -1;
                core->unk_8C5 = demonstration_state;
                ++plant_index;
            }
            ++reveal_frame;
            break;
        case 1:
            if (wait_frame == finish_wait)
            {
                core->unk_8A0 = 2;
                HardwareBlendObject * blend = core->blend.object;
                if (!core->blend.IsQueued())
                {
                    blend->blend.End(0x889, 1, 1);
                    HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
                    commands->Append(core->blend.object);
                }
            }
            ++wait_frame;
            break;
        case 2:
        {
            if (!core->blend.IsQueued())
            {
                core->unk_8A0 = 0;
                core->phase = 3;
            }
            break;
        }
        }
        DrawWateringMinigameFrame(core);
    }
}


extern "C" void DrawWateringMinigameFrame(HarvestSpriteWateringCore *);

void HarvestSpriteWateringCore::FinishRound()
{
    u32 frames = 0;
    for (i32 i = 0; i < GRID_WIDTH * GRID_WIDTH; ++i) {
        cell_animations[i].watered = 0;
        cell_animations[i].sparkling = 0;
    }
    sprite_x = 120;
    sprite_y = 81;
    cursor_row = 2;
    cursor_column = 2;
    cell_offset_y = 0;
    cell_offset_x = 0;
    blend.object->Begin(0x889, 1, 1);
    GetHardwareCommandList(&this->state)->Append(blend.object);
    DrawWateringMinigameFrame(this);
    music_player_2.Start(AUDIO_SFX_MINIGAME_TIME_UP);
    while (phase == 3) {
        UpdateHardwareFrame(this);
        if (frames == 120)
            phase = 4;
        ++frames;
        DrawWateringMinigameFrame(this);
    }
}

asm_unified(
);

extern "C" void RunWateringMinigameRound(HarvestSpriteWateringCore * core)
{
    enum {
        Playing = 4,
        Running = 0,
        Paused = 1,
        FramesPerSecond = 60,
        RoundIndicatorPalette = 3,
        PlaybackDelta = 256,
    };
    i32 frame = 0;
    IndexedResourceHandle * handle = new IndexedResourceHandle(
        core->pause_banner_archive.value, 0, PlaybackDelta);
    if (handle != core->sprite_550_handle.value)
        delete core->sprite_550_handle.value;
    core->sprite_550_handle.value = handle;
    ResolveIndexedResourceHandle(handle, 0);
    core->sprite_550_group = core->sprite_550_handle.value->GetGroupData();

    DmaTransferDescriptor transfer;
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourceTileRange const & range = core->sprite_550_group.tiles;
        IndexedResourceTileUnit const * data = range.GetData();
        u32 tile = core->tiles.round_banner.GetTileIndex();
        u32 length = range.GetByteCount();
        HardwareDmaQueue & destination = *queue;
        transfer.SetCopy(data, OBJ_VRAM_TILES[tile], length);
        destination.PushBack(transfer);
    }
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourcePaletteRange const & range = core->sprite_550_group.palettes;
        IndexedResourcePaletteBank const * data = range.GetData();
        u32 length = range.GetByteCount();
        HardwareDmaQueue & destination = *queue;
        DmaTransferDescriptor * command = &transfer;
        void * palette = OBJ_PLTT_BANKS[RoundIndicatorPalette];
        // Match the original Thumb argument order without emitting an
        // instruction or fixing either value to a particular register.
        asm ("" : "+l"(command), "+l"(palette));
        command->SetCopy(data, palette, length);
        destination.PushBack(transfer);
    }

    DrawWateringMinigameFrame(core);
    while (core->phase == Playing) {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        switch (core->animations_paused) {
        case Running:
            core->HandleWateringInput();
            core->UpdateDirection();
            core->UpdateMotion();
            core->TogglePause();
            ++frame;
            UpdateWateringCountdown(core, frame);
            if (frame == FramesPerSecond)
                frame = 0;
            break;
        case Paused:
            core->TogglePause();
            break;
        }
        DrawWateringMinigameFrame(core);
    }
}

// This queue path keeps the native range reload after allocation and the
// descriptor address used by the final word of the fast-path copy.
static inline DmaTransferDescriptor * CopyTimeUpDmaDescriptors(
    DmaTransferDescriptor * first, DmaTransferDescriptor * end, DmaTransferDescriptor * output)
{
    for (; first != end; ++first, ++output)
        std::construct(output, *first);
    return output;
}

static inline DmaTransferDescriptor * FillTimeUpDmaDescriptors(
    u32 count, DmaTransferDescriptor * output, DmaTransferDescriptor const * value)
{
    for (; count != 0; --count, ++output)
        std::construct(output, *value);
    return output;
}

static inline void * AllocateTimeUpDmaStorage(u32 size)
{
    void * storage = malloc(size);
    if (storage == nullptr)
        storage = RetryMemoryAllocation(size);
    return storage;
}

static inline DmaTransferDescriptor * AllocateTimeUpDmaDescriptors(u32 count)
{
    return count != 0
        ? static_cast<DmaTransferDescriptor *>(AllocateTimeUpDmaStorage(count * sizeof(DmaTransferDescriptor)))
        : nullptr;
}

static inline void GrowTimeUpDmaQueue(HardwareDmaQueue * queue,
    DmaTransferDescriptor * position, u32 count, DmaTransferDescriptor const * value)
{
    u32 old_size = queue->last - queue->first;
    u32 new_size = old_size + std::max(old_size, count);
    DmaTransferDescriptor * storage = AllocateTimeUpDmaDescriptors(new_size);
    DmaTransferDescriptor * end;
    end = storage;
    end = CopyTimeUpDmaDescriptors(static_cast<HardwareDmaQueue volatile *>(queue)->first, position, end);
    if (count == 1) {
        std::construct(end, *value);
        ++end;
    } else {
        end = FillTimeUpDmaDescriptors(count, end, value);
    }

    std::destroy(queue->first, queue->last);
    if (queue->first != nullptr)
        free(queue->first);

    u32 capacity = new_size * sizeof(DmaTransferDescriptor);
    capacity += reinterpret_cast<uptr>(storage);
    queue->first = storage;
    queue->last = end;
    queue->allocation.end = reinterpret_cast<DmaTransferDescriptor *>(capacity);
}

static inline void AppendTimeUpDmaTransfer(HardwareDmaQueue * queue, DmaTransferDescriptor * transfer)
{
    DmaTransferDescriptor * value;
    value = transfer;
    if (queue->last != queue->allocation.end) {
        if (queue->last != nullptr) {
            DmaTransferDescriptor const * source = value;
            // Keep the final control word addressed through the descriptor.
            asm ("" : "+l"(source));
            std::construct(queue->last, *source);
        }
        ++queue->last;
    } else {
        GrowTimeUpDmaQueue(queue, queue->last, 1, value);
    }
}

static inline void SetTimeUpDmaCopy(DmaTransferDescriptor * transfer, void * source,
    u32 destination, u32 size)
{
    transfer->SetCopy(source, reinterpret_cast<void *>(destination), static_cast<u16>(size));
}

static inline bool IsTimeUpBlendLinked(HarvestSpriteWateringCore * core)
{
    uptr slot;
    // Keep the link read in its own register allocation scope.
    THUMB_REGISTER_SCOPE(2, slot = reinterpret_cast<uptr>(core->blend.object->previous_slot));
    return static_cast<i32>((0 - slot) | slot) < 0;
}

extern "C" void RunWateringMinigameTimeUp(HarvestSpriteWateringCore * core)
{
    enum {
        Demonstration = 2,
        TimeUp = 5,
        Results = 6,
        TimeUpFrames = 180,
        RoundSeconds = 25,
        RoundBannerPalette = 3,
        PlaybackDelta = 256,
        BlendStep = 0x889,
    };
#if defined(REGION_JP)
    char text[7];
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    char text[4];
#endif
    i32 frame;
    u32 reset;
    frame = 0;
    reset = 0;
    core->sprite_5F0_handle.value->scroll_delta = frame;
    core->sprite_5A0_handle.value->scroll_delta = frame;
    core->sprite_728_handle.value->scroll_delta = PlaybackDelta;
    IndexedResourceHandle * volatile & animation = core->sprite_728_handle.value;
    ResolveIndexedResourceHandle(animation, 6);
    core->unk_8C5 = 0;
    core->motion_state = 3;
    core->direction_changed = 1;
    DrawWateringMinigameFrame(core);

    while (core->phase == TimeUp) {
        UpdateHardwareFrame(core);
        if (static_cast<i32>(core->unk_8AC) <= 1) {
            if (frame == TimeUpFrames) {
                ++core->unk_8AC;
                core->phase = Demonstration;
                core->watering_order_broken = 0;
                {
                    void * storage = ::operator new(sizeof(IndexedResourceHandle));
                    // Keep the scaled member offset and the constructor's archive
                    // operand in the same low registers as the native Thumb sequence.
                    register u32 archive_offset asm("r5");
                    asm ("movs %0, %1\n\tlsl %0, %0, #3"
                        : "=l"(archive_offset)
                        : "I"(offsetof(HarvestSpriteWateringCore, pause_banner_archive) / 8)
                        : "cc");
                    register WateringMinigameArchiveOwner * archive asm("r1");
                    asm ("add %0, %1, %2"
                        : "=l"(archive) : "l"(core), "l"(archive_offset) : "cc");
                    IndexedResourceHandle * handle = ConstructIndexedResourceHandle(
                        static_cast<IndexedResourceHandle *>(storage), archive->value, 0, PlaybackDelta);
                    IndexedResourceHandle ** slot = &core->sprite_550_handle.value;
                    if (handle != *slot)
                        ::operator delete(*slot);
                    *slot = handle;
                }
                ResolveIndexedResourceHandle(core->sprite_550_handle.value, 0);
                core->sprite_550_group = core->sprite_550_handle.value->GetGroupData();

                {
                    DmaTransferDescriptor transfer;
                    HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
                    IndexedResourceTileRange const & range = core->sprite_550_group.tiles;
                    IndexedResourceTileUnit * tiles = range.data;
                    i32 tile = core->tiles.round_banner.GetTileIndex();
                    u32 size = range.GetByteCount();
                    SetTimeUpDmaCopy(&transfer, tiles, OBJ_VRAM0 + tile * TILE_SIZE_4BPP, size);
                    AppendTimeUpDmaTransfer(queue, &transfer);
                }
                {
                    DmaTransferDescriptor transfer;
                    HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
                    IndexedResourcePaletteRange const & range = core->sprite_550_group.palettes;
                    IndexedResourcePaletteBank * data = range.data;
                    IndexedResourcePaletteBank * palette = data;
                    u32 size = 0;
                    if (data != nullptr)
                        size = range.byte_count;
                    {
                        HardwareDmaQueue * destination = queue;
                        SetTimeUpDmaCopy(&transfer, palette, OBJ_PLTT + RoundBannerPalette * sizeof(OBJ_PLTT_BANKS[0]), size);
                        AppendTimeUpDmaTransfer(destination, &transfer);
                    }
                }

                core->total_watering_attempt_count += core->watering_attempt_count;
                core->watering_attempt_count = reset;
                core->watering_frame = reset;
                core->miss_frame = reset;
                core->unk_8C5 = reset;
            }
            ++frame;
        } else {
            core->phase = Results;
            core->total_watering_attempt_count += core->watering_attempt_count;
        }
        DrawWateringMinigameFrame(core);
    }

    if (core->phase == Demonstration) {
        {
            HardwareBlendObject ** slot = &core->blend.object;
            HardwareBlendObject * blend = *slot;
            i32 previous_slot = reinterpret_cast<i32>(blend->previous_slot);
            if (((-previous_slot) | previous_slot) >= 0) {
                {
                    i32 step = BlendStep;
                    EndHardwareBlend(&blend->blend, step, 1, 1);
                }
                GetHardwareCommandList(&core->state)->Append(*slot);
            }
            {
                i32 previous_slot = reinterpret_cast<i32>((*slot)->previous_slot);
                if (((-previous_slot) | previous_slot) < 0) {
                    do {
                        UpdateHardwareFrame(core);
                        DrawWateringMinigameFrame(core);
                        // Keep the frame context live through the link check.
                        asm ("" : : "l"(core));
                    } while (IsTimeUpBlendLinked(core));
                }
            }
        }
        {
            HardwareBlendObject ** slot = &core->blend.object;
            HardwareBlendObject * blend = *slot;
            {
                i32 step = BlendStep;
                BeginHardwareBlend(&blend->blend, step, 1, 1);
            }
            GetHardwareCommandList(&core->state)->Append(*slot);
        }
        {
            IndexedResourceHandle * shadow = core->sprite_5F0_handle.value;
            u32 delta = PlaybackDelta;
            i32 background = 0;
            shadow->scroll_delta = delta;
            core->sprite_5A0_handle.value->scroll_delta = delta;
            core->sprite_728_handle.value->scroll_delta = delta;
            core->seconds_remaining = RoundSeconds;
#if defined(REGION_JP)
            FormatFullWidthDecimal(RoundSeconds, text, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
            FormatSignedDecimal(RoundSeconds, text, 0);
#endif
            core->timer_tiles.Clear();
            core->timer_tiles.DrawStringExt(0, 0, text, background, 1);
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
                i32 tile = core->tiles.timer.GetTileIndex();
                {
                    DmaTransferDescriptor transfer;
                    HardwareDmaQueue * destination = queue;
                    SetTimeUpDmaCopy(&transfer, core->timer_tiles.tiles,
                        OBJ_VRAM0 + tile * TILE_SIZE_4BPP, delta);
                    AppendTimeUpDmaTransfer(destination, &transfer);
                }
            }
        }
    }
}

extern "C" void * CopyWateringResultScoreWords(void *, void const *, size_t) asm("memcpy");

struct WateringResultScores
{
    i32 values[4];

    WateringResultScores() {}

    void Clear()
    {
        i32 * row = values;
        for (i32 index = 0; index < 4; ++index)
            row[index] = 0;
    }

    WateringResultScores(i32 const & watering, u8 const & bonus, u8 const & mistakes, i32 const & total)
    {
        i32 scores[4];
        scores[0] = watering;
        scores[1] = bonus;
        scores[2] = mistakes;
        scores[3] = total;
        {
            i32 * destination = values;
            i32 * source = scores;
            // Keep both addresses in low registers across the stack copy.
        copy_score_words:
            CopyWateringResultScoreWords(destination, source, sizeof(values));
        }
    }

    WateringResultScores & operator=(WateringResultScores const & other)
    {
        i32 const * source = other.values;
        CopyWateringResultScoreWords(this, source, sizeof(values));
        return *this;
    }

    i32 & operator[](u32 index) { return values[index]; }
    i32 const & operator[](u32 index) const { return values[index]; }
};

// Storage from the ordinary allocation entry already has the required type and alignment.
inline void * operator new(size_t, IndexedResourceSpriteParameters * storage)
{
    return storage;
}

static inline IndexedResourceSpriteParameters * InitializeWateringResultsSprite(void * storage)
{
    return new (static_cast<IndexedResourceSpriteParameters *>(storage)) IndexedResourceSpriteParameters();
}

static inline void WriteWateringResultsDisplay(u16 * destination)
{
    u16 value;
    u16 * flags = &value;
    *flags = DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON;
    *destination = *flags;
}

static inline DmaTransferDescriptor * SetWateringResultsDmaCopy(DmaTransferDescriptor * transfer,
    void const * source, uptr destination, i32 size)
{
    transfer->SetCopy(source, reinterpret_cast<void *>(destination), static_cast<u16>(size));
    return transfer;
}

static inline void QueueWateringResultsTiles(HardwareDmaQueue * queue, void const * source,
    u32 tile, u32 size, uptr base)
{
    DmaTransferDescriptor transfer;
    HardwareDmaQueue * destination = queue;
    destination->PushBack(*SetWateringResultsDmaCopy(&transfer, source, (tile << 5) + base, size));
}

static inline void QueueWateringResultsPalette(HardwareDmaQueue * queue,
    IndexedResourcePaletteRange const & range, uptr address)
{
    DmaTransferDescriptor transfer;
    HardwareDmaQueue * destination;
    IndexedResourcePaletteBank const * data = range.data;
    IndexedResourcePaletteBank const * palette;
    palette = data;
    {
        u32 size = 0;
        if (palette != nullptr)
            size = range.byte_count;
        destination = queue;
        {
            DmaTransferDescriptor * descriptor = SetWateringResultsDmaCopy(&transfer, palette, address, size);
            destination->PushBack(*descriptor);
        }
    }
}

// Keep the hardware accessors and UI call in one expression scope.
#define WATERING_RESULTS_WINDOW_STEP(scene) ({ \
    UiStateOwner * dialog = (scene)->ui_state.Get(); \
    HardwareCoreState * input = GetHardwareCoreState(&(scene)->state); \
    HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&(scene)->state); \
    HardwareDisplayState * display = GetHardwareDisplayState(&(scene)->state); \
    HardwareLinkedList * commands = GetHardwareCommandList(&(scene)->state); \
    HardwareInterruptList * events = GetHardwareInterruptList(&(scene)->state); \
    HardwareMusicPlayerSlot * music = &(scene)->music_player_1; \
    dialog->Update(&input->input, sprites, display, commands, events, music); \
})

// Keep the computed tile handle address for the subsequent index load.
#define WATERING_RESULTS_TILE_INDEX(slot) reinterpret_cast<ObjTileCollectionEntry const *>(slot)->GetTileIndex()

#define UPLOAD_WATERING_RESULTS_GROUP(tile_range, tile_slot, palette_range, bank) \
    { \
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state); \
        IndexedResourceTileRange const & tiles = (tile_range); \
        IndexedResourceTileUnit const * pixels = tiles.data; \
        ObjTileCollectionEntry const * group_tile_slot = (tile_slot); \
        u32 index = group_tile_slot->GetTileIndex(); \
        QueueWateringResultsTiles(queue, pixels, index, tiles.GetByteCount(), OBJ_VRAM0); \
    } \
    QueueWateringResultsPalette(GetHardwareDmaQueue(&core->state), (palette_range), (bank));

static inline u8 * WateringResultRowAddress(u8 * scene, u32 row)
{
    return reinterpret_cast<u8 *>(row * sizeof(UiTextTileBuffer4x2) + reinterpret_cast<uptr>(scene));
}

static inline u8 * WateringResultRowAddress(u8 * scene, u32 row, u32 extra)
{
    return reinterpret_cast<u8 *>(row * sizeof(UiTextTileBuffer4x2) + (reinterpret_cast<uptr>(scene) + extra));
}

static inline u8 * WateringResultRowPixels(u8 * scene, u32 row)
{
    u8 * address = reinterpret_cast<u8 *>(row * sizeof(UiTextTileBuffer4x2) + reinterpret_cast<uptr>(scene));
    address += offsetof(HarvestSpriteWateringCore, result_tiles) + offsetof(UiTextTileBuffer4x2, tiles);
    return address;
}

static inline void DrawWateringResultsNumber(HarvestSpriteWateringCore * const core, u32 row, i32 value, char * text)
{
#define scene (reinterpret_cast<u8 *>(core))
    enum { RowPixels = offsetof(HarvestSpriteWateringCore, result_tiles) + offsetof(UiTextTileBuffer4x2, tiles) };
#if defined(REGION_JP)
    FormatFullWidthDecimal(value, text, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    FormatSignedDecimal(value, text, 0);
#endif
    {
        u8 * pixels = WateringResultRowAddress(scene, row);
        UiTextTileDimensions size(4, 2);
        Clear2DGfxBuffer(reinterpret_cast<u32 const &>(size), pixels += RowPixels, 0);
    }
    if (row != 2) {
        u32 x = 32 - strlen(text) * 8;
        // The narrowed width preserves the row address calculation after strlen.
        u8 * pixels = WateringResultRowAddress(scene, row, static_cast<u32>(static_cast<u16>(x)) >> 16);
        i32 color = 5;
        UiTextTileDimensions size(4, 2);
        DrawStringTo2DGfxBufferExt(reinterpret_cast<u32 const &>(size), pixels += RowPixels,
            x, 0, text, 0, color);
    } else {
        u32 x = 32 - strlen(text) * 8;
        i32 color = 7;
        UiTextTileDimensions size(4, row);
        DrawStringTo2DGfxBufferExt(reinterpret_cast<u32 const &>(size),
            scene + RowPixels + 2 * sizeof(UiTextTileBuffer4x2), x, 0, text, 0, color);
    }
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        u8 * pixels = WateringResultRowPixels(scene, row);
        u32 tiles_offset = offsetof(HarvestSpriteWateringCore, tiles) + offsetof(WateringMinigameTileHandles, result_score);
        u8 * slot;
        // Retain the tile handle address in its own register allocation scope.
        THUMB_REGISTER_SCOPE(1, slot = scene + tiles_offset);
        u32 tile = row * 8 + WATERING_RESULTS_TILE_INDEX(slot);
        u32 bytes = sizeof(core->result_tiles[row].tiles);
        QueueWateringResultsTiles(queue, pixels, tile, bytes, OBJ_VRAM0);
    }
}
#undef scene

static inline void ReplaceWateringResultAnimation(WateringMinigameHandleOwner & owner,
    IndexedResourceHandle * handle)
{
    if (handle != owner.value)
        delete owner.value;
    owner.value = handle;
}

// The archive's GCC 2.95 table places the destructor before these lookups.
struct WateringArchiveDispatch
{
    uptr header[2];
    void (*destroy)(IndexedResourceArchive *, u32);
    IndexedResourceResult (*resolve)(IndexedResourceArchive const *, u32);
    IndexedResourceGroupResult (*get_group)(IndexedResourceArchive const *, u32);
};

static inline IndexedResourceGroupResult GetWateringResultArchiveGroup(
    WateringArchiveDispatch const * dispatch, IndexedResourceArchive const * archive, u32 group)
{
    return dispatch->get_group(archive, group);
}

static inline void ReplaceWateringResultSprite(WateringMinigameParametersOwner & owner,
    IndexedResourceSpriteParameters * value)
{
    if (value != owner.value)
        delete owner.value;
    owner.value = value;
}

extern "C" void ShowWateringMinigameResults(HarvestSpriteWateringCore * const core)
{
    enum {
        ResultsPhase = 6,
        ExitPhase = 7,
        BeforeSummary = 0,
        CountScores = 1,
        ShowBanner = 2,
        WaitForExit = 3,
        AcceptKeys = A_BUTTON | START_BUTTON,
        BannerPalette = 9,
        ActorPalette = 4,
        SeedlingPalette = 5,
        EmotionPalette = 8,
        PlaybackDelta = 256,
        ActorSequenceBase = 1068,
        SequencesPerVariant = 84,
    };

    i32 watering_score = core->total_watering_attempt_count - core->mistake_count;
    reinterpret_cast<i32 &>(core->score) = watering_score + core->ordered_watering_count - core->mistake_count;
    if (reinterpret_cast<i32 &>(core->score) < 0)
        reinterpret_cast<i32 &>(core->score) = 0;
    if (reinterpret_cast<i32 &>(core->score) >= core->target_score)
        core->succeeded = true;

    WateringResultScores target;
    WateringResultScores snapshot(watering_score, core->ordered_watering_count,
        core->mistake_count, reinterpret_cast<i32 &>(core->score));
    target = snapshot;
    WriteWateringResultsDisplay(&GetHardwareDisplayState(&core->state)->registers.control.dispcnt);
    core->ui_state = nullptr;
    {
        void * storage = ::operator new(sizeof(UiStateOwner));
        ObjTileCollection tiles;
        ObjPaletteCollection palettes;
        core->ui_state = ConstructUiStateOwner(storage, 0, 24, 0, 0, tiles, palettes);
    }
    WATERING_RESULTS_WINDOW_STEP(core);

    // Declare the shared row index before banner setup to preserve spill order.
    i32 row;
    if (!core->succeeded)
        ReplaceWateringResultAnimation(core->result_banner_handle, ConstructIndexedResourceHandle(
            static_cast<IndexedResourceHandle *>(::operator new(sizeof(IndexedResourceHandle))),
            core->miss_banner_archive.value, 0, PlaybackDelta));
    else
        ReplaceWateringResultAnimation(core->result_banner_handle, ConstructIndexedResourceHandle(
            static_cast<IndexedResourceHandle *>(::operator new(sizeof(IndexedResourceHandle))),
            core->clear_banner_archive.value, 0, PlaybackDelta));

    ReplaceWateringResultSprite(core->result_banner_parameters,
        InitializeWateringResultsSprite(::operator new(sizeof(IndexedResourceSpriteParameters))));
    ResolveIndexedResourceHandle(core->result_banner_handle.value, 0);
    core->result_banner_parameters.value->x = 64;
    core->result_banner_parameters.value->y = 64;
    {
        IndexedResourceSpriteParameters * banner = core->result_banner_parameters.value;
        banner->tile_offset = core->tiles.result_banner.GetTileIndex();
    }
    core->result_banner_parameters.value->palette_offset = BannerPalette;
    core->result_banner_parameters.value->mosaic = true;
    {
        core->result_banner_group = core->result_banner_handle.value->GetGroupData();
    }
    UPLOAD_WATERING_RESULTS_GROUP(core->result_banner_group.tiles, &core->tiles.result_banner,
        core->result_banner_group.palettes, OBJ_PLTT + BannerPalette * sizeof(OBJ_PLTT_BANKS[0]))

    char text[8];
    for (row = 0; row <= 3; ++row) {
        FillHardwareDma3(0, &core->result_sprites[row], sizeof(core->result_sprites[row]));
        DrawWateringResultsNumber(core, row, 0, text);
        if (row != 3) {
            ObjTileCollectionEntry const * slot = &core->tiles.result_score;
            core->result_sprites[row] = InitializeMosaicSpriteOam(
                120, 109 + row * 16, slot->GetTileIndex() + row * 8, 2, 0, 2, 1);
        } else {
            ObjTileCollectionEntry const * slot = &core->tiles.result_score;
            core->result_sprites[3] = InitializeMosaicSpriteOam(
                200, 141, slot->GetTileIndex() + row * 8, 2, 0, 2, 1);
        }
    }

    ReplaceWateringResultAnimation(core->sprite_798_handle, ConstructIndexedResourceHandle(
        static_cast<IndexedResourceHandle *>(::operator new(sizeof(IndexedResourceHandle))),
        core->actor_archive.value, 0, PlaybackDelta));
    ReplaceWateringResultSprite(core->sprite_798_parameters,
        InitializeWateringResultsSprite(::operator new(sizeof(IndexedResourceSpriteParameters))));
    ResolveIndexedResourceHandle(core->sprite_798_handle.value,
        core->sprite_variant * SequencesPerVariant + ActorSequenceBase);
    core->sprite_798_parameters.value->x = 112;
    core->sprite_798_parameters.value->y = 133;
    {
        IndexedResourceSpriteParameters * actor = core->sprite_798_parameters.value;
        actor->tile_offset = core->tiles.result_actor.GetTileIndex();
    }
    core->sprite_798_parameters.value->palette_offset = ActorPalette;
    core->sprite_798_parameters.value->mosaic = true;
    {
        core->sprite_798_group = core->sprite_798_handle.value->GetGroupData();
    }
    UPLOAD_WATERING_RESULTS_GROUP(core->sprite_798_group.tiles, &core->tiles.result_actor,
        core->sprite_798_group.palettes, OBJ_PLTT + ActorPalette * sizeof(OBJ_PLTT_BANKS[0]))

    ReplaceWateringResultAnimation(core->sprite_7C0_handle, ConstructIndexedResourceHandle(
        static_cast<IndexedResourceHandle *>(::operator new(sizeof(IndexedResourceHandle))),
        core->seedling_archive.value, 0, PlaybackDelta));
    {
        IndexedResourceSpriteParameters * seedlings =
            InitializeWateringResultsSprite(::operator new(sizeof(IndexedResourceSpriteParameters)));
        ReplaceWateringResultSprite(core->sprite_7C0_parameters, seedlings);
        seedlings->x = 104;
        seedlings->y = 125;
        {
            ObjTileCollectionEntry const * slot = &core->tiles.seedlings;
            seedlings->tile_offset = slot->GetTileIndex();
        }
    }
    core->sprite_7C0_parameters.value->palette_offset = SeedlingPalette;
    core->sprite_7C0_parameters.value->mosaic = true;
    {
        core->sprite_7C0_group = core->sprite_7C0_handle.value->GetGroupData();
    }
    UPLOAD_WATERING_RESULTS_GROUP(core->sprite_7C0_group.tiles, &core->tiles.seedlings,
        core->sprite_7C0_group.palettes, OBJ_PLTT + SeedlingPalette * sizeof(OBJ_PLTT_BANKS[0]))

    {
        IndexedResourceSpriteParameters * emotion =
            InitializeWateringResultsSprite(::operator new(sizeof(IndexedResourceSpriteParameters)));
        ReplaceWateringResultSprite(core->sprite_7E8_parameters, emotion);
        emotion->x = 104;
        emotion->y = 141;
        ObjTileCollectionEntry const * slot = &core->tiles.emotion_bubble;
        emotion->tile_offset = core->tiles.emotion_bubble.GetTileIndex();
        core->sprite_7E8_parameters.value->palette_offset = EmotionPalette;
        core->sprite_7E8_parameters.value->mosaic = true;
        {
            IndexedResourceGroupResult * group = &core->sprite_7E8_group;
            IndexedResourceArchive const * archive = core->emotion_bubble_archive.value;
            WateringArchiveDispatch const * dispatch =
                *reinterpret_cast<WateringArchiveDispatch const * const *>(archive);
            IndexedResourceResult sequence = dispatch->resolve(archive, 6);
            *group = GetWateringResultArchiveGroup(dispatch, archive, sequence[3].group_index);
        }
        UPLOAD_WATERING_RESULTS_GROUP(core->sprite_7E8_group.tiles, slot,
            core->sprite_7E8_group.palettes, OBJ_PLTT + EmotionPalette * sizeof(OBJ_PLTT_BANKS[0]))
    }

    core->music_player_0.SetVolume(205, 0xFFFF);
    DrawWateringMinigameFrame(core);
    i32 opening_frames = 0, result_frames = 0;
    WateringResultScores shown;
    shown.Clear();
    i32 current_row = 0, increment_frames = 0;
    while (core->phase == ResultsPhase) {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        if (core->result_phase == BeforeSummary) {
            if (++opening_frames == 120) {
                opening_frames = 0;
                core->result_phase = CountScores;
            }
        } else {
            u32 keys = GetHardwareRepeatedKeys(&core->state);
            u32 previous_window_state = core->ui_state.Get()->GetState();
            switch (WATERING_RESULTS_WINDOW_STEP(core)) {
            case 0:
                OpenUiWindow(core->ui_state.Get());
                break;
            case 3:
                if (previous_window_state == 1) {
                    SetUiWindowText(core->ui_state.Get(), gText_HarvestSpriteMiniGame_Watering_ScoreSummary);
                    core->ui_state.Get()->DisableResume();
                    core->show_score_summary = previous_window_state;
                }
                break;
            case 1:
            case 2:
            case 4:
            case 5:
            case 6:
                break;
            }
            switch (static_cast<i32>(core->result_phase)) {
            case CountScores:
                if (core->show_score_summary) {
                    if (++increment_frames == 20) {
                        increment_frames = 0;
                        ++shown[current_row];
                        if (current_row != 2)
                            core->music_player_4.Start(AUDIO_SEQUENCE_191);
                        else
                            core->music_player_4.Start(AUDIO_SFX_QUESTION_EMOTE);
                        DrawWateringResultsNumber(core, current_row, shown[current_row], text);
                    }
                    if (shown[current_row] == target[current_row])
                        ++current_row;
                    if (keys & AcceptKeys) {
                        for (row = 0; row <= 3; ++row) {
                            shown[row] = target[row];
                            DrawWateringResultsNumber(core, row, shown[row], text);
                        }
                    }
                    {
                        i32 * scores = shown.values;
                        if (shown[0] == target[0] && scores[1] == target[1]
                            && scores[2] == target[2] && scores[3] == target[3])
                            core->result_phase = ShowBanner;
                    }
                }
                break;
            case ShowBanner:
                if (++result_frames == 60) {
                    core->show_result_banner = true;
                    if (!core->succeeded)
                        core->music_player_2.Start(AUDIO_SEQUENCE_183);
                    else
                        core->music_player_2.Start(AUDIO_SFX_ITEM_OBTAINED);
                }
                if (result_frames == 240) {
                    result_frames = 0;
                    core->result_phase = WaitForExit;
                }
                break;
            case WaitForExit:
                ++result_frames;
                if ((keys & AcceptKeys) || result_frames == 600)
                    core->phase = ExitPhase;
                break;
            }
        }
        DrawWateringMinigameFrame(core);
    }
}

#undef WATERING_RESULTS_WINDOW_STEP
#undef WATERING_RESULTS_TILE_INDEX
#undef UPLOAD_WATERING_RESULTS_GROUP

#undef UPLOAD_WATERING_RESULTS_GROUP
#undef WATERING_RESULTS_WINDOW_STEP
#undef WATERING_RESULTS_TILE_INDEX

void HarvestSpriteWateringCore::UpdateMotion()
{
    HardwareKeySnapshot keys;
    keys.value = GetHardwareHeldKeys(&this->state);
    switch (motion_state) {
    case MOTION_LEFT:
        if (sprite_x > 88) {
            sprite_x -= 2;
            i8 offset = (cell_offset_x -= 2);
            if (offset == -16) {
                cell_offset_x = 0;
                --cursor_column;
                if (keys.MaskedLowByte(DPAD_LEFT) == 0) {
                    motion_state = 0;
                    direction_changed = 1;
                }
            } else if (offset == 0) {
                if (keys.MaskedLowByte(DPAD_LEFT) == 0) {
                    motion_state = 0;
                    direction_changed = 1;
                }
            }
        } else if (sprite_x == 88) {
            motion_state = 0;
            direction_changed = 1;
        }
        break;
    case MOTION_RIGHT:
        if (sprite_x < 152) {
            sprite_x += 2;
            i8 offset = (cell_offset_x += 2);
            if (offset == 16) {
                cell_offset_x = 0;
                ++cursor_column;
                if (keys.MaskedLowByte(DPAD_RIGHT) == 0) {
                    motion_state = 1;
                    direction_changed = 1;
                }
            } else if (offset == 0) {
                if (keys.MaskedLowByte(DPAD_RIGHT) == 0) {
                    motion_state = 1;
                    direction_changed = 1;
                }
            }
        } else if (sprite_x == 152) {
            motion_state = 1;
            direction_changed = 1;
        }
        break;
    case MOTION_UP:
        if (sprite_y > 49) {
            sprite_y -= 2;
            i8 offset = (cell_offset_y -= 2);
            if (offset == -16) {
                cell_offset_y = 0;
                --cursor_row;
                if (keys.MaskedLowByte(DPAD_UP) == 0) {
                    motion_state = 2;
                    direction_changed = 1;
                }
            } else if (offset == 0) {
                if (keys.MaskedLowByte(DPAD_UP) == 0) {
                    motion_state = 2;
                    direction_changed = 1;
                }
            }
        } else if (sprite_y == 49) {
            motion_state = 2;
            direction_changed = 1;
        }
        break;
    case MOTION_DOWN:
        if (sprite_y < 113) {
            sprite_y += 2;
            i8 offset = (cell_offset_y += 2);
            if (offset == 16) {
                cell_offset_y = 0;
                ++cursor_row;
                if (keys.MaskedLowByte(DPAD_DOWN) == 0) {
                    motion_state = 3;
                    direction_changed = 1;
                }
            } else if (offset == 0) {
                if (keys.MaskedLowByte(DPAD_DOWN) == 0) {
                    motion_state = 3;
                    direction_changed = 1;
                }
            }
        } else if (sprite_y == 113) {
            motion_state = 3;
            direction_changed = 1;
        }
        break;
    case MOTION_WATER: {
        u32 cell = cursor_column + cursor_row * GRID_WIDTH;
        if (watering_frame == 0) {
            unk_8C5 = 1;
            sprite_y -= 10;
        } else if (watering_frame == 20) {
            cell_animations[cell].watered = 1;
        } else if (watering_frame == 50) {
            if (watering_order_broken == 0) {
                cell_animations[cell].sparkling = 1;
                music_player_4.Start(AUDIO_SFX_THROW_ITEM);
            }
        }
        if (++watering_frame == 60) {
            sprite_y += 10;
            unk_8C5 = 0;
            watering_frame = 0;
            motion_state = watering_motion_state;
            direction_changed = 1;
            if (keys.value & A_BUTTON)
                input_enabled = 0;
            if (watered_count == gWateringMinigameDifficulties[difficulty_index].plant_count) {
                watered_count = 0;
                phase = 5;
                music_player_0.SetTempo(256);
                music_player_2.Start(AUDIO_SFX_MINIGAME_TIME_UP);
            }
        }
        break;
    }
    case MOTION_WATER_MISS:
        if (++miss_frame == 60) {
            miss_frame = 0;
            motion_state = watering_motion_state;
            direction_changed = 1;
            sprite_728_handle.value->SetScrollDelta(256);
            ResolveIndexedResourceHandle(sprite_728_handle.value, 6);
            if (keys.value & A_BUTTON)
                input_enabled = 0;
        }
        break;
    }
    if (input_enabled)
        return;
    if (keys.value & A_BUTTON)
        return;
    input_enabled = 1;
}


extern "C" u16 GetWateringSpriteResourceIndex(HarvestSpriteWateringCore * core)
{
    u16 const * table = gWateringSpriteMotionResourceIndices;
    u16 value = table[core->motion_state];
    return (u16)(core->sprite_variant * 0x54 + value);
}

extern "C" u16 GetWateringInstructionPortrait(HarvestSpriteWateringCore * core)
{
    return gWateringInstructionPortraits[core->instruction_portrait_index];
}

WateringMinigameCellPosition HarvestSpriteWateringCore::GetCellPosition(u8 index)
{
    WateringMinigameCellPosition position;
    position.x = index;
    position.y = 0;
    while (position.x > 4) {
        position.x -= 5;
        ++position.y;
    }
    position.x = position.x * 16 + 80;
    position.y = position.y * 16 + 40;
    return position;
}

void HarvestSpriteWateringCore::HandleWateringInput()
{
    if ((GetHardwareHeldKeys(&this->state) & A_BUTTON) == 0)
        return;
    if (motion_state > 3)
        return;
    if (input_enabled == 0)
        return;

    watering_motion_state = motion_state;
    ++watering_attempt_count;
    u32 cell = cursor_column + cursor_row * GRID_WIDTH;
    i32 i;
    for (i = 0; i < NUM_PLANT_SLOTS; ++i) {
        if (plants[i].end_of_list != 0) {
            ++mistake_count;
            motion_state = MOTION_WATER_MISS;
            direction_changed = 1;
            watering_order_broken = 1;
            music_player_4.Start(AUDIO_SFX_INCORRECT_ANSWER);
            break;
        }
        if (plants[i].cell_index == cell) {
            if (plants[i].watered != 0) {
                motion_state = MOTION_WATER_MISS;
                direction_changed = 1;
                ++mistake_count;
                watering_order_broken = 1;
                music_player_4.Start(AUDIO_SFX_INCORRECT_ANSWER);
            } else {
                plants[i].watered = 1;
                if (i == watering_attempt_count - 1 && watering_order_broken == 0)
                    ++ordered_watering_count;
                else
                    watering_order_broken = 1;
                motion_state = MOTION_WATER;
                direction_changed = 1;
                music_player_4.Start(AUDIO_SFX_STAR_SPARKLE);
                music_player_2.Start(AUDIO_SFX_HARVEST_GODDESS_APPEARS);
                ++watered_count;
            }
            break;
        }
    }
    if (i == NUM_PLANT_SLOTS) {
        ++mistake_count;
        motion_state = MOTION_WATER_MISS;
        direction_changed = 1;
        watering_order_broken = 1;
        music_player_4.Start(AUDIO_SFX_INCORRECT_ANSWER);
    }
}


void HarvestSpriteWateringCore::TogglePause()
{
    if (GetHardwarePressedKeys(&this->state) & START_BUTTON) {
        music_player_3.Start(184);
        switch (animations_paused) {
        case 0:
            animations_paused = 1;
            sprite_5F0_handle.value->SetScrollDelta(0);
            sprite_5A0_handle.value->SetScrollDelta(0);
            sprite_728_handle.value->SetScrollDelta(0);
            break;
        case 1:
            animations_paused = 0;
            sprite_5F0_handle.value->SetScrollDelta(256);
            sprite_5A0_handle.value->SetScrollDelta(256);
            sprite_728_handle.value->SetScrollDelta(256);
            break;
        }
    }
}

void HarvestSpriteWateringCore::UpdateDirection()
{
    u32 keys = GetHardwareHeldKeys(&this->state);
    if (motion_state <= MOTION_DOWN) {
        if ((keys & DPAD_LEFT) && motion_state != MOTION_UP && motion_state != MOTION_DOWN && motion_state != MOTION_LEFT)
            motion_state = MOTION_LEFT;
        else if ((keys & DPAD_RIGHT) && motion_state != MOTION_UP && motion_state != MOTION_DOWN && motion_state != MOTION_RIGHT)
            motion_state = MOTION_RIGHT;
        else if ((keys & DPAD_UP) && motion_state != MOTION_LEFT && motion_state != MOTION_RIGHT && motion_state != MOTION_UP)
            motion_state = MOTION_UP;
        else if ((keys & DPAD_DOWN) && motion_state != MOTION_LEFT && motion_state != MOTION_RIGHT && motion_state != MOTION_DOWN)
            motion_state = MOTION_DOWN;
        else
            return;
        direction_changed = 1;
    }
}

HarvestSpriteWateringUiScene::HarvestSpriteWateringUiScene(HarvestSpriteWateringSetup const & setup)
{
    core = new HarvestSpriteWateringCore(setup);
}

HarvestSpriteWateringUiScene::~HarvestSpriteWateringUiScene()
{
    delete core;
}

bool HarvestSpriteWateringUiScene::Succeeded()
{
    return core->Succeeded();
}

u32 HarvestSpriteWateringUiScene::GetScore()
{
    return core->score;
}

SceneTransitionOwner HarvestSpriteWateringUiScene::Run()
{
    return core->Run();
}



HarvestSpriteInstructionPortraitOrder const gWateringInstructionPortraitOrder = {
    { 4, 0, 1, 6, 3, 2, 5 },
};

#include FOMT_TEXT_INCLUDE(scene_watering_minigame_2.cc)

u16 const gWateringSpriteMotionResourceIndices[10] = {
        0x03E2, 0x03E3, 0x03E1, 0x03E0, 0x03E6,
        0x03E7, 0x03E5, 0x03E4, 0x03F0, 0x03E1,
    };

u16 const gWateringInstructionPortraits[7] = {
    TALK_PORTRAIT_STAID_NORMAL,
    TALK_PORTRAIT_TIMID_NORMAL,
    TALK_PORTRAIT_NAPPY_NORMAL,
    TALK_PORTRAIT_BOLD_NORMAL,
    TALK_PORTRAIT_CHEF_NORMAL,
    TALK_PORTRAIT_AQUA_NORMAL,
    TALK_PORTRAIT_HOGGY_NORMAL,
};
