#include "prelude.h"
#include "new.hh"
#include "thumb_register_scope.h"
#include "hardware_input.hh"
struct HarvestSpriteAnimalCareCore;
extern "C" void DrawAnimalCareMinigameFrame(HarvestSpriteAnimalCareCore *);
extern "C" void UpdateAnimalCareChickenStates(HarvestSpriteAnimalCareCore *);
extern "C" void AdvanceAnimalCareSlotCounters(HarvestSpriteAnimalCareCore *);
#include "scene_minigames.hh"
#include "obj_palette_collection.hh"
#include "prelude.h"
#include "fomt_constants.hh"
#include "scene_animal_care_minigame.hh"
// The UI scene allocates its concrete minigame core.
#include <new>
#include "hardware_display_state.hh"
#include "gbaio.h"
#include "compression.hh"
#include "decimal_text.hh"
#include "hardware_dma_queue.hh"
#include "hardware_dma.hh"
#include "hardware_display_state.hh"

extern "C" void DrawAnimalCareMinigameFrame(HarvestSpriteAnimalCareCore *);

extern u8 const gMinigameStartBannerArchive[];
extern u8 const gMinigamePauseBannerArchive[];
extern u8 const gMinigameGoldenSwirlArchive[];
extern u8 const gActorIndexedResourceArchive[];
extern u8 const gAnimalCareFeedSpriteArchive[];
extern u8 const gCharacterEmotionBubbleArchive[];
extern u8 const gMinigameClearBannerArchive[];
extern u8 const gMinigameMissBannerArchive[];
extern HarvestSpriteInstructionPortraitOrder const gAnimalCareInstructionPortraitOrder;

HarvestSpriteAnimalCareCore::HarvestSpriteAnimalCareCore(HarvestSpriteAnimalCareSetup const & setup)
    : HardwareContext(),
      ui_state(new UiStateOwner(0, 24, 0, 0, ObjTileCollection(), ObjPaletteCollection())),
      start_banner_archive(new IndexedResourceArchive(gMinigameStartBannerArchive)),
      pause_banner_archive(new IndexedResourceArchive(gMinigamePauseBannerArchive)),
      golden_swirl_archive(new IndexedResourceArchive(gMinigameGoldenSwirlArchive)),
      actor_archive(new IndexedResourceArchive(gActorIndexedResourceArchive)),
      feed_archive(new IndexedResourceArchive(gAnimalCareFeedSpriteArchive)),
      emotion_bubble_archive(new IndexedResourceArchive(gCharacterEmotionBubbleArchive)),
      clear_banner_archive(new IndexedResourceArchive(gMinigameClearBannerArchive)),
      miss_banner_archive(new IndexedResourceArchive(gMinigameMissBannerArchive)),
      blend(new HardwareBlendObject(GetHardwareDisplayState(&this->state))),
      sprite_460_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_488_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_4B0_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_4D8_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_500_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_528_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_7BC_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_7E4_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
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

bool HarvestSpriteAnimalCareCore::Succeeded()
{
    return succeeded;
}

extern "C" void LoadAnimalCareMinigameGraphics(HarvestSpriteAnimalCareCore * core);
extern "C" void InitializeAnimalCareMinigameDisplay(HarvestSpriteAnimalCareCore * core);
extern "C" void ShowAnimalCareMinigameTargetScore(HarvestSpriteAnimalCareCore * core);
extern "C" void RunAnimalCareMinigameRound(HarvestSpriteAnimalCareCore * core);
extern "C" void ShowAnimalCareMinigameResults(HarvestSpriteAnimalCareCore * core);
extern "C" void func_080AE6C0(HardwareContext * context);

SceneTransitionOwner HarvestSpriteAnimalCareCore::Run()
{
    func_080AE6C0(this);
    HardwareDisplayState * display = GetHardwareDisplayState(&this->state);
    HardwareDisplayRegisterValue control(BLDCNT_TGT1_ALL);
    display->SetBlendControl(control);
    blend.object->Begin(0x889, 1, 1);
    GetHardwareCommandList(&this->state)->Append(blend.object);
    ConfigureDifficulty();
    ResetState();
    LoadAnimalCareMinigameGraphics(this);
    InitializeAnimalCareMinigameDisplay(this);
    music_player_0.Start(AUDIO_BGM_HARVEST_SPRITE_MINIGAME);
    while (phase != 5) {
        UpdateHardwareFrame(this);
        switch (phase) {
        case 0:
            RunInstructions();
            break;
        case 1:
            ShowAnimalCareMinigameTargetScore(this);
            break;
        case 2:
            WaitForStart();
            break;
        case 3:
            RunAnimalCareMinigameRound(this);
            break;
        case 4:
            ShowAnimalCareMinigameResults(this);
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
        DrawAnimalCareMinigameFrame(this);
    }
    return SceneTransitionOwner();
}

extern "C" void func_080AE6C0(struct HardwareContext * context)
{
    EnableHardwareForcedBlank(context);
}

EC void ResetAnimalCareMinigameTiles(HarvestSpriteAnimalCareCore * core)
{
    core->tiles.timer.Reset(3);
    core->tiles.unk_08.Reset(6);
    core->tiles.unk_18.Reset(5);
    core->tiles.unk_20.Reset(2);
    core->tiles.unk_28.Reset(4);
    core->tiles.unk_30.Reset(5);
    core->tiles.unk_38.Reset(5);
    core->tiles.unk_40.Reset(5);
    core->tiles.unk_48.Reset(6);
    core->tiles.unk_50.Reset(6);
}

extern "C" void LoadAnimalCareMinigameGraphics(HarvestSpriteAnimalCareCore * core)
{
    FillHardwareDma3(0, &BG_CHAR_BLOCKS[1][BG_CHAR_SIZE - TILE_SIZE_4BPP], TILE_SIZE_4BPP);
    FillHardwareDma3(0xFFFFFFFF, BG_SCREEN_BLOCKS[30], BG_SCREEN_SIZE);
    FillHardwareDma3(0xFFFFFFFF, BG_SCREEN_BLOCKS[31], BG_SCREEN_SIZE);
    Unpack(gUiResourcePageMap0, BG_SCREEN_BLOCKS[31]);
    Unpack(gUiResourcePageMap1, BG_SCREEN_BLOCKS[30]);
    Unpack(gUiResourcePageTiles, BG_CHAR_BLOCKS[0]);
    CopyHardwareDma3(gUiResourcePagePalette, BG_PLTT_BANKS[0], BG_PLTT_SIZE);
    GetHardwareDisplayState(&core->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON);
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(1,
        BGCNT_PRIORITY(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(30));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(2,
        BGCNT_PRIORITY(2) | BGCNT_MOSAIC | BGCNT_SCREENBASE(31));
}

// Index the scene before selecting the field. The Thumb loops keep one byte
// offset per stride and reload each range separately for its address and count.
#define FRAME_ELEMENT(table, index, field)                                                             \
    ({                                                                                                 \
        u8 * row =                                                                                     \
            reinterpret_cast<u8 *>((index) * sizeof(core->table[0]) + reinterpret_cast<uptr>(core));   \
        row += offsetof(HarvestSpriteAnimalCareCore, field);                                           \
        reinterpret_cast<__typeof__(core->field) *>(row);                                              \
    })
#define FRAME_SLOT(table, index) FRAME_ELEMENT(table, index, table[0])
#define FRAME_GROUP_RANGE(table, index, field) FRAME_ELEMENT(table, index, table[0].field)

extern "C" void InitializeAnimalCareMinigameDisplay(HarvestSpriteAnimalCareCore * core)
{
    CopyHardwareDma3(gUiSharedPalette, OBJ_PLTT_BANKS[14], PLTT_SIZE_4BPP);
    ResetAnimalCareMinigameTiles(core);

    volatile u16 * timer_palette = &OBJ_PLTT_BANKS[2][5];
    *timer_palette++ = OBJ_PLTT_BANKS[14][1];
    *timer_palette++ = OBJ_PLTT_BANKS[14][2];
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
    core->timer_sprite = InitializeMosaicSpriteOam(timer_x, 8, core->tiles.timer.GetTileIndex(), 2, 0,
                                                   ST_OAM_SIZE_2, ST_OAM_H_RECTANGLE);

    core->sprite_4B0_handle.Reset(new IndexedResourceHandle(core->start_banner_archive.value, 0, 256));
    core->sprite_4B0_parameters.Reset(new IndexedResourceSpriteParameters);
    ResolveIndexedResourceHandle(core->sprite_4B0_handle.value, 0);
    core->sprite_4B0_parameters.value->x = 64;
    core->sprite_4B0_parameters.value->y = 64;
    IndexedResourceSpriteParameters * const start_banner_parameters = core->sprite_4B0_parameters.value;
    start_banner_parameters->tile_offset = core->tiles.unk_08.GetTileIndex();
    core->sprite_4B0_parameters.value->palette_offset = 3;
    core->sprite_4B0_group = core->sprite_4B0_handle.Get()->GetGroupData();
    QueueObjTileTransfer(GetHardwareDmaQueue(&core->state), core->sprite_4B0_group.tiles.GetData(),
                         core->tiles.unk_08.GetTileIndex(), 0,
                         core->sprite_4B0_group.tiles.GetByteCount());
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
                             core->sprite_4B0_group.palettes.GetData(), OBJ_PLTT_BANKS[3],
                             core->sprite_4B0_group.palettes.GetByteCount());

    core->sprite_4D8_handle.Reset(new IndexedResourceHandle(core->golden_swirl_archive.value, 0, 256));
    core->sprite_4D8_parameters.Reset(new IndexedResourceSpriteParameters);
    ResolveIndexedResourceHandle(core->sprite_4D8_handle.value, 0);
    core->sprite_4D8_parameters.value->x = 192;
    core->sprite_4D8_parameters.value->y = 0;
    IndexedResourceSpriteParameters * const swirl_parameters = core->sprite_4D8_parameters.value;
    swirl_parameters->tile_offset = core->tiles.unk_18.GetTileIndex();
    core->sprite_4D8_parameters.value->palette_offset = 4;
    core->sprite_4D8_parameters.value->priority = 1;
    core->sprite_4D8_parameters.value->mosaic = 1;
    core->sprite_4D8_group = core->sprite_4D8_handle.Get()->GetGroupData();
    QueueObjTileTransfer(GetHardwareDmaQueue(&core->state), core->sprite_4D8_group.tiles.GetData(),
                         core->tiles.unk_18.GetTileIndex(), 0,
                         core->sprite_4D8_group.tiles.GetByteCount());
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
                             core->sprite_4D8_group.palettes.GetData(), OBJ_PLTT_BANKS[4],
                             core->sprite_4D8_group.palettes.GetByteCount());

    core->sprite_500_handle.Reset(new IndexedResourceHandle(core->actor_archive.value, 0, 256));
    core->sprite_500_parameters.Reset(new IndexedResourceSpriteParameters);
    core->sprite_500_handle.Get()->SetScrollDelta(256);
    core->sprite_500_parameters.value->x = core->feed_cursor_x;
    core->sprite_500_parameters.value->y = 64;
    IndexedResourceSpriteParameters * const cursor_parameters = core->sprite_500_parameters.value;
    cursor_parameters->tile_offset = core->tiles.unk_28.GetTileIndex();
    core->sprite_500_parameters.value->palette_offset = 5;
    core->sprite_500_parameters.value->priority = 1;
    core->sprite_500_parameters.value->mosaic = 1;

    IndexedResourceHandle * feed_graphic = new IndexedResourceHandle(core->actor_archive.value, 0, 256);
    core->sprite_528_handle.Reset(feed_graphic);
    ResolveIndexedResourceHandle(feed_graphic, ANIMATION_ID_2330);
    core->sprite_528_group = core->sprite_528_handle.Get()->GetGroupData();
    QueueObjTileTransfer(GetHardwareDmaQueue(&core->state), core->sprite_528_group.tiles.GetData(),
                         core->tiles.unk_20.GetTileIndex(), 0,
                         core->sprite_528_group.tiles.GetByteCount());
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
                             core->sprite_528_group.palettes.GetData(), OBJ_PLTT_BANKS[13],
                             core->sprite_528_group.palettes.GetByteCount());

    IndexedResourceSpriteParameters * feed_preview = new IndexedResourceSpriteParameters;
    core->sprite_528_parameters.Reset(feed_preview);
    feed_preview->tile_offset = core->tiles.unk_20.GetTileIndex();
    core->sprite_528_parameters.value->palette_offset = 13;
    core->sprite_528_parameters.value->priority = 1;
    core->sprite_528_parameters.value->mosaic = 1;
    core->sprite_528_parameters.value->y = 64;

    u32 slot_positions[5];
    memcpy(slot_positions, gAnimalCareInitialSpriteXPositions, sizeof(slot_positions));
    i32 i;
    for (i = 0; i < 5; ++i) {
        IndexedResourceSpriteParameters * feed_parameters = new IndexedResourceSpriteParameters;
        // Staging the mosaic halfword keeps the slot base ahead of the tile handle in Thumb code.
        u16 mosaic[1] = { 1 };
        AnimalCareMinigameSpriteParametersOwner * owner = &core->parameters_6E0[i];
        ObjTileCollectionEntry * tiles = &core->tiles.unk_20;
        u32 * positions = slot_positions;
        owner->Reset(feed_parameters);
        feed_parameters->tile_offset = tiles->GetTileIndex();
        core->parameters_6E0[i].value->palette_offset = 13;
        core->parameters_6E0[i].value->priority = 1;
        core->parameters_6E0[i].value->mosaic = mosaic[0];
        core->parameters_6E0[i].value->x = positions[i];
    }

    AnimalCareSpritePosition sprite_layout[5];
    memcpy(sprite_layout, gAnimalCareInitialFeedPositions, sizeof(sprite_layout));
    for (i = 0; i < 5; ++i) {
        IndexedResourceHandle * handle = new IndexedResourceHandle(core->feed_archive.value, 0, 256);
        FRAME_SLOT(handles_550, i)->Reset(handle);
        IndexedResourceSpriteParameters * replacement = new IndexedResourceSpriteParameters;
        FRAME_SLOT(parameters_564, i)->Reset(replacement);
        FRAME_SLOT(parameters_564, i)->value->x = sprite_layout[i].x;
        FRAME_SLOT(parameters_564, i)->value->y = sprite_layout[i].y;
        IndexedResourceSpriteParameters * const sprite = FRAME_SLOT(parameters_564, i)->value;
        sprite->tile_offset = core->tiles.unk_30.GetTileIndex() + i * 4;
        FRAME_SLOT(parameters_564, i)->value->palette_offset = 9;
        FRAME_SLOT(parameters_564, i)->value->priority = 1;
        FRAME_SLOT(parameters_564, i)->value->mosaic = 1;
    }

    for (i = 0; i < 5; ++i) {
        IndexedResourceHandle * handle = new IndexedResourceHandle(core->actor_archive.value, 0, 256);
        FRAME_SLOT(handles_618, i)->Reset(handle);
        IndexedResourceSpriteParameters * replacement = new IndexedResourceSpriteParameters;
        FRAME_SLOT(parameters_62C, i)->Reset(replacement);
        FRAME_SLOT(handles_618, i)->Get()->SetScrollDelta(256);
        FRAME_SLOT(parameters_62C, i)->value->x = slot_positions[i];
        FRAME_SLOT(parameters_62C, i)->value->y = core->chicken_y[i];
        IndexedResourceSpriteParameters * const chicken = FRAME_SLOT(parameters_62C, i)->value;
        chicken->tile_offset = core->tiles.unk_38.GetTileIndex() + i * 4;
        FRAME_SLOT(parameters_62C, i)->value->palette_offset = 10;
        FRAME_SLOT(parameters_62C, i)->value->priority = 1;
        FRAME_SLOT(parameters_62C, i)->value->mosaic = 1;
    }

    for (i = 0; i < 5; ++i) {
        IndexedResourceHandle * handle =
            new IndexedResourceHandle(core->emotion_bubble_archive.value, 0, 256);
        FRAME_SLOT(handles_6F4, i)->Reset(handle);
        IndexedResourceSpriteParameters * replacement = new IndexedResourceSpriteParameters;
        FRAME_SLOT(parameters_708, i)->Reset(replacement);
        FRAME_SLOT(parameters_708, i)->value->x = slot_positions[i] - 17;
        FRAME_SLOT(parameters_708, i)->value->y = core->chicken_y[i] - 24;
        IndexedResourceSpriteParameters * const emotion = FRAME_SLOT(parameters_708, i)->value;
        emotion->tile_offset = core->tiles.unk_40.GetTileIndex() + i * 4;
        FRAME_SLOT(parameters_708, i)->value->palette_offset = 11;
        FRAME_SLOT(parameters_708, i)->value->priority = 1;
        FRAME_SLOT(parameters_708, i)->value->mosaic = 1;
    }
}

