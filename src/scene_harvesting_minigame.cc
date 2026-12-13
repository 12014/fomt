#include "prelude.h"
#include "new.hh"
#include "hardware_input.hh"
struct HarvestSpriteHarvestingCore;
extern "C" void DrawHarvestingMinigameFrame(HarvestSpriteHarvestingCore *);
extern "C" void HandleHarvestingRoundInput(HarvestSpriteHarvestingCore *);
#include <iterator>
#include "scene_minigames.hh"
#include "obj_palette_collection.hh"
#include "prelude.h"
#include "scene_harvesting_minigame.hh"
// The UI scene allocates its concrete minigame core.
#include <new>
#include "hardware_display_state.hh"
#include "gbaio.h"
#include "fomt_constants.hh"
#include "compression.hh"
#include "hardware_dma.hh"
#include "decimal_text.hh"
#include "hardware_dma_queue.hh"

extern "C" void DrawHarvestingMinigameFrame(HarvestSpriteHarvestingCore *);

extern HarvestSpriteInstructionPortraitOrder const gHarvestingInstructionPortraitOrder;

HarvestSpriteHarvestingCore::HarvestSpriteHarvestingCore(HarvestSpriteHarvestingSetup const & setup)
    : HardwareContext(),
      ui_state(new UiStateOwner(0, 24, 0, 0, ObjTileCollection(), ObjPaletteCollection())),
      start_banner_archive(new IndexedResourceArchive(gMinigameStartBannerArchive)),
      pause_banner_archive(new IndexedResourceArchive(gMinigamePauseBannerArchive)),
      common_sprite_archive(new IndexedResourceArchive(gCommonIndexedResourceArchive)),
      golden_swirl_archive(new IndexedResourceArchive(gMinigameGoldenSwirlArchive)),
      actor_archive(new IndexedResourceArchive(gActorIndexedResourceArchive)),
      emotion_bubble_archive(new IndexedResourceArchive(gCharacterEmotionBubbleArchive)),
      clear_banner_archive(new IndexedResourceArchive(gMinigameClearBannerArchive)),
      miss_banner_archive(new IndexedResourceArchive(gMinigameMissBannerArchive)),
      blend(new HardwareBlendObject(GetHardwareDisplayState(&this->state))),
      start_banner_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      score_summary_decoration_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      golden_swirl_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      harvesting_sprite_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      actor_shadow_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      emotion_bubble_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      result_banner_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      music_player_0(0), music_player_1(1), music_player_2(2), music_player_3(3),
      score(0), sprite_variant(setup.sprite_variant), experience(setup.experience)
{
}

bool HarvestSpriteHarvestingCore::Succeeded()
{
    return succeeded;
}

extern "C" void LoadHarvestingMinigameGraphics(HarvestSpriteHarvestingCore * core);
extern "C" void InitializeHarvestingMinigameDisplay(HarvestSpriteHarvestingCore * core);
extern "C" void RunHarvestingMinigameInstructions(HarvestSpriteHarvestingCore * core);
extern "C" void ShowHarvestingMinigameTargetScore(HarvestSpriteHarvestingCore * core);
extern "C" void RunHarvestingMinigameRound(HarvestSpriteHarvestingCore * core);
extern "C" void ShowHarvestingMinigameResults(HarvestSpriteHarvestingCore * core);

SceneTransitionOwner HarvestSpriteHarvestingCore::Run()
{
    PrepareDisplay();
    HardwareDisplayState * display = GetHardwareDisplayState(&this->state);
    HardwareDisplayRegisterValue control(BLDCNT_TGT1_ALL);
    display->SetBlendControl(control);
    blend.object->Begin(0x889, 1, 1);
    GetHardwareCommandList(&this->state)->Append(blend.object);
    ConfigureDifficulty();
    ResetState();
    LoadHarvestingMinigameGraphics(this);
    InitializeHarvestingMinigameDisplay(this);
    music_player_0.Start(AUDIO_BGM_HARVEST_SPRITE_MINIGAME);
    while (phase != 5) {
        UpdateHardwareFrame(this);
        switch (phase) {
        case 0:
            RunHarvestingMinigameInstructions(this);
            break;
        case 1:
            ShowHarvestingMinigameTargetScore(this);
            break;
        case 2:
            WaitForStart();
            break;
        case 3:
            RunHarvestingMinigameRound(this);
            break;
        case 4:
            ShowHarvestingMinigameResults(this);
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
        DrawHarvestingMinigameFrame(this);
    }
    return SceneTransitionOwner();
}

void HarvestSpriteHarvestingCore::PrepareDisplay()
{
    EnableHardwareForcedBlank(this);
}

EC void ResetHarvestingMinigameTiles(HarvestSpriteHarvestingCore * core)
{
    core->tiles.timer.Reset(3);
    core->tiles.start_banner.Reset(6);
    core->tiles.pause_banner.Reset(2);
    core->tiles.score_summary_decoration.Reset(5);
    core->tiles.golden_swirl.Reset(5);
    core->tiles.emotion_bubble.Reset(2);
    core->tiles.harvesting_sprite.Reset(4);
    core->tiles.actor_shadow.Reset(2);
    core->tiles.result_banner.Reset(6);
}

extern "C" void LoadHarvestingMinigameGraphics(HarvestSpriteHarvestingCore * core)
{
    FillHardwareDma3(0xFFFFFFFF, BG_SCREEN_BLOCKS[30], BG_SCREEN_SIZE);
    FillHardwareDma3(0xFFFFFFFF, BG_SCREEN_BLOCKS[31], BG_SCREEN_SIZE);
    Unpack(gHarvestingMinigameBg2TilemapLz, BG_SCREEN_BLOCKS[31]);
    Unpack(gHarvestingMinigameBg1TilemapLz, BG_SCREEN_BLOCKS[30]);
    Unpack(gHarvestingMinigameBgTilesLz, BG_CHAR_BLOCKS[0]);
    CopyHardwareDma3(gHarvestingMinigameBgPalettes, BG_PLTT_BANKS[0], BG_PLTT_SIZE);
    GetHardwareDisplayState(&core->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON);
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(1,
        BGCNT_PRIORITY(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(30));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(2,
        BGCNT_PRIORITY(2) | BGCNT_MOSAIC | BGCNT_SCREENBASE(31));
}

extern "C" void InitializeHarvestingMinigameDisplay(HarvestSpriteHarvestingCore * core)
{
    CopyHardwareDma3(gUiSharedPalette, OBJ_PLTT_BANKS[9],
        PLTT_SIZE_4BPP);
    ResetHarvestingMinigameTiles(core);

    volatile u16 * timer_palette = &OBJ_PLTT_BANKS[2][5];
    volatile u16 const * const ui_palette = OBJ_PLTT_BANKS[9];
    *timer_palette++ = ui_palette[1];
    *timer_palette++ = ui_palette[2];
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
    timer_palette = OBJ_PLTT_BANKS[2];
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

    core->start_banner_handle.Reset(new IndexedResourceHandle(core->start_banner_archive.value, 0, 256));
    core->start_banner_parameters.Reset(new IndexedResourceSpriteParameters);
    ResolveIndexedResourceHandle(core->start_banner_handle.value, 0);
    core->start_banner_parameters.value->x = 64;
    core->start_banner_parameters.value->y = 64;
    IndexedResourceSpriteParameters * const start_banner_parameters = core->start_banner_parameters.value;
    start_banner_parameters->tile_offset = core->tiles.start_banner.GetTileIndex();
    core->start_banner_parameters.value->palette_offset = 3;
    core->start_banner_group = core->start_banner_handle->GetGroupData();
    QueueObjTileTransfer(GetHardwareDmaQueue(&core->state), core->start_banner_group.tiles.GetData(),
        core->tiles.start_banner.GetTileIndex(), 0, core->start_banner_group.tiles.GetByteCount());
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state), core->start_banner_group.palettes.GetData(),
        OBJ_PLTT_BANKS[3], core->start_banner_group.palettes.GetByteCount());

    core->golden_swirl_handle.Reset(new IndexedResourceHandle(core->golden_swirl_archive.value, 0, 256));
    core->golden_swirl_parameters.Reset(new IndexedResourceSpriteParameters);
    ResolveIndexedResourceHandle(core->golden_swirl_handle.value, 0);
    core->golden_swirl_parameters.value->x = 192;
    core->golden_swirl_parameters.value->y = 0;
    IndexedResourceSpriteParameters * const swirl_parameters = core->golden_swirl_parameters.value;
    swirl_parameters->tile_offset = core->tiles.golden_swirl.GetTileIndex();
    core->golden_swirl_parameters.value->palette_offset = 5;
    core->golden_swirl_parameters.value->priority = 1;
    core->golden_swirl_parameters.value->mosaic = 1;
    core->golden_swirl_group = core->golden_swirl_handle->GetGroupData();
    QueueObjTileTransfer(GetHardwareDmaQueue(&core->state), core->golden_swirl_group.tiles.GetData(),
        core->tiles.golden_swirl.GetTileIndex(), 0, core->golden_swirl_group.tiles.GetByteCount());
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state), core->golden_swirl_group.palettes.GetData(),
        OBJ_PLTT_BANKS[5], core->golden_swirl_group.palettes.GetByteCount());

    core->emotion_bubble_handle.Reset(new IndexedResourceHandle(core->emotion_bubble_archive.value, 0, 256));
    core->emotion_bubble_parameters.Reset(new IndexedResourceSpriteParameters);
    ResolveIndexedResourceHandle(core->emotion_bubble_handle.value, 0);
    core->emotion_bubble_parameters.value->x = 128;
    core->emotion_bubble_parameters.value->y = 48;
    IndexedResourceSpriteParameters * const emotion_parameters = core->emotion_bubble_parameters.value;
    emotion_parameters->tile_offset = core->tiles.emotion_bubble.GetTileIndex();
    core->emotion_bubble_parameters.value->palette_offset = 6;
    core->emotion_bubble_group = core->emotion_bubble_handle->GetGroupData();
    QueueObjTileTransfer(GetHardwareDmaQueue(&core->state), core->emotion_bubble_group.tiles.GetData(),
        core->tiles.emotion_bubble.GetTileIndex(), 0, core->emotion_bubble_group.tiles.GetByteCount());
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state), core->emotion_bubble_group.palettes.GetData(),
        OBJ_PLTT_BANKS[6], core->emotion_bubble_group.palettes.GetByteCount());

    core->harvesting_sprite_handle.Reset(new IndexedResourceHandle(core->actor_archive.value, 0, 256));
    IndexedResourceSpriteParameters * actor = new IndexedResourceSpriteParameters;
    core->harvesting_sprite_parameters.Reset(actor);
    actor->x = 133;
    actor->y = 80;
    actor->tile_offset = core->tiles.harvesting_sprite.GetTileIndex();
    core->harvesting_sprite_parameters.value->palette_offset = 10;
    core->harvesting_sprite_parameters.value->priority = 1;
    core->harvesting_sprite_parameters.value->mosaic = 1;

    core->actor_shadow_handle.Reset(new IndexedResourceHandle(core->actor_archive.value, 0, 256));
    core->actor_shadow_parameters.Reset(new IndexedResourceSpriteParameters);
    ResolveIndexedResourceHandle(core->actor_shadow_handle.value, ANIMATION_ID_2330);
    IndexedResourceSpriteParameters * const actor_shadow_parameters = core->actor_shadow_parameters.value;
    actor_shadow_parameters->tile_offset = core->tiles.actor_shadow.GetTileIndex();
    core->actor_shadow_parameters.value->palette_offset = 8;
    core->actor_shadow_parameters.value->priority = 1;
    core->actor_shadow_parameters.value->mosaic = 1;
    core->actor_shadow_group = core->actor_shadow_handle->GetGroupData();
    QueueObjTileTransfer(GetHardwareDmaQueue(&core->state), core->actor_shadow_group.tiles.GetData(),
        core->tiles.actor_shadow.GetTileIndex(), 0, core->actor_shadow_group.tiles.GetByteCount());
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state), core->actor_shadow_group.palettes.GetData(),
        OBJ_PLTT_BANKS[8], core->actor_shadow_group.palettes.GetByteCount());
}

