#include "obj_palette_collection.hh"
#include "game_scene.hh"
#include <new>
#include "hardware_context.hh"
#include "hardware_display_state.hh"
#include "scene_chicken_festival.hh"
#include "random.hh"
#include "thumb_register_scope.h"
#include "compression.hh"
#include "hardware_dma.hh"
#include "hardware_dma_queue.hh"
#include "gbaio.h"

extern "C" {
void PrepareChickenFestivalNameDisplay(ChickenFestivalMinigameCore * core, u32 first_tile);
void InitializeChickenFestivalRoundOverlaySprites(ChickenFestivalMinigameCore *, ObjPaletteCollectionEntry);
void DrawChickenFestivalParticipant(ChickenFestivalMinigameCore *, u8, u32);
void LoadChickenFestivalArenaSprites(ChickenFestivalMinigameCore * core, u32 first_tile);
void DrawChickenFestivalArenaSprites(ChickenFestivalMinigameCore *, u32);
void func_080BA1F4(void *);
void func_080BA1F8(void *);
void func_080BA1FC(void *);
void func_080BA200(void *);
}

ChickenFestivalEntrant::ChickenFestivalEntrant()
    : name(gText_ChickenFestival_EmptyEntrantName), year(0), affection(0)
{
}

extern "C" {
void LoadChickenFestivalGraphics(ChickenFestivalMinigameCore * core);
void ResetChickenFestivalParticipants(ChickenFestivalMinigameCore * core);
extern u8 const gFarmOutdoorTilesLz[];
extern u8 const gUiLayeredSceneAuxMap0[];
extern u8 const gUiLayeredSceneAuxMap1[];
extern u8 const gUiLayeredSceneAuxTiles[];
extern u8 const gFarmOutdoorBaseTilemapLz[];
extern u8 const gFarmOutdoorPaletteLz[];
extern u16 const gChickenFestivalArenaPaletteBank7[];
}

extern "C" {
extern u8 const gActorIndexedResourceArchive[];
extern u8 const gMinigamePauseBannerArchive[];
extern u8 const gCharacterEmotionBubbleArchive[];
extern u8 const gChickenFestivalRoundLabelArchive[];
extern u8 const gChickenFestivalRightFacingPortraitArchive[];
extern u8 const gChickenFestivalLeftFacingPortraitsArchive[];
extern u8 const gChickenFestivalChickenIconArchive[];
extern u8 const gChickenFestivalMatchBackdropArchive[];
extern u8 const gChickenFestivalVersusBadgeArchive[];
}

ChickenFestivalMinigameCore::ChickenFestivalMinigameCore(ChickenFestivalEntrant const & entrant)
    : HardwareContext(), music_player_0(0), music_player_1(1), music_player_2(2),
      music_player_3(3), music_player_4(4),
      ui_state(new UiStateOwner(0, 15, 0, 0, ObjTileCollection(), ObjPaletteCollection())),
      palette_71C(false), palette_724(false),
      archive_77C(new IndexedResourceArchive(gActorIndexedResourceArchive)),
      archive_780(new IndexedResourceArchive(gMinigamePauseBannerArchive)),
      archive_784(new IndexedResourceArchive(gCharacterEmotionBubbleArchive)),
      archive_788(new IndexedResourceArchive(gChickenFestivalRoundLabelArchive)),
      archive_78C(new IndexedResourceArchive(gChickenFestivalRightFacingPortraitArchive)),
      archive_790(new IndexedResourceArchive(gChickenFestivalLeftFacingPortraitsArchive)),
      archive_794(new IndexedResourceArchive(gChickenFestivalChickenIconArchive)),
      archive_798(new IndexedResourceArchive(gChickenFestivalMatchBackdropArchive)),
      archive_79C(new IndexedResourceArchive(gChickenFestivalVersusBadgeArchive)),
      blend(new HardwareBlendObject(GetHardwareDisplayState(&state))),
      won(false)
{
    starting_round = 0;
    unk_B59 = 90;
    opponent_response_interval = 25;
    ai_turn_interval = 25;
    cone_radii[0] = 2;
    cone_radii[1] = 16;
    default_movement_step = 25;
    unk_B60 = 25;
    unk_B62 = 25;
    unk_B64 = 34;
    unk_B66 = 25;
    unk_B68 = 36;

    response_thresholds[0].high_affection = 70;
    response_thresholds[0].low_affection = 20;
    response_thresholds[1].high_affection = 60;
    response_thresholds[1].low_affection = 115;
    response_thresholds[2].high_affection = 60;
    response_thresholds[2].low_affection = 115;
    response_thresholds[3].high_affection = 60;
    response_thresholds[3].low_affection = 115;
    cone_half_angle = 45;
    unk_B74 = 180;
    unk_B75 = 120;
    unk_B76 = 180;
    unk_B77 = 180;

    player_entrant.name = entrant.name;
    player_entrant.year = entrant.year;
    player_entrant.affection = entrant.affection;
    // Convert degrees to the 16-bit angle used by the attack cone.
    cone_half_angle = (cone_half_angle << 16) / 360;

    palette_71C.Reset();
    palette_724.Reset();
    for (i32 i = 0; i < 2; ++i)
        palettes_72C[i].Reset();
    for (i32 i = 0; i < 8; ++i)
        palettes_73C[i].Reset();
    ui_state.Get()->ShowPortrait(0);
}

bool ChickenFestivalMinigameCore::HasWon() const
{
    return won;
}

SceneTransitionOwner ChickenFestivalMinigameCore::Run()
{
    PrepareDisplay();
    HardwareDisplayState * display = GetHardwareDisplayState(&this->state);
    HardwareDisplayRegisterValue control(0x3F);
    display->SetBlendControl(control);
    ResetRun();
    music_player_0.Start(0x21);
    while (!finished) {
        UpdateHardwareFrame(this);
        switch (phase) {
        case 1: UpdateRoundIntroduction(); break;
        case 2: UpdateActiveRound(); break;
        case 0: UpdateRoundPreview(); break;
        case 3: UpdateRoundResult(); break;
        }
    }
    while (blend.IsQueued())
        UpdateHardwareFrame(this);
    return SceneTransitionOwner();
}

void ChickenFestivalMinigameCore::PrepareDisplay()
{
    EnableHardwareForcedBlank(this);
}

void ChickenFestivalMinigameCore::ResetRun()
{
    paused = 0;
    finished = false;
    round_index = starting_round;
    phase = 0;
    opponent_indices[0] = 22;
    opponent_indices[1] = 22;
    opponent_indices[2] = 22;
    UiStateOwner * window = ui_state.Get();
    HardwareInputState * input = &GetHardwareCoreState(&this->state)->input;
    HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&this->state);
    HardwareDisplayState * display = GetHardwareDisplayState(&this->state);
    HardwareLinkedList * commands = GetHardwareCommandList(&this->state);
    HardwareInterruptList * interrupts = GetHardwareInterruptList(&this->state);
    HardwareMusicPlayerSlot * music = &music_player_1;
    window->Update(input, sprites, display, commands, interrupts, music);
}

// Both a 4bpp tile and a palette bank occupy 32 bytes. Keep the index separate until DMA setup.
static inline void TransferChickenGraphics(HardwareDmaQueue * queue, DmaTransferDescriptor & copy,
                                           void const * data, u32 index, uptr base, u32 size)
{
    copy.SetCopy(data, reinterpret_cast<void *>(base + index * TILE_SIZE_4BPP), size);
    // Pass the descriptor by address to preserve its lifetime across queue growth.
    DmaTransferDescriptor * element = &copy;
    queue->Append<true>(*element);
}

extern "C" i32 UpdateChickenFestivalDialogue(ChickenFestivalMinigameCore * core, i32 timer);

void ChickenFestivalMinigameCore::UpdateRoundIntroduction()
{
    ui_state = nullptr;
    {
        void * storage = ::operator new(sizeof(UiStateOwner));
        ObjTileCollection tiles;
        ObjPaletteCollection palettes;
        ui_state = ConstructUiStateOwner(storage, 0, 15, 0, 0, tiles, palettes);
    }
    ui_state.Get()->ShowPortrait(0);

    ObjTileCollectionEntry participant_tiles;
    ObjTileCollectionEntry arena_tiles;
    ObjTileCollectionEntry effect_tiles;
    ObjTileCollectionEntry reserved_tiles_0;
    ObjTileCollectionEntry reserved_tiles_1;
    participant_tiles.Reset(3);
    u32 participant_tile_index = participant_tiles.GetTileIndex();
    arena_tiles.Reset(7);
    u32 arena_tile_index = arena_tiles.GetTileIndex();
    effect_tiles.Reset(3);
    u32 effect_tile_index = effect_tiles.GetTileIndex();
    ObjPaletteCollectionEntry result_palette;

    i32 timer = 121;
    unk_B33[0] = 0;
    unk_B33[1] = 0;
    unk_B3B[1] = 1;
    unk_B3B[0] = 0;
    LoadChickenFestivalGraphics(this);
    InitializeChickenFestivalRoundOverlaySprites(this, result_palette);

    for (u32 index = 0; index < ARRAY_COUNT(handles_91C); ++index) {
        handles_91C[index] = new IndexedResourceHandle(archive_784.value, 0, 256);
        parameters_924[index] = new IndexedResourceSpriteParameters;
        ResolveIndexedResourceHandle(handles_91C[index].Get(), 2);
        parameters_924[index].Get()->x = (slots[index].y_q8 >> 8) - 9;
        parameters_924[index].Get()->y = (slots[index].x_q8 >> 8) - 32;
        parameters_924[index].Get()->tile_offset = index * 4 + effect_tile_index;
        parameters_924[index].Get()->palette_offset = palette_71C.GetIndex();
        groups_92C[index] = handles_91C[index].Get()->GetGroupData();

        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&this->state);
            void const * data = groups_92C[index].tiles.GetData();
            u32 tile = index * 4 + effect_tile_index;
            u32 bytes = groups_92C[index].tiles.GetByteCount();
            // Keep the queue live across descriptor construction.
            HardwareDmaQueue * pending = queue;
            DmaTransferDescriptor transfer;
            TransferChickenGraphics(pending, transfer, data, tile, OBJ_VRAM0, bytes);
        }
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&this->state);
            void const * data = groups_92C[index].palettes.GetData();
            u32 bank = palette_71C.GetIndex();
            u32 bytes = groups_92C[index].palettes.GetByteCount();
            HardwareDmaQueue * pending = queue;
            DmaTransferDescriptor transfer;
            TransferChickenGraphics(pending, transfer, data, bank, OBJ_PLTT, bytes);
        }
    }

    cached_round_sprite_frames[0] = cached_round_sprite_frames[1] = round_sprite_frames[0] =
        round_sprite_frames[1] = 1;
    cached_match_sprite_frame = match_sprite_frame = 0;
    LoadChickenFestivalArenaSprites(this, arena_tile_index);

    // Share the frame cursor across iterations to retain the original spill order.
    i32 participant;
    bool faded_in = false;
    while (phase == 1) {
        UpdateHardwareFrame(this);
        UpdateHardwareInput(&this->state);
        if (!blend.IsQueued()) {
            if (round_index == 0 || unk_B33[0] == 1) {
                timer = UpdateChickenFestivalDialogue(this, timer);
            } else if (static_cast<u32>(round_index - 1) <= 1) {
                i32 previous_state = ui_state.Get()->GetState();
                UiStateOwner const * window = ui_state.Get();
                HardwareInputState * input = &GetHardwareCoreState(&this->state)->input;
                HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&this->state);
                HardwareDisplayState * display = GetHardwareDisplayState(&this->state);
                HardwareLinkedList * commands = GetHardwareCommandList(&this->state);
                HardwareInterruptList * interrupts = GetHardwareInterruptList(&this->state);
                HardwareMusicPlayerSlot * music = &music_player_1;
                switch (window->Update(input, sprites, display, commands, interrupts, music)) {
                case 0:
                    if (unk_B33[1])
                        phase = 2;
                    else
                        OpenUiWindow(ui_state.Get());
                    break;
                case 3:
                    switch (previous_state) {
                    default:
                        CloseUiWindow(ui_state.Get());
                        break;
                    case 1:
                        if (round_index == 1)
                            SetUiWindowText(
                                ui_state.Get(),
                                gText_HarvestSpriteMiniGame_ChickenFestival_SemiFinalsAnnouncement);
                        else if (round_index == 2)
                            SetUiWindowText(
                                ui_state.Get(),
                                gText_HarvestSpriteMiniGame_ChickenFestival_FinalRoundAnnouncement);
                        break;
                    case 4:
                    case 5:
                        if (!unk_B33[1])
                            SetUiWindowPromptChoices(
                                ui_state.Get(),
                                gText_HarvestSpriteMiniGame_ChickenFestival_ExplanationQuestion,
                                gText_HarvestSpriteMiniGame_ChickenFestival_ExplanationNo,
                                gText_HarvestSpriteMiniGame_ChickenFestival_ExplanationYes, nullptr,
                                nullptr, nullptr);
                        break;
                    case 6:
                        switch (ui_state.Get()->GetChoiceResult()) {
                        case 1:
                            switch (round_index) {
                            case 0:
                                SetUiWindowText(
                                    ui_state.Get(),
                                    gText_HarvestSpriteMiniGame_ChickenFestival_RoundOneStart);
                                break;
                            case 1:
                                SetUiWindowText(
                                    ui_state.Get(),
                                    gText_HarvestSpriteMiniGame_ChickenFestival_SemiFinalsStart);
                                break;
                            case 2:
                                SetUiWindowText(
                                    ui_state.Get(),
                                    gText_HarvestSpriteMiniGame_ChickenFestival_FinalsStart);
                                break;
                            }
                            ui_state.Get()->DisableResume();
                            timer = 0;
                            break;
                        case 2:
                            unk_B33[0] = 1;
                            break;
                        }
                        break;
                    }
                    // Fall through to advance the announcement timer.
                case 1:
                case 2:
                case 4:
                case 5:
                case 6:
                    if (timer <= 119)
                        ++timer;
                    if (timer == 120) {
                        match_sprite_frame = 1;
                        timer = 122;
                        ui_state.Get()->EnableResume();
                        SetUiWindowText(ui_state.Get(),
                                        gText_HarvestSpriteMiniGame_ChickenFestival_Start);
                        ui_state.Get()->DisableResume();
                    }
                    if (static_cast<u32>(timer - 122) <= 89)
                        ++timer;
                    if (timer == 212) {
                        match_sprite_frame = 0;
                        timer = 121;
                        ui_state.Get()->EnableResume();
                        CloseUiWindow(ui_state.Get());
                        unk_B33[0] = 0;
                        unk_B33[1] = 1;
                    }
                    break;
                }
            }
        }

        DrawChickenFestivalArenaSprites(this, arena_tile_index);
        UpdateParticipantSlots();
        for (participant = 0; participant < 2; ++participant) {
            DrawChickenFestivalParticipant(this, participant, participant_tile_index);
            if (!slots[participant].presentation.effect_active)
                continue;

            parameters_924[participant].Get()->x = (slots[participant].y_q8 >> 8) - 9;
            parameters_924[participant].Get()->y = (slots[participant].x_q8 >> 8) - 32;
            if (UpdateIndexedResourceHandle(handles_91C[participant].Get()).flags.group_changed) {
                groups_92C[participant] = handles_91C[participant].Get()->GetGroupData();
                {
                    HardwareDmaQueue * queue = GetHardwareDmaQueue(&this->state);
                    void const * data = groups_92C[participant].tiles.GetData();
                    u32 tile = participant * 4 + effect_tile_index;
                    u32 bytes = groups_92C[participant].tiles.GetByteCount();
                    HardwareDmaQueue * pending = queue;
                    DmaTransferDescriptor transfer;
                    TransferChickenGraphics(pending, transfer, data, tile, OBJ_VRAM0, bytes);
                }
                {
                    HardwareDmaQueue * queue = GetHardwareDmaQueue(&this->state);
                    void const * data = groups_92C[participant].palettes.GetData();
                    u32 bank = palette_71C.GetIndex();
                    u32 bytes = groups_92C[participant].palettes.GetByteCount();
                    DmaTransferDescriptor transfer;
                    TransferChickenGraphics(queue, transfer, data, bank, OBJ_PLTT, bytes);
                }
            }
            HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&this->state);
            DrawIndexedResourceSprites(buffer, groups_92C[participant].sprites.Data(),
                                       groups_92C[participant].sprites.Count(),
                                       parameters_924[participant].Get());
        }
        for (i32 i = 0; i < 10; ++i) {
            if (i < 8) {
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&this->state);
                DrawIndexedResourceSprites(buffer, group_ACC.sprites.Data(), group_ACC.sprites.Count(),
                                           parameters_AEC[i].Get());
            } else {
                ChickenFestivalSlot const & slot = slots[i - 8];
                parameters_AEC[i].Get()->x = slot.y_q8 >> 8;
                parameters_AEC[i].Get()->y = slot.x_q8 >> 8;
                parameters_AEC[i].Get()->priority = slot.unk_29;
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&this->state);
                DrawIndexedResourceSprites(buffer, group_AA8.sprites.Data(), group_AA8.sprites.Count(),
                                           parameters_AEC[i].Get());
            }
        }
        if (!faded_in) {
            HardwareBlendObject * effect = blend.object;
            i16 step = 0x889;
            effect->blend.Begin(step, 1, 1);
            GetHardwareCommandList(&this->state)->Append(blend.object);
            faded_in = true;
        }
    }
}