extern "C" u16 GetAnimalCareFeedResourceIndex(HarvestSpriteAnimalCareCore *, u32);
extern "C" u16 GetAnimalCareChickenResourceIndex(HarvestSpriteAnimalCareCore *, u32);
extern "C" u16 GetAnimalCareTimerResourceIndex(HarvestSpriteAnimalCareCore *, u32);

// Retain the address of the initialized descriptor for the queue's inline insertion.
static inline DmaTransferDescriptor * SetAnimalCareFrameTransfer(DmaTransferDescriptor * transfer,
                                                                 void const * source,
                                                                 void * destination, u32 bytes)
{
    transfer->SetCopy(source, destination, bytes);
    return transfer;
}

static inline void UploadAnimalCareFrameTiles(HardwareDmaQueue * queue,
                                              IndexedResourceTileUnit const * source, u32 tile,
                                              u32 bytes)
{
    DmaTransferDescriptor transfer;
    HardwareDmaQueue * destination = queue;
    destination->PushBack(*SetAnimalCareFrameTransfer(&transfer, source, OBJ_VRAM_TILES[tile], bytes));
}

// Borrow the range after obtaining the buffer, and use it for both loads.
#define SUBMIT_ANIMAL_CARE_SPRITES(sprite_range, parameters)                                           \
    {                                                                                                  \
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);                    \
        IndexedResourceSpriteRange const * range = &(sprite_range);                                    \
        HardwareSpriteOamRecord const * data = range->data;                                            \
        HardwareSpriteOamRecord const * sprites = data;                                                \
        u16 count = 0;                                                                                 \
        if (sprites != nullptr)                                                                        \
            count = range->count;                                                                      \
        DrawIndexedResourceSprites(buffer, sprites, count, (parameters));                              \
    }