extern "C" u16 SelectHarvestingSpriteAnimation(HarvestSpriteHarvestingCore & core);

static inline void SubmitHarvestingFrameOam(HardwareSpriteBufferState * buffer, HardwareSpriteOamEntry const & sprite)
{
    u32 count = buffer->sprite_count;
    if (count < ARRAY_COUNT(buffer->sprites)) {
        HardwareSpriteOamWords & target = buffer->sprites[count].words;
        HardwareSpriteOamWords const & attributes = reinterpret_cast<HardwareSpriteOamWords const &>(sprite);
        target.position_and_mode = attributes.position_and_mode;
        target.tile_palette = attributes.tile_palette;
        buffer->sprite_count = count + 1;
    }
}

// Retain the address of the initialized descriptor for the queue's inline insertion.
static inline DmaTransferDescriptor * SetHarvestingFrameTransfer(DmaTransferDescriptor * transfer,
    void const * source, void * destination, u32 bytes)
{
    transfer->SetCopy(source, destination, bytes);
    return transfer;
}

static inline void UploadHarvestingFrameTiles(HardwareDmaQueue * queue,
    void const * source, u32 tile, u32 bytes)
{
    DmaTransferDescriptor transfer;
    HardwareDmaQueue * destination = queue;
    destination->PushBack(*SetHarvestingFrameTransfer(&transfer, source, OBJ_VRAM_TILES[tile], bytes));
}

static inline void UploadHarvestingFramePalette(HardwareDmaQueue * queue,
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
                SetHarvestingFrameTransfer(&transfer, palette, address, bytes);
            destination->PushBack(*descriptor);
        }
    }
}

// Borrow the range after obtaining the buffer, and use it for both loads.
#define SUBMIT_HARVESTING_SPRITES(sprite_range, parameters) { \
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

#define UPLOAD_HARVESTING_FRAME(group, tile, palette) { \
    { \
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state); \
        IndexedResourceTileRange const & tiles = (group).tiles; \
        IndexedResourceTileUnit const * data = tiles.data; \
        u32 index = (tile).GetTileIndex(); \
        UploadHarvestingFrameTiles(queue, data, index, tiles.GetByteCount()); \
    } \
    UploadHarvestingFramePalette(GetHardwareDmaQueue(&core->state), (group).palettes, OBJ_PLTT_BANKS[(palette)]); \
}