extern "C" i32 GetChickenFestivalRingBoundaryResult(ChickenFestivalMinigameCore *, u32, u32);

extern "C" void UpdateChickenFestivalInstructionDemo(ChickenFestivalMinigameCore * core)
{
    if (core->unk_B3B[1] > 6)
        return;
    switch (core->unk_B3B[1])
    {
    case 1:
        core->round_sprite_frames[0] = 0;
        core->round_sprite_frames[1] = 1;
        break;
    case 2:
        core->slots[0].state = 0;
        core->slots[0].direction = 2;
        core->unk_B3B[0] = 0;
        core->slots[0].unk_1C = 0;
        core->round_sprite_frames[0] = 1;
        core->round_sprite_frames[1] = 1;
        core->music_player_2.StartIfChangedOrPaused(204);
        break;
    case 3:
        if (core->unk_B3B[0] == 1)
        {
            core->music_player_2.Start(166);
            ResolveIndexedResourceHandle(core->handles_91C[1].value, 2);
            core->slots[1].presentation.effect_active = 1;
        }
        if (core->unk_B3B[0] <= 59)
        {
            core->round_sprite_frames[0] = 2;
            ++core->slots[0].unk_1C;
            core->slots[0].state = 5;
            core->slots[1].state = 3;
        }
        else if (core->unk_B3B[0] <= 179)
        {
            core->round_sprite_frames[0] = 1;
            core->slots[0].state = 1;
            core->slots[1].state = 1;
            core->slots[1].movement_step = core->unk_B64;
            core->slots[1].direction = 2;
        }
        else
        {
            core->slots[1].presentation.effect_active = 0;
            core->slots[0].state = 0;
            core->slots[1].state = 0;
            core->unk_B3B[0] = 180;
        }
        break;
    case 4:
        core->music_player_2.StartIfChangedOrPaused(204);
        core->unk_B3B[0] = 0;
        core->slots[0].unk_1C = 0;
        core->slots[1].state = 2;
        core->slots[1].direction = 1;
        core->slots[0].direction = 3;
        core->slots[0].ring_boundary_result = GetChickenFestivalRingBoundaryResult(core, core->slots[0].y_q8, core->slots[0].x_q8);
        if (core->slots[0].ring_boundary_result > 0)
            core->slots[0].state = 1;
        else if (core->slots[0].ring_boundary_result == 0)
        {
            core->slots[0].state = 0;
            core->ui_state.Get()->EnableResume();
        }
        break;
    case 5:
        core->slots[1].state = 2;
        core->slots[1].direction = 1;
        if (core->unk_B3B[0] == 1)
            core->music_player_2.Start(166);
        if (core->unk_B3B[0] <= 59)
        {
            core->round_sprite_frames[0] = 2;
            ++core->slots[0].unk_1C;
            core->slots[0].state = 5;
        }
        else if (core->unk_B3B[0] <= 179)
        {
            core->slots[0].state = 1;
            core->round_sprite_frames[0] = 1;
        }
        else
            core->unk_B3B[0] = 180;
        if (core->slots[0].ring_boundary_result >= 0)
        {
            core->slots[0].ring_boundary_result = GetChickenFestivalRingBoundaryResult(core, core->slots[0].y_q8, core->slots[0].x_q8);
            if (core->slots[0].ring_boundary_result < 0)
            {
                core->ui_state.Get()->EnableResume();
                core->unk_B3B[0] = 180;
                core->slots[0].state = 0;
                if (core->slots[0].x_q8 >> 11 <= 9)
                    core->slots[0].unk_29 = 2;
                core->slots[0].x_q8 += 768;
            }
        }
        break;
    case 6:
        core->slots[0].unk_1C = 0;
        core->unk_B3B[0] = 0;
        core->slots[0].unk_29 = 1;
        for (u32 index = 0; index < 2; ++index)
        {
            core->slots[index].state = 2;
            core->slots[index].y_q8 = 120 << 8;
            core->slots[index].x_q8 = (index * 24 + 58) << 8;
        }
        core->slots[0].direction = 2;
        core->slots[1].direction = 0;
        core->round_sprite_frames[0] = 0;
        break;
    }
    ++core->unk_B3B[0];
}

void LoadChickenFestivalGraphics(ChickenFestivalMinigameCore * core)
{
    u16 tilemap[4096];
    EnableHardwareForcedBlank(core);
    Unpack(gFarmOutdoorBaseTilemapLz, tilemap);
    enum {
        MAP_ROW_TILES = 60,
        CROP_COLUMN = 13,
        CROP_ROW = 18,
        SCREEN_ROW_TILES = 32,
        SCREEN_ROWS = 32,
    };
    u16 * screen = BG_SCREEN_BLOCKS[30];
    for (i32 row = 0; row < SCREEN_ROWS; ++row) {
        u16 const * source = tilemap + (CROP_ROW + row) * MAP_ROW_TILES + CROP_COLUMN;
        CopyHardwareDma3(source, screen + row * SCREEN_ROW_TILES, SCREEN_ROW_TILES * sizeof(u16));
    }
    Unpack(gFarmOutdoorTilesLz, BG_CHAR_BLOCKS[0]);
    Unpack(gFarmOutdoorPaletteLz, BG_PLTT_BANKS[0]);
    Unpack(gUiLayeredSceneAuxMap0, BG_SCREEN_BLOCKS[29]);
    Unpack(gUiLayeredSceneAuxMap1, BG_SCREEN_BLOCKS[31]);
    Unpack(gUiLayeredSceneAuxTiles, BG_CHAR_BLOCKS[1]);
    CopyHardwareDma3(gChickenFestivalArenaPaletteBank7, BG_PLTT_BANKS[7], 512);
    GetHardwareDisplayState(&core->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON);
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(1,
        BGCNT_PRIORITY(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(31) | BGCNT_CHARBASE(1));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(2,
        BGCNT_PRIORITY(3) | BGCNT_MOSAIC | BGCNT_SCREENBASE(30));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(3,
        BGCNT_PRIORITY(2) | BGCNT_MOSAIC | BGCNT_SCREENBASE(29) | BGCNT_CHARBASE(1));
    FillHardwareDma3(0, &BG_CHAR_BLOCKS[2][511 * TILE_SIZE_4BPP], TILE_SIZE_4BPP);
    GetHardwareDisplayState(&core->state)->SetHorizontalOffset(1, 184);
    GetHardwareDisplayState(&core->state)->SetVerticalOffset(1, 224);
    GetHardwareDisplayState(&core->state)->SetHorizontalOffset(3, 184);
    GetHardwareDisplayState(&core->state)->SetVerticalOffset(3, 224);
    ResetChickenFestivalParticipants(core);
    UiStateOwner * ui = core->ui_state.value;
    HardwareCoreState * hardware = GetHardwareCoreState(&core->state);
    HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
    HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
    HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
    HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);
    HardwareMusicPlayerSlot * music = &core->music_player_1;
    ui->Update(&hardware->input, sprites, display, commands, interrupts, music);
}

extern "C" void LoadChickenFestivalParticipantGraphic(ChickenFestivalMinigameCore *, u8 index);

extern "C" void ResetChickenFestivalParticipants(ChickenFestivalMinigameCore * core)
{
    for (i32 i = 0; i < 2; ++i) {
        core->slots[i].y_q8 = 120 << 8;
        core->slots[i].x_q8 = (58 + i * 24) << 8;
        core->slots[i].movement_step = core->default_movement_step;
        core->slots[i].unk_31 = 1;
        core->slots[i].unk_29 = 1;
        core->slots[i].state = 2;
        core->slots[i].cached_state = 2;
        core->slots[i].presentation.effect_active = 0;
    }
    core->slots[0].direction = 3;
    core->slots[0].cached_direction = 3;
    core->slots[1].direction = 1;
    core->slots[1].cached_direction = 1;
    LoadChickenFestivalParticipantGraphic(core, 0);
    LoadChickenFestivalParticipantGraphic(core, 1);
}

// Empty barriers adjust the old optimizer's expression table without emitting instructions.
template <int N>
static inline void KeepPreviewStackOrder()
{
    KeepPreviewStackOrder<N / 2>();
    KeepPreviewStackOrder<N - N / 2>();
}

template <>
inline void KeepPreviewStackOrder<1>()
{
    asm("");
}