extern "C" void DrawAnimalCareMinigameFrame(HarvestSpriteAnimalCareCore * core)
{
    // The passes reuse one slot counter on the stack.
    i32 i;
    if (core->show_score_summary) {
        HardwareSpriteOamEntry const * sprite = core->result_sprites;
        i = 0;
        do {
            HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
            u32 count = buffer->sprite_count;
            if (count < ARRAY_COUNT(buffer->sprites)) {
                HardwareSpriteOamWords & target = buffer->sprites[count].words;
                HardwareSpriteOamWords const & attributes =
                    reinterpret_cast<HardwareSpriteOamWords const &>(*sprite);
                target.position_and_mode = attributes.position_and_mode;
                target.tile_palette = attributes.tile_palette;
                buffer->sprite_count = count + 1;
            }
            ++sprite;
            ++i;
        } while (i < 3);
        SUBMIT_ANIMAL_CARE_SPRITES(core->sprite_460_group.sprites, core->sprite_460_parameters.value);
        SUBMIT_ANIMAL_CARE_SPRITES(core->sprite_488_group.sprites, core->sprite_488_parameters.value);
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
            enum {
                TimerPalette = offsetof(HarvestSpriteAnimalCareCore, timer_sprite)
                               + offsetof(HardwareSpriteOamWords, tile_palette)
            };
            u8 const * scene = reinterpret_cast<u8 const *>(core);
            target.tile_palette = *reinterpret_cast<u16 const *>(scene + TimerPalette);
            buffer->sprite_count = count + 1;
        }
    }

    if (core->animations_paused == 1 || core->phase == 2) {
        SUBMIT_ANIMAL_CARE_SPRITES(core->sprite_4B0_group.sprites, core->sprite_4B0_parameters.value);
    }
    SUBMIT_ANIMAL_CARE_SPRITES(core->sprite_4D8_group.sprites, core->sprite_4D8_parameters.value);

    core->sprite_500_parameters.value->x = core->feed_cursor_x;
    if ((core->phase != 3 || !core->animations_paused) && core->animation_dirty) {
        ResolveIndexedResourceHandle(core->sprite_500_handle.value,
                                     GetAnimalCareSpriteResourceIndex(core));
        core->animation_dirty = 0;
    }
    if (UpdateIndexedResourceHandle(core->sprite_500_handle.value).flags.group_changed) {
        core->sprite_500_group = core->sprite_500_handle.Get()->GetGroupData();
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourceTileRange const & tiles = core->sprite_500_group.tiles;
            IndexedResourceTileUnit const * data = tiles.data;
            u32 index = core->tiles.unk_28.GetTileIndex();
            UploadAnimalCareFrameTiles(queue, data, index, tiles.GetByteCount());
        }
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourcePaletteRange const & range = core->sprite_500_group.palettes;

            DmaTransferDescriptor transfer;
            // Stage the palette source before testing its length, as in the sprite path.
            IndexedResourcePaletteBank const * data = range.data;
            IndexedResourcePaletteBank const * palette;
            palette = data;
            u32 bytes = 0;
            if (palette != nullptr)
                bytes = range.byte_count;
            HardwareDmaQueue * destination = queue;
            DmaTransferDescriptor * descriptor =
                SetAnimalCareFrameTransfer(&transfer, palette, OBJ_PLTT_BANKS[5], bytes);
            destination->PushBack(*descriptor);
        }
    }
    SUBMIT_ANIMAL_CARE_SPRITES(core->sprite_500_group.sprites, core->sprite_500_parameters.value);

    {
        AnimalCareMinigameSpriteParametersOwner * parameters = core->parameters_708;
        for (i = 0; i < 5; ++i) {

            parameters[i].value->y = core->chicken_y[i] - 24;
            if (core->timers[i]) {
                u8 * flags = core->phase_flags;
                u8 * dirty = flags + i;
                if (*dirty) {
                    ResolveIndexedResourceHandle(FRAME_SLOT(handles_6F4, i)->value,
                                                 GetAnimalCareTimerResourceIndex(core, i));
                    *dirty = 0;
                }
                AnimalCareMinigameResourceHandleOwner * handle = FRAME_SLOT(handles_6F4, i);
                if (UpdateIndexedResourceHandle(handle->value).flags.group_changed) {
                    IndexedResourceGroupResult * group = &core->groups_71C[i];
                    *group = handle->Get()->GetGroupData();
                    HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);

                    // Keep the tile source in r5 across the tile-index lookup.
                    register IndexedResourceTileUnit const * tile_source asm("r5") = group->tiles.data;
                    IndexedResourceTileUnit const * data;
                    asm("" : "=l"(data) : "0"(tile_source));
                    u32 offset = i * 4 + core->tiles.unk_40.GetTileIndex();
                    UploadAnimalCareFrameTiles(queue, data, offset,
                                               core->groups_71C[i].tiles.GetByteCount());
                    {
                        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
                        IndexedResourcePaletteBank const * source =
                            FRAME_GROUP_RANGE(groups_71C, i, palettes)->data;
                        IndexedResourcePaletteRange const * range =
                            FRAME_GROUP_RANGE(groups_71C, i, palettes);
                        u32 size = range->GetByteCount();
                        HardwareDmaQueue * target = queue;
                        DmaTransferDescriptor transfer;
                        target->PushBack(
                            *SetAnimalCareFrameTransfer(&transfer, source, OBJ_PLTT_BANKS[11], size));
                    }
                }
                {
                    HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
                    HardwareSpriteOamRecord const * sprites =
                        FRAME_GROUP_RANGE(groups_71C, i, sprites)->data;
                    IndexedResourceSpriteRange const * range =
                        FRAME_GROUP_RANGE(groups_71C, i, sprites);
                    u16 count = range->Count();
                    DrawIndexedResourceSprites(buffer, sprites, count, parameters[i].value);
                }
            }
        }
    }

    {
        AnimalCareMinigameSpriteParametersOwner * parameters = core->parameters_62C;
        for (i = 0; i < 5; ++i) {

            parameters[i].value->y = core->chicken_y[i];
            if (static_cast<u32>(core->chicken_phases[i]) - ANIMAL_CARE_CHICKEN_OUTSIDE > 1) {
                u8 * flags = core->chicken_graphics_dirty;
                u8 * dirty = flags + i;
                if (*dirty) {
                    ResolveIndexedResourceHandle(FRAME_SLOT(handles_618, i)->value,
                                                 GetAnimalCareChickenResourceIndex(core, i));
                    *dirty = 0;
                }
                AnimalCareMinigameResourceHandleOwner * handle = FRAME_SLOT(handles_618, i);
                if (UpdateIndexedResourceHandle(handle->value).flags.group_changed) {
                    IndexedResourceGroupResult * group = &core->groups_640[i];
                    *group = handle->Get()->GetGroupData();
                    HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);

                    // Keep the tile source in r5 across the tile-index lookup.
                    register IndexedResourceTileUnit const * tile_source asm("r5") = group->tiles.data;
                    IndexedResourceTileUnit const * data;
                    asm("" : "=l"(data) : "0"(tile_source));
                    u32 offset = i * 4 + core->tiles.unk_38.GetTileIndex();
                    UploadAnimalCareFrameTiles(queue, data, offset,
                                               core->groups_640[i].tiles.GetByteCount());
                    {
                        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
                        IndexedResourcePaletteBank const * source =
                            FRAME_GROUP_RANGE(groups_640, i, palettes)->data;
                        IndexedResourcePaletteRange const * range =
                            FRAME_GROUP_RANGE(groups_640, i, palettes);
                        u32 size = range->GetByteCount();
                        HardwareDmaQueue * target = queue;
                        DmaTransferDescriptor transfer;
                        target->PushBack(
                            *SetAnimalCareFrameTransfer(&transfer, source, OBJ_PLTT_BANKS[10], size));
                    }
                }
                {
                    HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
                    HardwareSpriteOamRecord const * sprites =
                        FRAME_GROUP_RANGE(groups_640, i, sprites)->data;
                    IndexedResourceSpriteRange const * range =
                        FRAME_GROUP_RANGE(groups_640, i, sprites);
                    u16 count = range->Count();
                    DrawIndexedResourceSprites(buffer, sprites, count, parameters[i].value);
                }
            }
        }
    }

    core->sprite_528_parameters.value->x = core->feed_cursor_x;
    SUBMIT_ANIMAL_CARE_SPRITES(core->sprite_528_group.sprites, core->sprite_528_parameters.value);
    for (i = 0; i < 5; ++i) {
        (core->parameters_6E0 + i)->value->y = core->chicken_y[i];
        SUBMIT_ANIMAL_CARE_SPRITES(core->sprite_528_group.sprites, (core->parameters_6E0 + i)->value);
    }

    for (i = 0; i < 5; ++i) {
        if (core->feed_states[i] == ANIMAL_CARE_FEED_HIDDEN)
            continue;
        ResolveIndexedResourceHandle(FRAME_SLOT(handles_550, i)->value,
                                     GetAnimalCareFeedResourceIndex(core, i));
        if (UpdateIndexedResourceHandle(FRAME_SLOT(handles_550, i)->value).flags.group_changed) {
            // Reuse r5 for the group offset and the tile range across both calls.
            register u8 * fields asm("r5") = reinterpret_cast<u8 *>(
                i * sizeof(IndexedResourceGroupResult) + reinterpret_cast<uptr>(core));
            IndexedResourceGroupResult * group = reinterpret_cast<IndexedResourceGroupResult *>(
                fields + offsetof(HarvestSpriteAnimalCareCore, groups_578));
            *group = FRAME_SLOT(handles_550, i)->Get()->GetGroupData();
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);

            fields += offsetof(HarvestSpriteAnimalCareCore, groups_578)
                      + offsetof(IndexedResourceGroupResult, tiles);
            IndexedResourceTileRange * range = reinterpret_cast<IndexedResourceTileRange *>(fields);
            IndexedResourceTileUnit const * data = range->data;
            u32 offset = i * 4 + core->tiles.unk_30.GetTileIndex();
            UploadAnimalCareFrameTiles(queue, data, offset, range->GetByteCount());
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
                IndexedResourcePaletteBank const * source =
                    FRAME_GROUP_RANGE(groups_578, i, palettes)->data;
                IndexedResourcePaletteRange const * range = FRAME_GROUP_RANGE(groups_578, i, palettes);
                u32 size = range->GetByteCount();
                HardwareDmaQueue * target = queue;
                DmaTransferDescriptor transfer;
                target->PushBack(
                    *SetAnimalCareFrameTransfer(&transfer, source, OBJ_PLTT_BANKS[9], size));
            }
        }
        {
            // Keep the output buffer in r6 while r5 serves the count lookup.
            register HardwareSpriteBufferState * buffer asm("r6") =
                GetHardwareSpriteBuffer(&core->state);
            HardwareSpriteOamRecord const * sprites = FRAME_GROUP_RANGE(groups_578, i, sprites)->data;
            register IndexedResourceSpriteRange const * range asm("r5") =
                FRAME_GROUP_RANGE(groups_578, i, sprites);
            asm("" : : "l"(range));
            u16 count = range->Count();
            DrawIndexedResourceSprites(buffer, sprites, count, FRAME_SLOT(parameters_564, i)->value);
        }
    }

    // Retain the register weighting of the final sprite submission.
    THUMB_REGISTER_SCOPE(3, if (core->show_result_sprite) {
        SUBMIT_ANIMAL_CARE_SPRITES(core->sprite_7E4_group.sprites, core->sprite_7E4_parameters.value);
    });
}

#undef FRAME_GROUP_RANGE
#undef FRAME_SLOT
#undef FRAME_ELEMENT
#undef SUBMIT_ANIMAL_CARE_SPRITES

u32 const gAnimalCareInitialSpriteXPositions[5] = {
    72, 96, 120, 144, 168,
};
AnimalCareSpritePosition const gAnimalCareInitialFeedPositions[5] = {
    {  72, 94 },
    {  96, 94 },
    { 120, 94 },
    { 144, 94 },
    { 168, 94 },
};



extern "C" void UpdateAnimalCareCountdown(HarvestSpriteAnimalCareCore * core, i32 frame)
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
            core->music_player_0.SetTempo(256);
            core->music_player_2.Start(AUDIO_SFX_MINIGAME_TIME_UP);
        }
    }
}

extern "C" void PauseAnimalCareAnimations(HarvestSpriteAnimalCareCore * core)
{
    core->sprite_500_handle.value->SetScrollDelta(0);
    for (i32 i = 0; i < 5; ++i) {
        core->handles_618[i].Get()->SetScrollDelta(0);
        core->handles_6F4[i].Get()->SetScrollDelta(0);
    }
}

extern "C" void ResumeAnimalCareAnimations(HarvestSpriteAnimalCareCore * core)
{
    core->sprite_500_handle.value->SetScrollDelta(0x100);
    for (i32 i = 0; i < 5; ++i) {
        core->handles_618[i].Get()->SetScrollDelta(0x100);
        core->handles_6F4[i].Get()->SetScrollDelta(0x100);
    }
}

void HarvestSpriteAnimalCareCore::ConfigureDifficulty()
{
    HarvestSpriteInstructionPortraitOrder order = gAnimalCareInstructionPortraitOrder;
    instruction_portrait_index = order.by_sprite_variant[sprite_variant];
    if (experience <= 2)
        target_score = 10;
    else if (experience >= 3 && experience <= 5)
        target_score = 15;
    else if (experience >= 6 && experience <= 8)
        target_score = 20;
    else if (experience >= 9 && experience <= 10)
        target_score = 30;
    else if (experience >= 11 && experience <= 13)
        target_score = 35;
    else if (experience >= 14 && experience <= 16)
        target_score = 45;
    else if (experience >= 17 && experience <= 19)
        target_score = 55;
    else
        target_score = 60;
}

void HarvestSpriteAnimalCareCore::ResetState()
{
    selection_index = 0;
    for (i32 i = 0; i < 5; ++i) {
        chicken_phases[i] = ANIMAL_CARE_CHICKEN_IDLE;
        feed_states[i] = ANIMAL_CARE_FEED_IDLE;
        timers[i] = 0;
        chicken_y[i] = 112;
        chicken_phase_frames[i] = 0;
        needs_wait_interval[i] = true;
        chicken_reentry_frames[i] = 0;
        counters[i] = 0;
        chicken_graphics_dirty[i] = 1;
        phase_flags[i] = 1;
        feed_count_pending[i] = 1;
    }
    feed_cursor_x = 120;
    seconds_remaining = 60;
    feed_action_frames = 0;
    feeds_counted = 0;
    feeding_mistakes = 0;
    feed_slot_index = 2;
    phase = 0;
    animations_paused = 0;
    result_phase = 0;
    feed_action_ready = 1;
    animation_dirty = 1;
    show_score_summary = 0;
    show_result_sprite = 0;
    succeeded = 0;
}

extern "C" u16 GetAnimalCareInstructionPortrait(HarvestSpriteAnimalCareCore const *);
extern "C" void UpdateAnimalCareFeedSlotIndex(HarvestSpriteAnimalCareCore *);

// Preserve the zero register used for the idle state across the slot lookup.
static inline u32 MoveTutorialFeedCursor(u8 * cursor, u32 next)
{
    u32 zero = (reinterpret_cast<uptr>(cursor) >> 16) >> 16;
    *cursor = next;
    return zero;
}

