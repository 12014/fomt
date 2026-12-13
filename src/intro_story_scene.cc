#include "hardware_dma_queue.hh"
#include "hardware_blend_owner.hh"
#include "obj_palette_collection.hh"
#include "intro_story_scene.hh"
#include "game_scene.hh"

#include "hardware_context.hh"
#include "hardware_input.hh"
#include "hardware_display_state.hh"
#include "hardware_dma.hh"
#include "compression.hh"
#include "gbaio.h"
#include "game_state.hh"

#include <new>

IntroStorySceneCore::IntroStorySceneCore(GameStateSaveImage * saved)
    : HardwareContext(HardwareInputRepeatParameters(30, 1)), saved(saved), unk_0C(0),
      ui_state(::operator new(sizeof(UiStateOwner)), 15, unk_0C),
      music_player_1(1), music_player_0(0), music_player_2(2)
{
    ClearUiStateLowFlags(*ui_state.Get(), UI_SOUND_OPEN | UI_SOUND_BIT_1 | UI_SOUND_WAIT);
    scene_step = 0;
    transition_phase = 0;
    dialogue_state = 2;
    story_step = 0;
    variables.player_name = this->saved->farmer.GetName();
}

enum IntroStoryTransitionPhase {
    STORY_FADE_IN_FROM_BLACK = 1,
    STORY_WAIT_BEFORE_FADE_IN = 2,
    STORY_FADE_IN_FROM_WHITE = 3,
    STORY_WAIT_FOR_FADE_IN = 4,
    STORY_WAIT_BEFORE_DIALOGUE = 5,
    STORY_WAIT_FOR_DIALOGUE = 6,
    STORY_HOLD_PICTURE = 7,
    STORY_ADVANCE = 8,
    STORY_PREPARE_PICTURE = 9,
    STORY_WAIT_FOR_EXIT = 10,
};

enum {
    STORY_FADE_WHITE = 1,
    STORY_FADE_BLACK = 2,
    STORY_FADE_STEP = 0x889,
};

static inline void FadeInIntroStory(IntroStorySceneCore * core, HardwareBlendOwner const & blend, u32 mode)
{
    HardwareBlendObject * fade = blend.object;
    i16 step = STORY_FADE_STEP;
    fade->blend.Begin(step, mode, 0);
    GetHardwareCommandList(&core->state)->Append(blend.object);
}

static inline void FadeOutIntroStory(IntroStorySceneCore * core, HardwareBlendOwner const & blend,
    u32 mode, u32 mosaic)
{
    HardwareBlendObject * fade = blend.object;
    i16 step = STORY_FADE_STEP;
    fade->blend.End(step, mode, mosaic);
    GetHardwareCommandList(&core->state)->Append(blend.object);
}