extern "C" void DrawHarvestingMinigameFrame(HarvestSpriteHarvestingCore * core)
{
    enum {
        EmotionPalette = 6,
        HarvestingSpritePalette = 10,
        ResultSpriteY = 80,
    };

    if (core->show_score_summary) {
        HardwareSpriteOamEntry const * sprite = core->result_sprites;
        i32 remaining = ARRAY_COUNT(core->result_sprites) - 1;
        do {
            SubmitHarvestingFrameOam(GetHardwareSpriteBuffer(&core->state), *sprite);
            ++sprite;
            --remaining;
        } while (remaining >= 0);
    }

    {
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        HardwareSpriteOamWords const & timer =
            reinterpret_cast<HardwareSpriteOamWords const &>(core->timer_sprite);
        u32 count = buffer->sprite_count;
        if (count < ARRAY_COUNT(buffer->sprites)) {
            HardwareSpriteOamWords & target = buffer->sprites[count].words;
            target.position_and_mode = timer.position_and_mode;
            // Load the timer tile and palette halfword separately from the position word.
            enum { TimerPalette = offsetof(HarvestSpriteHarvestingCore, timer_sprite)
                                 + offsetof(HardwareSpriteOamWords, tile_palette) };
            u8 const * scene = reinterpret_cast<u8 const *>(core);
            target.tile_palette = *reinterpret_cast<u16 const *>(scene + TimerPalette);
            buffer->sprite_count = count + 1;
        }
    }

    if (static_cast<u32>(core->activity_state) - 2 <= 1 || core->phase == 2) {
        SUBMIT_HARVESTING_SPRITES(core->start_banner_group.sprites, core->start_banner_parameters.value)
    }
    if (core->show_score_summary) {
        SUBMIT_HARVESTING_SPRITES(core->score_summary_decoration_group.sprites,
            core->score_summary_decoration_parameters.value)
    }
    SUBMIT_HARVESTING_SPRITES(core->golden_swirl_group.sprites, core->golden_swirl_parameters.value)

    if (core->phase - 4 > 1) {
        HarvestingMinigameHandleOwner * handle = &core->emotion_bubble_handle;
        if (UpdateIndexedResourceHandle(handle->value).flags.group_changed) {
            core->emotion_bubble_group = handle->value->GetGroupData();
            UPLOAD_HARVESTING_FRAME(core->emotion_bubble_group, core->tiles.emotion_bubble, EmotionPalette)
        }
        if (core->animation_stage == 3) {
            SUBMIT_HARVESTING_SPRITES(core->emotion_bubble_group.sprites, core->emotion_bubble_parameters.value)
        }
    } else if (core->show_score_summary) {
        SUBMIT_HARVESTING_SPRITES(core->emotion_bubble_group.sprites, core->emotion_bubble_parameters.value)
    }

    if (core->phase != 3 && core->phase != 0) {
        IndexedResourceHandle * handle = core->harvesting_sprite_handle.value;
        ResolveIndexedResourceHandle(handle, SelectHarvestingSpriteAnimation(*core));
    } else if (core->animation_dirty) {
        IndexedResourceHandle * handle = core->harvesting_sprite_handle.value;
        ResolveIndexedResourceHandle(handle, SelectHarvestingSpriteAnimation(*core));
        core->animation_dirty = 0;
    }

    {
        HarvestingMinigameHandleOwner * handle = &core->harvesting_sprite_handle;
        if (UpdateIndexedResourceHandle(handle->value).flags.group_changed) {
            core->harvesting_sprite_group = handle->value->GetGroupData();
            UPLOAD_HARVESTING_FRAME(core->harvesting_sprite_group, core->tiles.harvesting_sprite, HarvestingSpritePalette)
        }
    }
    SUBMIT_HARVESTING_SPRITES(core->harvesting_sprite_group.sprites, core->harvesting_sprite_parameters.value)

    if (core->show_result_sprite) {
        HarvestingMinigameParametersOwner * parameters = &core->actor_shadow_parameters;
        parameters->value->x = core->result_sprite_x;
        parameters->value->y = ResultSpriteY;
        SUBMIT_HARVESTING_SPRITES(core->actor_shadow_group.sprites, parameters->value)
    }
    if (core->show_result_banner) {
        SUBMIT_HARVESTING_SPRITES(core->result_banner_group.sprites, core->result_banner_parameters.value)
    }
}
#undef SUBMIT_HARVESTING_SPRITES
#undef UPLOAD_HARVESTING_FRAME

extern "C" void UpdateHarvestingCountdown(HarvestSpriteHarvestingCore * core, i32 frame)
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
            core->phase = 4;
            core->animation_stage = 0;
            core->music_player_0.SetTempo(256);
            core->music_player_2.Start(AUDIO_SFX_MINIGAME_TIME_UP);
        }
    }
}

void HarvestSpriteHarvestingCore::ConfigureDifficulty()
{
    HarvestSpriteInstructionPortraitOrder order = gHarvestingInstructionPortraitOrder;
    instruction_portrait_index = order.by_sprite_variant[sprite_variant];
    if (experience <= 2)
        target_score = 2;
    else if (experience >= 3 && experience <= 5)
        target_score = 3;
    else if (experience >= 6 && experience <= 8)
        target_score = 4;
    else if (experience >= 9 && experience <= 10)
        target_score = 5;
    else if (experience >= 11 && experience <= 13)
        target_score = 7;
    else if (experience >= 14 && experience <= 16)
        target_score = 9;
    else if (experience >= 17 && experience <= 19)
        target_score = 10;
    else
        target_score = 11;
}

void HarvestSpriteHarvestingCore::ResetState()
{
    phase = 0;
    activity_state = 0;
    result_stage = 0;
    animation_stage = 0;
    press_interval_frames = 0;
    press_count = 0;
    slow_press_count = 0;
    rapid_press_count = 0;
    seconds_remaining = 60;
    harvested_count = 0;
    mistake_count = 0;
    result_sprite_x = 0x85;
    action_active = 0;
    harvest_succeeded = 0;
    show_score_summary = 0;
    animation_dirty = 1;
    show_result_banner = 0;
    show_result_sprite = 1;
    force_idle_animation = 0;
    succeeded = 0;
}

extern "C" u16 GetHarvestingInstructionPortrait(HarvestSpriteHarvestingCore * core);