void HarvestSpriteAnimalCareCore::RunInstructions()
{
    enum Lesson {
        OfferExplanation,
        OpenIntroduction,
        Introduction,
        FeedingExample,
        MissedFeeds,
        TimedFeeds,
        AskToRepeat,
        OpenStartMessage,
        StartMessage,
    };

    i32 lesson = OfferExplanation;
    i32 message_pauses = 0;
    i32 frame = 0;
    i32 wait_frames[5];
    i32 counters[5];
    u8 fed[5];
    i32 hunger_delays[5];
    i32 feeding_order[5];
    i32 slot;

    for (slot = 0; slot < 5; ++slot) {
        counters[slot] = 0;
        fed[slot] = 0;
    }

    i32 all_outside = 0;
    i32 feeding_pause = 0;
    memcpy(hunger_delays, gUnk_080B0BB8FirstValues, sizeof(hunger_delays));
    memcpy(feeding_order, gUnk_080B0BB8SecondValues, sizeof(feeding_order));
    i32 order_index = 0;
    i32 feeding_shown = 0;
    i32 show_missed_feeds = 0;
    i32 show_timed_feeds = 0;
    i32 first_finished = 0;
    i32 second_finished = 0;

    {
        // Stage DISPCNT through a halfword before publishing it to the display shadow.
        u16 * control = &GetHardwareDisplayState(&state)->registers.control.dispcnt;
        u16 display_flags;
        u16 * flags = &display_flags;
        *control = *flags =
            DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON;
    }
    {
        UiStateOwner * window = ui_state.Get();
        HardwareInputState * input = &GetHardwareCoreState(&state)->input;
        HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&state);
        HardwareDisplayState * display = GetHardwareDisplayState(&state);
        HardwareLinkedList * commands = GetHardwareCommandList(&state);
        HardwareInterruptList * interrupts = GetHardwareInterruptList(&state);
        HardwareMusicPlayerSlot * music = &music_player_1;
        window->Update(input, sprites, display, commands, interrupts, music);
    }
    UiStateOwner * portrait_window = ui_state.Get();
    u16 portrait = GetAnimalCareInstructionPortrait(this);
    portrait_window->ShowPortrait(portrait);

    while (phase == 0) {
        UpdateHardwareFrame(this);
        UpdateHardwareInput(&state);
        i32 previous_state = ui_state.Get()->GetState();
        u32 window_state;
        {
            UiStateOwner * window = ui_state.Get();
            HardwareInputState * input = &GetHardwareCoreState(&state)->input;
            HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&state);
            HardwareDisplayState * display = GetHardwareDisplayState(&state);
            HardwareLinkedList * commands = GetHardwareCommandList(&state);
            HardwareInterruptList * interrupts = GetHardwareInterruptList(&state);
            HardwareMusicPlayerSlot * music = &music_player_1;
            window_state = window->Update(input, sprites, display, commands, interrupts, music);
        }

        switch (window_state) {
        case 0:
            if (lesson == StartMessage)
                phase = 1;
            else if (lesson == MissedFeeds) {
                show_missed_feeds = 1;
                if (first_finished) {
                    OpenUiWindow(ui_state.Get());
                    lesson = TimedFeeds;
                    frame = 0;
                    for (slot = 0; slot < 5; ++slot) {
                        chicken_phases[slot] = ANIMAL_CARE_CHICKEN_WAITING;
                        chicken_graphics_dirty[slot] = 1;
                    }
                }
            } else if (lesson == TimedFeeds) {
                show_timed_feeds = 1;
                if (second_finished) {
                    ResetState();
                    OpenUiWindow(ui_state.Get());
                    lesson = AskToRepeat;
                    frame = 0;
                    HardwareBlendObject * fade = blend.object;
                    if (!blend.IsQueued()) {
                        {
                            u32 step = 0x889;
                            HardwareBlendController * controller = &fade->blend;
                            controller->End(step, 1, true);
                        }
                        GetHardwareCommandList(&state)->Append(blend.object);
                    }
                    while (blend.IsQueued()) {
                        UpdateHardwareFrame(this);
                        DrawAnimalCareMinigameFrame(this);
                    }
                    {
                        HardwareBlendObject * fade = blend.object;
                        u32 step = 0x889;
                        fade->blend.Begin(step, 1, true);
                    }
                    GetHardwareCommandList(&state)->Append(blend.object);
                }
            } else {
                OpenUiWindow(ui_state.Get());
                if (lesson != OfferExplanation && lesson != AskToRepeat) {
                    ++lesson;
                    frame = 0;
                    if (lesson != Introduction && lesson != StartMessage) {
                        for (slot = 0; slot < 5; ++slot) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_WAITING;
                            chicken_graphics_dirty[slot] = 1;
                        }
                    }
                }
                if (lesson == MissedFeeds) {
                    {
                        u32 variation = 60;
                        i32 * delay = wait_frames;
                        for (slot = 4; slot >= 0; --slot)
                            *delay++ = ((variation * static_cast<u16>(rand())) >> 16) + 120;
                    }
                    {
                        AnimalCareFeedState idle = ANIMAL_CARE_FEED_IDLE;
                        for (slot = 4; slot >= 0; --slot)
                            feed_states[slot] = idle;
                    }
                    slot = 5;
                    selection_index = 0;
                    animation_dirty = 1;
                    chicken_y[2] = 0x70;
                    timers[2] = 0;
                    feed_states[2] = ANIMAL_CARE_FEED_IDLE;
                }
            }
            break;
        case 3:
            switch (previous_state) {
            default:
                CloseUiWindow(ui_state.Get());
                break;
            case 1:
                switch (lesson) {
                case OfferExplanation:
                    SetUiWindowPromptChoices(
                        ui_state.Get(), gText_HarvestSpriteMiniGame_AnimalHusbandry_ExplanationQuestion,
                        gText_HarvestSpriteMiniGame_AnimalHusbandry_Yes,
                        gText_HarvestSpriteMiniGame_AnimalHusbandry_No, 0, 0, 0);
                    break;
                case Introduction:
                    SetUiWindowText(ui_state.Get(),
                                    gText_HarvestSpriteMiniGame_AnimalHusbandry_Introduction);
                    break;
                case FeedingExample:
                    SetUiWindowText(ui_state.Get(),
                                    gText_HarvestSpriteMiniGame_AnimalHusbandry_FeedingInstructions);
                    break;
                case MissedFeeds:
                    SetUiWindowText(
                        ui_state.Get(),
                        gText_HarvestSpriteMiniGame_AnimalHusbandry_ChickenBehaviorInstructions);
                    break;
                case TimedFeeds:
                    SetUiWindowText(ui_state.Get(),
                                    gText_HarvestSpriteMiniGame_AnimalHusbandry_WatchInstructions);
                    break;
                case AskToRepeat:
                    SetUiWindowPromptChoices(
                        ui_state.Get(), gText_HarvestSpriteMiniGame_AnimalHusbandry_UnderstandQuestion,
                        gText_HarvestSpriteMiniGame_AnimalHusbandry_UnderstandYes,
                        gText_HarvestSpriteMiniGame_AnimalHusbandry_UnderstandAgain, 0, 0, 0);
                    break;
                case StartMessage:
                    SetUiWindowText(ui_state.Get(), gText_HarvestSpriteMiniGame_AnimalHusbandry_Start);
                    break;
                }
                break;
            case 6:
                switch (ui_state.Get()->GetChoiceResult()) {
                case 1:
                    if (lesson == OfferExplanation)
                        lesson = OpenIntroduction;
                    else if (lesson == AskToRepeat)
                        lesson = OpenStartMessage;
                    break;
                case 2:
                    if (lesson == OfferExplanation)
                        lesson = OpenStartMessage;
                    else if (lesson == AskToRepeat) {
                        lesson = OpenIntroduction;
                        message_pauses = 0;
                        frame = 0;
                        for (slot = 0; slot < 5; ++slot) {
                            counters[slot] = 0;
                            fed[slot] = 0;
                        }
                        all_outside = 0;
                        feeding_pause = 0;
                        order_index = 0;
                        show_missed_feeds = 0;
                        show_timed_feeds = 0;
                        first_finished = 0;
                        second_finished = 0;
                        feeding_shown = 0;
                    }
                    break;
                }
                break;
            case 4:
            case 5:
                break;
            }
            break;
        case 4:
            if (lesson == FeedingExample && previous_state == 5) {
                ++message_pauses;
                if (!feeding_shown && message_pauses == 2)
                    ui_state.Get()->DisableResume();
            }
            break;
        case 5:
        case 6:
            break;
        }

        // Advance the example in lockstep with the instruction window.
        switch (lesson) {
        case OfferExplanation:
            break;
        case FeedingExample: {
            // The completed scan leaves slot at five. The indexed byte then belongs to phase_flags[0].
            if (frame == 0) {
                selection_index = 3;
                animation_dirty = 1;
                chicken_phases[2] = ANIMAL_CARE_CHICKEN_WAITING;
                chicken_graphics_dirty[2] = 1;
                music_player_2.Start(AUDIO_SFX_THROW_ITEM);
            } else if (frame == 30) {
                timers[2] = 1;
                phase_flags[2] = 1;
                music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
            }

            else if (frame == 60) {
                timers[2] = 0;
                selection_index = 0;
                animation_dirty = 1;
                chicken_phases[2] = ANIMAL_CARE_CHICKEN_WAITING;
                {
                    u8 * flags = reinterpret_cast<u8 *>(this)
                                 + offsetof(HarvestSpriteAnimalCareCore, chicken_graphics_dirty);
                    flags[slot] = 1;
                }
            } else if (frame == 90) {
                feed_states[2] = ANIMAL_CARE_FEED_REQUESTED;
                selection_index = 3;
                animation_dirty = 1;
                chicken_phases[2] = ANIMAL_CARE_CHICKEN_HUNGRY;
                {
                    u8 * flags = reinterpret_cast<u8 *>(this)
                                 + offsetof(HarvestSpriteAnimalCareCore, chicken_graphics_dirty);
                    flags[slot] = 1;
                }
                music_player_2.Start(AUDIO_SFX_THROW_ITEM);
            } else if (frame == 120) {
                feed_states[2] = ANIMAL_CARE_FEED_IDLE;
                timers[2] = 2;
                phase_flags[2] = 1;
                selection_index = 0;
                animation_dirty = 1;
                chicken_phases[2] = ANIMAL_CARE_CHICKEN_WAITING;
                {
                    u8 * flags = reinterpret_cast<u8 *>(this)
                                 + offsetof(HarvestSpriteAnimalCareCore, chicken_graphics_dirty);
                    flags[slot] = 1;
                }
                music_player_4.Start(AUDIO_SFX_STAR_SPARKLE);
            } else if (frame == 150) {
                timers[2] = 0;
            } else if (frame == 180) {
                chicken_phases[2] = ANIMAL_CARE_CHICKEN_HUNGRY;
                {
                    u8 * flags = reinterpret_cast<u8 *>(this)
                                 + offsetof(HarvestSpriteAnimalCareCore, chicken_graphics_dirty);
                    flags += slot;
                    AnimalCareFeedState request = ANIMAL_CARE_FEED_REQUESTED;
                    *flags = request;
                    feed_states[2] = request;
                }
            } else if (frame == 210) {
                feed_states[2] = ANIMAL_CARE_FEED_HIDDEN;
                chicken_phases[2] = ANIMAL_CARE_CHICKEN_LEAVING;
                chicken_graphics_dirty[2] = 1;
                music_player_2.Start(AUDIO_SEQUENCE_166);
            } else if (frame == 240) {
                selection_index = 3;
                {
                    u8 * next = &animation_dirty;
                    AnimalCareFeedState cleared = ANIMAL_CARE_FEED_IDLE;
                    u32 value = 1;
                    *next = value;
                    feed_states[2] = cleared;
                }
                chicken_phases[2] = ANIMAL_CARE_CHICKEN_ENTERING;
                chicken_graphics_dirty[2] = 1;
                music_player_2.Start(AUDIO_SFX_THROW_ITEM);
            } else if (frame == 270) {
                selection_index = 0;
                animation_dirty = 1;
                chicken_phases[2] = ANIMAL_CARE_CHICKEN_WAITING;
                chicken_graphics_dirty[2] = 1;
                timers[2] = 2;
                phase_flags[2] = 1;
                music_player_4.Start(AUDIO_SFX_STAR_SPARKLE);
            } else if (frame == 300) {
                timers[2] = 0;
                ui_state.Get()->EnableResume();
                frame = -1;
                feeding_shown = 1;
            }
            // Keep the original word-sized comparisons for the chicken phases.
            if (static_cast<i32>(chicken_phases[2]) == ANIMAL_CARE_CHICKEN_LEAVING)
                ++chicken_y[2];
            else if (static_cast<i32>(chicken_phases[2]) == ANIMAL_CARE_CHICKEN_ENTERING)
                --chicken_y[2];
            ++frame;
        } break;

        // In the first example, wait for all five chickens before moving the cursor.
        case MissedFeeds:
            if (show_missed_feeds) {
                for (slot = 0; slot < 5; ++slot) {
                    switch (chicken_phases[slot]) {
                    case ANIMAL_CARE_CHICKEN_WAITING:
                        if (++counters[slot] == (wait_frames[slot] >> 1)) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_HUNGRY;
                            chicken_graphics_dirty[slot] = 1;
                            counters[slot] = 0;
                            feed_states[slot] = ANIMAL_CARE_FEED_REQUESTED;
                        }
                        break;
                    case ANIMAL_CARE_CHICKEN_HUNGRY:
                        if (++counters[slot] == (wait_frames[slot] >> 1)) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_LEAVING;
                            chicken_graphics_dirty[slot] = 1;
                            counters[slot] = 0;
                            feed_states[slot] = ANIMAL_CARE_FEED_HIDDEN;
                            music_player_2.Start(AUDIO_SEQUENCE_166);
                        }
                        break;
                    case ANIMAL_CARE_CHICKEN_OUTSIDE:
                        if (fed[slot] && ++counters[slot] == 120) {
                            counters[slot] = 0;
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_ENTERING;
                            chicken_graphics_dirty[slot] = 1;
                        }
                        break;
                    case ANIMAL_CARE_CHICKEN_ENTERING:
                        if (--chicken_y[slot] == 0x70) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_IDLE;
                            chicken_graphics_dirty[slot] = 1;
                            timers[slot] = 2;
                            phase_flags[slot] = 1;
                            music_player_4.Start(AUDIO_SFX_STAR_SPARKLE);
                        }
                        break;
                    case ANIMAL_CARE_CHICKEN_LEAVING:
                        if (++chicken_y[slot] == 0xA8) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_OUTSIDE;
                            chicken_graphics_dirty[slot] = 1;
                            timers[slot] = 1;
                            phase_flags[slot] = 1;
                            music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
                        }
                        break;
                    }
                }
                if (!all_outside) {
                    for (slot = 0;
                         slot < 5
                         && static_cast<i32>(chicken_phases[slot]) == ANIMAL_CARE_CHICKEN_OUTSIDE;
                         ++slot) {
                    }
                    if (slot == 5) {
                        all_outside = 1;
                        selection_index = 1;
                        animation_dirty = 1;
                    }
                } else {
                    i32 action = selection_index;
                    switch (action) {
                    case 0:
                        break;
                    case 1: {
                        u32 idle = MoveTutorialFeedCursor(&feed_cursor_x, feed_cursor_x - 2);
                        UpdateAnimalCareFeedSlotIndex(this);
                        if (feed_slot_index == 0) {
                            selection_index = 3;
                            animation_dirty = action;
                            feed_states[0] = static_cast<AnimalCareFeedState>(idle);
                            fed[0] = action;
                            music_player_2.Start(AUDIO_SFX_THROW_ITEM);
                        } else if (feed_slot_index == 2) {
                            selection_index = idle;
                            animation_dirty = action;
                        }
                        break;
                    }
                    case 2: {
                        u32 idle = MoveTutorialFeedCursor(&feed_cursor_x, feed_cursor_x + 2);
                        UpdateAnimalCareFeedSlotIndex(this);
                        if (feed_slot_index != 0 && feed_slot_index != 5) {
                            selection_index = 3;
                            animation_dirty = 1;
                            i32 target = feed_slot_index;
                            feed_states[target] = static_cast<AnimalCareFeedState>(idle);
                            fed[target] = 1;
                            music_player_2.Start(AUDIO_SFX_THROW_ITEM);
                        }
                        break;
                    }
                    case 3:
                        if (++feeding_pause > 30) {
                            if (feed_slot_index != 4)
                                selection_index = 2;
                            else
                                selection_index = 1;
                            animation_dirty = 1;
                            feeding_pause = 0;
                        }
                        break;
                    }
                }
                first_finished = 1;
                for (slot = 0; slot < 5; ++slot) {
                    if (static_cast<i32>(chicken_phases[slot]) != ANIMAL_CARE_CHICKEN_IDLE) {
                        first_finished = 0;
                        break;
                    }
                }
            }
            break;

        // In the second example, feed each chicken in the scheduled order.
        case TimedFeeds:
            if (show_timed_feeds) {
                if (frame == 0) {
                    frame = 1;
                    wait_frames[0] = 120;
                    wait_frames[1] = 210;
                    wait_frames[2] = 180;
                    wait_frames[3] = 210;
                    wait_frames[4] = 60;
                    feed_slot_index = 4;
                    {
                        u8 * next = &feed_cursor_x;
                        i32 idle = 0;
                        u8 x = 0xA8;
                        *next = x;
                        selection_index = idle;
                    }
                    animation_dirty = 1;
                    feeding_pause = 0;
                    {
                        // The signed comparison includes the first byte. The folded zero keeps
                        // the end address separate from the loop cursor in Thumb code.
                        i32 start = reinterpret_cast<i32>(fed);
                        i32 address = start + 4 + ((reinterpret_cast<uptr>(this) >> 16) >> 16);
                        do
                            *reinterpret_cast<u8 *>(address) = 0;
                        while (--address >= start);
                    }
                }
                for (slot = 0; slot < 5; ++slot) {
                    switch (chicken_phases[slot]) {
                    case ANIMAL_CARE_CHICKEN_WAITING:
                        if (++counters[slot] == wait_frames[slot]) {
                            counters[slot] = 0;
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_HUNGRY;
                            chicken_graphics_dirty[slot] = 1;
                            feed_states[slot] = ANIMAL_CARE_FEED_REQUESTED;
                        }
                        break;
                    case ANIMAL_CARE_CHICKEN_HUNGRY:
                        if (++counters[slot] == hunger_delays[slot]) {
                            counters[slot] = 0;
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_LEAVING;
                            chicken_graphics_dirty[slot] = 1;
                            feed_states[slot] = ANIMAL_CARE_FEED_HIDDEN;
                            music_player_2.Start(AUDIO_SEQUENCE_166);
                        }
                        if (fed[slot]) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_IDLE;
                            chicken_graphics_dirty[slot] = 1;
                            timers[slot] = 2;
                            phase_flags[slot] = 1;
                            music_player_4.Start(AUDIO_SFX_STAR_SPARKLE);
                        }
                        break;
                    case ANIMAL_CARE_CHICKEN_LEAVING:
                        if (++chicken_y[slot] == 0xA8) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_OUTSIDE;
                            chicken_graphics_dirty[slot] = 1;
                            timers[slot] = 1;
                            phase_flags[slot] = 1;
                            music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
                        }
                        if (fed[slot]) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_ENTERING;
                            chicken_graphics_dirty[slot] = 1;
                        }
                        break;
                    case ANIMAL_CARE_CHICKEN_ENTERING:
                        if (--chicken_y[slot] == 0x70) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_IDLE;
                            chicken_graphics_dirty[slot] = 1;
                            timers[slot] = 2;
                            phase_flags[slot] = 1;
                            music_player_4.Start(AUDIO_SFX_STAR_SPARKLE);
                        }
                        break;
                    case ANIMAL_CARE_CHICKEN_OUTSIDE:
                        if (fed[slot]) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_ENTERING;
                            chicken_graphics_dirty[slot] = 1;
                        }
                        break;
                    }
                }

                // Keep the action field in memory until the second demonstration starts its move.
                asm("" : : "m"(selection_index));
                i32 action = selection_index;
                switch (action) {
                case 0: {
                    i32 target = feeding_order[order_index];
                    if (static_cast<i32>(chicken_phases[target]) > ANIMAL_CARE_CHICKEN_WAITING) {
                        selection_index = 3;
                        animation_dirty = 1;
                        fed[target] = 1;
                        feed_states[feeding_order[order_index]] = ANIMAL_CARE_FEED_IDLE;
                        music_player_2.Start(AUDIO_SFX_THROW_ITEM);
                    }
                    break;
                }
                case 1: {
                    u32 idle = MoveTutorialFeedCursor(&feed_cursor_x, feed_cursor_x - 2);
                    UpdateAnimalCareFeedSlotIndex(this);
                    if (feed_slot_index == feeding_order[order_index]) {
                        selection_index = idle;
                        animation_dirty = action;
                    }
                    break;
                }
                case 2: {
                    u32 idle = MoveTutorialFeedCursor(&feed_cursor_x, feed_cursor_x + 2);
                    UpdateAnimalCareFeedSlotIndex(this);
                    if (feed_slot_index == feeding_order[order_index]) {
                        selection_index = idle;
                        animation_dirty = 1;
                    }
                    break;
                }
                case 3:
                    if (++feeding_pause == 30) {
                        feeding_pause = 0;
                        if (order_index == 0 || order_index == 2)
                            selection_index = 1;
                        else if (order_index == 1 || order_index == 3)
                            selection_index = 2;
                        animation_dirty = 1;
                        ++order_index;
                    }
                    break;
                }
                second_finished = 1;
                for (slot = 0; slot < 5; ++slot) {
                    if (static_cast<i32>(chicken_phases[slot]) != ANIMAL_CARE_CHICKEN_IDLE) {
                        second_finished = 0;
                        break;
                    }
                }
            }
            break;
        }
        AdvanceAnimalCareSlotCounters(this);
        DrawAnimalCareMinigameFrame(this);
    }
}