SceneTransitionOwner RunIntroStorySceneCore(IntroStorySceneCore * core)
{
    i16 countdown = 0;
    bool finished = false;
    HardwareDisplayRegisterValue display_flags;

    EnableHardwareForcedBlank(core);
    GetHardwareDisplayState(&core->state)->SetBlendControl(display_flags = BLDCNT_TGT1_ALL);

    HardwareBlendOwner blend(new HardwareBlendObject(GetHardwareDisplayState(&core->state)));
    InitializeIntroStoryGraphics(core);
    core->music_player_0.Start(0x25);
    FadeInIntroStory(core, blend, STORY_FADE_WHITE);
    core->transition_phase = STORY_WAIT_FOR_FADE_IN;

    do {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);

        switch (core->transition_phase) {
        case STORY_FADE_IN_FROM_BLACK:
            FadeInIntroStory(core, blend, STORY_FADE_BLACK);
            core->transition_phase = STORY_WAIT_FOR_FADE_IN;
            break;
        case STORY_WAIT_BEFORE_FADE_IN:
            if (--countdown < 0)
                core->transition_phase = STORY_FADE_IN_FROM_WHITE;
            break;
        case STORY_FADE_IN_FROM_WHITE:
            FadeInIntroStory(core, blend, STORY_FADE_WHITE);
            core->transition_phase = STORY_WAIT_FOR_FADE_IN;
            break;
        case STORY_WAIT_FOR_FADE_IN:
            if (!blend.IsQueued()) {
                core->transition_phase = STORY_WAIT_BEFORE_DIALOGUE;
                switch (core->scene_step) {
                case 1:
                case 11:
                case 12:
                    countdown = 60;
                    break;
                default:
                    countdown = 0;
                    break;
                }
            }
            break;
        case STORY_WAIT_BEFORE_DIALOGUE:
            if (--countdown < 0) {
                core->transition_phase = STORY_WAIT_FOR_DIALOGUE;
                core->dialogue_state = 0;
                switch (core->scene_step) {
                case 0:
                    core->story_step = 0;
                    break;
                case 1:
                    core->story_step = 4;
                    break;
                case 2:
                    core->story_step = 5;
                    break;
                case 9:
                    core->story_step = 14;
                    break;
                case 10:
                    core->story_step = 16;
                    break;
                case 11:
                    core->story_step = 19;
                    break;
                case 12:
                    core->story_step = 22;
                    break;
                case 13:
                    core->story_step = 25;
                    break;
                default:
                    countdown = 180;
                    core->dialogue_state = 2;
                    core->transition_phase = STORY_HOLD_PICTURE;
                    break;
                }
            }
            break;
        case STORY_WAIT_FOR_DIALOGUE:
            if (core->dialogue_state == 2)
                core->transition_phase = STORY_ADVANCE;
            break;
        case STORY_HOLD_PICTURE:
            if (--countdown < 0)
                core->transition_phase = STORY_ADVANCE;
            break;
        case STORY_ADVANCE:
            ++core->scene_step;
            if (core->scene_step <= 13) {
                if (core->scene_step >= 9 && core->scene_step <= 11)
                    FadeOutIntroStory(core, blend, STORY_FADE_WHITE, 0);
                else
                    FadeOutIntroStory(core, blend, STORY_FADE_BLACK, 0);
                core->transition_phase = STORY_PREPARE_PICTURE;
            } else {
                FadeOutIntroStory(core, blend, STORY_FADE_WHITE, 1);
                core->transition_phase = STORY_WAIT_FOR_EXIT;
            }
            // Fall through so a completed fade can load the next picture this frame.
        case STORY_PREPARE_PICTURE:
            if (!blend.IsQueued()) {
                i32 tilemap = -1;
                switch (core->scene_step) {
                case 1:
                    tilemap = 0;
                    core->transition_phase = STORY_FADE_IN_FROM_BLACK;
                    break;
                case 2:
                case 13:
                {
                    u16 & control = GetHardwareDisplayState(&core->state)->registers.control.dispcnt;
                    u16 & flags = display_flags.value;
                    flags = DISPCNT_OBJ_1D_MAP | DISPCNT_BG1_ON | DISPCNT_OBJ_ON;
                    control = ReadHardwareDisplayHalfword(flags);
                    core->transition_phase = STORY_FADE_IN_FROM_BLACK;
                    break;
                }
                case 9:
                {
                    u16 & control = GetHardwareDisplayState(&core->state)->registers.control.dispcnt;
                    u16 & flags = display_flags.value;
                    flags = DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON;
                    control = ReadHardwareDisplayHalfword(flags);
                    core->transition_phase = STORY_FADE_IN_FROM_WHITE;
                    break;
                }
                case 3:
                case 4:
                case 5:
                case 6:
                case 7:
                case 8:
                    tilemap = (core->scene_step - 2) * 2;
                    core->transition_phase = STORY_FADE_IN_FROM_BLACK;
                    break;
                case 10:
                    core->transition_phase = STORY_FADE_IN_FROM_WHITE;
                    tilemap = (core->scene_step - 3) * 2;
                    break;
                case 11:
                    countdown = 120;
                    core->transition_phase = STORY_WAIT_BEFORE_FADE_IN;
                    tilemap = (core->scene_step - 3) * 2;
                    break;
                case 12:
                    core->transition_phase = STORY_FADE_IN_FROM_BLACK;
                    tilemap = (core->scene_step - 3) * 2;
                    break;
                }

                if (tilemap != -1) {
                    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
                        core->background_tilemaps[tilemap], BG_SCREEN_BLOCKS[30],
                        sizeof(core->background_tilemaps[tilemap]));
                    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
                        core->background_tilemaps[tilemap + 1], BG_SCREEN_BLOCKS[29],
                        sizeof(core->background_tilemaps[tilemap + 1]));

                    u16 & control = GetHardwareDisplayState(&core->state)->registers.control.dispcnt;
                    u16 & flags = display_flags.value;
                    flags = DISPCNT_OBJ_1D_MAP | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON;
                    control = ReadHardwareDisplayHalfword(flags);
                }
            }
            break;
        case STORY_WAIT_FOR_EXIT:
            if (!blend.IsQueued())
                finished = true;
            break;
        }

        UpdateIntroStoryUi(core);
    } while (!finished);

    return SceneTransitionOwner();
}