void ChickenFestivalMinigameCore::UpdateRoundPreview()
{
    HardwareSpriteOamSlot names[6];
    i32 i;
    IndexedResourceHandle * icon;
    IndexedResourceHandle * backdrop;
    ObjTileCollectionEntry name_tiles;
    ObjTileCollectionEntry label_tiles;
    ObjTileCollectionEntry portrait_tiles;
    ObjTileCollectionEntry icon_tiles;
    ObjTileCollectionEntry backdrop_tiles;
    ObjTileCollectionEntry versus_tiles;

    name_tiles.Reset(6);
    i32 name_tile = name_tiles.GetTileIndex();
    label_tiles.Reset(5);
    i32 label_tile = label_tiles.GetTileIndex();
    portrait_tiles.Reset(8);
    i32 portrait_tile = portrait_tiles.GetTileIndex();
    icon_tiles.Reset(3);
    i32 icon_tile = icon_tiles.GetTileIndex();
    backdrop_tiles.Reset(7);
    i32 backdrop_tile = backdrop_tiles.GetTileIndex();
    versus_tiles.Reset(6);
    i32 versus_tile = versus_tiles.GetTileIndex();

    SelectRoundOpponent();
    PrepareChickenFestivalNameDisplay(this, name_tile);

    for (i = 0; i < 6; ++i)
        FillHardwareDma3(0, &names[i], sizeof(names[i]));
    for (i = 0; i < 6; ++i) {
        HardwareSpriteOamRecord & part = names[i].bits;
        part.size = 2;
        part.shape = 1;
        part.palette_bank = 0;
        part.tile_index = i * 8 + name_tile;
        part.mosaic = 1;
        if (i < 3) {
            i32 left = 56 + i * 32;
            part.x = left - (strlen(slots[0].presentation.name) >> 1) * 8;
            part.y = 48;
        } else {
            i32 left = 88 + i * 32;
            part.x = left - (strlen(slots[1].presentation.name) >> 1) * 8;
            part.y = 136;
        }
    }

    sprite_96C_handle = new IndexedResourceHandle(archive_788.value, 0, 256);
    sprite_96C_parameters = new IndexedResourceSpriteParameters;
    ResolveIndexedResourceHandle(sprite_96C_handle.Get(), round_index);
    sprite_96C_parameters.Get()->x = 96;
#if defined(REGION_JP) || defined(REGION_DE)
    sprite_96C_parameters.Get()->y = 8;
#elif defined(REGION_US) || defined(REGION_EU)
    sprite_96C_parameters.Get()->y = 10;
#endif
    sprite_96C_parameters.Get()->tile_offset = label_tile;
    sprite_96C_parameters.Get()->palette_offset = 1;
    sprite_96C_parameters.Get()->mosaic = 1;
    sprite_96C_group = sprite_96C_handle.Get()->GetGroupData();
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&state), sprite_96C_group.tiles.GetData(),
                             OBJ_VRAM_TILES[label_tile], sprite_96C_group.tiles.GetByteCount());
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&state), sprite_96C_group.palettes.GetData(),
                             OBJ_PLTT_BANKS[1], sprite_96C_group.palettes.GetByteCount());

    sprite_994_handle = new IndexedResourceHandle(archive_78C.value, 0, 256);
    sprite_994_parameters = new IndexedResourceSpriteParameters;
    ResolveIndexedResourceHandle(sprite_994_handle.Get(), 0);
    sprite_994_parameters.Get()->x = 16;
    sprite_994_parameters.Get()->y = 74;
    sprite_994_parameters.Get()->tile_offset = portrait_tile;
    sprite_994_parameters.Get()->palette_offset = 2;
    sprite_994_parameters.Get()->mosaic = 1;
    sprite_994_group = sprite_994_handle.Get()->GetGroupData();
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&state), sprite_994_group.tiles.GetData(),
                             OBJ_VRAM_TILES[portrait_tile], sprite_994_group.tiles.GetByteCount());
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&state), sprite_994_group.palettes.GetData(),
                             OBJ_PLTT_BANKS[2], sprite_994_group.palettes.GetByteCount());

    IndexedResourceSpriteParameters opponent;
    opponent.x = 144;
    opponent.y = 38;
    opponent.tile_offset = portrait_tile + 110;
    opponent.palette_offset = 3;
    opponent.mosaic = 1;
    IndexedResourceGroupResult base = archive_790.value->GetGroupData(0);
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&state), base.tiles.GetData(),
                             OBJ_VRAM_TILES[portrait_tile + 110], base.tiles.GetByteCount());

    sprite_9BC_handle = new IndexedResourceHandle(archive_790.value, 0, 256);
    sprite_9BC_parameters = new IndexedResourceSpriteParameters;
    ResolveIndexedResourceHandle(sprite_9BC_handle.Get(), opponent_indices[round_index]);
    sprite_9BC_parameters.Get()->x = 144;
    sprite_9BC_parameters.Get()->y = 38;
    sprite_9BC_parameters.Get()->tile_offset = portrait_tile + 220;
    sprite_9BC_parameters.Get()->palette_offset = 3;
    sprite_9BC_parameters.Get()->mosaic = 1;
    sprite_9BC_group = sprite_9BC_handle.Get()->GetGroupData();
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&state), sprite_9BC_group.tiles.GetData(),
                             OBJ_VRAM_TILES[portrait_tile + 220],
                             sprite_9BC_group.tiles.GetByteCount());
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&state), sprite_9BC_group.palettes.GetData(),
                             OBJ_PLTT_BANKS[3], sprite_9BC_group.palettes.GetByteCount());

    icon = new IndexedResourceHandle(archive_794.value, 0, 256);
    handle_9E4 = icon;
    ResolveIndexedResourceHandle(icon, 0);
    // Share one zero for the two word-sized modes across both icons.
    u32 modes = 0;
    for (i = 0; i < 2; ++i) {
        i32 tile = icon_tile + i * 4;
        IndexedResourceSpriteParameters * sprite = new IndexedResourceSpriteParameters(modes, modes);
        ChickenFestivalSpriteParametersOwner * entry = &parameters_9E8[i];
        *entry = sprite;
        sprite->x = 40 + i * 158;
        sprite->y = 14;
        sprite->tile_offset = tile;
        sprite->palette_offset = 4;
        sprite->mosaic = 1;

        if (i == 0) {
            parameters_9E8[i].Get()->flips = 1;
        }
        groups_9F0[i] = handle_9E4.Get()->GetGroupData();
        QueueObjTileTransfer(GetHardwareDmaQueue(&state), groups_9F0[i].tiles.GetData(), tile, 0,
                             groups_9F0[i].tiles.GetByteCount());
        QueueHardwareDmaTransfer(GetHardwareDmaQueue(&state), groups_9F0[i].palettes.GetData(),
                                 OBJ_PLTT_BANKS[4], groups_9F0[i].palettes.GetByteCount());
    }

    backdrop = new IndexedResourceHandle(archive_798.value, 0, 256);
    handle_A30 = backdrop;
    ResolveIndexedResourceHandle(backdrop, 0);
    handle_A30.Get()->SetScrollDelta(144);
    for (i = 0; i < 2; ++i) {
        i32 offset = i * 36;
        IndexedResourceSpriteParameters * sprite = new IndexedResourceSpriteParameters;
        ChickenFestivalSpriteParametersOwner * entry = &parameters_A34[i];
        *entry = sprite;
        sprite->x = 16 + (i << 7);
        sprite->y = 74 - offset;
        sprite->tile_offset = backdrop_tile;
        sprite->palette_offset = 5;
        sprite->mosaic = 1;
    }

    IndexedResourceHandle * versus = new IndexedResourceHandle(archive_79C.value, 0, 256);
    sprite_A7C_handle = versus;
    ResolveIndexedResourceHandle(versus, 0);
    IndexedResourceSpriteParameters * badge = new IndexedResourceSpriteParameters;
    sprite_A7C_parameters = badge;
    badge->x = 96;
    badge->y = 72;
    badge->tile_offset = versus_tile;
    badge->palette_offset = 6;
    badge->mosaic = 1;

    bool first_frame = true;
    bool finishing = false;
    if (phase == 0) {
        do {
            HardwareBlendOwner * fade = &blend;
            UpdateHardwareFrame(this);
            UpdateHardwareInput(&state);
            u32 keys = GetHardwareRepeatedKeys(&state);
            if (first_frame) {
                fade->Begin(0x889, 1, 1);
                GetHardwareCommandList(&state)->Append(fade->object);
                first_frame = false;
            }
            if (finishing) {
                if (!fade->IsQueued())
                    phase = 1;
            } else if ((keys &= A_BUTTON) != 0) {
                // Only A remains set. Recompute the blend owner here instead of reusing the loop address.
                u32 index = (keys >> 1) + 1;
                HardwareBlendOwner * exit_blend = &blend + (index - 1);
                if (!exit_blend->IsQueued()) {
                    finishing = true;
                    exit_blend->End(0x889, 1, 1);
                    GetHardwareCommandList(&state)->Append(exit_blend->object);
                }
            }
            // Keep the fade owner live through the input branch.
            asm("" : : "g"(fade));

            for (i = 0; i < 6; ++i) {
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&state);
                u32 count = buffer->sprite_count;
                if (count < ARRAY_COUNT(buffer->sprites)) {
                    HardwareSpriteOamWords & dest = buffer->sprites[count].words;
                    dest.position_and_mode = names[i].words.position_and_mode;
                    dest.tile_palette = names[i].words.tile_palette;
                    buffer->sprite_count = count + 1;
                }
            }
            {
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&state);
                DrawIndexedResourceSprites(buffer, sprite_96C_group.sprites.Data(),
                                           sprite_96C_group.sprites.Count(),
                                           sprite_96C_parameters.Get());
            }
            {
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&state);
                DrawIndexedResourceSprites(buffer, sprite_994_group.sprites.Data(),
                                           sprite_994_group.sprites.Count(),
                                           sprite_994_parameters.Get());
            }
            if (opponent_indices[round_index]) {
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&state);
                DrawIndexedResourceSprites(buffer, sprite_9BC_group.sprites.Data(),
                                           sprite_9BC_group.sprites.Count(),
                                           sprite_9BC_parameters.Get());
            }
            {
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&state);
                DrawIndexedResourceSprites(buffer, base.sprites.Data(), base.sprites.Count(),
                                           &opponent);
            }

            for (i = 0; i < 2; ++i) {
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&state);
                DrawIndexedResourceSprites(buffer, groups_9F0[i].sprites.Data(),
                                           groups_9F0[i].sprites.Count(), parameters_9E8[i].Get());
            }

            for (i = 0; i < 2; ++i) {
                ChickenFestivalResourceHandleOwner * animation = &handle_A30;
                if (UpdateIndexedResourceHandle(animation->value).flags.group_changed) {
                    groups_A3C[i] = animation->value->GetGroupData();
                    QueueObjTileTransfer(GetHardwareDmaQueue(&state), groups_A3C[i].tiles.GetData(),
                                         backdrop_tile, 0, groups_A3C[i].tiles.GetByteCount());
                    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&state),
                                             groups_A3C[i].palettes.GetData(), OBJ_PLTT_BANKS[5],
                                             groups_A3C[i].palettes.GetByteCount());
                }
                {
                    HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&state);
                    DrawIndexedResourceSprites(buffer, groups_A3C[i].sprites.Data(),
                                               groups_A3C[i].sprites.Count(), parameters_A34[i].Get());
                }
                // Keep the shared handle address live until both DMA and drawing finish.
                asm("" : : "g"(animation));
            }
            if (UpdateIndexedResourceHandle(sprite_A7C_handle.Get()).flags.group_changed) {
                sprite_A7C_group = sprite_A7C_handle.Get()->GetGroupData();
                QueueObjTileTransfer(GetHardwareDmaQueue(&state), sprite_A7C_group.tiles.GetData(),
                                     versus_tile, 0, sprite_A7C_group.tiles.GetByteCount());
                QueueHardwareDmaTransfer(GetHardwareDmaQueue(&state),
                                         sprite_A7C_group.palettes.GetData(), OBJ_PLTT_BANKS[6],
                                         sprite_A7C_group.palettes.GetByteCount());
            }
            {
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&state);
                DrawIndexedResourceSprites(buffer, sprite_A7C_group.sprites.Data(),
                                           sprite_A7C_group.sprites.Count(),
                                           sprite_A7C_parameters.Get());
            }
        } while (phase == 0);
    }

    // Keep the DMA descriptor addresses in their original spill slots across both loops.
    KeepPreviewStackOrder<92>();
}

extern "C" {
extern u8 const gUiTwoLayerBackgroundMap0[];
extern u8 const gUiTwoLayerBackgroundMap1[];
extern u8 const gUiTwoLayerBackgroundTiles[];
extern u16 const gChickenFestivalNameEntryBackgroundPalette[];
u8 * CopyChickenFestivalNamePart(ChickenFestivalMinigameCore *, i32, i32, u8 const *);
}

extern "C" void PrepareChickenFestivalNameDisplay(ChickenFestivalMinigameCore * core, u32 first_tile)
{
    enum {
        LowerLayerBlock = 30,
        UpperLayerBlock = 31,
        BlankBackgroundTile = 1535,
        NameParts = 3,
        NamePartCharacterPairs = 2,
    };
    typedef NewGameTextTileBuffer<4> NamePart;
    i32 part;

    EnableHardwareForcedBlank(core);
    Unpack(gUiTwoLayerBackgroundMap0, BG_SCREEN_BLOCKS[LowerLayerBlock]);
    Unpack(gUiTwoLayerBackgroundMap1, BG_SCREEN_BLOCKS[UpperLayerBlock]);
    Unpack(gUiTwoLayerBackgroundTiles, BG_CHAR_BLOCKS[0]);
    FillHardwareDma3(0, BG_VRAM_TILES[BlankBackgroundTile], TILE_SIZE_4BPP);
    CopyHardwareDma3(gChickenFestivalNameEntryBackgroundPalette, BG_PLTT_BANKS, BG_PLTT_SIZE);

    GetHardwareDisplayState(&core->state)->SetDisplayFlags(
        DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(1,
        BGCNT_PRIORITY(1) | BGCNT_SCREENBASE(UpperLayerBlock) | BGCNT_MOSAIC);
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(2,
        BGCNT_PRIORITY(2) | BGCNT_SCREENBASE(LowerLayerBlock) | BGCNT_MOSAIC);
    GetHardwareDisplayState(&core->state)->SetHorizontalOffset(1, 0);
    GetHardwareDisplayState(&core->state)->SetVerticalOffset(1, 0);

    volatile u16 * const colors = OBJ_PLTT_BANKS[0];
    colors[0] = RGB(0, 31, 0);
    colors[1] = RGB(30, 31, 31) | (1u << 15);
    colors[2] = RGB(20, 25, 31);

    for (part = 0; part < NameParts; ++part) {
        core->name_tiles[part].Clear();
        u8 * name = CopyChickenFestivalNamePart(core, NamePartCharacterPairs,
            part * NamePartCharacterPairs,
            reinterpret_cast<u8 const *>(core->slots[0].presentation.name));
        core->name_tiles[part].DrawStringExt(0, 0,
            reinterpret_cast<char const *>(name), 0, 1);
        QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
            core->name_tiles[part].TileData(),
            OBJ_VRAM_TILES[first_tile + part * NamePart::TileCount],
            core->name_tiles[part].TileBytes());

        core->name_tiles[part + NameParts].Clear();
        name = CopyChickenFestivalNamePart(core, NamePartCharacterPairs,
            part * NamePartCharacterPairs,
            reinterpret_cast<u8 const *>(core->slots[1].presentation.name));
        core->name_tiles[part + NameParts].DrawStringExt(0, 0,
            reinterpret_cast<char const *>(name), 0, 1);
        QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
            core->name_tiles[part + NameParts].TileData(),
            OBJ_VRAM_TILES[first_tile + (NameParts + part) * NamePart::TileCount],
            core->name_tiles[part + NameParts].TileBytes());
    }
}

static inline u32 RandomChickenFestivalChoice(u32 limit)
{
    u32 sample = static_cast<u32>(rand()) & 0xFFFF;
    return (sample * limit) >> 16;
}

void ChickenFestivalMinigameCore::SelectRoundOpponent()
{
    u32 choice = 0;
    i32 index = 0;
    char * player = reinterpret_cast<char *>(&slots[0].presentation);
    char empty_byte = 0;
    char * opponent = reinterpret_cast<char *>(&slots[1].presentation);
    char * player_name = slots[0].presentation.name;
    char * opponent_name = slots[1].presentation.name;
    for (; index < static_cast<i32>(sizeof(ChickenFestivalSlotPresentation)); ++index) {
        player[index] = empty_byte;
        opponent[index] = empty_byte;
    }
    strcpy(player_name, player_entrant.name);
    switch (round_index) {
    case 0:
        choice = RandomChickenFestivalChoice(6);
        break;
    case 1:
        choice = RandomChickenFestivalChoice(7);
        choice += 6;
        break;
    case 2:
        choice = RandomChickenFestivalChoice(7);
        choice += 13;
        break;
    }
    opponent_indices[round_index] = choice;
    strcpy(opponent_name, gText_ChickenFestival_ContestantNames[choice]);
}

extern "C" {
void InitializeChickenFestivalRound(ChickenFestivalMinigameCore *);
void ToggleChickenFestivalPauseOnStart(ChickenFestivalMinigameCore *);
void UpdateChickenFestivalRoundInput(ChickenFestivalMinigameCore *);
void func_080BA284(ChickenFestivalMinigameCore *);
void UpdateChickenFestivalAiAction(ChickenFestivalMinigameCore *, u8);
void UpdateChickenFestivalIdleFacing(ChickenFestivalMinigameCore *, u8);
void CheckChickenFestivalRoundWinner(ChickenFestivalMinigameCore *);
void DrawChickenFestivalCachedArenaSprites(ChickenFestivalMinigameCore *, u32);
}