extern "C" void ShowAnimalCareMinigameTargetScore(HarvestSpriteAnimalCareCore * core)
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
        LeadBytes = 14, LeadCapacity = 16,
        SuffixBytes = 10, SuffixCapacity = 12,
    };
#elif defined(REGION_DE)
    enum {
        DigitCapacity = 4,
        PrefixBytes = 6, PrefixCapacity = 8,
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
    register char const * prefix asm("r4") = gText_HarvestSpriteMiniGame_AnimalHusbandry_ScorePrefix;
    memcpy(prefix_copy_buffer, prefix, PrefixBytes);
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    register char * lead_copy_buffer asm("r0") = prompt.lead_copy;
    asm("" : "+l"(lead_copy_buffer));
    register char const * lead asm("r6") = gText_HarvestSpriteMiniGame_AnimalHusbandry_ScoreResultPrefix;
    memcpy(lead_copy_buffer, lead, LeadBytes);
#endif
    register char * suffix_copy_buffer asm("r0") = prompt.suffix_copy;
    asm("" : "+l"(suffix_copy_buffer));
#if defined(REGION_JP)
    register char const * suffix asm("r6") = gText_HarvestSpriteMiniGame_AnimalHusbandry_ScoreResultSuffix;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    register char const * suffix asm("r8") = gText_HarvestSpriteMiniGame_AnimalHusbandry_ScoreResultSuffix;
#endif
    memcpy(suffix_copy_buffer, suffix, SuffixBytes);

    // Keep the concatenation pointer separate from the later window argument.
    char * message = prompt.message;
    asm("" : "+l"(message));
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    typedef u16 PrefixTail;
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
        register u32 owner_offset asm("r0") = offsetof(HarvestSpriteAnimalCareCore, ui_state);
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

    // Start with the same draw and phase check used after each update.
    u32 phase;
    goto draw_frame;
    do {
        {
            UpdateHardwareFrame(core);
            UpdateHardwareInput(&core->state);
            // Keep the owner slot across GetState and the window update.
            register u32 owner_offset asm("r0") = offsetof(HarvestSpriteAnimalCareCore, ui_state);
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
                    register u32 owner_offset asm("r3") = offsetof(HarvestSpriteAnimalCareCore, ui_state);
                    register GameSceneTalkWindowOwner * owner asm("r4");
                    asm("add %0, %1, %2" : "=l"(owner) : "l"(core), "l"(owner_offset));
                    SetUiWindowText(owner->Get(), prompt.message);
                    owner->Get()->DisableResume();
                    // Store the cleared pending flag from the return register.
                    register i32 shown asm("r0") = 0;
                    asm("" : "+l"(shown));
                    prompt.score_pending = shown;
                }
                // Fall through to the timeout while the window is active.
            case 1:
            case 2:
            case 4:
            case 5:
            case 6: {
                // Use the original stack load, increment, and store for the frame counter.
                register i32 frame asm("r1");
                asm("ldr %0, %1\n\tadd %0, #1\n\tstr %0, %1"
                    : "=&l"(frame), "+m"(prompt.elapsed_frames) : : "cc");
                if (frame > 120) {
                    // Reload the owner slot for both timeout calls.
                    register u32 owner_offset asm("r2") = offsetof(HarvestSpriteAnimalCareCore, ui_state);
                    register GameSceneTalkWindowOwner * owner asm("r4");
                    asm("add %0, %1, %2" : "=l"(owner) : "l"(core), "l"(owner_offset));
                    owner->Get()->EnableResume();
                    CloseUiWindow(owner->Get());
                }
                break;
            }
            }
        }
draw_frame:
        DrawAnimalCareMinigameFrame(core);
        {
            register u32 phase_offset asm("r3") = offsetof(HarvestSpriteAnimalCareCore, phase);
            register u32 current_phase asm("r0");
            asm("add %0, %1, %2\n\tldr %0, [%0]"
                : "=l"(current_phase) : "l"(core), "l"(phase_offset) : "memory", "cc");
            phase = current_phase;
        }
    } while (phase == 1);
}