void UpdateIntroStoryUi(IntroStorySceneCore * core)
{
    UiStateOwner * ui = core->ui_state.Get();
    HardwareCoreState * state = static_cast<HardwareCoreState *>(GetHardwareCoreState(&core->state));
    HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
    HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
    HardwareLinkedList * links = GetHardwareCommandList(&core->state);
    HardwareInterruptList * manager = GetHardwareInterruptList(&core->state);
    HardwareMusicPlayerSlot * music = &core->music_player_1;
    switch (ui->Update(&state->input, sprites, display, links, manager, music))
    {
    case 0:
        if (core->dialogue_state == 0)
        {
            HideUiWindowNameplate(core->ui_state.Get());
            OpenUiWindow(core->ui_state.Get());
            core->dialogue_state = 3;
        }
        else if (core->dialogue_state == 6)
            core->dialogue_state = 0;
        else
            core->dialogue_state = 2;
        break;
    case 1:
    case 2:
        break;
    case 3:
        if (core->dialogue_state == 5)
        {
            CloseUiWindow(core->ui_state.Get());
            core->dialogue_state = 1;
        }
        else if (core->dialogue_state == 6)
            CloseUiWindow(core->ui_state.Get());
        else if (core->dialogue_state == 3)
        {
            core->dialogue_state = 5;
            switch (core->story_step)
            {
            case 0:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_MotherName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_MotherTravelGreeting, &core->variables);
                core->dialogue_state = 6;
                core->story_step = 1;
                break;
            case 1:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_FatherName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_FatherFishingInvitation, &core->variables);
                core->dialogue_state = 6;
                core->story_step = 2;
                break;
            case 2:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_MotherName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_MotherCannotFindPlayer, &core->variables);
                core->dialogue_state = 6;
                core->story_step = 3;
                break;
            case 3:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_FatherName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_PlayerResponseWhat, &core->variables);
                break;
            case 4:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_OldManName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_OldManFindsPlayer, &core->variables);
                break;
            case 5:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_MotherName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_MotherThanksOldMan, &core->variables);
                core->dialogue_state = 6;
                core->story_step = 6;
                break;
            case 6:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_FatherName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_FatherExplainsVacation, &core->variables);
                core->dialogue_state = 6;
                core->story_step = 7;
                break;
            case 7:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_OldManName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_OldManOffersStay, &core->variables);
                core->dialogue_state = 6;
                core->story_step = 9;
                break;
            case 8:
                break;
            case 9:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_FatherName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_FatherAsksAboutStay, &core->variables);
                core->dialogue_state = 6;
                core->story_step = 10;
                break;
            case 10:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_OldManName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_OldManWelcomesFamily, &core->variables);
                core->dialogue_state = 6;
                core->story_step = 11;
                break;
            case 11:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_MotherName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_MotherTellsPlayerToPlay, &core->variables);
                break;
            case 12:
                break;
            case 13:
                break;
            case 14:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_UnknownName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_UnknownCallsPlayer, &core->variables);
                core->dialogue_state = 6;
                core->story_step = 15;
                break;
            case 15:
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_UnknownFindsPlayer, &core->variables);
                break;
            case 16:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_GirlName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_GirlThinksPlayerDead, &core->variables);
                core->dialogue_state = 6;
                core->story_step = 17;
                break;
            case 17:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_GirlName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_GirlInvitesPlayerToPlay, &core->variables);
                core->dialogue_state = 6;
                core->story_step = 18;
                break;
            case 18:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_GirlName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_GirlAsksPlayerStory, &core->variables);
                break;
            case 19:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_OldManName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_OldManFarewell, &core->variables);
                core->dialogue_state = 6;
                core->story_step = 20;
                break;
            case 20:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_OldManName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_OldManRequestsLetter, &core->variables);
                core->dialogue_state = 6;
                core->story_step = 21;
                break;
            case 21:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_OldManName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_OldManGivesAddress, &core->variables);
                break;
            case 22:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_GirlName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_GirlSaysGoodbye, &core->variables);
                core->dialogue_state = 6;
                core->story_step = 23;
                break;
            case 23:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_GirlName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_GirlAsksPlayerToReturn, &core->variables);
                core->dialogue_state = 6;
                core->story_step = 24;
                break;
            case 24:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_OldManName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_OldManNotesFriend, &core->variables);
                break;
            case 25:
                SetUiWindowNameplate(core->ui_state.Get(), gText_IntroScene_OldManName);
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_IntroScene_OldManWaitsForLetter, &core->variables);
                break;
            }
        }
        break;
    case 4:
    case 5:
    case 6:
        break;
    }
}