void ChickenFestivalMinigameCore::UpdateActiveRound()
{
    ObjTileCollectionEntry pause_tiles;
    ObjTileCollectionEntry participant_tiles;
    ObjTileCollectionEntry arena_tiles;
    ObjTileCollectionEntry effect_tiles;
    ObjTileCollectionEntry marker_tiles;
    ObjTileCollectionEntry decoration_tiles;

    pause_tiles.Reset(6);
    u32 pause_tile = GetObjTileIndex(&pause_tiles, pause_tiles.handle);
    participant_tiles.Reset(3);
    u32 participant_tile = participant_tiles.GetTileIndex();
    arena_tiles.Reset(7);
    u32 arena_tile = arena_tiles.GetTileIndex();
    effect_tiles.Reset(3);
    u32 effect_tile = effect_tiles.GetTileIndex();
    marker_tiles.Reset(2);
    decoration_tiles.Reset(3);
    ObjPaletteCollectionEntry palette;

    sprite_8F4_handle = new IndexedResourceHandle(archive_780.value, 0, 256);
    sprite_8F4_parameters = new IndexedResourceSpriteParameters;
    ResolveIndexedResourceHandle(sprite_8F4_handle.Get(), 0);
    sprite_8F4_parameters.Get()->x = 64;
    sprite_8F4_parameters.Get()->y = 64;
    sprite_8F4_parameters.Get()->tile_offset = pause_tile;
    sprite_8F4_parameters.Get()->palette_offset = palette_724.GetIndex();
    sprite_8F4_group = sprite_8F4_handle.Get()->GetGroupData();

    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&this->state);
        void const * data = sprite_8F4_group.tiles.GetData();
        u32 index = pause_tile;
        u32 bytes = sprite_8F4_group.tiles.GetByteCount();
        HardwareDmaQueue * pending = queue;
        DmaTransferDescriptor transfer;
        TransferChickenGraphics(pending, transfer, data, index, OBJ_VRAM0, bytes);
    }

    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&this->state);
        void const * data = sprite_8F4_group.palettes.GetData();
        u32 index = palette_724.GetIndex();
        u32 bytes = sprite_8F4_group.palettes.GetByteCount();
        HardwareDmaQueue * pending = queue;
        DmaTransferDescriptor transfer;
        TransferChickenGraphics(pending, transfer, data, index, OBJ_PLTT, bytes);
    }

    InitializeChickenFestivalRound(this);

    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&this->state);
        void const * data = group_AA8.tiles.GetData();
        u32 index = marker_tiles.GetTileIndex();
        u32 bytes = group_AA8.tiles.GetByteCount();
        HardwareDmaQueue * pending = queue;
        DmaTransferDescriptor transfer;
        TransferChickenGraphics(pending, transfer, data, index, OBJ_VRAM0, bytes);
    }

    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&this->state);
        void const * data = group_ACC.tiles.GetData();
        u32 index = decoration_tiles.GetTileIndex();
        u32 bytes = group_ACC.tiles.GetByteCount();
        HardwareDmaQueue * pending = queue;
        DmaTransferDescriptor transfer;
        TransferChickenGraphics(pending, transfer, data, index, OBJ_VRAM0, bytes);
    }

    i32 i;
    for (i = 0; i < 10; ++i) {
        if (i < 8)
            parameters_AEC[i].Get()->tile_offset = decoration_tiles.GetTileIndex();
        else
            parameters_AEC[i].Get()->tile_offset = marker_tiles.GetTileIndex();
        parameters_AEC[i].Get()->mosaic = 1;
    }
    for (i = 0; i < 10; ++i) {
        if (i < 8) {
            HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&this->state);
            DrawIndexedResourceSprites(buffer, group_ACC.sprites.Data(), group_ACC.sprites.Count(),
                                       parameters_AEC[i].Get());
        } else {
            ChickenFestivalSlot const & slot = slots[i - 8];
            parameters_AEC[i].Get()->x = slot.y_q8 >> 8;
            parameters_AEC[i].Get()->y = slot.x_q8 >> 8;
            parameters_AEC[i].Get()->priority = slot.unk_29;
            HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&this->state);
            DrawIndexedResourceSprites(buffer, group_AA8.sprites.Data(), group_AA8.sprites.Count(),
                                       parameters_AEC[i].Get());
        }
    }

    for (i = 0; i < 2; ++i) {
        parameters_924[i].Get()->tile_offset = effect_tile + i * 4;

        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&this->state);
            void const * data = groups_92C[i].tiles.GetData();
            u32 index = effect_tile + i * 4;
            u32 bytes = groups_92C[i].tiles.GetByteCount();
            DmaTransferDescriptor transfer;
            TransferChickenGraphics(queue, transfer, data, index, OBJ_VRAM0, bytes);
        }
    }
    DrawChickenFestivalCachedArenaSprites(this, arena_tile);

    u8 participant;
    while (phase == 2) {
        UpdateHardwareFrame(this);
        UpdateHardwareInput(&this->state);
        ToggleChickenFestivalPauseOnStart(this);

        if (!paused) {
            UpdateChickenFestivalRoundInput(this);
            func_080BA284(this);

            for (participant = 0; participant < 2; ++participant) {

                slots[participant].ring_boundary_result = GetChickenFestivalRingBoundaryResult(
                    this, slots[participant].y_q8, slots[participant].x_q8);
                if (!slots[participant].unk_30) {
                    if (slots[participant].unk_2C[1] && !slots[participant].unk_2C[2]) {
                        if (participant == 0)
                            UpdateChickenFestivalAttack(this, 0, 1);
                        else
                            UpdateChickenFestivalAttack(this, 1, 0);
                    }
                    if (slots[participant].unk_2C[2] == 1)
                        UpdateChickenFestivalParticipantAction(this, participant);
                    if (!slots[participant].unk_30)
                        continue;
                }

                if (slots[participant].unk_24[1] > unk_B59) {
                    SelectChickenFestivalParticipantAction(&slots[participant]);
                    slots[participant].unk_24[1] = 0;
                }
                // The action dispatcher compares the stored choice as a signed word.
                switch (static_cast<i32>(slots[participant].action_choice)) {
                case 0:
                    music_player_2.StartIfChangedOrPaused(AUDIO_SFX_CHICKEN_CLUCK);
                    UpdateChickenFestivalAiAction(this, participant);
                    break;
                case 1:
                    if (!slots[participant].unk_24[1])
                        SetSlotState2(participant);
                    break;
                case 2:
                    if (!slots[participant].unk_24[1])
                        SetSlotState4(participant);
                    break;
                case 3:
                    if (!slots[participant].unk_24[1])
                        UpdateChickenFestivalIdleFacing(this, participant);
                    break;
                }

                // Each action advances both timers, even when both chickens act in one frame.
                ++slots[0].unk_24[1];
                ++slots[1].unk_24[1];
            }
            CheckChickenFestivalRoundWinner(this);
            UpdateParticipantSlots();
        } else {
            HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&this->state);
            DrawIndexedResourceSprites(buffer, sprite_8F4_group.sprites.Data(),
                                       sprite_8F4_group.sprites.Count(), sprite_8F4_parameters.Get());
        }

        // The vertical screen position determines which chicken is submitted first.
        for (participant = 0; participant < 2; ++participant) {
            if (slots[0].x_q8 > slots[1].x_q8)
                DrawChickenFestivalParticipant(this, participant, participant_tile);
            else
                DrawChickenFestivalParticipant(this, 1 - participant, participant_tile);
            if (!slots[participant].presentation.effect_active)
                continue;

            parameters_924[participant].Get()->x = (slots[participant].y_q8 >> 8) - 9;
            parameters_924[participant].Get()->y = (slots[participant].x_q8 >> 8) - 32;
            if (UpdateIndexedResourceHandle(handles_91C[participant].Get()).flags.group_changed) {
                groups_92C[participant] = handles_91C[participant].Get()->GetGroupData();
                {
                    HardwareDmaQueue * queue = GetHardwareDmaQueue(&this->state);
                    void const * data = groups_92C[participant].tiles.GetData();
                    u32 tile = participant * 4 + effect_tile;
                    u32 bytes = groups_92C[participant].tiles.GetByteCount();
                    HardwareDmaQueue * pending = queue;
                    DmaTransferDescriptor transfer;
                    TransferChickenGraphics(pending, transfer, data, tile, OBJ_VRAM0, bytes);
                }
                {
                    HardwareDmaQueue * queue = GetHardwareDmaQueue(&this->state);
                    void const * data = groups_92C[participant].palettes.GetData();
                    u32 bank = palette_71C.GetIndex();
                    u32 bytes = groups_92C[participant].palettes.GetByteCount();
                    DmaTransferDescriptor transfer;
                    TransferChickenGraphics(queue, transfer, data, bank, OBJ_PLTT, bytes);
                }
            }
            HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&this->state);
            DrawIndexedResourceSprites(buffer, groups_92C[participant].sprites.Data(),
                                       groups_92C[participant].sprites.Count(),
                                       parameters_924[participant].Get());
        }

        DrawChickenFestivalArenaSprites(this, arena_tile);
        for (i = 0; i < 10; ++i) {
            if (i < 8) {
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&this->state);
                DrawIndexedResourceSprites(buffer, group_ACC.sprites.Data(), group_ACC.sprites.Count(),
                                           parameters_AEC[i].Get());
            } else {
                ChickenFestivalSlot const & slot = slots[i - 8];
                parameters_AEC[i].Get()->x = slot.y_q8 >> 8;
                parameters_AEC[i].Get()->y = slot.x_q8 >> 8;
                parameters_AEC[i].Get()->priority = slot.unk_29;
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&this->state);
                DrawIndexedResourceSprites(buffer, group_AA8.sprites.Data(), group_AA8.sprites.Count(),
                                           parameters_AEC[i].Get());
            }
        }
    }
}

extern "C" void InitializeChickenFestivalRound(ChickenFestivalMinigameCore * core)
{
    GetHardwareDisplayState(&core->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG1_ON | DISPCNT_BG2_ON
        | DISPCNT_BG3_ON | DISPCNT_OBJ_ON);
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(1,
        BGCNT_PRIORITY(1) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(31));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(2,
        BGCNT_PRIORITY(3) | BGCNT_MOSAIC | BGCNT_SCREENBASE(30));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(3,
        BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(29));
    for (u8 index = 0; index < 2; ++index) {
        core->slots[index].unk_2C[0] = 0;
        core->slots[index].unk_1C = 0;
        core->slots[index].unk_1D = 0;
        core->slots[index].unk_2C[1] = 0;
        core->slots[index].unk_2C[2] = 0;
        core->slots[index].y_q8 = 120 << 8;
        core->slots[index].x_q8 = (index * 24 + 58) << 8;
        core->slots[index].movement_step = core->default_movement_step;
        core->slots[index].unk_2F = 0;
        core->slots[index].state = 2;
        core->slots[index].cached_state = 2;
        core->slots[index].unk_31 = 1;
        core->slots[index].action_choice = 3;
        core->slots[index].flags = 0;
        core->slots[index].unk_24[0] = 0;
        core->slots[index].unk_30 = 1;
        core->slots[index].unk_24[1] = 0;
        core->slots[index].unk_26 = 0;
        core->slots[index].ai_turn_ticks = core->ai_turn_interval;
        core->slots[index].ai_action_ticks = 2;
        core->slots[index].unk_29 = 1;
        core->slots[index].presentation.effect_active = 0;
    }
    core->slots[0].direction = ChickenFestivalSlot::DIRECTION_RIGHT;
    core->slots[0].cached_direction = ChickenFestivalSlot::DIRECTION_UP;
    core->slots[1].direction = ChickenFestivalSlot::DIRECTION_LEFT;
    core->slots[1].cached_direction = ChickenFestivalSlot::DIRECTION_DOWN;

    LoadChickenFestivalParticipantGraphic(core, 0);
    LoadChickenFestivalParticipantGraphic(core, 1);
    core->round_sprite_frames[0] = core->round_sprite_frames[1] = 1;
    core->match_sprite_frame = 0;

    switch (core->round_index) {
    case 0:
        if (core->player_entrant.year == 0) {
            core->slots[1].affection = RandomChickenFestivalChoice(86);
        }
        else
            core->slots[1].affection = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
        break;
    case 1:
        if (core->player_entrant.year == 0) {
            core->slots[1].affection = RandomChickenFestivalChoice(171);
        }
        else
            core->slots[1].affection = (static_cast<u32>(rand()) & 0xFFFF) >> 8;
        break;
    case 2:
        if (core->player_entrant.year == 0)
            core->slots[1].affection = (static_cast<u32>(rand()) & 0xFFFF) >> 8;
        else {
            u32 range = 85;
            u32 scaled_roll = (static_cast<u32>(rand()) & 0xFFFF) * range;
            u8 & opponent_affection = core->slots[1].affection;
            opponent_affection = (scaled_roll >> 16) + 171;
        }
        break;
    }
    core->slots[0].affection = core->player_entrant.affection;
    core->opponent_response_ticks = 0;
}

void ChickenFestivalMinigameCore::PrepareRoundDisplay()
{
    GetHardwareDisplayState(&this->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON
        | DISPCNT_BG3_ON | DISPCNT_OBJ_ON);
    GetHardwareDisplayState(&this->state)->SetBackgroundFlags(1,
        BGCNT_PRIORITY(1) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(31));
    GetHardwareDisplayState(&this->state)->SetBackgroundFlags(2,
        BGCNT_PRIORITY(3) | BGCNT_MOSAIC | BGCNT_SCREENBASE(30));
    GetHardwareDisplayState(&this->state)->SetBackgroundFlags(3,
        BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(29));
    FillHardwareDma3(0, &BG_CHAR_BLOCKS[2][BG_CHAR_SIZE - TILE_SIZE_4BPP], TILE_SIZE_4BPP);
    UiStateOwner * window = ui_state.Get();
    HardwareInputState * input = &GetHardwareCoreState(&this->state)->input;
    HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&this->state);
    HardwareDisplayState * display = GetHardwareDisplayState(&this->state);
    HardwareLinkedList * commands = GetHardwareCommandList(&this->state);
    HardwareInterruptList * interrupts = GetHardwareInterruptList(&this->state);
    window->Update(input, sprites, display, commands, interrupts, nullptr);
    slots[1].unk_31 = 1;
    slots[0].unk_31 = 1;
}

void ChickenFestivalMinigameCore::UpdateRoundResult()
{
    ui_state = nullptr;
    {
        void * storage = ::operator new(sizeof(UiStateOwner));
        ObjTileCollection tiles;
        ObjPaletteCollection palettes;
        ui_state = ConstructUiStateOwner(storage, 0, 15, 0, 0, tiles, palettes);
    }
    ui_state.Get()->ShowPortrait(0);

    ObjTileCollectionEntry participant_tiles;
    ObjTileCollectionEntry arena_tiles;
    ObjTileCollectionEntry result_tiles;
    ObjTileCollectionEntry reserved_tiles_0;
    ObjTileCollectionEntry reserved_tiles_1;
    participant_tiles.Reset(3);
    u32 participant_tile_index = participant_tiles.GetTileIndex();
    arena_tiles.Reset(7);
    u32 arena_tile_index = arena_tiles.GetTileIndex();
    result_tiles.Reset(5);
    ObjPaletteCollectionEntry result_palette;

    winner_message[0] = '\0';
    if (slots[1].ring_boundary_result < 0)
        winner_message += slots[0].presentation.name;
    else
        winner_message += slots[1].presentation.name;

    enum { WINNER_MESSAGE_DELAY = 180 };
    i32 resume_timer = WINNER_MESSAGE_DELAY + 1;
    i32 message_step = 0;
    PrepareRoundDisplay();
    InitializeChickenFestivalRoundOverlaySprites(this, result_palette);
    DrawChickenFestivalParticipant(this, 0, participant_tile_index);
    DrawChickenFestivalParticipant(this, 1, participant_tile_index);
    LoadChickenFestivalArenaSprites(this, arena_tile_index);
    music_player_3.StartOrContinue(AUDIO_SEQUENCE_180);

    bool fading_out = false;
    while (phase == 3) {
        GameSceneTalkWindowOwner & dialogue = ui_state;
        UpdateHardwareFrame(this);
        UpdateHardwareInput(&this->state);
        i32 previous_state = dialogue.Get()->GetState();
        UiStateOwner const * window = dialogue.Get();
        HardwareInputState * input = &GetHardwareCoreState(&this->state)->input;
        HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&this->state);
        HardwareDisplayState * display = GetHardwareDisplayState(&this->state);
        HardwareLinkedList * commands = GetHardwareCommandList(&this->state);
        HardwareInterruptList * interrupts = GetHardwareInterruptList(&this->state);
        HardwareMusicPlayerSlot * music = &music_player_1;
        i32 state = window->Update(input, sprites, display, commands, interrupts, music);

        if (fading_out) {
            if (!blend.IsQueued())
                phase = 0;
        } else {
            switch (state) {
            case 0:
                if (message_step >= 2) {
                    fading_out = true;
                    blend.End(0x889, 1, 1);
                    GetHardwareCommandList(&this->state)->Append(blend.object);
                    if (slots[1].ring_boundary_result < 0) {
                        if (round_index < 2) {
                            ++round_index;
                        } else {
                            finished = true;
                            won = true;
                        }
                    } else {
                        finished = true;
                    }
                } else {
                    OpenUiWindow(dialogue.Get());
                }
                break;
            case 3:
                if (previous_state != 1) {
                    CloseUiWindow(dialogue.Get());
                } else {
                    switch (message_step) {
                    case 0:
                        SetUiWindowText(dialogue.Get(),
                            gText_HarvestSpriteMiniGame_ChickenFestival_Stop);
                        message_step = 1;
                        break;
                    case 1:
                        music_player_3.Stop();
                        round_sprite_frames[0] = 0;
                        round_sprite_frames[1] = 1;
                        match_sprite_frame = 0;
                        winner_message += gText_HarvestSpriteMiniGame_ChickenFestival_WinnerSuffix;
                        SetUiWindowText(dialogue.Get(), winner_message);
                        dialogue.Get()->DisableResume();
                        resume_timer = 0;
                        ++message_step;
                        break;
                    }
                }
                break;
            }
        }

        if (resume_timer < WINNER_MESSAGE_DELAY)
            ++resume_timer;
        if (resume_timer == WINNER_MESSAGE_DELAY)
            dialogue.Get()->EnableResume();

        for (i32 i = 0; i < 2; ++i) {
            if (slots[0].ring_boundary_result < 0)
                DrawChickenFestivalParticipant(this, 1 - i, participant_tile_index);
            else
                DrawChickenFestivalParticipant(this, i, participant_tile_index);
        }
        DrawChickenFestivalArenaSprites(this, arena_tile_index);
        for (i32 i = 0; i < 10; ++i) {
            if (i < 8) {
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&this->state);
                DrawIndexedResourceSprites(buffer, group_ACC.sprites.Data(),
                    group_ACC.sprites.Count(), parameters_AEC[i].Get());
            } else {
                ChickenFestivalSlot const & slot = slots[i - 8];
                parameters_AEC[i].Get()->x = slot.y_q8 >> 8;
                parameters_AEC[i].Get()->y = slot.x_q8 >> 8;
                parameters_AEC[i].Get()->priority = slot.unk_29;
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&this->state);
                DrawIndexedResourceSprites(buffer, group_AA8.sprites.Data(),
                    group_AA8.sprites.Count(), parameters_AEC[i].Get());
            }
        }
    }
}