void HarvestSpriteAnimalCareCore::WaitForStart()
{
    i32 frames = 0;
    GetHardwareDisplayState(&this->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON);
    DrawAnimalCareMinigameFrame(this);
    music_player_2.Start(AUDIO_SFX_MINIGAME_TIME_UP);
    while (phase == 2) {
        UpdateHardwareFrame(this);
        DrawAnimalCareMinigameFrame(this);
        if (++frames > 120)
            phase = 3;
    }
}

extern "C" void RunAnimalCareMinigameRound(HarvestSpriteAnimalCareCore * core)
{
    enum {
        Playing = 3,
        Running = 0,
        Paused = 1,
        FramesPerSecond = 60,
        RoundIndicatorPalette = 3,
        PlaybackDelta = 256,
    };
    i32 frame = 0;
    for (i32 i = 0; i < static_cast<i32>(ARRAY_COUNT(core->chicken_phases)); ++i) {
        core->chicken_phases[i] = ANIMAL_CARE_CHICKEN_WAITING;
        core->chicken_graphics_dirty[i] = 1;
    }
    IndexedResourceHandle * handle = new IndexedResourceHandle(
        core->pause_banner_archive.value, 0, PlaybackDelta);
    if (handle != core->sprite_4B0_handle.value)
        delete core->sprite_4B0_handle.value;
    core->sprite_4B0_handle.value = handle;
    ResolveIndexedResourceHandle(handle, 0);
    core->sprite_4B0_group = core->sprite_4B0_handle.value->GetGroupData();
    DmaTransferDescriptor transfer;
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourceTileRange const & range = core->sprite_4B0_group.tiles;
        IndexedResourceTileUnit const * data = range.GetData();
        u32 tile = core->tiles.unk_08.GetTileIndex();
        u32 length = range.GetByteCount();
        HardwareDmaQueue & destination = *queue;
        transfer.SetCopy(data, OBJ_VRAM_TILES[tile], length);
        destination.PushBack(transfer);
    }
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourcePaletteRange const & range = core->sprite_4B0_group.palettes;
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

    DrawAnimalCareMinigameFrame(core);

    while (core->phase == Playing) {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        switch (core->animations_paused) {
        case Running:
            UpdateAnimalCareInput(core);
            UpdateAnimalCareChickenStates(core);
            AdvanceAnimalCareSlotCounters(core);
            ++frame;
            UpdateAnimalCareCountdown(core, frame);
            if (frame == FramesPerSecond)
                frame = 0;
            break;
        case Paused:
            if (GetHardwarePressedKeys(&core->state) & START_BUTTON)
                ToggleAnimalCareAnimationPause(core);
            break;
        }
        DrawAnimalCareMinigameFrame(core);
    }
}

static inline void SetResultsDisplay(HarvestSpriteAnimalCareCore * core)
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

static inline void ClearResultsDialog(GameSceneTalkWindowOwner & window)
{
    UiStateOwner * old = window.Get();
    UiStateOwner * empty = nullptr;
    if (old != empty) {
        // Keep the owner check separate from the destructor null check.
        asm("" : "+r"(old));
        delete old;
    }
    window.value = empty;
}

static inline void CreateResultsDialog(HarvestSpriteAnimalCareCore * core)
{
    void * memory = ::operator new(sizeof(UiStateOwner));
    ResultWindowResources resources;
    core->ui_state = new (InPlace, memory) UiStateOwner(0, 24, 0, 0, resources.tiles, resources.palettes);
}

// Empty barriers around setup and submission preserve the Thumb spill order across the nine DMA copies.
struct ResultTileTransfer : DmaTransferDescriptor {
    ResultTileTransfer(void const * source, void * destination, u32 bytes)
    {
        SetCopy(source, destination, bytes);
        asm("");
    }
};

static inline void QueueResultTransfer(HardwareDmaQueue * queue, ResultTileTransfer const & transfer)
{
    DmaTransferDescriptor const * element = &transfer;
    asm("");
    queue->Append<true>(*element);
    asm("");
}

struct AnimalCareScoreRows {
    i32 rows[3];
    void Set(u32 index, i32 value)
    {
        rows[index] = value;
    }
};

// Keep both score snapshots as out-of-line copies.
namespace AnimalCareResults
{
extern "C" void * memcpy(void *, void const *, u32);
}

extern "C" void ShowAnimalCareMinigameResults(HarvestSpriteAnimalCareCore * core)
{
    enum {
        NUM_SCORE_ROWS = 3,
        TILES_PER_SCORE_ROW = 8,
        MAX_DISPLAYED_SCORE = 99,
        LEFT_SCORE_SPRITE_TILES = 36,
        RIGHT_SCORE_SPRITE_TILES = 40,
    };

    i32 i = 0;
    core->selection_index = i;
    core->animation_dirty = 1;
    for (; i < static_cast<i32>(ARRAY_COUNT(core->chicken_phases)); ++i) {
        if (static_cast<i32>(core->chicken_phases[i]) != ANIMAL_CARE_CHICKEN_OUTSIDE) {
            core->chicken_phases[i] = ANIMAL_CARE_CHICKEN_IDLE;
            core->chicken_graphics_dirty[i] = 1;
        }
        core->timers[i] = 0;
        core->phase_flags[i] = 1;
    }

    core->feeds_counted -= ARRAY_COUNT(core->chicken_phases);
    core->score = core->feeds_counted - core->feeding_mistakes;
    if (static_cast<i32>(core->score) < 0)
        core->score = 0;
    if (core->feeds_counted > MAX_DISPLAYED_SCORE)
        core->feeds_counted = MAX_DISPLAYED_SCORE;
    if (core->feeding_mistakes > MAX_DISPLAYED_SCORE)
        core->feeding_mistakes = MAX_DISPLAYED_SCORE;
    if (static_cast<i32>(core->score) > MAX_DISPLAYED_SCORE)
        core->score = MAX_DISPLAYED_SCORE;

    i32 final_scores[NUM_SCORE_ROWS];
    i32 snapshot[NUM_SCORE_ROWS];
    {
        AnimalCareScoreRows values;
        values.Set(0, core->feeds_counted);
        values.Set(1, core->feeding_mistakes);
        values.Set(2, core->score);
        AnimalCareResults::memcpy(snapshot, &values, sizeof(snapshot));
    }
    AnimalCareResults::memcpy(final_scores, snapshot, sizeof(final_scores));
    i32 count_frame = 0;

    SetResultsDisplay(core);
    ClearResultsDialog(core->ui_state);
    CreateResultsDialog(core);
    {
        UiStateOwner * window = core->ui_state.Get();
        HardwareInputState * input = &GetHardwareCoreState(&core->state)->input;
        HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
        HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
        HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
        HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);
        HardwareMusicPlayerSlot * music = &core->music_player_1;
        window->Update(input, sprites, display, commands, interrupts, music);
    }

    // Each score uses a 4 x 2 tile buffer. Form the row address before adding the tile offset.
    char score_text[8];
#if defined(REGION_JP)
    FormatFullWidthDecimal(0, score_text, 0);
#else
    FormatSignedDecimal(0, score_text, 0);