extern "C" void RunHarvestingMinigameInstructions(HarvestSpriteHarvestingCore * core)
{
    i32 page = 0;
    i32 frame = 0;
    core->instruction_fatigue_animation = 0;
    core->instruction_success_animation = 0;
    i32 rested = 0;
    u16 result_x_q8 = 133 << 8;

    GetHardwareDisplayState(&core->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON);

    UiStateOwner * window = core->ui_state.Get();
    HardwareCoreState * hardware = GetHardwareCoreState(&core->state);
    HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
    HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
    HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
    HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);
    HardwareMusicPlayerSlot * music = &core->music_player_1;
    window->Update(&hardware->input, sprites, display, commands, interrupts, music);

    window = core->ui_state.Get();
    window->ShowPortrait(GetHarvestingInstructionPortrait(core));

    while (core->phase == 0) {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);

        i32 previous_state = core->ui_state.Get()->GetState();
        UiStateOwner * window = core->ui_state.Get();
        HardwareCoreState * hardware = GetHardwareCoreState(&core->state);
        HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
        HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
        HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
        HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);
        HardwareMusicPlayerSlot * music = &core->music_player_1;
        switch (window->Update(&hardware->input, sprites, display, commands, interrupts, music)) {
        case 0:
            if (page == 8) {
                core->phase = 1;
            } else {
                OpenUiWindow(core->ui_state.Get());
                if (page == 5) {
                    if (!core->blend.IsQueued()) {
                        core->blend.End(0x889, 1, 1);
                        GetHardwareCommandList(&core->state)->Append(core->blend.object);
                    }
                    while (core->blend.IsQueued()) {
                        UpdateHardwareFrame(core);
                        DrawHarvestingMinigameFrame(core);
                    }
                    HardwareBlendObject * fade = core->blend.object;
                    i16 step = 0x889;
                    fade->Begin(step, 1, 1);
                    GetHardwareCommandList(&core->state)->Append(core->blend.object);
                }
            }
            break;
        case 3:
            switch (previous_state) {
            default:
                CloseUiWindow(core->ui_state.Get());
                break;
            case 1:
                switch (page) {
                case 0:
                    SetUiWindowPromptChoices(core->ui_state.Get(),
                        gText_HarvestSpriteMiniGame_Harvest_ExplanationQuestion,
                        gText_HarvestSpriteMiniGame_Harvest_Yes,
                        gText_HarvestSpriteMiniGame_Harvest_No, nullptr, nullptr, nullptr);
                    break;
                case 1:
                    SetUiWindowText(core->ui_state.Get(),
                        gText_HarvestSpriteMiniGame_Harvest_Introduction);
                    ++page;
                    break;
                case 2:
                    SetUiWindowText(core->ui_state.Get(),
                        gText_HarvestSpriteMiniGame_Harvest_Instructions);
                    ++page;
                    break;
                case 3:
                    SetUiWindowText(core->ui_state.Get(),
                        gText_HarvestSpriteMiniGame_Harvest_FatigueWarning);
                    frame = 0;
                    ++page;
                    break;
                case 4:
                    SetUiWindowText(core->ui_state.Get(),
                        gText_HarvestSpriteMiniGame_Harvest_RestInstructions);
                    core->ui_state.Get()->DisableResume();
                    frame = 0;
                    ++page;
                    core->instruction_fatigue_animation = 0;
                    break;
                case 5:
                    SetUiWindowPromptChoices(core->ui_state.Get(),
                        gText_HarvestSpriteMiniGame_Harvest_UnderstandQuestion,
                        gText_HarvestSpriteMiniGame_Harvest_UnderstandYes,
                        gText_HarvestSpriteMiniGame_Harvest_UnderstandAgain, nullptr, nullptr, nullptr);
                    core->instruction_success_animation = 0;
                    core->animation_stage = 0;
                    core->action_active = 0;
                    core->animation_dirty = 1;
                    ++page;
                    frame = 0;
                    break;
                case 7:
                    SetUiWindowText(core->ui_state.Get(),
                        gText_HarvestSpriteMiniGame_Harvest_Start);
                    ++page;
                    frame = 0;
                    break;
                }
                break;
            case 4:
            case 5:
                break;
            case 6:
                switch (core->ui_state.Get()->GetChoiceResult()) {
                case 1:
                    if (page == 0)
                        page = 1;
                    else if (page == 6)
                        page = 7;
                    break;
                case 2:
                    if (page == 0)
                        page = 7;
                    else if (page == 6) {
                        page = 1;
                        rested = 0;
                    }
                    break;
                }
                break;
            }
            break;
        case 4:
            if (previous_state == 5 && !rested && page == 4)
                core->ui_state.Get()->DisableResume();
            break;
        case 1:
        case 2:
        case 5:
        case 6:
            break;
        }

        switch (page - 1) {
        case 2:
            if (frame == 0) {
                core->action_active = 1;
                core->animation_dirty = 1;
                frame = 1;
            }
            core->music_player_2.StartIfChangedOrPaused(AUDIO_SEQUENCE_189);
            break;
        case 3:
            if (!core->instruction_fatigue_animation)
                core->music_player_2.StartIfChangedOrPaused(AUDIO_SEQUENCE_189);
            if (frame == 30) {
                core->animation_stage = 1;
                core->animation_dirty = 1;
            } else if (frame == 60) {
                core->animation_stage = 2;
                core->animation_dirty = 1;
            } else if (frame == 90) {
                core->animation_stage = 3;
                core->animation_dirty = 1;
            } else if (frame == 120) {
                core->instruction_fatigue_animation = 1;
                core->animation_dirty = 1;
                core->music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
            } else if (frame >= 121 && frame < 150) {
                result_x_q8 += 32;
                core->result_sprite_x = result_x_q8 >> 8;
            } else if (frame == 150) {
                result_x_q8 = 133 << 8;
                core->result_sprite_x = 133;
                core->instruction_fatigue_animation = 0;
                core->animation_stage = 0;
                core->animation_dirty = 1;
                frame = 0;
                rested = 1;
                core->ui_state.Get()->EnableResume();
            }
            ++frame;
            break;
        case 4:
            if (!core->instruction_success_animation)
                core->music_player_2.StartIfChangedOrPaused(AUDIO_SEQUENCE_189);
            if (frame == 0) {
                core->instruction_success_animation = 0;
                core->animation_stage = 0;
                core->animation_dirty = 1;
            } else if (frame == 30) {
                core->animation_stage = 1;
                core->animation_dirty = 1;
            } else if (frame == 60) {
                core->animation_stage = 2;
                core->animation_dirty = 1;
            } else if (frame == 90) {
                core->animation_stage = 3;
                core->animation_dirty = 1;
            } else if (frame == 120) {
                core->animation_stage = 2;
                core->animation_dirty = 1;
            } else if (frame == 150) {
                core->animation_stage = 1;
                core->animation_dirty = 1;
            } else if (frame == 180) {
                core->instruction_success_animation = 1;
                core->animation_dirty = 1;
                core->music_player_2.Start(AUDIO_SFX_STAR_SPARKLE);
            } else if (frame == 210) {
                core->ui_state.Get()->EnableResume();
                frame = -1;
            }
            ++frame;
            break;
        }
        DrawHarvestingMinigameFrame(core);
    }
}

extern char const gText_HarvestSpriteMiniGame_Harvest_ScorePrefix[];
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
extern char const gText_HarvestSpriteMiniGame_Harvest_ScoreResultPrefix[];
#endif
extern char const gText_HarvestSpriteMiniGame_Harvest_ScoreResultSuffix[];

extern "C" void ShowHarvestingMinigameTargetScore(HarvestSpriteHarvestingCore * core)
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
        PrefixBytes = 5, PrefixCapacity = 8,
        LeadBytes = 14, LeadCapacity = 16,
        SuffixBytes = 11, SuffixCapacity = 12,
    };
#endif
    struct ScorePrompt {
        char digits[DigitCapacity];
        char prefix_copy[PrefixCapacity];
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        char lead_copy[LeadCapacity];
#endif
        char suffix_copy[SuffixCapacity];
        char message[36];
        u16 display_flags;
        i32 score_pending;
        i32 elapsed_frames;
    } prompt;