extern "C" u16 func_080B8DAC(ChickenFestivalMinigameCore * core, i32 a, i32 b, u8 c)
{
    if (c == 1)
        c = core->round_index + 1;

    return gUnk_HarvestSpriteMiniGameChickenFestivalValues[c][a]
         + gUnk_HarvestSpriteMiniGameChickenFestivalOffsets[b];
}

extern "C" void LoadChickenFestivalParticipantGraphic(ChickenFestivalMinigameCore * core, u8 index)
{
    const i16 scroll_delta = 0x100;
    core->handles_7A4[index] = new IndexedResourceHandle(core->archive_77C.value, 0, scroll_delta);
    core->parameters_7AC[index] = new IndexedResourceSpriteParameters;

    IndexedResourceHandle * handle = core->handles_7A4[index].Get();
    ResolveIndexedResourceHandle(handle,
        func_080B8DAC(core, core->slots[index].state, core->slots[index].direction, index));
    core->handles_7A4[index].Get()->SetScrollDelta(scroll_delta);
}

extern "C" void DrawChickenFestivalParticipant(ChickenFestivalMinigameCore * core, u8 index,
                                               u32 first_tile)
{
    if (core->slots[index].cached_direction != core->slots[index].direction
        || core->slots[index].cached_state != core->slots[index].state) {
        core->slots[index].cached_direction = core->slots[index].direction;
        core->slots[index].cached_state = core->slots[index].state;
        ResolveIndexedResourceHandle(
            core->handles_7A4[index].Get(),
            func_080B8DAC(core, core->slots[index].state, core->slots[index].direction, index));
    }

    u32 changed = core->slots[index].unk_31 != 0;
    IndexedResourceUpdateResult update = UpdateIndexedResourceHandle(core->handles_7A4[index].Get());
    // The original tests the low byte of the group-change flags.
    changed |= ((static_cast<u8>(update.value) >> 1) & 1);
    core->slots[index].unk_31 = changed;

    IndexedResourceGroupResult group = core->handles_7A4[index].Get()->GetGroupData();
    IndexedResourceSpriteParameters parameters;
    DmaTransferDescriptor copy;
    u32 state;
    // Keep the copied sprite parameters and the state in the same Thumb allocation scope.
    THUMB_REGISTER_SCOPE(1,
        parameters = *core->parameters_7AC[index].Get();
        parameters.x = core->slots[index].y_q8 >> 8;
        state = core->slots[index].state;);
    if (state != 5)
        parameters.y = core->slots[index].x_q8 >> 8;
    else
        parameters.y = core->slots[index].unk_2A >> 8;
    u32 tile;
    parameters.tile_offset = tile = first_tile + index * 4;
    parameters.palette_offset = core->palettes_72C[index].GetIndex();
    parameters.mosaic = 1;
    parameters.priority = core->slots[index].unk_29;
    {
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        // Retain the record pointer while resolving the optional sprite count.
        HardwareSpriteOamRecord * records = group.sprites.data;
        HardwareSpriteOamRecord * data = records;
        u32 count = group.sprites.Count();
        DrawIndexedResourceSprites(buffer, data, count, &parameters);
    }

    // Keep queue acquisition separate from the tile and palette lookups.
    if (core->slots[index].unk_31) {
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourceTileRange const * tiles = &group.tiles;
            IndexedResourceTileUnit const * data = tiles->data;
            u32 size = tiles->GetByteCount();
            HardwareDmaQueue * pending = queue;
            TransferChickenGraphics(pending, copy, data, tile, OBJ_VRAM0, size);
        }
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourcePaletteBank const * palette = group.palettes.data;
            u32 bank = core->palettes_72C[index].GetIndex();
            u32 size = group.palettes.GetByteCount();
            HardwareDmaQueue * pending = queue;
            TransferChickenGraphics(pending, copy, palette, bank, OBJ_PLTT, size);
        }
        core->slots[index].unk_31 = 0;
    }
}

extern "C" void UpdateChickenFestivalOpponentResponse(ChickenFestivalMinigameCore * core)
{
    if (core->slots[1].state <= 1) {
        if (IsChickenFestivalTargetInCone(core, core->slots[1].y_q8, core->slots[1].x_q8,
            core->slots[1].direction, core->slots[0].y_q8, core->slots[0].x_q8,
            core->cone_radii[1], core->cone_half_angle)) {
            if (core->slots[1].affection > 80) {
                u32 roll = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
                if (roll < core->response_thresholds[0].high_affection)
                    func_080B9428(core);
            } else {
                u32 roll = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
                if (roll > core->response_thresholds[0].low_affection)
                    func_080B9428(core);
            }
        } else if (core->GetRelativeTargetDirection(1, 0) == 0) {
            if (core->slots[1].affection > 80) {
                u32 roll = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
                if (roll < core->response_thresholds[1].high_affection)
                    func_080B9428(core);
            } else {
                u32 roll = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
                if (roll > core->response_thresholds[1].low_affection)
                    func_080B9428(core);
            }
        } else if (core->slots[1].affection > 80) {
            u32 roll = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
            if (roll > core->response_thresholds[2].high_affection)
                func_080B9428(core);
        } else {
            u32 roll = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
            if (roll < core->response_thresholds[2].low_affection)
                func_080B9428(core);
        }
    } else if (core->slots[1].affection > 80) {
        u32 roll = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
        if (roll < core->response_thresholds[3].high_affection)
            func_080B9428(core);
    } else {
        u32 roll = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
        if (roll > core->response_thresholds[3].low_affection)
            func_080B9428(core);
    }
}

extern "C" void func_080B9428(ChickenFestivalMinigameCore * self)
{
    self->slots[1].unk_2C[0] = 1;

    if (self->slots[1].state > 1)
    {
        return;
    }

    self->slots[1].unk_30 = 0;
    self->slots[1].unk_1C = 0;
    self->slots[1].unk_2C[1] = 1;
    self->slots[1].state = 5;

    self->music_player_2.Start(0xCC);
}

extern "C" i32 GetChickenFestivalRingBoundaryResult(ChickenFestivalMinigameCore *, u32 y_q8, u32 x_q8)
{
    u32 y_bits = y_q8 << 16;
    u32 x_bits = x_q8 << 16;
    i32 a;
    i32 b;
    i32 v;

    a = (y_bits >> 24) - 120;
    b = (x_bits >> 24) - 76;
    v = 0x384000 - (a * a * 1600 + b * b * 2304);

    if ((u32)(v - 1) <= 0x2c6fe)
        v = 0;

    return v;
}

extern "C" void func_080B97FC(ChickenFestivalMinigameCore * self, u8 flag);
extern "C" void func_080B9828(ChickenFestivalMinigameCore * self, u8 flag);

extern "C" void UpdateChickenFestivalAttack(ChickenFestivalMinigameCore * core,
    u8 index, u8 target_index)
{
    ++core->slots[index].unk_1C;
    ++core->slots[index].unk_1D;
    if (core->slots[index].unk_1D < core->cone_radii[0])
    {
        if (core->slots[target_index].state == 5)
        {
            if (IsChickenFestivalTargetInCone(core, core->slots[target_index].y_q8, core->slots[target_index].x_q8,
                    core->slots[target_index].direction, core->slots[index].y_q8, core->slots[index].x_q8,
                    core->cone_radii[1], core->cone_half_angle)
                && IsChickenFestivalTargetInCone(core, core->slots[index].y_q8, core->slots[index].x_q8,
                    core->slots[index].direction, core->slots[target_index].y_q8, core->slots[target_index].x_q8,
                    core->cone_radii[1], core->cone_half_angle))
            {
                core->slots[index].unk_2C[1] = 0;
                core->slots[index].unk_2C[2] = 1;
                core->slots[target_index].unk_2C[1] = 0;
                core->slots[target_index].unk_2C[2] = 1;
                core->slots[target_index].unk_30 = 0;
                core->slots[index].unk_24[0] = 0;
                core->slots[target_index].unk_24[0] = 0;
                ResolveChickenFestivalClash(core);
                return;
            }
        }
    }
    else
    {
        if (IsChickenFestivalTargetInCone(core, core->slots[index].y_q8, core->slots[index].x_q8,
            core->slots[index].direction, core->slots[target_index].y_q8, core->slots[target_index].x_q8,
            core->cone_radii[1], core->cone_half_angle))
        {
            func_080B97FC(core, index);
            ResolveIndexedResourceHandle(core->handles_91C[target_index].Get(), 2);
            core->slots[target_index].presentation.effect_active = 1;
            core->slots[index].unk_2F = 1;
            core->slots[index].unk_2C[1] = 0;
            core->slots[index].unk_2C[2] = 1;
            core->slots[target_index].unk_2C[1] = 0;
            core->slots[target_index].unk_2C[2] = 1;
            core->slots[target_index].unk_30 = 0;
            core->slots[target_index].unk_24[0] = 0;
            return;
        }
    }
    if (core->slots[index].unk_1D > 1)
        core->slots[index].unk_1D = 0;
    if (core->slots[index].unk_1C > 59)
    {
        core->slots[index].unk_1C = 0;
        func_080B9828(core, index);
        core->slots[index].unk_2F = 0;
        core->slots[index].unk_2C[1] = 0;
        core->slots[index].unk_2C[2] = 1;
        core->music_player_3.Start(0xB5);
    }
}

extern "C" bool IsChickenFestivalTargetInCone(ChickenFestivalMinigameCore const *,
    u16 origin_y, u16 origin_x, i32 direction, u16 target_y, u16 target_x,
    u8 radius, u16 half_angle)
{
    // The downward cone wraps around zero on the 16-bit angle circle.
    u32 wrapped_half_width = half_angle;
    i32 signed_half_width = static_cast<u16>(wrapped_half_width);
    i32 dy = (target_y >> 8) - (origin_y >> 8);
    i32 dx = (origin_x >> 8) - (target_x >> 8);
    if (dy * dy + dx * dx > radius * radius)
        return false;
    u16 angle = ArcTan2(dy, dx);
    i32 lower_bound;
    if (direction == ChickenFestivalSlot::DIRECTION_DOWN) {
        if (angle < wrapped_half_width)
            return true;
        lower_bound = 0x10000 - wrapped_half_width;
    } else {
        i32 center = direction;
        if (center == ChickenFestivalSlot::DIRECTION_UP)
            center = ChickenFestivalSlot::DIRECTION_DOWN;
        ++center;
        center <<= 14;
        if (angle >= signed_half_width + center)
            return false;
        lower_bound = center - signed_half_width;
    }
    if (angle <= lower_bound)
        return false;
    return true;
}

extern "C" void ResolveChickenFestivalClash(ChickenFestivalMinigameCore * core)
{
    u32 percentage_range = 100;
    u32 roll = (percentage_range * (static_cast<u32>(rand()) & 0xFFFF)) >> 16;
    if (core->slots[0].affection > core->slots[1].affection) {
        if (roll < 90) {
            core->slots[0].flags = 3;
            ResolveIndexedResourceHandle(core->handles_91C[1].value, 2);
            core->slots[1].presentation.effect_active = 1;
            core->slots[1].flags = 5;
        } else {
            core->slots[0].flags = 5;
            ResolveIndexedResourceHandle(core->handles_91C[0].value, 2);
            core->slots[0].presentation.effect_active = 1;
            core->slots[1].flags = 3;
        }
    } else {
        if (roll >= 90) {
            core->slots[0].flags = 3;
            ResolveIndexedResourceHandle(core->handles_91C[1].value, 2);
            core->slots[1].presentation.effect_active = 1;
            core->slots[1].flags = 5;
        } else {
            core->slots[0].flags = 5;
            ResolveIndexedResourceHandle(core->handles_91C[0].value, 2);
            core->slots[0].presentation.effect_active = 1;
            core->slots[1].flags = 3;
        }
    }
    for (i32 index = 0; index < 2; ++index) {
        if (core->slots[index].flags == 5)
            core->slots[index].unk_2F = 0;
        else
            core->slots[index].unk_2F = 1;
    }
}

extern "C" void func_080B97FC(ChickenFestivalMinigameCore * self, u8 flag)
{
    if (flag != 0)
    {
        self->slots[0].flags = 4;
        self->slots[1].flags = 2;
    }
    else
    {
        self->slots[0].flags = 2;
        self->slots[1].flags = 4;
    }
}

extern "C" void func_080B9828(ChickenFestivalMinigameCore * self, u8 flag)
{
    if (flag)
        self->slots[1].flags = 1;
    else
        self->slots[0].flags = 1;
}

static inline void ResetChickenFestivalParticipantAction(ChickenFestivalMinigameCore * core,
    u32 index)
{
    core->slots[index].unk_24[0] = 0;
    core->slots[index].flags = 0;
    core->slots[index].unk_30 = 1;
    core->slots[index].unk_2C[2] = 0;
    core->slots[index].movement_step = core->default_movement_step;
    core->slots[index].unk_24[1] = core->unk_B59 + 1;
}

extern "C" void UpdateChickenFestivalParticipantAction(ChickenFestivalMinigameCore * core, u8 index)
{
    u8 other = index + 1;
    if (other > 1)
        other = 0;
    if (static_cast<u8>(core->slots[index].unk_1C - 1) <= 58 && core->slots[index].state == 5) {
        if (++core->slots[index].unk_1C > 59) {
            core->slots[index].unk_1C = 0;
            core->music_player_3.Start(181);
        }
        return;
    }

    switch (core->slots[index].flags) {
    case 0:
        core->slots[index].unk_30 = 1;
        core->slots[index].unk_2C[2] = 0;
        break;
    case 1:
        if (core->slots[index].unk_24[0] < core->unk_B75) {
            core->slots[index].movement_step = core->unk_B60;
            core->slots[index].state = 1;
        } else
            ResetChickenFestivalParticipantAction(core, index);
        break;
    case 2:
        if (core->slots[index].unk_24[0] < core->unk_B74 - 60) {
            core->slots[index].movement_step = core->unk_B62;
            core->slots[index].state = 1;
        } else
            ResetChickenFestivalParticipantAction(core, index);
        break;
    case 3:
        if (core->slots[index].unk_24[0] < 60) {
            core->slots[index].state = 5;
            core->slots[index].unk_1C = 1;
            core->slots[index].unk_24[0] = 60;
        } else if (core->slots[index].unk_24[0] < core->unk_B76) {
            core->slots[index].movement_step = core->unk_B64;
            core->slots[index].state = 1;
        } else
            ResetChickenFestivalParticipantAction(core, index);
        break;
    case 4:
        if (core->slots[index].unk_24[0] < 60) {
            if (core->slots[index].unk_24[0] == 0) {
                if (core->slots[index].state <= 1)
                    core->slots[index].movement_step = core->unk_B66;
                if (core->slots[index].state == 2 || core->slots[index].state == 4)
                    core->slots[index].movement_step = core->unk_B64;
            }
            core->slots[index].state = 3;
        } else if (core->slots[index].unk_24[0] < core->unk_B74) {
            if (core->slots[index].unk_24[0] == 60)
                core->slots[index].direction = core->slots[other].direction;
            core->slots[index].state = 1;
        } else {
            core->slots[index].presentation.effect_active = 0;
            ResetChickenFestivalParticipantAction(core, index);
        }
        break;
    case 5:
        if (core->slots[index].unk_24[0] < 30)
            core->slots[index].state = 3;
        else if (core->slots[index].unk_24[0] < core->unk_B77 - 60) {
            if (core->slots[index].unk_24[0] == 30)
                core->slots[index].direction = core->slots[other].direction;
            core->slots[index].movement_step = core->unk_B68;
            core->slots[index].state = 1;
        } else {
            core->slots[index].presentation.effect_active = 0;
            ResetChickenFestivalParticipantAction(core, index);
        }
        break;
    }
    ++core->slots[index].unk_24[0];
}