#endif
    for (i = 0; i < NUM_SCORE_ROWS; ++i) {
        {
            {
                u8 * data = reinterpret_cast<u8 *>(i * sizeof(core->result_tiles[0])
                                                   + reinterpret_cast<uptr>(core));
                UiTextTileDimensions size(4, 2);
                u32 dimensions = reinterpret_cast<u32 const &>(size);
                data += offsetof(HarvestSpriteAnimalCareCore, result_tiles[0].tiles);
                Clear2DGfxBuffer(dimensions, data, 0);
            }
            u32 text_color;
            if (i != 1) {
                i32 x = 32 - strlen(score_text) * 8;
                u8 * data = reinterpret_cast<u8 *>(i * sizeof(core->result_tiles[0])
                                                   + reinterpret_cast<uptr>(core));
                text_color = 5;
                UiTextTileDimensions size(4, 2);
                u32 dimensions = reinterpret_cast<u32 const &>(size);
                data += offsetof(HarvestSpriteAnimalCareCore, result_tiles[0].tiles);
                DrawStringTo2DGfxBufferExt(dimensions, data, x, 0, score_text, 0, text_color);
            } else {
                i32 x = 32 - strlen(score_text) * 8;
                u32 warning_color = 7;

                UiTextTileDimensions warning_size(4, 2);
                DrawStringTo2DGfxBufferExt(reinterpret_cast<u32 const &>(warning_size),
                                           core->result_tiles[1].tiles, x, 0, score_text, 0,
                                           warning_color);
            }
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            void const * buffer = core->result_tiles[i].tiles;
            u32 base = core->tiles.unk_48.GetTileIndex();
            u32 tile = i * TILES_PER_SCORE_ROW + base;
            {
                HardwareDmaQueue * target = queue;
                QueueResultTransfer(target, ResultTileTransfer(buffer, OBJ_VRAM_TILES[tile],
                                                               sizeof(core->result_tiles[i].tiles)));
            }
        }
        FillHardwareDma3(0, &core->result_sprites[i], sizeof(core->result_sprites[i]));
        if (i != 2) {
            core->result_sprites[i] = InitializeMosaicSpriteOam(
                120, i * 16 + 109, core->tiles.unk_48.GetTileIndex() + i * TILES_PER_SCORE_ROW, 2, 0,
                ST_OAM_SIZE_2, ST_OAM_H_RECTANGLE);
        } else {
            core->result_sprites[2] = InitializeMosaicSpriteOam(
                184, 141, core->tiles.unk_48.GetTileIndex() + 2 * TILES_PER_SCORE_ROW, 2, 0,
                ST_OAM_SIZE_2, ST_OAM_H_RECTANGLE);
        }
    }

    IndexedResourceHandle * feed_icon = new IndexedResourceHandle(core->feed_archive.value, 0, 256);
    core->sprite_460_handle.Reset(feed_icon);
    IndexedResourceSpriteParameters * feed_parameters = new IndexedResourceSpriteParameters;
    core->sprite_460_parameters.Reset(feed_parameters);
    ResolveIndexedResourceHandle(core->sprite_460_handle.value, 1);
    core->sprite_460_parameters.value->x = 112;
    core->sprite_460_parameters.value->y = 117;
    IndexedResourceSpriteParameters * feed_sprite = core->sprite_460_parameters.value;
    feed_sprite->tile_offset = core->tiles.unk_48.GetTileIndex() + LEFT_SCORE_SPRITE_TILES;
    core->sprite_460_parameters.value->palette_offset = 9;
    core->sprite_460_parameters.value->mosaic = 1;
    core->sprite_460_group = core->sprite_460_handle.Get()->GetGroupData();
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourceTileRange const & tiles = core->sprite_460_group.tiles;
        IndexedResourceTileUnit const * source = tiles.data;
        u32 tile = core->tiles.unk_48.GetTileIndex();
        u32 bytes = tiles.GetByteCount();
        QueueResultTransfer(
            queue, ResultTileTransfer(source, OBJ_VRAM_TILES[tile + LEFT_SCORE_SPRITE_TILES], bytes));
    }
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourcePaletteRange const & palette = core->sprite_460_group.palettes;
        IndexedResourcePaletteBank const * data = palette.data;
        IndexedResourcePaletteBank const * source = data;
        u32 bytes = palette.GetByteCount();
        {
            HardwareDmaQueue * target = queue;
            QueueResultTransfer(target, ResultTileTransfer(source, OBJ_PLTT_BANKS[9], bytes));
        }
    }

    IndexedResourceHandle * mistake_icon =
        new IndexedResourceHandle(core->emotion_bubble_archive.value, 0, 256);
    core->sprite_488_handle.Reset(mistake_icon);
    IndexedResourceSpriteParameters * mistake_parameters = new IndexedResourceSpriteParameters;
    core->sprite_488_parameters.Reset(mistake_parameters);
    ResolveIndexedResourceHandle(core->sprite_488_handle.value, 0);
    core->sprite_488_parameters.value->x = 104;
    core->sprite_488_parameters.value->y = 125;
    IndexedResourceSpriteParameters * mistake_sprite = core->sprite_488_parameters.value;
    mistake_sprite->tile_offset = core->tiles.unk_48.GetTileIndex() + RIGHT_SCORE_SPRITE_TILES;
    core->sprite_488_parameters.value->palette_offset = 11;
    core->sprite_488_parameters.value->mosaic = 1;
    core->sprite_488_group = core->sprite_488_handle.Get()->GetGroupData();
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourceTileRange const & tiles = core->sprite_488_group.tiles;
        IndexedResourceTileUnit const * source = tiles.data;
        u32 tile = core->tiles.unk_48.GetTileIndex();
        u32 bytes = tiles.GetByteCount();
        QueueResultTransfer(
            queue, ResultTileTransfer(source, OBJ_VRAM_TILES[tile + RIGHT_SCORE_SPRITE_TILES], bytes));
    }
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourcePaletteRange const & palette = core->sprite_488_group.palettes;
        IndexedResourcePaletteBank const * data = palette.data;
        IndexedResourcePaletteBank const * source = data;
        u32 bytes = palette.GetByteCount();
        {
            HardwareDmaQueue * target = queue;
            QueueResultTransfer(target, ResultTileTransfer(source, OBJ_PLTT_BANKS[11], bytes));
        }
    }

    if (static_cast<i32>(core->score) < core->target_score) {
        IndexedResourceHandle * reaction =
            new IndexedResourceHandle(core->miss_banner_archive.value, 0, 256);
        core->sprite_7E4_handle.Reset(reaction);
    } else {
        IndexedResourceHandle * reaction =
            new IndexedResourceHandle(core->clear_banner_archive.value, 0, 256);
        core->sprite_7E4_handle.Reset(reaction);
        core->succeeded = true;
    }
    IndexedResourceSpriteParameters * reaction_parameters = new IndexedResourceSpriteParameters;
    core->sprite_7E4_parameters.Reset(reaction_parameters);
    ResolveIndexedResourceHandle(core->sprite_7E4_handle.value, 0);
    core->sprite_7E4_parameters.value->x = 64;
    core->sprite_7E4_parameters.value->y = 64;
    IndexedResourceSpriteParameters * reaction_sprite = core->sprite_7E4_parameters.value;
    reaction_sprite->tile_offset = core->tiles.unk_50.GetTileIndex();
    core->sprite_7E4_parameters.value->palette_offset = 12;
    core->sprite_7E4_parameters.value->mosaic = 1;
    core->sprite_7E4_group = core->sprite_7E4_handle.value->GetGroupData();
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourceTileRange const & tiles = core->sprite_7E4_group.tiles;
        IndexedResourceTileUnit const * source = tiles.data;
        u32 tile = core->tiles.unk_50.GetTileIndex();
        u32 bytes = tiles.GetByteCount();
        QueueResultTransfer(queue, ResultTileTransfer(source, OBJ_VRAM_TILES[tile], bytes));
    }
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourcePaletteRange const & palette = core->sprite_7E4_group.palettes;
        IndexedResourcePaletteBank const * data = palette.data;
        IndexedResourcePaletteBank const * source = data;
        u32 bytes = palette.GetByteCount();
        {
            HardwareDmaQueue * target = queue;
            QueueResultTransfer(target, ResultTileTransfer(source, OBJ_PLTT_BANKS[12], bytes));
        }
    }

    PauseAnimalCareAnimations(core);
    core->music_player_0.SetVolume(205, 0xFFFF);
    DrawAnimalCareMinigameFrame(core);

    i32 intro_frame = 0;
    i32 reaction_frame = 0;
    i32 displayed_scores[NUM_SCORE_ROWS];
    for (i32 j = 0; j < NUM_SCORE_ROWS; ++j)
        displayed_scores[j] = 0;
    i32 score_row = 0;
    while (core->phase == 4) {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        if (core->result_phase == 0) {
            if (++intro_frame == 120) {
                intro_frame = 0;
                core->result_phase = 1;
            }
        } else {
            u32 keys = GetHardwareRepeatedKeys(&core->state);
            i32 previous_window_state = core->ui_state.Get()->GetState();
            u32 state;
            {
                UiStateOwner * window = core->ui_state.Get();
                HardwareInputState * input = &GetHardwareCoreState(&core->state)->input;
                HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
                HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
                HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
                HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);
                HardwareMusicPlayerSlot * music = &core->music_player_1;
                state = window->Update(input, sprites, display, commands, interrupts, music);
            }
            switch (state) {
            case 0:
                OpenUiWindow(core->ui_state.Get());
                break;
            case 1:
            case 2:
            case 4:
            case 5:
            case 6:
                break;
            case 3:
                if (previous_window_state == 1) {
                    SetUiWindowText(core->ui_state.Get(),
                                    gText_HarvestSpriteMiniGame_AnimalHusbandry_ScoreSummary);
                    core->ui_state.Get()->DisableResume();
                    core->show_score_summary = previous_window_state;
                }
                break;
            }

            switch (static_cast<i32>(core->result_phase)) {
            case 1:
                if (core->show_score_summary != 0) {
                    if (++count_frame == 20) {
                        count_frame = 0;
                        ++displayed_scores[score_row];
                        core->music_player_2.Start(AUDIO_SEQUENCE_166);
#if defined(REGION_JP)
                        FormatFullWidthDecimal(displayed_scores[score_row], score_text, 0);
#else
                        FormatSignedDecimal(displayed_scores[score_row], score_text, 0);
#endif
                        {
                            {
                                u8 * data =
                                    reinterpret_cast<u8 *>(score_row * sizeof(core->result_tiles[0])
                                                           + reinterpret_cast<uptr>(core));
                                UiTextTileDimensions size(4, 2);
                                u32 dimensions = reinterpret_cast<u32 const &>(size);
                                data += offsetof(HarvestSpriteAnimalCareCore, result_tiles[0].tiles);
                                Clear2DGfxBuffer(dimensions, data, 0);
                            }
                            u32 text_color;
                            if (score_row != 1) {
                                i32 x = 32 - strlen(score_text) * 8;
                                u8 * data =
                                    reinterpret_cast<u8 *>(score_row * sizeof(core->result_tiles[0])
                                                           + reinterpret_cast<uptr>(core));
                                text_color = 5;
                                UiTextTileDimensions size(4, 2);
                                u32 dimensions = reinterpret_cast<u32 const &>(size);
                                data += offsetof(HarvestSpriteAnimalCareCore, result_tiles[0].tiles);
                                DrawStringTo2DGfxBufferExt(dimensions, data, x, 0, score_text, 0,
                                                           text_color);
                            } else {
                                i32 x = 32 - strlen(score_text) * 8;
                                text_color = 7;

                                UiTextTileDimensions warning_size(4, 2);
                                DrawStringTo2DGfxBufferExt(reinterpret_cast<u32 const &>(warning_size),
                                                           core->result_tiles[1].tiles, x, 0,
                                                           score_text, 0, text_color);
                            }
                            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
                            void const * buffer = core->result_tiles[score_row].tiles;
                            u32 base = core->tiles.unk_48.GetTileIndex();
                            u32 tile = score_row * TILES_PER_SCORE_ROW + base;
                            u32 size_bytes = sizeof(core->result_tiles[score_row].tiles);
                            {
                                HardwareDmaQueue * target = queue;
                                QueueResultTransfer(
                                    target,
                                    ResultTileTransfer(buffer, OBJ_VRAM_TILES[tile], size_bytes));
                            }
                        }
                    }
                    if (displayed_scores[score_row] == final_scores[score_row])
                        ++score_row;
                    if (keys & (A_BUTTON | START_BUTTON)) {
                        for (i = 0; i < NUM_SCORE_ROWS; ++i) {
                            displayed_scores[i] = final_scores[i];
#if defined(REGION_JP)
                            FormatFullWidthDecimal(displayed_scores[i], score_text, 0);
#else
                            FormatSignedDecimal(displayed_scores[i], score_text, 0);
#endif
                            {
                                {
                                    u8 * data = reinterpret_cast<u8 *>(i * sizeof(core->result_tiles[0])
                                                                       + reinterpret_cast<uptr>(core));
                                    UiTextTileDimensions size(4, 2);
                                    u32 dimensions = reinterpret_cast<u32 const &>(size);
                                    data +=
                                        offsetof(HarvestSpriteAnimalCareCore, result_tiles[0].tiles);
                                    Clear2DGfxBuffer(dimensions, data, 0);
                                }
                                u32 text_color;
                                if (i != 1) {
                                    i32 x = 32 - strlen(score_text) * 8;
                                    u8 * data = reinterpret_cast<u8 *>(i * sizeof(core->result_tiles[0])
                                                                       + reinterpret_cast<uptr>(core));
                                    text_color = 5;
                                    UiTextTileDimensions size(4, 2);
                                    u32 dimensions = reinterpret_cast<u32 const &>(size);
                                    data +=
                                        offsetof(HarvestSpriteAnimalCareCore, result_tiles[0].tiles);
                                    DrawStringTo2DGfxBufferExt(dimensions, data, x, 0, score_text, 0,
                                                               text_color);
                                } else {
                                    i32 x = 32 - strlen(score_text) * 8;
                                    u32 warning_color = 7;
                                    // Keep the shared color live in the fast-forward loop.
                                    text_color = warning_color;

                                    UiTextTileDimensions warning_size(4, 2);
                                    DrawStringTo2DGfxBufferExt(
                                        reinterpret_cast<u32 const &>(warning_size),
                                        core->result_tiles[1].tiles, x, 0, score_text, 0,
                                        warning_color);
                                }
                                HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
                                void const * buffer = core->result_tiles[i].tiles;
                                u32 base = core->tiles.unk_48.GetTileIndex();
                                u32 tile = i * TILES_PER_SCORE_ROW + base;
                                {
                                    HardwareDmaQueue * target = queue;
                                    QueueResultTransfer(
                                        target,
                                        ResultTileTransfer(buffer, OBJ_VRAM_TILES[tile],
                                                           sizeof(core->result_tiles[i].tiles)));
                                }
                            }
                        }
                    }
                    if (displayed_scores[0] == final_scores[0] && displayed_scores[1] == final_scores[1]
                        && displayed_scores[2] == final_scores[2])
                        core->result_phase = 2;
                }
                break;
            case 2:
                ++reaction_frame;
                if (reaction_frame == 60) {
                    core->show_result_sprite = 1;
                    if (!core->succeeded)
                        core->music_player_2.Start(AUDIO_SEQUENCE_183);
                    else
                        core->music_player_2.Start(AUDIO_SFX_ITEM_OBTAINED);
                }
                if (reaction_frame == 240) {
                    reaction_frame = 0;
                    core->result_phase = 3;
                }
                break;
            case 3:
                ++reaction_frame;
                if ((keys & (A_BUTTON | START_BUTTON)) || reaction_frame == 600)
                    core->phase = 5;
                break;
            }
        }
        DrawAnimalCareMinigameFrame(core);
    }
}

extern "C" void UpdateAnimalCareFeedSlotIndex(HarvestSpriteAnimalCareCore * self)
{
    for (i32 i = 0; i <= 4; i++)
    {
        if (self->feed_cursor_x
            == gAnimalCareFeedSlotXPositions[i])
        {
            self->feed_slot_index = i;
            return;
        }
    }

    self->feed_slot_index = 5;
}