#if defined(REGION_JP)
    FormatFullWidthDecimal(core->target_score, prompt.digits, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    FormatSignedDecimal(core->target_score, prompt.digits, 0);
#endif

    // Form each stack-buffer argument before loading its source symbol.
    register char * prefix_copy_buffer asm("r0") = prompt.prefix_copy;
    asm("" : "+l"(prefix_copy_buffer));
    register char const * prefix asm("r4") = gText_HarvestSpriteMiniGame_Harvest_ScorePrefix;
    memcpy(prefix_copy_buffer, prefix, PrefixBytes);
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    register char * lead_copy_buffer asm("r0") = prompt.lead_copy;
    asm("" : "+l"(lead_copy_buffer));
    register char const * lead asm("r6") = gText_HarvestSpriteMiniGame_Harvest_ScoreResultPrefix;
    memcpy(lead_copy_buffer, lead, LeadBytes);
#endif
    register char * suffix_copy_buffer asm("r0") = prompt.suffix_copy;
    asm("" : "+l"(suffix_copy_buffer));
#if defined(REGION_JP)
    register char const * suffix asm("r6") = gText_HarvestSpriteMiniGame_Harvest_ScoreResultSuffix;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    register char const * suffix asm("r8") = gText_HarvestSpriteMiniGame_Harvest_ScoreResultSuffix;
#endif
    memcpy(suffix_copy_buffer, suffix, SuffixBytes);

    // Keep the concatenation pointer separate from the later window argument.
    char * message = prompt.message;
    asm("" : "+l"(message));
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
#if defined(REGION_US) || defined(REGION_EU)
    typedef u16 PrefixTail;
#elif defined(REGION_DE)
    typedef u8 PrefixTail;
#endif
    // Preserve both prefix writes with the original word and tail widths.
    u32 const control = *reinterpret_cast<u32 const *>(prefix);
    *reinterpret_cast<volatile u32 *>(prompt.message) = control;
    PrefixTail const tail = *reinterpret_cast<PrefixTail const *>(prefix + sizeof(control));
    *reinterpret_cast<volatile PrefixTail *>(message + sizeof(control)) = tail;
    *reinterpret_cast<volatile u32 *>(prompt.message) = control;
    *reinterpret_cast<volatile PrefixTail *>(message + sizeof(control)) = tail;
    strcat(message, lead);
#elif defined(REGION_JP)
    // Copy the Japanese control prefix twice, using two words and a halfword each time.
    asm volatile("add r1, %1, #0\n"
        "add r0, %0, #0\n"
        "ldmia r0!, {r2, r3}\n"
        "stmia r1!, {r2, r3}\n"
        "ldrh r0, [r0]\n"
        "strh r0, [r1]\n"
        "add r0, %1, #0\n"
        "ldmia %0!, {r1, r2}\n"
        "stmia r0!, {r1, r2}\n"
        "ldrh r1, [%0]\n"
        "strh r1, [r0]\n"
        : "+l"(prefix)
        : "l"(message)
        : "r0", "r1", "r2", "r3", "cc", "memory");
#endif
    strcat(message, prompt.digits);
    strcat(message, suffix);

    // Keep the two counter initializations in the original scratch registers.
    register i32 pending_value asm("r3") = 1;
    asm("" : "+l"(pending_value));
    prompt.score_pending = pending_value;
    register i32 first_frame asm("r0") = 0;
    asm("" : "+l"(first_frame));
    prompt.elapsed_frames = first_frame;
    {
        u16 * shadow = &GetHardwareDisplayState(&core->state)->registers.control.dispcnt;
        enum {
            DisplayFlags = DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON
                         | DISPCNT_BG2_ON | DISPCNT_OBJ_ON,
        };
        // Form the local halfword address before expanding the display mask.
        register u16 * flags asm("r2") = &prompt.display_flags;
        asm("" : "+l"(flags));
        register u16 value asm("r1");
        asm("mov r3, %1\n\tlsl r3, r3, #5\n\tadd %0, r3, #0"
            : "=l"(value) : "I"(DisplayFlags >> 5) : "r3", "cc");
        *flags = value;
        *shadow = value;
    }

    {
        // Retain the window owner across the portrait and first window update.
        register u32 owner_offset asm("r0") = offsetof(HarvestSpriteHarvestingCore, ui_state);
        register GameSceneTalkWindowOwner * owner asm("r4");
        asm("add %0, %1, %2" : "=l"(owner) : "l"(core), "l"(owner_offset));
        HideUiWindowPortrait(owner->Get());
        // Preserve the callee-saved registers for the first frame arguments.
        register UiStateOwner * window asm("sl") = owner->Get();
        asm("" : "+r"(window));
        register HardwareCoreState * hardware asm("sb") = GetHardwareCoreState(&core->state);
        asm("" : "+r"(hardware));
        register HardwareSpriteBufferState * sprites asm("r8") = GetHardwareSpriteBuffer(&core->state);
        asm("" : "+r"(sprites));
        register HardwareDisplayState * display asm("r6") = GetHardwareDisplayState(&core->state);
        asm("" : "+l"(display));
        HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
        HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);
        HardwareMusicPlayerSlot * music = &core->music_player_1;
        window->Update(&hardware->input, sprites, display, commands, interrupts, music);
    }

    DrawHarvestingMinigameFrame(core);
    u32 const * phase;
    {
        // Use the original scratch register for the first phase check.
        register u32 phase_offset asm("r3") = offsetof(HarvestSpriteHarvestingCore, phase);
        register u32 const * observed asm("r0");
        asm("add %0, %1, %2" : "=l"(observed) : "l"(core), "l"(phase_offset));
        phase = observed;
    }
    // The first and subsequent frame checks share the same phase load.
    goto check_phase;
    do {
        {
            UpdateHardwareFrame(core);
            UpdateHardwareInput(&core->state);
            // Keep the owner slot across GetState and the window update.
            register u32 owner_offset asm("r0") = offsetof(HarvestSpriteHarvestingCore, ui_state);
            register GameSceneTalkWindowOwner * owner asm("r4");
            asm("add %0, %1, %2" : "=l"(owner) : "l"(core), "l"(owner_offset));
            i32 previous_state = owner->Get()->GetState();
            UiStateOwner * window = owner->Get();
            HardwareCoreState * hardware = GetHardwareCoreState(&core->state);
            HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
            HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
            HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
            HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);
            HardwareMusicPlayerSlot * music = &core->music_player_1;
            u32 next_state = window->Update(&hardware->input, sprites, display, commands, interrupts, music);
            switch (next_state) {
            case 0: {
                // Preserve the distinct load used for the close-or-open decision.
                register i32 pending asm("r3") = prompt.score_pending;
                asm("" : "+l"(pending));
                if (pending == 0)
                    core->phase = 2;
                else
                    OpenUiWindow(core->ui_state.Get());
                break;
            }
            case 3:
                if (previous_state == 1) {
                    // Keep the same slot for the text and resume calls.
                    register u32 owner_offset asm("r3") = offsetof(HarvestSpriteHarvestingCore, ui_state);
                    register GameSceneTalkWindowOwner * owner asm("r4");
                    asm("add %0, %1, %2" : "=l"(owner) : "l"(core), "l"(owner_offset));
                    SetUiWindowText(owner->Get(), prompt.message);
                    owner->Get()->DisableResume();
                    // Store the cleared pending flag from the return register.
                    register i32 shown asm("r0") = 0;
                    asm("" : "+l"(shown));
                    prompt.score_pending = shown;
                }
                break;
            case 1:
            case 2:
            case 4:
            case 5:
            case 6:
                break;
            }
            // Keep the timeout check independent of the switch decision.
            register i32 pending asm("r1") = prompt.score_pending;
            asm("" : "+l"(pending));
            if (!pending) {
                // Use the original stack load, increment, and store for the frame counter.
                register i32 frame asm("r2");
                asm("ldr %0, %1\n\tadd %0, #1\n\tstr %0, %1"
                    : "=&l"(frame), "+m"(prompt.elapsed_frames) : : "cc");
                if (frame > 120) {
                    // Reload the owner slot for both timeout calls.
                    register u32 owner_offset asm("r3") = offsetof(HarvestSpriteHarvestingCore, ui_state);
                    register GameSceneTalkWindowOwner * owner asm("r4");
                    asm("add %0, %1, %2" : "=l"(owner) : "l"(core), "l"(owner_offset));
                    owner->Get()->EnableResume();
                    CloseUiWindow(owner->Get());
                }
            }
            DrawHarvestingMinigameFrame(core);
            {
                // Retain the scratch register used by the loop-back path.
                register u32 phase_offset asm("r1") = offsetof(HarvestSpriteHarvestingCore, phase);
                register u32 const * observed asm("r0");
                asm("add %0, %1, %2" : "=l"(observed) : "l"(core), "l"(phase_offset));
                phase = observed;
            }
        }
check_phase:
        ;
    } while (*phase == 1);
}

void HarvestSpriteHarvestingCore::WaitForStart()
{
    i32 frames = 0;
    GetHardwareDisplayState(&this->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON);
    DrawHarvestingMinigameFrame(this);
    music_player_2.Start(AUDIO_SFX_MINIGAME_TIME_UP);
    while (phase == 2) {
        UpdateHardwareFrame(this);
        DrawHarvestingMinigameFrame(this);
        if (++frames > 120)
            phase = 3;
    }
}