void ChickenFestivalMinigameCore::UpdateParticipantSlots()
{
    for (u32 index = 0; index < 2; ++index) {
        switch (slots[index].state) {
        case 1:
            slots[index].Move();
            break;
        case 2:
            func_080BA1F4(&slots[index]);
            break;
        case 4:
            func_080BA1F8(&slots[index]);
            break;
        case 0:
            func_080BA1FC(&slots[index]);
            break;
        case 3:
            func_080BA200(&slots[index]);
            break;
        case 5:
            UpdateChickenFestivalState5Offset(&slots[index]);
            break;
        }
    }
}

extern "C" void UpdateChickenFestivalAiAction(ChickenFestivalMinigameCore * core, u8 index)
{
    u8 target = index + 1;
    if (target > 1)
        target -= 2;

    i32 direction = core->slots[index].direction;
    i32 affection_roll = (static_cast<u32>(rand()) & 0xFFFF) >> 8;
    if (core->slots[index].ai_turn_ticks > core->ai_turn_interval - 1) {
        core->slots[index].ai_turn_ticks = 0;
        if (affection_roll <= core->slots[index].affection) {
            i32 roll = RandomChickenFestivalChoice(100);
            switch (static_cast<i32>(core->GetRelativeTargetDirection(index, target))) {
            case 0:
                if (roll >= 90 && roll <= 94)
                    // Give the facing pointer priority over the new direction in Thumb code.
                    THUMB_REGISTER_SCOPE(9, direction = core->slots[index].direction + 3;);
                else if (roll >= 95 && roll <= 99)
                    direction = core->slots[index].direction + 1;
                break;
            case 1:
                if (roll >= 95 && roll <= 99)
                    direction = core->slots[index].direction + 2;
                else if (roll <= 89)
                    direction = core->slots[index].direction + 1;
                break;
            case 2:
                if (roll >= 90 && roll <= 94)
                    direction = core->slots[index].direction + 3;
                else if (roll >= 95 && roll <= 99)
                    direction = core->slots[index].direction + 1;
                else
                    direction = core->slots[index].direction + 2;
                break;
            case 3:
                if (roll >= 95 && roll <= 99)
                    direction = core->slots[index].direction + 2;
                else if (roll <= 89)
                    direction = core->slots[index].direction + 3;
                break;
            }
        } else {
            i32 roll = RandomChickenFestivalChoice(100);
            switch (static_cast<i32>(core->GetRelativeTargetDirection(index, target))) {
            case 0:
                if (roll >= 75 && roll <= 79)
                    direction = core->slots[index].direction + 2;
                else if (roll >= 80 && roll <= 89)
                    direction = core->slots[index].direction + 3;
                else if (roll >= 90 && roll <= 99)
                    direction = core->slots[index].direction + 1;
                break;
            case 1:
                if (roll >= 10 && roll <= 19)
                    direction = core->slots[index].direction + 2;
                else if (roll >= 20 && roll <= 24)
                    direction = core->slots[index].direction + 3;
                else if (roll >= 25 && roll <= 99)
                    direction = core->slots[index].direction + 1;
                break;
            case 2:
                if (roll >= 5 && roll <= 79)
                    direction = core->slots[index].direction + 2;
                else if (roll >= 80 && roll <= 89)
                    direction = core->slots[index].direction + 3;
                else if (roll >= 90 && roll <= 99)
                    direction = core->slots[index].direction + 1;
                break;
            case 3:
                if (roll >= 10 && roll <= 19)
                    direction = core->slots[index].direction + 2;
                else if (roll >= 20 && roll <= 94)
                    direction = core->slots[index].direction + 3;
                else if (roll >= 95 && roll <= 99)
                    direction = core->slots[index].direction + 1;
                break;
            }
        }
    }
    if (direction > 3)
        direction -= 4;
    core->slots[index].direction = direction;

    if (core->slots[index].ai_action_ticks > 1) {
        // Reuse the reset value when a chicken faces its target without attacking.
        core->slots[index].ai_action_ticks = direction = 0;
        if (IsChickenFestivalTargetInCone(core, core->slots[index].y_q8, core->slots[index].x_q8,
                                          core->slots[index].direction, core->slots[target].y_q8,
                                          core->slots[target].x_q8, 16, 0x2000)) {
            if (core->slots[index].affection > 239
                && ((static_cast<u32>(rand()) & 0xFFFF) >> 9) > 120) {
                if (index == 0) {
                    if (core->slots[0].state <= 1) {
                        core->slots[0].unk_30 = 0;
                        core->slots[0].unk_1C = 0;
                        core->slots[0].unk_2C[1] = 1;
                        core->slots[0].state = 5;
                        core->music_player_2.Start(AUDIO_SFX_CHICKEN_CLUCK);
                    }
                } else if (index == 1) {
                    if (core->slots[1].state <= 1) {
                        core->slots[1].unk_30 = 0;
                        core->slots[1].unk_1C = 0;
                        core->slots[1].unk_2C[1] = 1;
                        core->slots[1].state = 5;
                        core->music_player_2.Start(AUDIO_SFX_CHICKEN_CLUCK);
                    }
                }
            } else
                core->slots[index].state = direction;
        } else {
            i32 boundary;
            // Keep the boundary result available for the idle-state write.
            THUMB_REGISTER_SCOPE(1, boundary = core->slots[index].ring_boundary_result;);
            if (boundary == 0
                && (((static_cast<u32>(rand()) & 0xFFFF) >> 9) < core->slots[index].affection
                    || ((static_cast<u32>(rand()) & 0xFFFF) >> 9) <= 110))
                core->slots[index].state = boundary;
            else
                core->slots[index].state = 1;
        }
    }
    ++core->slots[index].ai_action_ticks;
    ++core->slots[index].ai_turn_ticks;
}

extern "C" void UpdateChickenFestivalIdleFacing(ChickenFestivalMinigameCore * core, u8 index)
{
    u8 target = index + 1;
    if (target > 1)
        target = 0;

    i32 direction = core->slots[index].direction;
    if (((static_cast<u32>(rand()) & 0xFFFF) >> 8) < core->slots[index].affection) {
        i32 choice = (static_cast<u32>(rand()) & 0xFFFF) >> 15;
        switch (core->GetRelativeTargetDirection(index, target)) {
        case 0:
            direction = core->slots[index].direction;
            break;
        case 4:
            if (choice <= 0)
                break;
        case 1:
            direction = core->slots[index].direction + 1;
            break;
        case 5:
            if (choice > 0) {
                direction = core->slots[index].direction + 1;
                break;
            }
        case 2:
            direction = core->slots[index].direction + 2;
            break;
        case 6:
            if (choice <= 0) {
                direction = core->slots[index].direction + 2;
                break;
            }
        case 3:
            direction = core->slots[index].direction + 3;
            break;
        case 7:
            if (choice > 0)
                direction = core->slots[index].direction + 3;
            break;
        }
    }

    if (direction > ChickenFestivalSlot::DIRECTION_UP)
        direction -= 4;
    core->slots[index].direction = direction;
    core->slots[index].state = 0;
}

void ChickenFestivalMinigameCore::SetSlotState2(u8 index)
{
    slots[index].state = 2;
    u32 choice = (static_cast<u32>(rand()) & 0xFFFF) >> 14;
    slots[index].direction = choice;
}

void ChickenFestivalMinigameCore::SetSlotState4(u8 index)
{
    slots[index].state = 4;
    u32 choice = (static_cast<u32>(rand()) & 0xFFFF) >> 14;
    slots[index].direction = choice;
}

u8 ChickenFestivalMinigameCore::GetRelativeTargetDirection(u8 origin, u8 target) const
{
    u8 relative = 0;
    i32 dy = slots[target].y_q8 - slots[origin].y_q8;
    i32 dx = slots[origin].x_q8 - slots[target].x_q8;
    if ((dy > 0 && dx > 0 && dx > dy)
        || (dy < 0 && dx > 0 && dx > -dy)
        || (dx > 0 && dy == 0))
        relative = 4 - slots[origin].direction;
    else if (dy > 0 && ((dx > 0 && dy > dx)
        || (dx < 0 && dy > -dx) || dx == 0))
        relative = 5 - slots[origin].direction;
    else if ((dy > 0 && dx < 0 && dy < -dx)
        || (dy < 0 && dx < 0 && dy > dx)
        || (dx < 0 && dy == 0))
        relative = 6 - slots[origin].direction;
    else if (dy < 0 && ((dx < 0 && dy < dx)
        || (dx > 0 && dy < -dx) || dx == 0))
        relative = 7 - slots[origin].direction;
    else if (dy > 0 && dx > 0 && dy == dx)
        relative = 12 - slots[origin].direction;
    else if (dy > 0 && dx < 0 && dy == -dx)
        relative = 13 - slots[origin].direction;
    else if (dy < 0 && dx < 0 && dy == dx)
        relative = 14 - slots[origin].direction;
    else if (dy < 0 && dx > 0 && dy == -dx)
        relative = 15 - slots[origin].direction;
    u8 cardinal = relative - 4;
    if (cardinal <= 7)
        relative = cardinal;
    else if (relative > 11)
        relative -= 8;
    return relative;
}
extern "C" void SelectChickenFestivalParticipantAction(ChickenFestivalSlot * slot)
{
    u32 percentage_range = 100;
    u32 roll = (percentage_range * (static_cast<u32>(rand()) & 0xFFFF)) >> 16;
    u8 affection = slot->affection;
    if (slot->affection <= 80) {
        if (slot->unk_2F) {
            if (roll < 30)
                slot->action_choice = 0;
            else if (roll < 45)
                slot->action_choice = 1;
            else if (roll < 60)
                slot->action_choice = 2;
            else
                slot->action_choice = 3;
        } else {
            if (roll < 35)
                slot->action_choice = 0;
            else if (roll < 55)
                slot->action_choice = 1;
            else if (roll < 75)
                slot->action_choice = 2;
            else
                slot->action_choice = 3;
        }
    } else if (static_cast<u8>(affection - 81) <= 159) {
        if (slot->unk_2F) {
            if (roll < 35)
                slot->action_choice = 0;
            else if (roll < 45)
                slot->action_choice = 1;
            else if (roll < 55)
                slot->action_choice = 2;
            else
                slot->action_choice = 3;
        } else {
            if (roll < 40)
                slot->action_choice = 0;
            else if (roll < 55)
                slot->action_choice = 1;
            else if (roll < 70)
                slot->action_choice = 2;
            else
                slot->action_choice = 3;
        }
    } else if (slot->affection > 240) {
        if (slot->unk_2F) {
            if (roll < 40)
                slot->action_choice = 0;
            else if (roll < 45)
                slot->action_choice = 1;
            else if (roll < 50)
                slot->action_choice = 2;
            else
                slot->action_choice = 3;
        } else {
            if (roll < 45)
                slot->action_choice = 0;
            else if (roll < 55)
                slot->action_choice = 1;
            else if (roll < 65)
                slot->action_choice = 2;
            else
                slot->action_choice = 3;
        }
    }
}

void ChickenFestivalSlot::Move()
{
    if (direction == DIRECTION_LEFT)
        x_q8 -= movement_step;
    else if (direction == DIRECTION_DOWN)
        y_q8 += movement_step;
    else if (direction == DIRECTION_RIGHT)
        x_q8 += movement_step;
    else if (direction == DIRECTION_UP)
        y_q8 -= movement_step;
}

// Anonymous four-byte stubs reached from the minigame phase dispatch. The JP
// object keeps them as bare returns; the dispatch already holds the receiver
// in r0, so an unused parameter reproduces the same entry.
extern "C" void func_080BA1F4(void * self)
{
}

extern "C" void func_080BA1F8(void * self)
{
}

extern "C" void func_080BA1FC(void * self)
{
}

extern "C" void func_080BA200(void * self)
{
}

extern "C" void UpdateChickenFestivalState5Offset(ChickenFestivalSlot * slot)
{
    if (slot->unk_1C == 0 || slot->unk_1C == 1)
        slot->unk_2A = slot->x_q8;
    else if (slot->unk_1C == 2)
        slot->unk_2A = slot->x_q8;
    else if (slot->unk_1C == 9)
        slot->unk_2A = slot->x_q8 - 0x350;
    else if (slot->unk_1C == 19)
        slot->unk_2A = slot->x_q8 - 0x600;
    else if (slot->unk_1C == 29)
        slot->unk_2A = slot->x_q8 - 0x800;
    else if (slot->unk_1C == 39)
        slot->unk_2A = slot->x_q8 - 0x600;
    else if (slot->unk_1C == 49)
        slot->unk_2A = slot->x_q8 - 0x350;
    else if (slot->unk_1C == 57)
        slot->unk_2A = slot->x_q8;
    else if (slot->unk_1C > 57)
        slot->unk_2A = slot->x_q8;
}

extern "C" void func_080BA284(ChickenFestivalMinigameCore * self)
{
    for (i32 i = 0; i <= 1; i++)
    {
        if (self->slots[i].unk_2C[0] == 0)
            continue;

        self->round_sprite_frames[i] = 2;

        if (++self->slots[i].unk_26 > 0x3C)
        {
            self->round_sprite_frames[i] = 1;
            self->slots[i].unk_2C[0] = 0;
            self->slots[i].unk_26 = 0;
        }
    }
}