extern "C" void UpdateAnimalCareInput(HarvestSpriteAnimalCareCore * core)
{
    GetHardwareRepeatedKeys(&core->state);
    u32 held = GetHardwareHeldKeys(&core->state);
    u32 pressed = GetHardwarePressedKeys(&core->state);
    switch (core->selection_index) {
    case 1:
    case 2:
        {
            u32 horizontal = held & (DPAD_LEFT | DPAD_RIGHT);
            if (horizontal == 0) {
                UpdateAnimalCareFeedSlotIndex(core);
                if (core->feed_slot_index != 5) {
                    core->selection_index = 0;
                    core->animation_dirty = 1;
                }
            } else if ((held & DPAD_LEFT) && core->selection_index != 1) {
                core->selection_index = 1;
                core->animation_dirty = 1;
            } else if ((held & DPAD_RIGHT) && core->selection_index != 2) {
                core->selection_index = 2;
                core->animation_dirty = 1;
            }
        }
        break;
    case 0:
        if ((held & A_BUTTON) && core->feed_action_ready)
            ApplyAnimalCareFeedAction(core);
        if (core->selection_index == 0) {
            if (held & DPAD_LEFT) {
                core->selection_index = 1;
                core->animation_dirty = 1;
            } else if (held & DPAD_RIGHT) {
                core->selection_index = 2;
                core->animation_dirty = 1;
            }
        }
        break;
    case 3:
        if (++core->feed_action_frames > 30) {
            core->selection_index = 0;
            core->animation_dirty = 1;
            core->feed_action_frames = 0;
            if (held & A_BUTTON)
                core->feed_action_ready = 0;
        }
        break;
    }
    if (core->feed_action_ready == 0 && (held & A_BUTTON) == 0)
        core->feed_action_ready = 1;
    if (core->selection_index == 1 && core->feed_cursor_x > 73)
        core->feed_cursor_x -= 2;
    else if (core->selection_index == 2 && core->feed_cursor_x <= 166)
        core->feed_cursor_x += 2;
    if (pressed & START_BUTTON)
        ToggleAnimalCareAnimationPause(core);
}

extern "C" void UpdateAnimalCareChickenStates(HarvestSpriteAnimalCareCore * core)
{
    for (i32 index = 0; index < static_cast<i32>(ARRAY_COUNT(core->wait_intervals)); ++index) {
        if (core->needs_wait_interval[index]) {
            i32 const minimum_wait = 180;
            i32 interval_range = 180;
            u16 sample = rand();
            i32 scaled_wait = (sample * interval_range) >> 16;
            i32 const byte_offset = index * sizeof(core->wait_intervals[0]);
            u8 * timer_address = reinterpret_cast<u8 *>(&core->wait_intervals);
            timer_address += byte_offset;
            u16 & timer = *reinterpret_cast<u16 *>(timer_address);
            bool request_pending = false;
            timer = scaled_wait + minimum_wait;
            core->needs_wait_interval[index] = request_pending;
        }
        switch (core->chicken_phases[index]) {
        case ANIMAL_CARE_CHICKEN_ENTERING:
            if (core->chicken_y[index] > 112)
                --core->chicken_y[index];
            if (core->chicken_y[index] == 112) {
                core->chicken_phases[index] = ANIMAL_CARE_CHICKEN_WAITING;
                core->timers[index] = 2;
                core->needs_wait_interval[index] = true;
                core->chicken_phase_frames[index] = 0;
                core->chicken_graphics_dirty[index] = 1;
                core->phase_flags[index] = 1;
            }
            break;
        case ANIMAL_CARE_CHICKEN_LEAVING:
            ++core->chicken_y[index];
            if (core->chicken_y[index] == 168) {
                core->chicken_phases[index] = ANIMAL_CARE_CHICKEN_OUTSIDE;
                core->timers[index] = 1;
                ++core->feeding_mistakes;
                core->chicken_graphics_dirty[index] = 1;
                core->phase_flags[index] = 1;
                core->music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
            }
            break;
        case ANIMAL_CARE_CHICKEN_REENTRY_DELAY:
            ++core->chicken_reentry_frames[index];
            if (core->chicken_reentry_frames[index] == 300) {
                core->chicken_reentry_frames[index] = 0;
                core->chicken_phases[index] = ANIMAL_CARE_CHICKEN_ENTERING;
                core->chicken_graphics_dirty[index] = 1;
            }
            break;
        case ANIMAL_CARE_CHICKEN_WAITING:
            ++core->chicken_phase_frames[index];
            if (core->chicken_phase_frames[index] == (core->wait_intervals[index] >> 1)) {
                core->chicken_phase_frames[index] = 0;
                core->chicken_phases[index] = ANIMAL_CARE_CHICKEN_HUNGRY;
                core->feed_states[index] = ANIMAL_CARE_FEED_REQUESTED;
                core->chicken_graphics_dirty[index] = 1;
            }
            if (core->feed_count_pending[index]) {
                ++core->feeds_counted;
                core->feed_count_pending[index] = 0;
                if (core->feeds_counted > 5)
                    core->music_player_4.Start(AUDIO_SFX_STAR_SPARKLE);
            }
            break;
        case ANIMAL_CARE_CHICKEN_HUNGRY:
            ++core->chicken_phase_frames[index];
            if (core->chicken_phase_frames[index] == (core->wait_intervals[index] >> 1)) {
                core->chicken_phase_frames[index] = 0;
                core->chicken_phases[index] = ANIMAL_CARE_CHICKEN_LEAVING;
                core->feed_states[index] = ANIMAL_CARE_FEED_HIDDEN;
                core->chicken_graphics_dirty[index] = 1;
                core->music_player_2.Start(AUDIO_SEQUENCE_166);
            }
            break;
        }
    }
}

extern "C" void AdvanceAnimalCareSlotCounters(HarvestSpriteAnimalCareCore * core)
{
    for (i32 index = 0; index < static_cast<i32>(ARRAY_COUNT(core->timers)); ++index)
    {
        switch (core->timers[index])
        {
        case 1:
        case 2:
            ++core->counters[index];
            if (core->counters[index] == 60)
            {
                core->counters[index] = 0;
                core->timers[index] = 0;
                core->phase_flags[index] = 1;
            }
            break;
        }
    }
}

u16 GetAnimalCareSpriteResourceIndex(HarvestSpriteAnimalCareCore * self)
{
    return gAnimalCareSpriteSelectionResourceIndices[
               self->selection_index] +
        self->sprite_variant * 0x54;
}

extern "C" u16 GetAnimalCareFeedResourceIndex(HarvestSpriteAnimalCareCore * core, u32 index)
{
    u16 const * table = gAnimalCareFeedResourceIndices;
    return table[core->feed_states[index]];
}

extern "C" u16 GetAnimalCareChickenResourceIndex(HarvestSpriteAnimalCareCore * core, u32 index)
{
    u16 const * table = gAnimalCareChickenResourceIndices;
    return table[core->chicken_phases[index]];
}

extern "C" u16 GetAnimalCareTimerResourceIndex(HarvestSpriteAnimalCareCore * core, u32 index)
{
    u16 const * table = gAnimalCareTimerResourceIndices;
    return table[core->timers[index]];
}

extern "C" u16 GetAnimalCareInstructionPortrait(HarvestSpriteAnimalCareCore const * core)
{
    u16 const * table = gAnimalCareInstructionPortraits;
    return table[core->instruction_portrait_index];
}

extern "C" void ApplyAnimalCareFeedAction(HarvestSpriteAnimalCareCore * core)
{
    UpdateAnimalCareFeedSlotIndex(core);
    core->selection_index = 3;
    core->animation_dirty = 1;
    if (core->feed_states[core->feed_slot_index] == ANIMAL_CARE_FEED_IDLE) {
        if (core->chicken_phases[core->feed_slot_index] == ANIMAL_CARE_CHICKEN_WAITING) {
            core->chicken_phase_frames[core->feed_slot_index] = 0;
            core->timers[core->feed_slot_index] = 1;
            ++core->feeding_mistakes;
            core->phase_flags[core->feed_slot_index] = 1;
            core->counters[core->feed_slot_index] = 0;
            core->music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
        }
    } else if (core->feed_states[core->feed_slot_index] == ANIMAL_CARE_FEED_REQUESTED) {
        u32 feed_slot = core->feed_slot_index;
        core->feed_states[feed_slot] = ANIMAL_CARE_FEED_IDLE;
        core->chicken_phase_frames[feed_slot] = 0;
        core->needs_wait_interval[core->feed_slot_index] = true;
        u32 animation_slot = core->feed_slot_index;
        core->chicken_phases[animation_slot] = ANIMAL_CARE_CHICKEN_WAITING;
        core->timers[animation_slot] = 2;
        core->chicken_graphics_dirty[animation_slot] = 1;
        core->feed_count_pending[core->feed_slot_index] = 1;
        core->phase_flags[core->feed_slot_index] = 1;
        core->music_player_2.Start(AUDIO_SFX_THROW_ITEM);
    } else {
        core->music_player_2.Start(AUDIO_SFX_THROW_ITEM);
        u32 feed_slot = core->feed_slot_index;
        core->feed_states[feed_slot] = ANIMAL_CARE_FEED_IDLE;
        core->feed_count_pending[feed_slot] = 1;
        u32 animation_slot = core->feed_slot_index;
        if (core->chicken_phases[animation_slot] == ANIMAL_CARE_CHICKEN_LEAVING) {
            core->chicken_phases[animation_slot] = ANIMAL_CARE_CHICKEN_ENTERING;
            core->chicken_graphics_dirty[animation_slot] = 1;
        } else if (core->chicken_phases[animation_slot] == ANIMAL_CARE_CHICKEN_OUTSIDE) {
            core->chicken_phases[animation_slot] = ANIMAL_CARE_CHICKEN_REENTRY_DELAY;
            core->chicken_graphics_dirty[animation_slot] = 1;
        }
    }
}

extern "C" void ToggleAnimalCareAnimationPause(HarvestSpriteAnimalCareCore * core)
{
    core->music_player_3.Start(AUDIO_SFX_ATTENTION_CHIME);
    if (core->animations_paused == 0)
    {
        core->animations_paused = 1;
        PauseAnimalCareAnimations(core);
    }
    else
    {
        core->animations_paused = 0;
        ResumeAnimalCareAnimations(core);
    }
}

HarvestSpriteAnimalCareUiScene::HarvestSpriteAnimalCareUiScene(HarvestSpriteAnimalCareSetup const & setup)
{
    core = new HarvestSpriteAnimalCareCore(setup);
}

HarvestSpriteAnimalCareUiScene::~HarvestSpriteAnimalCareUiScene()
{
    delete core;
}

SceneTransitionOwner HarvestSpriteAnimalCareUiScene::Run()
{
    return core->Run();
}

bool HarvestSpriteAnimalCareUiScene::Succeeded()
{
    return core->Succeeded();
}

u32 HarvestSpriteAnimalCareUiScene::GetScore()
{
    return core->score;
}

// These value groups are copied directly by still-native callers.  Their
// high-level gameplay roles remain unknown, so the names identify only the
// consuming function and their fixed layout.
HarvestSpriteInstructionPortraitOrder const gAnimalCareInstructionPortraitOrder = {
    { 4, 0, 1, 6, 3, 2, 5 },
};

u32 const gUnk_080B0BB8FirstValues[5] = {
    0x3C, 0x1E, 0x3C, 0x1E, 0x3C,
};
u32 const gUnk_080B0BB8SecondValues[5] = {
    4, 0, 2, 1, 3,
};

#include FOMT_TEXT_INCLUDE(scene_animal_care_minigame_2.cc)

// Horizontal positions of the five feeding slots.
u8 const gAnimalCareFeedSlotXPositions[5] = {
    72, 96, 120, 144, 168,
};

u16 const gAnimalCareSpriteSelectionResourceIndices[4] = {
    0x0424, 0x0422, 0x0423, 0x0428,
};
u16 const gAnimalCareFeedResourceIndices[3] = {
    1, 0, 0,
};
// The draw loop skips the outside and reentry-delay phases.
u16 const gAnimalCareChickenResourceIndices[5] = {
    0x071D, 0x0725, 0x0731, 0x0721, 0x0720,
};
u16 const gAnimalCareTimerResourceIndices[3] = {
    0, 0, 5,
};
u16 const gAnimalCareInstructionPortraits[7] = {
    TALK_PORTRAIT_STAID_NORMAL,
    TALK_PORTRAIT_TIMID_NORMAL,
    TALK_PORTRAIT_NAPPY_NORMAL,
    TALK_PORTRAIT_BOLD_NORMAL,
    TALK_PORTRAIT_CHEF_NORMAL,
    TALK_PORTRAIT_AQUA_NORMAL,
    TALK_PORTRAIT_HOGGY_NORMAL,
};