extern "C" void RunHarvestingMinigameRound(HarvestSpriteHarvestingCore * core)
{
    enum {
        Playing = 3,
        Harvesting = 0,
        Recovering = 1,
        Paused = 2,
        ResultPause = 3,
        FramesPerSecond = 60,
        RoundIndicatorPalette = 3,
        PlaybackDelta = 256,
        HarvestingSound = 189,
        InitialEffectX = 0x85,
        EffectMovement = 0x20,
    };
    i32 countdown_frame;
    i32 recovery_frame;
    recovery_frame = 0;
    countdown_frame = 0;
    u16 effect_x_q8 = InitialEffectX * 256;
    IndexedResourceHandle * handle = new IndexedResourceHandle(
        core->pause_banner_archive.value, 0, PlaybackDelta);
    if (handle != core->start_banner_handle.value)
        delete core->start_banner_handle.value;
    core->start_banner_handle.value = handle;
    ResolveIndexedResourceHandle(handle, 0);
    core->start_banner_group = core->start_banner_handle.value->GetGroupData();
    DmaTransferDescriptor transfer;
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourceTileRange const & range = core->start_banner_group.tiles;
        IndexedResourceTileUnit const * data = range.GetData();
        u32 tile = core->tiles.start_banner.GetTileIndex();
        u32 length = range.GetByteCount();
        HardwareDmaQueue & destination = *queue;
        transfer.SetCopy(data, OBJ_VRAM_TILES[tile], length);
        destination.PushBack(transfer);
    }
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourcePaletteRange const & range = core->start_banner_group.palettes;
        IndexedResourcePaletteBank const * data = range.GetData();
        u32 length = range.GetByteCount();
        HardwareDmaQueue & destination = *queue;
        DmaTransferDescriptor * command = &transfer;
        void * palette = OBJ_PLTT_BANKS[RoundIndicatorPalette];
        // Keep the Thumb argument order without emitting instructions.
        asm ("" : "+l"(command), "+l"(palette));
        command->SetCopy(data, palette, length);
        destination.PushBack(transfer);
    }

    DrawHarvestingMinigameFrame(core);
    while (core->phase == Playing) {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        switch (core->activity_state) {
        case Harvesting:
            HandleHarvestingRoundInput(core);
            ++core->press_interval_frames;
            ++countdown_frame;
            UpdateHarvestingCountdown(core, countdown_frame);
            if (countdown_frame == FramesPerSecond)
                countdown_frame = 0;
            if (core->action_active != 0)
                core->music_player_2.StartIfChangedOrPaused(HarvestingSound);
            break;
        case Recovering:
            core->TogglePause();
            if (!(GetHardwarePressedKeys(&core->state) & START_BUTTON)) {
                ++countdown_frame;
                UpdateHarvestingCountdown(core, countdown_frame);
                if (countdown_frame == FramesPerSecond)
                    countdown_frame = 0;
                if (core->harvest_succeeded == 0 && recovery_frame <= 32) {
                    effect_x_q8 += EffectMovement;
                    core->result_sprite_x = effect_x_q8 >> 8;
                }
                if (core->harvest_succeeded == 0 && recovery_frame == 33) {
                    core->force_idle_animation = 1;
                    core->animation_dirty = 1;
                    effect_x_q8 = InitialEffectX * 256;
                    core->result_sprite_x = InitialEffectX;
                }
                if (++recovery_frame == FramesPerSecond) {
                    recovery_frame = 0;
                    core->animation_dirty = 1;
                    core->activity_state = Harvesting;
                }
            }
            break;
        case Paused:
        case ResultPause:
            core->TogglePause();
            break;
        }
        DrawHarvestingMinigameFrame(core);
    }
}

static inline void SetResultsDisplay(HarvestSpriteHarvestingCore * core)
{
    // Stage DISPCNT through a halfword before publishing it to the display shadow.
    u16 * control = &GetHardwareDisplayState(&core->state)->registers.control.dispcnt;
    u16 display_flags;
    u16 * flags = &display_flags;
    *control = *flags =
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON;
}

// Keep the window tile constructor inline so both resource owners share the score scratch space.
struct ResultWindowTiles : ObjTileCollection {
};

struct ResultWindowResources {
    ResultWindowTiles tiles;
    ObjPaletteCollection palettes;
};

static inline void CreateResultsDialog(HarvestSpriteHarvestingCore * core)
{
    void * memory = ::operator new(sizeof(UiStateOwner));
    ResultWindowResources resources;
    core->ui_state = new (InPlace, memory) UiStateOwner(0, 24, 0, 0, resources.tiles, resources.palettes);
}

// Keep the score snapshots as out-of-line copies.
namespace HarvestResults
{
extern "C" void * memcpy(void *, void const *, u32);
}

struct HarvestingResultScores {
    i32 values[3];

    void Set(u32 row, i32 value)
    {
        values[row] = value;
    }
};

enum HarvestScoreDrawStep {
    InitScore,
    CountScore,
    SkipScores,
};