extern "C" i32 UpdateChickenFestivalDialogue(ChickenFestivalMinigameCore * core, i32 timer)
{
    i32 previous_state = core->ui_state.Get()->GetState();
    UiStateOwner * window = core->ui_state.Get();
    HardwareCoreState * hardware = GetHardwareCoreState(&core->state);
    HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
    HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
    HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
    HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);
    HardwareMusicPlayerSlot * music = &core->music_player_1;
    switch (window->Update(&hardware->input, sprites, display, commands, interrupts, music))
    {
    case 0:
        if (core->unk_B33[1])
            core->phase = 2;
        else
        {
            if (core->unk_B3B[1] == 3 && core->unk_B3B[0] <= 179)
                break;
            OpenUiWindow(core->ui_state.Get());
        }
        break;
    case 3:
        switch (previous_state)
        {
        default:
            CloseUiWindow(core->ui_state.Get());
            break;
        case 1:
            if (core->unk_B3B[1] == 4 && core->slots[0].ring_boundary_result > 0)
                core->ui_state.Get()->DisableResume();
            if (core->unk_B3B[1] == 5 && core->slots[0].ring_boundary_result == 0)
                core->ui_state.Get()->DisableResume();
            ShowChickenFestivalInstruction(core, core->unk_B3B[1]);
            break;
        case 4:
        case 5:
            ++core->unk_B3B[1];
            if (core->unk_B3B[1] == 6)
                SetUiWindowPromptChoices(core->ui_state.Get(),
                    gText_HarvestSpriteMiniGame_ChickenFestival_UnderstandQuestion,
                    gText_HarvestSpriteMiniGame_ChickenFestival_UnderstandYes,
#if defined(REGION_JP)
                    gText_HarvestSpriteMiniGame_ChickenFestival_ExplanationYes,
#else
                    gText_HarvestSpriteMiniGame_ChickenFestival_UnderstandAgain,
#endif
                    nullptr, nullptr, nullptr);
            break;
        case 6:
            switch (core->ui_state.Get()->GetChoiceResult())
            {
            case 1:
                switch (core->round_index)
                {
                case 0:
                    SetUiWindowText(core->ui_state.Get(),
#if defined(REGION_DE)
                        gText_HarvestSpriteMiniGame_ChickenFestival_RoundOneStart_2);
#else
                        gText_HarvestSpriteMiniGame_ChickenFestival_RoundOneStart);
#endif
                    break;
                case 1:
                    SetUiWindowText(core->ui_state.Get(),
#if defined(REGION_DE)
                        gText_HarvestSpriteMiniGame_ChickenFestival_SemiFinalsStart_2);
#else
                        gText_HarvestSpriteMiniGame_ChickenFestival_SemiFinalsStart);
#endif
                    break;
                case 2:
                    SetUiWindowText(core->ui_state.Get(),
#if defined(REGION_DE)
                        gText_HarvestSpriteMiniGame_ChickenFestival_FinalsStart_2);
#else
                        gText_HarvestSpriteMiniGame_ChickenFestival_FinalsStart);
#endif
                    break;
                }
                core->ui_state.Get()->DisableResume();
                timer = 0;
                break;
            case 2:
                core->unk_B3B[1] = 1;
                core->unk_B33[0] = 1;
                break;
            }
            break;
        }
        // Continue the inter-round timing even when no instruction changed.
    case 1:
    case 2:
    case 4:
    case 5:
    case 6:
        if (timer <= 119)
            ++timer;
        if (timer == 120)
        {
            core->match_sprite_frame = 1;
            timer = 122;
            core->ui_state.Get()->EnableResume();
            SetUiWindowText(core->ui_state.Get(),
#if defined(REGION_DE)
                gText_HarvestSpriteMiniGame_ChickenFestival_Start_2);
#else
                gText_HarvestSpriteMiniGame_ChickenFestival_Start);
#endif
            core->ui_state.Get()->DisableResume();
        }
        if (static_cast<u32>(timer - 122) <= 89)
            ++timer;
        if (timer == 212)
        {
            core->match_sprite_frame = 0;
            timer = 121;
            core->ui_state.Get()->EnableResume();
            CloseUiWindow(core->ui_state.Get());
            core->unk_B33[0] = 0;
            core->unk_B33[1] = 1;
        }
        break;
    }
    UpdateChickenFestivalInstructionDemo(core);
    return timer;
}

void ShowChickenFestivalInstruction(ChickenFestivalMinigameCore * core, u32 instruction)
{
    switch (instruction) {
    case 1:
        SetUiWindowText(core->ui_state.value,
            gText_HarvestSpriteMiniGame_ChickenFestival_Introduction);
        break;
    case 2:
        SetUiWindowText(core->ui_state.value,
            gText_HarvestSpriteMiniGame_ChickenFestival_Rules);
        break;
    case 3:
        SetUiWindowText(core->ui_state.value,
            gText_HarvestSpriteMiniGame_ChickenFestival_Encouragement);
        break;
    case 4:
        SetUiWindowText(core->ui_state.value,
            gText_HarvestSpriteMiniGame_ChickenFestival_CautionAtRingEdge);
        break;
    case 5:
        SetUiWindowText(core->ui_state.value,
            gText_HarvestSpriteMiniGame_ChickenFestival_CautionLeavingRing);
        break;
    }
}

extern "C" void ToggleChickenFestivalPauseOnStart(ChickenFestivalMinigameCore * self)
{
    if ((GetHardwarePressedKeys(
            &self->state) & 8) == 0)
    {
        return;
    }

    self->music_player_4.Start(0xB8);

    if (self->paused != 0)
    {
        self->paused = 0;

        self->handles_7A4[0].value->SetScrollDelta(0x100);
        self->handles_7A4[1].value->SetScrollDelta(0x100);

        self->handles_87C[0].value->SetScrollDelta(0x100);
        self->handles_87C[1].value->SetScrollDelta(0x100);

        self->handles_91C[0].value->SetScrollDelta(0x100);
        self->handles_91C[1].value->SetScrollDelta(0x100);
    }
    else
    {
        self->handles_7A4[0].value->SetScrollDelta(0);
        self->handles_7A4[1].value->SetScrollDelta(0);

        self->handles_87C[0].value->SetScrollDelta(0);
        self->handles_87C[1].value->SetScrollDelta(0);

        self->handles_91C[0].value->SetScrollDelta(0);
        self->handles_91C[1].value->SetScrollDelta(0);

        self->paused = 1;
    }
}

extern "C" void UpdateChickenFestivalRoundInput(ChickenFestivalMinigameCore * self)
{
    u32 const keys = GetHardwareRepeatedKeys(&self->state);

    if (self->slots[0].unk_30 == 1 && (keys & 1) != 0)
    {
        self->slots[0].unk_2C[0] = 1;

        if (self->slots[0].state <= 1)
        {
            self->slots[0].unk_30 = 0;
            self->slots[0].unk_1C = 0;
            self->slots[0].unk_2C[1] = 1;
            self->slots[0].state = 5;

            self->music_player_2.Start(0xCC);
        }
    }

    if (self->slots[1].unk_30 == 1)
    {
        self->opponent_response_ticks++;

        if (self->opponent_response_ticks > self->opponent_response_interval - 1)
        {
            self->opponent_response_ticks = 0;

            UpdateChickenFestivalOpponentResponse(self);
        }
    }
}

extern "C" void CheckChickenFestivalRoundWinner(ChickenFestivalMinigameCore * self)
{
    if (self->slots[0].ring_boundary_result < 0)
    {
        if ((self->slots[0].x_q8 >> 8) <= 0x47)
        {
            self->slots[0].unk_29 = 2;
        }

        self->slots[0].x_q8 += 0x300;

        self->phase = 3;
        self->round_sprite_frames[0] = 0;
        self->round_sprite_frames[1] = 3;
        self->match_sprite_frame = 1;
    }
    else if (self->slots[1].ring_boundary_result < 0)
    {
        if ((self->slots[0].x_q8 >> 8) <= 0x47)
        {
            self->slots[1].unk_29 = 2;
        }

        self->slots[1].x_q8 += 0x300;

        self->phase = 3;
        self->round_sprite_frames[1] = 1;
        self->round_sprite_frames[0] = 3;
        self->match_sprite_frame = 1;
    }
}

enum {
    ArenaTilesPerDecoration = 15,
    ArenaSecondRow = 5 * ArenaTilesPerDecoration,
    ArenaMatchBanner = 7 * ArenaTilesPerDecoration,
};

extern "C" void DrawChickenFestivalCachedArenaSprites(ChickenFestivalMinigameCore * core,
                                                      u32 first_tile)
{
    DmaTransferDescriptor transfer;
    for (u32 i = 0; i < 5; ++i) {
        u32 tile = i * ArenaTilesPerDecoration + first_tile;
        core->parameters_7C8[i].Get()->tile_offset = tile;
    }

    u32 second = 0;
    u32 banner_tile = first_tile + ArenaMatchBanner;
    for (; second < 2; ++second) {
        u32 tile = second * ArenaTilesPerDecoration + first_tile + ArenaSecondRow;
        core->parameters_884[second].Get()->tile_offset = tile;
    }
    core->sprite_8CC_parameters.Get()->tile_offset = banner_tile;

    for (u32 i = 0; i < 5; ++i) {
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            // Form the group stride before adding the tile field, then release the scratch address.
            u32 stride = i * sizeof(core->groups_7DC[0]);
            uptr entry = stride + reinterpret_cast<uptr>(core);
            IndexedResourceTileUnit const * tiles =
                reinterpret_cast<IndexedResourceTileRange *>(
                    entry + offsetof(ChickenFestivalMinigameCore, groups_7DC[0].tiles))
                    ->data;
            entry = 0;
            u32 tile = i * ArenaTilesPerDecoration + first_tile;
            u32 bytes = core->groups_7DC[i].tiles.GetByteCount();
            TransferChickenGraphics(queue, transfer, tiles, tile, OBJ_VRAM0, bytes);
        }
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        HardwareSpriteOamRecord * sprites = core->groups_7DC[i].sprites.Data();
        DrawIndexedResourceSprites(buffer, sprites, core->groups_7DC[i].sprites.Count(),
                                   core->parameters_7C8[i].Get());
    }

    for (u32 i = 0; i < 2; ++i) {
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourceTileUnit const * tiles = core->groups_88C[i].tiles.GetData();
            u32 bytes = core->groups_88C[i].tiles.GetByteCount();
            uptr destination = i * ArenaTilesPerDecoration + first_tile;
            destination = (destination + ArenaSecondRow) * TILE_SIZE_4BPP + OBJ_VRAM0;
            transfer.SetCopy(tiles, reinterpret_cast<void *>(destination), bytes);
            queue->Append<true>(transfer);
        }
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        HardwareSpriteOamRecord * sprites = core->groups_88C[i].sprites.Data();
        DrawIndexedResourceSprites(buffer, sprites, core->groups_88C[i].sprites.Count(),
                                   core->parameters_884[i].Get());
    }

    TransferChickenGraphics(
        GetHardwareDmaQueue(&core->state), transfer, core->sprite_8CC_group.tiles.GetData(), first_tile,
        OBJ_VRAM0 + ArenaMatchBanner * TILE_SIZE_4BPP, core->sprite_8CC_group.tiles.GetByteCount());
    HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
    HardwareSpriteOamRecord * sprites = core->sprite_8CC_group.sprites.Data();
    DrawIndexedResourceSprites(buffer, sprites, core->sprite_8CC_group.sprites.Count(),
                               core->sprite_8CC_parameters.Get());

    // Empty statements retain the spill order of the two sets of row indices in agbcp.
    asm(""); asm(""); asm(""); asm("");
    asm(""); asm(""); asm(""); asm("");
    asm(""); asm(""); asm(""); asm("");
}

// Prepare palette DMA separately so the descriptor address is recomputed at the call site.
static inline void SetChickenFestivalPaletteCopy(DmaTransferDescriptor * copy, void const * data,
                                                 void * destination, u32 size)
{
    copy->SetCopy(data, destination, size);
}

extern "C" void LoadChickenFestivalArenaSprites(ChickenFestivalMinigameCore * core, u32 first_tile)
{
    // Reuse the index across setup and uploads to preserve the original loop strides.
    i32 i;
    ChickenFestivalDecorationPosition positions[8];
    memcpy(positions, gChickenFestivalArenaDecorationPositions, sizeof(positions));

    for (i = 0; i < 5; ++i) {
        core->handles_7B4[i] = new IndexedResourceHandle(core->archive_77C.value, 0, 256);
        core->parameters_7C8[i] = new IndexedResourceSpriteParameters;
        IndexedResourceHandle * handle = core->handles_7B4[i].Get();
        ResolveIndexedResourceHandle(handle, core->GetSpriteAnimationIndex(0, i, 0));
        core->parameters_7C8[i].Get()->tile_offset = i * ArenaTilesPerDecoration + first_tile;
        core->parameters_7C8[i].Get()->palette_offset = core->palettes_73C[i].GetIndex();
        core->parameters_7C8[i].Get()->priority = 1;
        core->parameters_7C8[i].Get()->mosaic = 1;
        core->parameters_7C8[i].Get()->x = positions[i].x;
        core->parameters_7C8[i].Get()->y = positions[i].y;
    }

    for (i = 0; i < 2; ++i) {
        core->handles_87C[i] = new IndexedResourceHandle(core->archive_77C.value, 0, 256);
        core->parameters_884[i] = new IndexedResourceSpriteParameters;
        IndexedResourceHandle * handle = core->handles_87C[i].Get();
        ResolveIndexedResourceHandle(handle,
                                     core->GetSpriteAnimationIndex(1, i, core->round_sprite_frames[i]));
        core->parameters_884[i].Get()->tile_offset = first_tile + ArenaSecondRow + i * ArenaTilesPerDecoration;
        core->parameters_884[i].Get()->palette_offset = core->palettes_73C[i + 5].GetIndex();
        core->parameters_884[i].Get()->priority = 1;
        // Keep the priority and mosaic stores separate during loop optimization.
        asm("");
        core->parameters_884[i].Get()->mosaic = 1;
        core->parameters_884[i].Get()->x = positions[i + 5].x;
        core->parameters_884[i].Get()->y = positions[i + 5].y;
    }

    {
        core->sprite_8CC_handle = new IndexedResourceHandle(core->archive_77C.value, 0, 256);
        core->sprite_8CC_parameters = new IndexedResourceSpriteParameters;
        IndexedResourceHandle * handle = core->sprite_8CC_handle.Get();
        ResolveIndexedResourceHandle(handle,
                                     core->GetSpriteAnimationIndex(2, 0, core->match_sprite_frame));
        core->sprite_8CC_parameters.Get()->tile_offset = first_tile + ArenaMatchBanner;
        core->sprite_8CC_parameters.Get()->palette_offset = core->palettes_73C[7].GetIndex();
        core->sprite_8CC_parameters.Get()->priority = 1;
        core->sprite_8CC_parameters.Get()->mosaic = 1;
        core->sprite_8CC_parameters.Get()->x = positions[7].x;
        core->sprite_8CC_parameters.Get()->y = positions[7].y;
    }

    for (i = 0; i < 5; ++i) {
        core->groups_7DC[i] = core->handles_7B4[i].Get()->GetGroupData();
        DmaTransferDescriptor transfer;
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourceTileUnit const * tiles = core->groups_7DC[i].tiles.GetData();
            u32 bytes = core->groups_7DC[i].tiles.GetByteCount();
            HardwareDmaQueue * pending = queue;
            transfer.SetCopy(tiles, OBJ_VRAM_TILES[i * ArenaTilesPerDecoration + first_tile], bytes);
            DmaTransferDescriptor * element = &transfer;
            pending->Append<true>(*element);
        }
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            // Form the group stride before the palette offset and end the address lifetime here.
            u32 stride = i * sizeof(core->groups_7DC[0]);
            uptr entry = stride + reinterpret_cast<uptr>(core);
            IndexedResourcePaletteBank const * palette =
                reinterpret_cast<IndexedResourcePaletteRange *>(
                    entry + offsetof(ChickenFestivalMinigameCore, groups_7DC[0].palettes))
                    ->data;
            entry = 0;
            u32 bank = core->palettes_73C[i].GetIndex();
            u32 bytes = core->groups_7DC[i].palettes.GetByteCount();
            SetChickenFestivalPaletteCopy(&transfer, palette, OBJ_PLTT_BANKS[bank], bytes);
            DmaTransferDescriptor * element = &transfer;
            queue->Append<true>(*element);
        }
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        HardwareSpriteOamRecord * sprites = core->groups_7DC[i].sprites.Data();
        DrawIndexedResourceSprites(buffer, sprites, core->groups_7DC[i].sprites.Count(),
                                   core->parameters_7C8[i].Get());
    }

    for (i = 0; i < 2; ++i) {
        core->groups_88C[i] = core->handles_87C[i].Get()->GetGroupData();
        DmaTransferDescriptor transfer;
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourceTileUnit const * tiles = core->groups_88C[i].tiles.GetData();
            u32 bytes = core->groups_88C[i].tiles.GetByteCount();
            HardwareDmaQueue * pending = queue;
            uptr destination = i * ArenaTilesPerDecoration + first_tile;
            destination = (destination + ArenaSecondRow) * TILE_SIZE_4BPP + OBJ_VRAM0;
            transfer.SetCopy(tiles, reinterpret_cast<void *>(destination), bytes);
            DmaTransferDescriptor * element = &transfer;
            pending->Append<true>(*element);
        }
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourcePaletteBank const * palette = core->groups_88C[i].palettes.GetData();
            u32 bank = core->palettes_73C[i + 5].GetIndex();
            u32 bytes = core->groups_88C[i].palettes.GetByteCount();
            SetChickenFestivalPaletteCopy(&transfer, palette, OBJ_PLTT_BANKS[bank], bytes);
            DmaTransferDescriptor * element = &transfer;
            queue->Append<true>(*element);
        }
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        HardwareSpriteOamRecord * sprites = core->groups_88C[i].sprites.Data();
        DrawIndexedResourceSprites(buffer, sprites, core->groups_88C[i].sprites.Count(),
                                   core->parameters_884[i].Get());
    }

    {
        core->sprite_8CC_group = core->sprite_8CC_handle.Get()->GetGroupData();
        DmaTransferDescriptor transfer;
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourceTileUnit const * tiles = core->sprite_8CC_group.tiles.data;
            u32 bytes = core->sprite_8CC_group.tiles.GetByteCount();
            HardwareDmaQueue * pending = queue;
            transfer.SetCopy(tiles, OBJ_VRAM_TILES[first_tile + ArenaMatchBanner], bytes);
            DmaTransferDescriptor * element = &transfer;
            pending->Append<true>(*element);
        }
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourcePaletteBank const * palette = core->sprite_8CC_group.palettes.data;
            u32 bank = core->palettes_73C[7].GetIndex();
            u32 bytes = core->sprite_8CC_group.palettes.GetByteCount();
            HardwareDmaQueue * pending = queue;
            SetChickenFestivalPaletteCopy(&transfer, palette, OBJ_PLTT_BANKS[bank], bytes);
            DmaTransferDescriptor * element = &transfer;
            pending->Append<true>(*element);
        }
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        HardwareSpriteOamRecord * sprites = core->sprite_8CC_group.sprites.Data();
        DrawIndexedResourceSprites(buffer, sprites, core->sprite_8CC_group.sprites.Count(),
                                   core->sprite_8CC_parameters.Get());
    }
}