extern u8 const gIntroStoryBackgroundTiles[];
extern u16 const gIntroStoryBackgroundPalettes[];

void InitializeIntroStoryGraphics(IntroStorySceneCore * core)
{
    FillHardwareDma3(0, BG_VRAM_TILES[1023], TILE_SIZE_4BPP);
    FillHardwareDma3(0x10661066, BG_SCREEN_BLOCKS[28], BG_SCREEN_SIZE);
    FillHardwareDma3(0x10661066, BG_SCREEN_BLOCKS[29], BG_SCREEN_SIZE);
    FillHardwareDma3(0x10661066, BG_SCREEN_BLOCKS[30], BG_SCREEN_SIZE);
    Unpack(gIntroStoryBackgroundTiles, BG_CHAR_BLOCKS[0]);
    CopyHardwareDma3(gIntroStoryBackgroundPalettes, BG_PLTT_BANKS[0], 2 * PLTT_SIZE_4BPP);
    volatile u16 * const backdrop_palette = BG_PLTT_BANKS[0];
    *backdrop_palette = RGB(31, 31, 31);
    GetHardwareDisplayState(&core->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON);
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(3,
        BGCNT_PRIORITY(3) | BGCNT_MOSAIC | BGCNT_SCREENBASE(30));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(2,
        BGCNT_PRIORITY(2) | BGCNT_MOSAIC | BGCNT_SCREENBASE(29));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(1,
        BGCNT_PRIORITY(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(28));
    GetHardwareDisplayState(&core->state)->SetHorizontalOffset(2, 0);
    GetHardwareDisplayState(&core->state)->SetVerticalOffset(2, 0);
    GetHardwareDisplayState(&core->state)->SetHorizontalOffset(3, 0);
    GetHardwareDisplayState(&core->state)->SetVerticalOffset(3, 0);
    for (i32 i = 0; i < static_cast<i32>(ARRAY_COUNT(gIntroStoryTilemapSources)); ++i)
        Unpack(gIntroStoryTilemapSources[i], core->background_tilemaps[i]);
}

static inline SceneTransition * TakeIntroStoryContinuation(SceneTransition *& next)
{
    SceneTransition * result = next;
    next = nullptr;
    return result;
}

IntroStoryScene::IntroStoryScene(SceneTransition *& next, GameStateSaveImage * saved)
    : core(new IntroStorySceneCore(saved)), continuation(TakeIntroStoryContinuation(next)) {}

IntroStoryScene::~IntroStoryScene() {}

SceneTransitionOwner IntroStoryScene::Run()
{
    RunIntroStorySceneCore(core.Get());
    return continuation;
}

EXTERN_C

// Ten pairs of compressed 32x20 BG tilemaps, in the loader's exact order.
// They are map entries, not 4bpp pixels or OAM descriptors.
u8 const * const gIntroStoryTilemapSources[20] = {
    gIntroStoryFrame00Bg3Tilemap, gIntroStoryFrame00Bg2Tilemap,
    gIntroStoryFrame01Bg3Tilemap, gIntroStoryFrame01Bg2Tilemap,
    gIntroStoryFrame02Bg3Tilemap, gIntroStoryFrame02Bg2Tilemap,
    gIntroStoryFrame03Bg3Tilemap, gIntroStoryFrame03Bg2Tilemap,
    gIntroStoryFrame04Bg3Tilemap, gIntroStoryFrame04Bg2Tilemap,
    gIntroStoryFrame05Bg3Tilemap, gIntroStoryFrame05Bg2Tilemap,
    gIntroStoryFrame06Bg3Tilemap, gIntroStoryFrame06Bg2Tilemap,
    gIntroStoryFrame07Bg3Tilemap, gIntroStoryFrame07Bg2Tilemap,
    gIntroStoryFrame08Bg3Tilemap, gIntroStoryFrame08Bg2Tilemap,
    gIntroStoryFrame09Bg3Tilemap, gIntroStoryFrame09Bg2Tilemap,
};

EXTERN_C_END

#include FOMT_TEXT_INCLUDE(intro_story_scene.cc)