template <HarvestScoreDrawStep Step>
static inline void DrawHarvestingResultNumber(HarvestSpriteHarvestingCore * core, u32 row, i32 value,
                                              char * text,
                                              ObjTileCollectionEntry const * tile_slot = nullptr)
{
    // The text routines receive the 4 x 2 dimensions as one word. Form the row address before the tile
    // offset.
    enum {
        RowWidth = 4,
        RowHeight = 2,
        TileCount = RowWidth * RowHeight
    };
#if defined(REGION_JP)
    FormatFullWidthDecimal(value, text, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    FormatSignedDecimal(value, text, 0);
#endif
    {
        u8 * data =
            reinterpret_cast<u8 *>(row * sizeof(core->result_tiles[0]) + reinterpret_cast<uptr>(core));
        UiTextTileDimensions size(RowWidth, RowHeight);
        u32 dimensions = reinterpret_cast<u32 const &>(size);
        data += offsetof(HarvestSpriteHarvestingCore, result_tiles[0].tiles);
        Clear2DGfxBuffer(dimensions, data, 0);
    }

    if (row != 1) {
        i32 x = RowWidth * 8 - strlen(text) * 8;
        u8 * data =
            reinterpret_cast<u8 *>(row * sizeof(core->result_tiles[0]) + reinterpret_cast<uptr>(core));
        u32 text_color = 5;
        UiTextTileDimensions size(RowWidth, RowHeight);
        u32 dimensions = reinterpret_cast<u32 const &>(size);
        data += offsetof(HarvestSpriteHarvestingCore, result_tiles[0].tiles);
        DrawStringTo2DGfxBufferExt(dimensions, data, x, 0, text, 0, text_color);
    } else {
        i32 x = RowWidth * 8 - strlen(text) * 8;
        u32 warning_color = 7;

        UiTextTileDimensions warning_size(RowWidth, RowHeight);
        DrawStringTo2DGfxBufferExt(reinterpret_cast<u32 const &>(warning_size),
                                   core->result_tiles[1].tiles, x, 0, text, 0, warning_color);
    }
    HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
    void const * pixels = core->result_tiles[row].tiles;

    // A row fits in 16 bits. Its zero high half keeps the slot address and byte count local to each
    // draw.
    u32 offset = static_cast<u16>(row) >> 16;
    ObjTileCollectionEntry const * target =
        Step == InitScore ? tile_slot : &core->tiles.score_summary_decoration + offset;
    u32 tile = row * TileCount + target->GetTileIndex();
    u32 bytes = sizeof(core->result_tiles[row].tiles);
    if (Step == CountScore)
        bytes += offset;
    UploadHarvestingFrameTiles(queue, pixels, tile, bytes);
}

extern "C" void ShowHarvestingMinigameResults(HarvestSpriteHarvestingCore * core)
{
    enum {
        ResultsPhase = 4,
        ExitPhase = 5,
        BeforeSummary = 0,
        CountScores = 1,
        ShowBanner = 2,
        WaitForExit = 3,
        AcceptKeys = A_BUTTON | START_BUTTON,
        ScoreSummaryPalette = 4,
        ResultBannerPalette = 7,
        PlaybackDelta = 256,
        ScoreSummarySequence = 457,
    };

    core->score = core->harvested_count - core->mistake_count;
    if (static_cast<i32>(core->score) < 0)
        core->score = 0;

    HarvestingResultScores target;
    HarvestingResultScores snapshot;
    {
        HarvestingResultScores values;
        values.Set(0, core->harvested_count);
        values.Set(1, core->mistake_count);
        values.Set(2, core->score);
        HarvestResults::memcpy(snapshot.values, values.values, sizeof(values));
    }
    HarvestResults::memcpy(&target, &snapshot, sizeof(snapshot));

    i32 row;
    i32 increment_frames = 0;

    SetResultsDisplay(core);
    core->ui_state = nullptr;
    CreateResultsDialog(core);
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

    {
        IndexedResourceHandle * handle =
            new IndexedResourceHandle(core->common_sprite_archive.value, 0, PlaybackDelta);
        core->score_summary_decoration_handle.Reset(handle);
        ResolveIndexedResourceHandle(handle, ScoreSummarySequence);
        IndexedResourceSpriteParameters * decoration = new IndexedResourceSpriteParameters();
        core->score_summary_decoration_parameters.Reset(decoration);
        decoration->x = 96;
        decoration->y = 117;
        decoration->tile_offset = core->tiles.pause_banner.GetTileIndex();
        core->score_summary_decoration_parameters.value->palette_offset = ScoreSummaryPalette;
        core->score_summary_decoration_parameters.value->mosaic = true;
        core->score_summary_decoration_group = core->score_summary_decoration_handle->GetGroupData();
    }
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourceTileRange const & tiles = core->score_summary_decoration_group.tiles;
        IndexedResourceTileUnit const * pixels = tiles.data;
        u32 index = core->tiles.pause_banner.GetTileIndex();
        UploadHarvestingFrameTiles(queue, pixels, index, tiles.GetByteCount());
    }
    UploadHarvestingFramePalette(GetHardwareDmaQueue(&core->state),
                                 core->score_summary_decoration_group.palettes,
                                 OBJ_PLTT_BANKS[ScoreSummaryPalette]);

    core->emotion_bubble_parameters.value->x = 88;
    core->emotion_bubble_parameters.value->y = 125;
    {
        IndexedResourceSpriteParameters * emotion = core->emotion_bubble_parameters.value;
        emotion->tile_offset = core->tiles.emotion_bubble.GetTileIndex();
    }
    core->emotion_bubble_parameters.value->mosaic = true;
    core->emotion_bubble_group = core->emotion_bubble_handle->GetGroupData();
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourceTileRange const & tiles = core->emotion_bubble_group.tiles;
        IndexedResourceTileUnit const * pixels = tiles.data;
        u32 index = core->tiles.emotion_bubble.GetTileIndex();
        UploadHarvestingFrameTiles(queue, pixels, index, tiles.GetByteCount());
    }

    char text[8];
    for (row = 0; row <= 2; ++row) {
        FillHardwareDma3(0, &core->result_sprites[row], sizeof(core->result_sprites[row]));
        ObjTileCollectionEntry const * slot = &core->tiles.score_summary_decoration;
        DrawHarvestingResultNumber<InitScore>(core, row, 0, text, slot);
        // Build the OAM destination before resolving the tile, including the fixed total on the right.
        u8 * output;
        if (row != 2) {
            output = reinterpret_cast<u8 *>(core) + row * sizeof(core->result_sprites[row]);
            output += offsetof(HarvestSpriteHarvestingCore, result_sprites);
            *reinterpret_cast<HardwareSpriteOamEntry *>(output) = InitializeMosaicSpriteOam(
                104, 109 + row * 16, slot->GetTileIndex() + row * 8, 2, 0, 2, 1);
        } else {
            output = reinterpret_cast<u8 *>(&core->result_sprites[2]);
            *reinterpret_cast<HardwareSpriteOamEntry *>(output) =
                InitializeMosaicSpriteOam(184, 141, slot->GetTileIndex() + row * 8, 2, 0, 2, 1);
        }
    }

    if (static_cast<i32>(core->score) < core->target_score) {
        core->result_banner_handle.Reset(
            new IndexedResourceHandle(core->miss_banner_archive.value, 0, PlaybackDelta));
    } else {
        core->result_banner_handle.Reset(
            new IndexedResourceHandle(core->clear_banner_archive.value, 0, PlaybackDelta));
        core->succeeded = true;
    }
    core->result_banner_parameters.Reset(new IndexedResourceSpriteParameters());
    ResolveIndexedResourceHandle(core->result_banner_handle.value, 0);
    core->result_banner_parameters.value->x = 64;
    core->result_banner_parameters.value->y = 64;
    {
        IndexedResourceSpriteParameters * banner = core->result_banner_parameters.value;
        banner->tile_offset = core->tiles.result_banner.GetTileIndex();
    }
    core->result_banner_parameters.value->palette_offset = ResultBannerPalette;
    core->result_banner_parameters.value->mosaic = true;
    core->result_banner_group = core->result_banner_handle->GetGroupData();
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourceTileRange const & tiles = core->result_banner_group.tiles;
        IndexedResourceTileUnit const * pixels = tiles.data;
        u32 index = core->tiles.result_banner.GetTileIndex();
        UploadHarvestingFrameTiles(queue, pixels, index, tiles.GetByteCount());
    }
    UploadHarvestingFramePalette(GetHardwareDmaQueue(&core->state), core->result_banner_group.palettes,
                                 OBJ_PLTT_BANKS[ResultBannerPalette]);

    core->music_player_0.SetVolume(205, 0xFFFF);
    DrawHarvestingMinigameFrame(core);

    i32 opening_frames = 0, result_frames = 0;
    HarvestingResultScores shown;
    for (row = 0; row <= 2; ++row)
        shown.values[row] = 0;
    i32 current_row = 0;
    while (core->phase == ResultsPhase) {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        if (core->result_stage == BeforeSummary) {
            if (++opening_frames == 120) {
                opening_frames = 0;
                core->result_stage = CountScores;
            }
        } else {
            u32 keys = GetHardwareRepeatedKeys(&core->state);
            GameSceneTalkWindowOwner const & owner = core->ui_state;
            u32 previous_state = owner.Get()->GetState();
            UiStateOwner * window = owner.Get();
            HardwareCoreState * hardware = GetHardwareCoreState(&core->state);
            HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
            HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
            HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
            HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);
            HardwareMusicPlayerSlot * music = &core->music_player_1;
            switch (window->Update(&hardware->input, sprites, display, commands, interrupts, music)) {
            case 0:
                OpenUiWindow(core->ui_state.Get());
                break;
            case 3:
                if (previous_state == 1) {
                    SetUiWindowText(core->ui_state.Get(),
                                    gText_HarvestSpriteMiniGame_Harvest_ScoreSummary);
                    core->ui_state.Get()->DisableResume();
                    core->show_score_summary = previous_state;
                }
                break;
            case 1:
            case 2:
            case 4:
            case 5:
            case 6:
                break;
            }
            switch (static_cast<i32>(core->result_stage)) {
            case CountScores:
                if (core->show_score_summary) {
                    if (++increment_frames == 20) {
                        increment_frames = 0;
                        ++shown.values[current_row];
                        core->music_player_2.Start(AUDIO_SFX_PICK_UP_ITEM);
                        DrawHarvestingResultNumber<CountScore>(core, current_row,
                                                               shown.values[current_row], text);
                    }
                    if (shown.values[current_row] == target.values[current_row])
                        ++current_row;
                    if (keys & AcceptKeys) {
                        for (row = 0; row <= 2; ++row) {
                            shown.values[row] = target.values[row];
                            DrawHarvestingResultNumber<SkipScores>(core, row, shown.values[row], text);
                        }
                    }
                    if (shown.values[0] == target.values[0] && shown.values[1] == target.values[1]
                        && shown.values[2] == target.values[2])
                        core->result_stage = ShowBanner;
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
                    core->result_stage = WaitForExit;
                }
                break;
            case WaitForExit:
                ++result_frames;
                if ((keys & AcceptKeys) || result_frames == 600)
                    core->phase = ExitPhase;
                break;
            }
        }
        DrawHarvestingMinigameFrame(core);
    }
}