u16 ChickenFestivalMinigameCore::GetSpriteAnimationIndex(i32 kind, u32 index, u32 frame) const
{
    u16 animation = 0;
    switch (kind) {
    case 0:
        animation = gUnk_080BB890FirstValues[index];
        break;
    case 1:
        if (index != 0)
            index += round_index;
        animation = gUnk_080BB890TableValues[index][frame];
        break;
    case 2:
        animation = gUnk_080BB890LastValues[frame];
        break;
    }
    return animation;
}

extern "C" void DrawChickenFestivalArenaSprites(ChickenFestivalMinigameCore * core, u32 first_tile)
{

    i32 i;
    // Both rows reuse the counter and each DMA upload retains its queue through setup.
    for (i = 0; i < 5; ++i) {
        if (UpdateIndexedResourceHandle(core->handles_7B4[i].Get()).flags.group_changed) {
            core->groups_7DC[i] = core->handles_7B4[i].Get()->GetGroupData();
            DmaTransferDescriptor transfer;
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
                IndexedResourceTileUnit const * tiles = core->groups_7DC[i].tiles.GetData();
                u32 bytes = core->groups_7DC[i].tiles.GetByteCount();
                HardwareDmaQueue * pending = queue;
                // The zero term keeps the loop induction variable in tiles rather than VRAM addresses.
                transfer.SetCopy(
                    tiles,
                    OBJ_VRAM_TILES[i * ArenaTilesPerDecoration + first_tile + (static_cast<u16>(i) >> 16)],
                    bytes);
                pending->Append<true>(transfer);
            }
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
                IndexedResourcePaletteBank const * palette = core->groups_7DC[i].palettes.GetData();
                u32 bank = core->palettes_73C[i].GetIndex();
                u32 bytes = core->groups_7DC[i].palettes.GetByteCount();
                TransferChickenGraphics(queue, transfer, palette, bank, OBJ_PLTT, bytes);
            }
        }

        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        HardwareSpriteOamRecord * sprites = core->groups_7DC[i].sprites.Data();
        DrawIndexedResourceSprites(buffer, sprites, core->groups_7DC[i].sprites.Count(),
                                   core->parameters_7C8[i].Get());
    }

    for (i = 0; i < 2; ++i) {
        if (core->cached_round_sprite_frames[i] != core->round_sprite_frames[i]) {
            ResolveIndexedResourceHandle(
                core->handles_87C[i].Get(),
                core->GetSpriteAnimationIndex(1, i, core->round_sprite_frames[i]));
            core->cached_round_sprite_frames[i] = core->round_sprite_frames[i];
        }

        if (UpdateIndexedResourceHandle(core->handles_87C[i].Get()).flags.group_changed) {
            core->groups_88C[i] = core->handles_87C[i].Get()->GetGroupData();
            DmaTransferDescriptor transfer;
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
                IndexedResourceTileUnit const * tiles = core->groups_88C[i].tiles.GetData();
                u32 bytes = core->groups_88C[i].tiles.GetByteCount();
                HardwareDmaQueue * pending = queue;
                // Scale the second row's index before forming the DMA destination.
                uptr destination = i * ArenaTilesPerDecoration + first_tile;
                destination = (destination + ArenaSecondRow) * TILE_SIZE_4BPP + OBJ_VRAM0;
                transfer.SetCopy(tiles, reinterpret_cast<void *>(destination), bytes);
                pending->Append<true>(transfer);
            }
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
                IndexedResourcePaletteBank const * palette = core->groups_88C[i].palettes.GetData();
                u32 bank = core->palettes_73C[i + 5].GetIndex();
                u32 bytes = core->groups_88C[i].palettes.GetByteCount();
                TransferChickenGraphics(queue, transfer, palette, bank, OBJ_PLTT, bytes);
            }
        }

        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        HardwareSpriteOamRecord * sprites = core->groups_88C[i].sprites.Data();
        DrawIndexedResourceSprites(buffer, sprites, core->groups_88C[i].sprites.Count(),
                                   core->parameters_884[i].Get());
    }

    if (core->cached_match_sprite_frame != core->match_sprite_frame) {
        ResolveIndexedResourceHandle(core->sprite_8CC_handle.Get(),
                                     core->GetSpriteAnimationIndex(2, 0, core->match_sprite_frame));
        core->cached_match_sprite_frame = core->match_sprite_frame;
    }

    if (UpdateIndexedResourceHandle(core->sprite_8CC_handle.Get()).flags.group_changed) {
        core->sprite_8CC_group = core->sprite_8CC_handle.Get()->GetGroupData();
        DmaTransferDescriptor transfer;
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourceTileUnit const * tiles = core->sprite_8CC_group.tiles.data;
            u32 bytes = core->sprite_8CC_group.tiles.GetByteCount();
            HardwareDmaQueue * pending = queue;
            TransferChickenGraphics(pending, transfer, tiles, first_tile + ArenaMatchBanner, OBJ_VRAM0,
                                    bytes);
        }
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourcePaletteBank const * palette = core->sprite_8CC_group.palettes.data;
            u32 bank = core->palettes_73C[7].GetIndex();
            u32 bytes = core->sprite_8CC_group.palettes.GetByteCount();
            HardwareDmaQueue * pending = queue;
            TransferChickenGraphics(pending, transfer, palette, bank, OBJ_PLTT, bytes);
        }
    }

    HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
    HardwareSpriteOamRecord * sprites = core->sprite_8CC_group.sprites.Data();
    DrawIndexedResourceSprites(buffer, sprites, core->sprite_8CC_group.sprites.Count(),
                               core->sprite_8CC_parameters.Get());
}

extern "C" u8 * CopyChickenFestivalNamePart(ChickenFestivalMinigameCore * self, i32 pair_count,
    i32 pair_offset, u8 const * name)
{
    for (i32 i = 0; i < pair_count * 2; i++)
    {
        self->name_part[i] = name[pair_offset * 2 + i];
    }

    return self->name_part;
}

extern "C" void InitializeChickenFestivalRoundOverlaySprites(ChickenFestivalMinigameCore * core,
                                                             ObjPaletteCollectionEntry palette)
{
    ObjTileCollectionEntry participant_tiles;
    ObjTileCollectionEntry decoration_tiles;
    participant_tiles.Reset(2);
    decoration_tiles.Reset(3);

    ChickenFestivalDecorationPosition positions[8];
    memcpy(positions, gChickenFestivalResultDecorationPositions, sizeof(positions));

    core->handle_AA4 = new IndexedResourceHandle(core->archive_77C.value, 0, 256);
    core->handle_AC8 = new IndexedResourceHandle(core->archive_77C.value, 0, 256);
    ResolveIndexedResourceHandle(core->handle_AA4.Get(), 0x91A);
    ResolveIndexedResourceHandle(core->handle_AC8.Get(), 0x91B);

    core->group_AA8 = core->handle_AA4.Get()->GetGroupData();
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        void const * data = core->group_AA8.tiles.data;
        u32 index = participant_tiles.GetTileIndex();
        u32 bytes = core->group_AA8.tiles.GetByteCount();

        DmaTransferDescriptor transfer;
        TransferChickenGraphics(queue, transfer, data, index, OBJ_VRAM0, bytes);
    }
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        void const * data = core->group_AA8.palettes.data;
        u32 index = palette.GetIndex();
        u32 bytes = core->group_AA8.palettes.GetByteCount();

        // Retain the queue through descriptor setup in the last two transfers.
        HardwareDmaQueue * pending = queue;
        DmaTransferDescriptor transfer;
        TransferChickenGraphics(pending, transfer, data, index, OBJ_PLTT, bytes);
    }

    core->group_ACC = core->handle_AC8.Get()->GetGroupData();
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        void const * data = core->group_ACC.tiles.data;
        u32 index = decoration_tiles.GetTileIndex();
        u32 bytes = core->group_ACC.tiles.GetByteCount();

        HardwareDmaQueue * pending = queue;
        DmaTransferDescriptor transfer;
        TransferChickenGraphics(pending, transfer, data, index, OBJ_VRAM0, bytes);
    }

    // The first eight entries are fixed. Keep the participant cursor as an integer
    // until the last two entries reach the actual slots.
    u32 i = 0;
    ChickenFestivalSpriteParametersOwner * current = core->parameters_AEC;
    uptr position = reinterpret_cast<uptr>(&core->slots[0].y_q8) - 8 * sizeof(ChickenFestivalSlot);
    // Keep the coordinate cursor in a low register ahead of the owner offset.
    asm("" : "+l"(position));
    u32 offset = 0;
    for (; i < 10; ++i) {
        IndexedResourceSpriteParameters * parameters = new IndexedResourceSpriteParameters;
        *current = parameters;
        if (i < 8) {
            parameters->x = positions[i].x;
            parameters->y = positions[i].y;
            parameters->tile_offset = decoration_tiles.GetTileIndex();
            current->Get()->palette_offset = palette.GetIndex();
            current->Get()->priority = 2;
            HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
            HardwareSpriteOamRecord * sprites = core->group_ACC.sprites.Data();
            u32 count = 0;
            // Compute the owner stride before the member offset, independently of the write cursor.
            uptr base = offset + reinterpret_cast<uptr>(core);
            if (sprites != nullptr)
                count = core->group_ACC.sprites.Count();
            ChickenFestivalSpriteParametersOwner * owner =
                reinterpret_cast<ChickenFestivalSpriteParametersOwner *>(
                    base + offsetof(ChickenFestivalMinigameCore, parameters_AEC));
            DrawIndexedResourceSprites(buffer, sprites, count, owner->Get());
        } else {
            ChickenFestivalSlot const & slot = *reinterpret_cast<ChickenFestivalSlot const *>(
                position - offsetof(ChickenFestivalSlot, y_q8));
            parameters->x = slot.y_q8 >> 8;
            parameters->y = slot.x_q8 >> 8;
            parameters->tile_offset = participant_tiles.GetTileIndex();
            current->Get()->palette_offset = palette.GetIndex();
            current->Get()->x = slot.y_q8 >> 8;
            current->Get()->y = slot.x_q8 >> 8;
            current->Get()->priority = slot.unk_29;
            HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
            HardwareSpriteOamRecord * sprites = core->group_AA8.sprites.Data();
            u32 count = 0;
            uptr base = offset + reinterpret_cast<uptr>(core);
            if (sprites != nullptr)
                count = core->group_AA8.sprites.Count();
            ChickenFestivalSpriteParametersOwner * owner =
                reinterpret_cast<ChickenFestivalSpriteParametersOwner *>(
                    base + offsetof(ChickenFestivalMinigameCore, parameters_AEC));
            DrawIndexedResourceSprites(buffer, sprites, count, owner->Get());
        }

        current->Get()->mosaic = 1;
        ++current;
        position += sizeof(ChickenFestivalSlot);
        offset += sizeof(*current);
    }
}

ChickenFestivalMinigameScene::ChickenFestivalMinigameScene(ChickenFestivalEntrant const & entrant)
    : core(new ChickenFestivalMinigameCore(entrant))
{
}

ChickenFestivalMinigameScene::~ChickenFestivalMinigameScene()
{
    delete core;
}

bool ChickenFestivalMinigameScene::HasWon() const
{
    return core->HasWon();
}

SceneTransitionOwner ChickenFestivalMinigameScene::Run()
{
    return core->Run();
}

#include FOMT_TEXT_INCLUDE(scene_chicken_festival_1.cc)

// The native Chicken Festival code selects a row with a twelve-byte stride,
// then adds one of these four byte offsets to the selected u16 value.  JP
// places the table at a two-byte (rather than four-byte) boundary.
u16 const gUnk_HarvestSpriteMiniGameChickenFestivalValues[4][6] ALIGN(2) = {
    { 0x071C, 0x0720, 0x0724, 0x0728, 0x072C, 0x0730 },
    { 0x06EA, 0x06EE, 0x06F2, 0x06F6, 0x06FA, 0x06FE },
    { 0x0703, 0x0707, 0x070B, 0x070F, 0x0713, 0x0717 },
    { 0x06D1, 0x06D5, 0x06D9, 0x06DD, 0x06E1, 0x06E5 },
};

u8 const gUnk_HarvestSpriteMiniGameChickenFestivalOffsets[4] = {
    1, 3, 0, 2,
};

#include FOMT_TEXT_INCLUDE(scene_chicken_festival_2.cc)

// These tables are read by the native Chicken Festival routines in this module.
// Their dimensions follow the actual indexed loads; gameplay meanings that
// remain unproven keep their gUnk names.
ChickenFestivalDecorationPosition const gChickenFestivalArenaDecorationPositions[8] = {
    {  75,  40 },
    { 200, 114 },
    { 205,  48 },
    {  90, 146 },
    {  36, 125 },
    { 120,  22 },
    { 120, 142 },
    {  58,  80 },
};

u16 const gUnk_080BB890FirstValues[5] ALIGN(2) = {
    0x09A1, 0x07B4, 0x08C2, 0x0230, 0x09F2,
};
u16 const gUnk_080BB890TableValues[4][4] ALIGN(2) = {
    { 0x0192, 0x01CA, 0x019A, 0x01C2 },
    { 0x0641, 0x063D, 0x0639, 0x0641 },
    { 0x064D, 0x0649, 0x0645, 0x064D },
    { 0x0635, 0x0631, 0x062D, 0x0635 },
};
u16 const gUnk_080BB890LastValues[3] ALIGN(2) = {
    0x0216, 0x0222, 0,
};

ChickenFestivalDecorationPosition const gChickenFestivalResultDecorationPositions[8] = {
    {  75,  40 },
    { 200, 114 },
    { 205,  48 },
    {  90, 146 },
    {  36, 125 },
    { 120,  22 },
    { 120, 142 },
    {  58,  80 },
};