void HarvestSpriteHarvestingCore::UpdateHarvestCompletion()
{
    if (press_count == 19) {
        if (animation_stage == 3)
            harvest_succeeded = 0;
        else
            harvest_succeeded = 1;
    } else if (press_count == 20) {
        slow_press_count = 0;
        rapid_press_count = 0;
        press_count = 0;
        action_active = 0;
        if (harvest_succeeded == 0) {
            ++mistake_count;
            music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
        } else {
            ++harvested_count;
            music_player_2.Start(AUDIO_SFX_STAR_SPARKLE);
        }
        animation_stage = 0;
        animation_dirty = 1;
        activity_state = 1;
    }
}

enum {
    HARVEST_SPRITE_ANIMATION_STRIDE = 84,
    HARVEST_ANIMATION_SUCCESS = 0,
    HARVEST_ANIMATION_ALTERNATE_FIRST = 1,
    HARVEST_ANIMATION_FATIGUE = 2,
    HARVEST_ANIMATION_ACTION_FIRST = 3,
    HARVEST_ANIMATION_ACTION_STAGES = 4,
};

extern "C" u16 SelectHarvestingSpriteAnimation(HarvestSpriteHarvestingCore & core)
{
    switch (core.phase) {
    case 0: {
        if (core.instruction_success_animation != 0)
            return gHarvestingSpriteAnimationOffsets[HARVEST_ANIMATION_SUCCESS]
                + core.sprite_variant * HARVEST_SPRITE_ANIMATION_STRIDE;
        if (core.instruction_fatigue_animation != 0)
            return gHarvestingSpriteAnimationOffsets[HARVEST_ANIMATION_FATIGUE]
                + core.sprite_variant * HARVEST_SPRITE_ANIMATION_STRIDE;
        u16 const * offset = gHarvestingSpriteAnimationOffsets;
        i32 row = core.action_active * HARVEST_ANIMATION_ACTION_STAGES;
        i32 column = core.animation_stage + HARVEST_ANIMATION_ACTION_FIRST;
        std::advance(offset, row + column);
        return *offset + core.sprite_variant * HARVEST_SPRITE_ANIMATION_STRIDE;
    }
    case 3:
        switch (core.activity_state) {
        case 0: {
            u16 const * offset = gHarvestingSpriteAnimationOffsets;
            i32 row = core.action_active * HARVEST_ANIMATION_ACTION_STAGES;
            i32 column = core.animation_stage + HARVEST_ANIMATION_ACTION_FIRST;
            std::advance(offset, row + column);
            return *offset + core.sprite_variant * HARVEST_SPRITE_ANIMATION_STRIDE;
        }
        case 1: {
            if (core.force_idle_animation != 0) {
                core.force_idle_animation = 0;
                return gHarvestingSpriteAnimationOffsets[HARVEST_ANIMATION_ACTION_FIRST]
                    + core.sprite_variant * HARVEST_SPRITE_ANIMATION_STRIDE;
            }
            if (core.harvest_succeeded != 0)
                return gHarvestingSpriteAnimationOffsets[HARVEST_ANIMATION_SUCCESS]
                    + core.sprite_variant * HARVEST_SPRITE_ANIMATION_STRIDE;
            u32 alternate = static_cast<u16>(rand()) >> 15;
            return gHarvestingSpriteAnimationOffsets[HARVEST_ANIMATION_ALTERNATE_FIRST + alternate]
                + core.sprite_variant * HARVEST_SPRITE_ANIMATION_STRIDE;
        }
        default:
            return gHarvestingSpriteAnimationOffsets[HARVEST_ANIMATION_ACTION_FIRST]
                + core.sprite_variant * HARVEST_SPRITE_ANIMATION_STRIDE;
        }
    default:
        return gHarvestingSpriteAnimationOffsets[HARVEST_ANIMATION_ACTION_FIRST]
            + core.sprite_variant * HARVEST_SPRITE_ANIMATION_STRIDE;
    }
}

extern "C" u16 GetHarvestingInstructionPortrait(HarvestSpriteHarvestingCore * core)
{
    return gHarvestingInstructionPortraits[core->instruction_portrait_index];
}

extern "C" void HandleHarvestingRoundInput(HarvestSpriteHarvestingCore * core)
{
    u32 keys = GetHardwarePressedKeys(&core->state);
    core->TogglePause();
    if ((keys & START_BUTTON) == 0)
        core->UpdateHarvestInput();
}

void HarvestSpriteHarvestingCore::UpdateHarvestInput()
{
    u32 keys = GetHardwarePressedKeys(&this->state);
    if ((keys & A_BUTTON) == 0) {
        if (action_active != 0) {
            ++idle_input_frames;
            if (idle_input_frames == 30) {
                action_active = 0;
                animation_dirty = 1;
                idle_input_frames = 0;
            }
        }
    } else {
        if (action_active == 0)
            animation_dirty = 1;
        action_active = 1;
        idle_input_frames = 0;
        ++press_count;
        if (press_count > 1) {
            if (press_count <= 20) {
                if (press_interval_frames <= 12) {
                    ++rapid_press_count;
                    slow_press_count = 0;
                    if (rapid_press_count > 4) {
                        rapid_press_count = 0;
                        if (animation_stage <= 2) {
                            ++animation_stage;
                            animation_dirty = 1;
                        }
                    }
                } else {
                    ++slow_press_count;
                    rapid_press_count = 0;
                    if (slow_press_count > 2) {
                        slow_press_count = 0;
                        if (animation_stage > 0) {
                            --animation_stage;
                            animation_dirty = 1;
                        }
                    }
                }
                press_interval_frames = 0;
            }
        }
        UpdateHarvestCompletion();
    }
}

void HarvestSpriteHarvestingCore::TogglePause()
{
    if (GetHardwarePressedKeys(&this->state) & START_BUTTON) {
        music_player_3.Start(184);
        switch (activity_state) {
        case 0:
            activity_state = 2;
            break;
        case 1:
            activity_state = 3;
            harvesting_sprite_handle->SetScrollDelta(0);
            break;
        case 3:
            activity_state = 1;
            harvesting_sprite_handle->SetScrollDelta(256);
            break;
        case 2:
            activity_state = 0;
            break;
        }
    }
}

HarvestSpriteHarvestingUiScene::HarvestSpriteHarvestingUiScene(HarvestSpriteHarvestingSetup const & setup)
{
    core = new HarvestSpriteHarvestingCore(setup);
}

HarvestSpriteHarvestingUiScene::~HarvestSpriteHarvestingUiScene()
{
    delete core;
}

bool HarvestSpriteHarvestingUiScene::Succeeded()
{
    return core->Succeeded();
}

u32 HarvestSpriteHarvestingUiScene::GetScore()
{
    return core->score;
}

SceneTransitionOwner HarvestSpriteHarvestingUiScene::Run()
{
    return core->Run();
}

HarvestSpriteInstructionPortraitOrder const gHarvestingInstructionPortraitOrder = {
    { 4, 0, 1, 6, 3, 2, 5 },
};

#include FOMT_TEXT_INCLUDE(scene_harvesting_minigame_2.cc)

// The first three entries select the success and alternate result animations.
// The remaining entries are two rows of four action stages.
// JP begins this native halfword lookup at a byte-aligned address.  Preserve
// that physical layout explicitly; the US native code is the decoded caller.
u16 const gHarvestingSpriteAnimationOffsets[11] ALIGN(1) = {
        0x03FE, 0x0402, 0x0406, 0x03F6, 0x040A, 0x040E,
        0x0412, 0x03FA, 0x0416, 0x041A, 0x041E,
    };

u16 const gHarvestingInstructionPortraits[7] ALIGN(2) = {
    TALK_PORTRAIT_STAID_NORMAL,
    TALK_PORTRAIT_TIMID_NORMAL,
    TALK_PORTRAIT_NAPPY_NORMAL,
    TALK_PORTRAIT_BOLD_NORMAL,
    TALK_PORTRAIT_CHEF_NORMAL,
    TALK_PORTRAIT_AQUA_NORMAL,
    TALK_PORTRAIT_HOGGY_NORMAL,
};
