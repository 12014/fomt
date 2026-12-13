#include "frisbee_core.hh"
#include "thumb_register_scope.h"
#include "hardware_blend_owner.hh"
#include "hardware_dma_queue.hh"
#include "hardware_display_state.hh"
#include "compression.hh"
#include "game_state_types.hh"
#include "hardware_input.hh"
#include "gbasvc.h"
#include "obj_tile_collection.hh"
#include "obj_palette_collection.hh"

// Rows are 50-point affection bands. Columns are daily throws capped at five.
extern u8 const gFrisbeePracticeRefusalChance[5][6] ALIGN(1) = {
    {   0,  50, 100, 100, 100, 100 },
    {   0,  10, 100, 100, 100, 100 },
    {   0,   0,  50, 100, 100, 100 },
    {   0,   0,   0,  50, 100, 100 },
    {   0,   0,   0,   0,  50, 100 },
};

// Rows are eight-pixel cursor bands. Columns are 25-point dog skill bands.
extern u8 const gFrisbeeThrowFailedRollOutcomes[12][11] ALIGN(1) = {
    { 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3 },
    { 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3 },
    { 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3 },
    { 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3 },
    { 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3 },
    { 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3 },
    { 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
};

extern u8 const gFrisbeeThrowPassedRollOutcomes[12][11] ALIGN(1) = {
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2 },
    { 0, 0, 0, 0, 0, 0, 0, 3, 3, 3, 3 },
    { 0, 0, 0, 0, 0, 0, 3, 3, 3, 3, 3 },
    { 0, 0, 0, 0, 0, 3, 3, 3, 3, 3, 3 },
    { 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1 },
    { 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
};

// Both native resource-selection readers load these IDs with LDRH.
extern u16 const gFrisbeeContestantPaletteResourceIds[] ALIGN(2) = {
    0x0635, 0x0641, 0x064D,
};

extern u8 const gAnimalFestivalRewardChanceWeights[] ALIGN(1) = {
    3, 10, 10, 15, 20, 20, 12, 10,
};

extern u32 const gAnimalFestivalRewardArticleIds[] ALIGN(4) = {
    ITEM_ARTICLE_FOSSIL_OF_FISH,
    ITEM_ARTICLE_AGATE,
    ITEM_ARTICLE_GOLD,
    ITEM_ARTICLE_SILVER,
    ITEM_ARTICLE_COPPER,
    ITEM_ARTICLE_BRANCHES,
    ITEM_ARTICLE_FISH_BONES,
    ITEM_ARTICLE_EMPTY_CAN,
};

#include FOMT_TEXT_INCLUDE(frisbee_core.cc)

extern u8 const gActorIndexedResourceArchive[];
extern u8 const gMinigamePauseBannerArchive[];
extern u8 const gMinigameDustPuffArchive[];
extern u8 const gMinigameStartBannerArchive[];
extern u8 const gCommonIndexedResourceArchive[];
extern u8 const gCharacterEmotionBubbleArchive[];
extern u8 const gMinigameMissBannerArchive[];
extern u8 const gFrisbeeInterfaceSpriteArchive[], gFrisbeeDirectionArrowArchive[];
extern u8 const gFrisbeeGoodBannerArchive[];

inline FrisbeeTextVariables::FrisbeeTextVariables() : article_id(0) {}

inline FrisbeePaletteSlot::FrisbeePaletteSlot() : ObjPaletteCollectionEntry(false) {}

inline FrisbeeSpriteState::FrisbeeSpriteState(IndexedResourceProvider * provider, u32 index)
    : resource(provider, index, 0x100), visible(0) {}

inline FrisbeeSpriteTiles::FrisbeeSpriteTiles() : tiles(4), palette(false) {}

inline FrisbeePalettePairTiles::FrisbeePalettePairTiles() : tiles(4)
{
    for (u32 i = 0; i < ARRAY_COUNT(palettes); ++i)
        palettes[i].Reset();
}

FrisbeeCore::FrisbeeCore(GameStateSaveImage * image, bool is_contest)
    : HardwareContext(HardwareInputRepeatParameters(30, 1)), save(image), unk_00C(0),
      ui_state(new UiStateOwner(0, 31, 0, unk_00C, ObjTileCollection(), ObjPaletteCollection())),
      music_player_1(1), music_player_0(0), music_player_2(2),
      actor_archive(gActorIndexedResourceArchive),
      interface_archive(gFrisbeeInterfaceSpriteArchive), direction_arrow_archive(gFrisbeeDirectionArrowArchive),
      start_banner_archive(gMinigameStartBannerArchive), pause_banner_archive(gMinigamePauseBannerArchive),
      miss_banner_archive(gMinigameMissBannerArchive),
      common_archive(gCommonIndexedResourceArchive),
      good_banner_archive(gFrisbeeGoodBannerArchive), dust_puff_archive(gMinigameDustPuffArchive),
      emotion_bubble_archive(gCharacterEmotionBubbleArchive),
      sprite_200(&actor_archive, 142), sprite_238(&actor_archive, 827),
      sprite_270(&interface_archive, 0), sprite_2A8(&direction_arrow_archive, 0),
      sprite_2E0(&actor_archive, 2330), sprite_318(&common_archive, 201),
      sprite_350(&dust_puff_archive, 1), sprite_388(&dust_puff_archive, 2),
      sprite_3C0(&actor_archive, 1601), sprite_3F8(&emotion_bubble_archive, 2),
      sprite_430(&common_archive, 167),
      tiles_468(4), palette_470(), interface_sprite_tiles(7), interface_sprite_palette(),
      tiles_488(3), palette_490(), tiles_498(6), palette_4A0(),
      tiles_4A8(2), palette_4B0(), tiles_4B8(2), palette_4C0(),
      tiles_4C8(3), tiles_4D0(3), palette_4D8(),
      tiles_4E0(3), palette_4E8(false), tiles_4F0(3), palette_4F8(false),
      contest(is_contest)
{
    dog_gauge_limit = save->dog.frisbee_gauge_limit;
    dog_affection = save->dog.GetAffection();
    round_banner = 0;
    loaded_round_banner = 0;
    background_animation_frame = 0;
    background_animation_tick = 0;
    first_throw_distance = 0;
    second_throw_distance = 0;
    last_distance = save->dog.frisbee_record;
    visible_distance_flags = 7;
    distance_flash_mask = 0;
    distance_flash_timer = 0;
    round_throw_count = 0;
    daily_throw_count = save->dog.frisbee_throws_today;
    pause_flags = 0;
    dialogue_phase = 2;
}

enum FrisbeeRoundBanner {
    FRISBEE_ROUND_BANNER_NONE,
    FRISBEE_ROUND_BANNER_START,
    FRISBEE_ROUND_BANNER_MISS,
    FRISBEE_ROUND_BANNER_GOOD
};

enum FrisbeeDialoguePhase {
    DIALOGUE_REQUEST_WINDOW = 0,
    DIALOGUE_CLOSE_WINDOW = 1,
    DIALOGUE_FINISHED = 2,
    DIALOGUE_QUEUE_MESSAGE = 3,
    DIALOGUE_WAIT_FOR_CHOICE = 4,
    DIALOGUE_MESSAGE_COMPLETE = 5
};

extern "C" void LoadFrisbeeBackground(FrisbeeCore * core);
extern "C" void InitializeFrisbeeInterfaceResources(FrisbeeCore * core);
extern "C" i32 UpdateFrisbeeRound(FrisbeeCore * core);
extern "C" void DrawFrisbeeRound(FrisbeeCore * core);
static void UpdateFrisbeeDialogue(FrisbeeCore * core);

enum FrisbeeRoundPhase {
    ROUND_OPEN = 0,
    ROUND_WAIT_FOR_INITIAL_FADE = 1,
    ROUND_ASK_FOR_EXPLANATION = 2,
    ROUND_DESCRIBE_TIMING = 3,
    ROUND_DEMONSTRATE_GAUGE = 4,
    ROUND_DESCRIBE_GREEN_ZONE = 5,
    ROUND_DESCRIBE_RED_ZONE = 6,
    ROUND_DESCRIBE_PRACTICE = 7,
    ROUND_DESCRIBE_TOURNAMENT = 8,
    ROUND_REPEAT_EXPLANATION = 9,
    ROUND_RESTART = 10,
    ROUND_WAIT_FOR_RESTART_FADE = 11,
    ROUND_START_COUNTDOWN = 12,
    ROUND_HIDE_START_BANNER = 13,
    ROUND_AIM = 14,
    ROUND_THROW_ACTIVE = 16,
    ROUND_HOLD_GOOD_BANNER = 17,
    ROUND_HOLD_DISTANCE = 18,
    ROUND_HOLD_MISS_BANNER = 19,
    ROUND_FOUND_ITEM = 20,
    ROUND_FOUND_NOTHING = 21,
    ROUND_RECORD_THROW = 22,
    ROUND_ASK_TO_PLAY_AGAIN = 23,
    ROUND_ANNOUNCE_NEXT_THROW = 24,
    ROUND_ANNOUNCE_TOURNAMENT_END = 25,
    ROUND_ANNOUNCE_DOG_REFUSAL = 26,
    ROUND_CLOSE = 27,
    ROUND_WAIT_FOR_FINAL_FADE = 28,
};

enum FrisbeeRunState {
    RUN_FINISH = 0,
    RUN_RESTART_AFTER_EXPLANATION = 1,
    RUN_RESTART_EXPLANATION = 2,
};

enum {
    ROUND_PAUSED = 1,
    ROUND_PAUSE_AVAILABLE = 2,
    INITIAL_DOG_SPRITE_ID = 0x33B,
    COURSE_FRAMES_PER_BACKGROUND = 20,
};

SceneTransitionOwner FrisbeeCore::Run()
{
    HardwareDisplayRegisterValue display_value;
    u32 throw_finished = 0;

    EnableHardwareForcedBlank(this);
    GetHardwareDisplayState(&state)->registers.blend_control =
        (display_value.value = BLDCNT_TGT1_ALL | BLDCNT_EFFECT_LIGHTEN);
    GetHardwareDisplayState(&state)->registers.blend_brightness = (display_value.value = 16);
    HardwareBlendOwner fade(new HardwareBlendObject(GetHardwareDisplayState(&state)));
    LoadFrisbeeBackground(this);
    InitializeFrisbeeInterfaceResources(this);
    previous_dog_animation_id = INITIAL_DOG_SPRITE_ID;
    music_player_0.Start(0x21);

    round_phase = ROUND_OPEN;
    bool finished = false;
    i32 restart = RUN_FINISH;

    do {
        UpdateHardwareFrame(this);
        UpdateHardwareInput(&state);
        rand();

        if (pause_flags & ROUND_PAUSE_AVAILABLE) {
            if (static_cast<u16>(GetHardwarePressedKeys(&state) & START_BUTTON)) {
                pause_flags ^= ROUND_PAUSED;
                music_player_2.Start(0xB8);
            }
            if (pause_flags & ROUND_PAUSED) {
                DrawFrisbeeRound(this);
                continue;
            }
        }

        switch (round_phase) {
        case ROUND_OPEN:
        case ROUND_RESTART: {
            dog_x = 96 << 16;
            dog_y = 80 << 16;
            throw_outcome = 0;
            dog_movement_flags = 0;
            dog_animation_id = INITIAL_DOG_SPRITE_ID;
            course_scroll_x = 0;
            power_gauge_cursor_y = 143;
            best_distance = 0;
            if (restart == RUN_RESTART_AFTER_EXPLANATION) {
                UpdatePowerGauge(dog_gauge_limit);
                round_phase = ROUND_WAIT_FOR_RESTART_FADE;
            } else {
                UpdatePowerGauge(128);
                round_phase = ROUND_WAIT_FOR_INITIAL_FADE;
            }
            sprite_318.visible = 0;
            disc_landing_effect_started = 0;
            round_action_phase = 0;
            disc_phase = 0;
            dog_action_phase = 0;

            HardwareBlendObject * effect = fade.object;
            i16 step = 0x889;
            effect->blend.Begin(step, 1, 1);
            GetHardwareCommandList(&state)->Append(fade.object);
            break;
        }

        case ROUND_WAIT_FOR_INITIAL_FADE: {
            if (fade.IsQueued())
                break;
            dialogue_phase = DIALOGUE_REQUEST_WINDOW;
            if (restart == RUN_FINISH) {
                round_phase = ROUND_ASK_FOR_EXPLANATION;
                break;
            }
            round_phase = ROUND_DESCRIBE_TIMING;
            break;
        }

        case ROUND_ASK_FOR_EXPLANATION:
            if (dialogue_phase != DIALOGUE_FINISHED)
                break;
            if (dialogue_choice == 1) {
                pause_flags = 0;
                restart = RUN_RESTART_AFTER_EXPLANATION;
                round_phase = ROUND_CLOSE;
            } else {
                round_action_phase = 4;
                round_phase = ROUND_DESCRIBE_TIMING;
            }
            break;

        case ROUND_DESCRIBE_TIMING:
            if (dialogue_phase != DIALOGUE_FINISHED)
                break;
            round_action_phase = 4;
            round_phase = ROUND_DEMONSTRATE_GAUGE;
            break;

        case ROUND_DEMONSTRATE_GAUGE:
            if (power_gauge_sweep_count > 2 && power_gauge_cursor_y <= 111) {
                pause_flags = ROUND_PAUSED;
                dialogue_phase = DIALOGUE_REQUEST_WINDOW;
                round_phase = ROUND_DESCRIBE_GREEN_ZONE;
            }
            break;

        case ROUND_DESCRIBE_GREEN_ZONE:
            if (dialogue_phase != DIALOGUE_FINISHED)
                break;
            dialogue_phase = DIALOGUE_REQUEST_WINDOW;
            round_phase = ROUND_DESCRIBE_RED_ZONE;
            break;

        case ROUND_DESCRIBE_RED_ZONE:
            if (dialogue_phase != DIALOGUE_FINISHED)
                break;
            dialogue_phase = DIALOGUE_REQUEST_WINDOW;
            if (!contest)
                round_phase = ROUND_DESCRIBE_PRACTICE;
            else
                round_phase = ROUND_DESCRIBE_TOURNAMENT;
            break;

        case ROUND_DESCRIBE_PRACTICE:
        case ROUND_DESCRIBE_TOURNAMENT:
        case ROUND_REPEAT_EXPLANATION:
            if (dialogue_phase != DIALOGUE_FINISHED)
                break;
            if (dialogue_choice == 0) {
                restart = RUN_RESTART_AFTER_EXPLANATION;
            } else {
                pause_flags = 0;
                round_action_phase = 2;
                restart = RUN_RESTART_EXPLANATION;
            }
            round_phase = ROUND_CLOSE;
            break;

        case ROUND_WAIT_FOR_RESTART_FADE: {
            if (fade.IsQueued())
                break;
            pause_flags = 0;
            round_action_phase = 2;
            countdown_frames = 60;
            round_phase = ROUND_START_COUNTDOWN;
            break;
        }

        case ROUND_START_COUNTDOWN:
            if (--countdown_frames < 0) {
                music_player_2.Start(0xBB);
                power_gauge_cursor_y = 143;
                countdown_frames = 60;
                round_banner = FRISBEE_ROUND_BANNER_START;
                round_phase++;
            }
            break;

        case ROUND_HIDE_START_BANNER:
            if (--countdown_frames < 0) {
                round_banner = FRISBEE_ROUND_BANNER_NONE;
                round_action_phase = 4;
                round_phase++;
            }
            break;

        case ROUND_AIM:
            if (static_cast<u16>(GetHardwarePressedKeys(&state) & A_BUTTON)) {
                round_phase = ROUND_THROW_ACTIVE;
                pause_flags = ROUND_PAUSE_AVAILABLE;
            }
            break;

        case ROUND_THROW_ACTIVE:
            if (!throw_finished)
                break;
            pause_flags = 0;
            switch (throw_outcome) {
            case 1:
            case 2:
                if (power_gauge_cursor_y < power_gauge_endpoint_y)
                    dog_gauge_limit += 2;
                else
                    ++dog_gauge_limit;
                if (dog_gauge_limit > 250)
                    dog_gauge_limit = 250;
                music_player_2.Start(0xBC);
                countdown_frames = 60;
                round_banner = FRISBEE_ROUND_BANNER_GOOD;
                round_phase = ROUND_HOLD_GOOD_BANNER;
                break;
            case 3:
            case 4:
            case 5:
            case 7:
                if (power_gauge_cursor_y < power_gauge_endpoint_y + 16)
                    dog_affection = dog_affection > 0 ? dog_affection - 1 : 0;
                music_player_2.Start(0xB7);
                countdown_frames = 60;
                round_banner = FRISBEE_ROUND_BANNER_MISS;
                round_phase = ROUND_HOLD_MISS_BANNER;
                break;
            case 6:
                dialogue_phase = DIALOGUE_REQUEST_WINDOW;
                round_phase = ROUND_ANNOUNCE_DOG_REFUSAL;
                break;
            case 8:
                music_player_2.Start(0xBC);
                dialogue_phase = DIALOGUE_REQUEST_WINDOW;
                round_phase = ROUND_FOUND_ITEM;
                break;
            case 9:
                music_player_2.Start(0xB7);
                dialogue_phase = DIALOGUE_REQUEST_WINDOW;
                round_phase = ROUND_FOUND_NOTHING;
                break;
            }
            break;

        case ROUND_HOLD_GOOD_BANNER:
            if (--countdown_frames < 0) {
                round_banner = FRISBEE_ROUND_BANNER_NONE;
                countdown_frames = 128;
                if (best_distance > last_distance)
                    last_distance = best_distance;
                if (!contest) {
                    distance_flash_mask = 1;
                } else if (round_throw_count == 0) {
                    distance_flash_mask = 2;
                    first_throw_distance = best_distance;
                } else {
                    distance_flash_mask = 4;
                    second_throw_distance = best_distance;
                }
                distance_flash_timer = 0;
                round_phase = ROUND_HOLD_DISTANCE;
            }
            break;

        case ROUND_HOLD_DISTANCE:
            if (--countdown_frames < 0) {
                visible_distance_flags = 7;
                distance_flash_mask = 0;
                dialogue_phase = DIALOGUE_REQUEST_WINDOW;
                round_phase = ROUND_RECORD_THROW;
            }
            break;

        case ROUND_HOLD_MISS_BANNER:
            if (--countdown_frames < 0) {
                round_banner = FRISBEE_ROUND_BANNER_NONE;
                dialogue_phase = DIALOGUE_REQUEST_WINDOW;
                round_phase = ROUND_RECORD_THROW;
            }
            break;

        case ROUND_FOUND_ITEM:
            if (dialogue_phase == DIALOGUE_FINISHED) {
                sprite_430.visible = 0;
                dialogue_phase = DIALOGUE_REQUEST_WINDOW;
                round_phase = ROUND_RECORD_THROW;
            }
            break;

        case ROUND_FOUND_NOTHING:
            if (dialogue_phase == DIALOGUE_FINISHED) {
                dialogue_phase = DIALOGUE_REQUEST_WINDOW;
                round_phase = ROUND_RECORD_THROW;
            }
            break;

        case ROUND_RECORD_THROW: {
            daily_throw_count++;
            ++round_throw_count;
            if (!contest) {
                round_phase = ROUND_ASK_TO_PLAY_AGAIN;
                break;
            }
            if (round_throw_count == 1) {
                round_phase = ROUND_ANNOUNCE_NEXT_THROW;
                break;
            }
            round_phase = ROUND_ANNOUNCE_TOURNAMENT_END;
            break;
        }

        case ROUND_ASK_TO_PLAY_AGAIN:
            if (dialogue_phase != DIALOGUE_FINISHED)
                break;
            if (dialogue_choice == 0)
                restart = RUN_RESTART_AFTER_EXPLANATION;
            else
                restart = RUN_FINISH;
            round_phase = ROUND_CLOSE;
            break;

        case ROUND_ANNOUNCE_NEXT_THROW:
            if (dialogue_phase != DIALOGUE_FINISHED)
                break;
            restart = RUN_RESTART_AFTER_EXPLANATION;
            round_phase = ROUND_CLOSE;
            break;

        case ROUND_ANNOUNCE_TOURNAMENT_END:
        case ROUND_ANNOUNCE_DOG_REFUSAL:
            if (dialogue_phase != DIALOGUE_FINISHED)
                break;
            restart = RUN_FINISH;
            round_phase = ROUND_CLOSE;
            break;

        case ROUND_CLOSE: {
            HardwareBlendObject * effect = fade.object;
            i16 step = 0x889;
            effect->blend.End(step, 1, 1);
            GetHardwareCommandList(&state)->Append(fade.object);
            round_phase++;
            break;
        }

        case ROUND_WAIT_FOR_FINAL_FADE: {
            if (fade.IsQueued())
                break;
            if (restart != RUN_FINISH) {
                round_phase = ROUND_OPEN;
                break;
            }

            save->dog.frisbee_gauge_limit = dog_gauge_limit;
            save->dog.frisbee_throws_today = daily_throw_count > 6 ? 7 : daily_throw_count;
            save->dog.frisbee_record = last_distance;

            if (contest == 1) {
                AnimalFestivalRankingEntry ranking;
                // Take the address before initializing the byte and halfword separately.
                asm("" : : "l"(&ranking));
                ranking.animal_index = 0;
                ranking.score = 0;
                i32 position = 10;
                if (first_throw_distance < second_throw_distance)
                    first_throw_distance = second_throw_distance;

                for (i32 i = 0; i < 10; ++i) {
                    CopyAnimalFestivalRankingEntry(save->animal_festival_opponents.entries,
                        &ranking, i);
                    if (static_cast<i16>(ranking.score) > first_throw_distance)
                        continue;
                    position = i;
                    break;
                }
                if (position < 10) {
                    if (position < 9) {
                        for (i32 i = 9; i > position; --i) {
                            CopyAnimalFestivalRankingEntry(save->animal_festival_opponents.entries,
                                &ranking, i - 1);
                            SetAnimalFestivalRankingEntry(save->animal_festival_opponents.entries,
                                &ranking, i);
                        }
                    }
                    ranking.animal_index = 0;
                    ranking.score = first_throw_distance;
                    SetAnimalFestivalRankingEntry(save->animal_festival_opponents.entries,
                        &ranking, position);
                    if (position == 0)
                        save->dog.SetFestivalWinner();
                }
            }
            finished = true;
            break;
        }
        }

        throw_finished = static_cast<u16>(UpdateFrisbeeRound(this));
        GetHardwareDisplayState(&state)->registers.background_scroll[3][0] =
            (display_value.value = course_scroll_x);
        if (background_animation_tick < COURSE_FRAMES_PER_BACKGROUND) {
            ++background_animation_tick;
        } else {
            // Keep the frame tick reset on the rollover path.
            u32 reset = 0;
            asm("" : "+l"(reset));
            background_animation_tick = reset;
            background_animation_frame = (background_animation_frame + 1) & 3;
            QueueHardwareDmaTransfer(GetHardwareDmaQueue(&state),
                background_animation_tiles[background_animation_frame],
                BG_CHAR_BLOCKS[0], sizeof(background_animation_tiles[0]));
        }
        UpdateFrisbeeDialogue(this);
        DrawFrisbeeRound(this);
    } while (!finished);

    return SceneTransitionOwner();
}

void UpdateFrisbeeDialogue(FrisbeeCore * core)
{
    UiStateOwner const * window = core->ui_state.Get();
    HardwareInputState * input = &GetHardwareCoreState(&core->state)->input;
    HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
    HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
    HardwareLinkedList * links = GetHardwareCommandList(&core->state);
    HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);

    HardwareMusicPlayerSlot * const music = &core->music_player_1;
    switch (window->Update(input, sprites, display, links, interrupts, music)) {
    case 0:
        if (core->dialogue_phase == DIALOGUE_REQUEST_WINDOW) {
            OpenUiWindow(core->ui_state.Get());
            core->dialogue_phase = DIALOGUE_QUEUE_MESSAGE;
        } else {
            core->dialogue_phase = DIALOGUE_FINISHED;
        }
        break;
    case 3:
        if (core->dialogue_phase == DIALOGUE_MESSAGE_COMPLETE) {
            CloseUiWindow(core->ui_state.Get());
            core->dialogue_phase = DIALOGUE_CLOSE_WINDOW;
        } else if (core->dialogue_phase == DIALOGUE_WAIT_FOR_CHOICE) {
            u32 choice = core->ui_state->GetChoiceResult();
            i16 first_option = 0;
            core->dialogue_phase = DIALOGUE_QUEUE_MESSAGE;
            switch (core->round_phase) {
            case ROUND_ASK_FOR_EXPLANATION:
                if (choice == 1) {
                    core->dialogue_choice = first_option;
                    core->round_phase = ROUND_DESCRIBE_TIMING;
                } else if (choice == 2) {
                    core->dialogue_choice = 1;
                    core->dialogue_phase = DIALOGUE_MESSAGE_COMPLETE;
                }
                break;
            case ROUND_REPEAT_EXPLANATION:
                if (choice == 1)
                    core->dialogue_choice = first_option;
                else if (choice == 2)
                    core->dialogue_choice = 1;
                core->dialogue_phase = DIALOGUE_MESSAGE_COMPLETE;
                break;
            case ROUND_ASK_TO_PLAY_AGAIN:
                if (choice == 1)
                    core->dialogue_choice = first_option;
                else if (choice == 2)
                    core->dialogue_choice = 1;
                core->dialogue_phase = DIALOGUE_MESSAGE_COMPLETE;
                break;
            }
        } else if (core->dialogue_phase == DIALOGUE_QUEUE_MESSAGE) {
            core->dialogue_phase = DIALOGUE_MESSAGE_COMPLETE;
            switch (core->round_phase) {
            case ROUND_ASK_FOR_EXPLANATION:
                SetUiWindowPromptChoices(core->ui_state.Get(), gText_Frisbee_ExplanationQuestion,
                    gText_Frisbee_Yes, gText_Frisbee_No, nullptr, nullptr, nullptr);
                core->dialogue_phase = DIALOGUE_WAIT_FOR_CHOICE;
                break;
            case ROUND_DESCRIBE_TIMING:
                SetUiWindowText(core->ui_state.Get(), gText_Frisbee_ExplanationCursorTiming);
                break;
            case ROUND_DESCRIBE_GREEN_ZONE:
                SetUiWindowText(core->ui_state.Get(), gText_Frisbee_ExplanationGreenZone);
                break;
            case ROUND_DESCRIBE_RED_ZONE:
                SetUiWindowText(core->ui_state.Get(), gText_Frisbee_ExplanationRedZone);
                break;
            case ROUND_DESCRIBE_PRACTICE:
                SetUiWindowText(core->ui_state.Get(), gText_Frisbee_ExplanationPractice);
                core->round_phase = ROUND_REPEAT_EXPLANATION;
                core->dialogue_phase = DIALOGUE_QUEUE_MESSAGE;
                break;
            case ROUND_DESCRIBE_TOURNAMENT:
                SetUiWindowText(core->ui_state.Get(), gText_Frisbee_ExplanationTournament);
                core->round_phase = ROUND_REPEAT_EXPLANATION;
                core->dialogue_phase = DIALOGUE_QUEUE_MESSAGE;
                break;
            case ROUND_REPEAT_EXPLANATION:
                SetUiWindowPromptChoices(core->ui_state.Get(), gText_Frisbee_ExplainAgain,
                    gText_Frisbee_No, gText_Frisbee_Yes, nullptr, nullptr, nullptr);
                core->dialogue_phase = DIALOGUE_WAIT_FOR_CHOICE;
                break;
            case ROUND_ANNOUNCE_NEXT_THROW:
                SetUiWindowText(core->ui_state.Get(), gText_Frisbee_ThrowAgain);
                break;
            case ROUND_ANNOUNCE_TOURNAMENT_END:
                SetUiWindowText(core->ui_state.Get(), gText_Frisbee_TournamentFinished);
                break;
            case ROUND_ASK_TO_PLAY_AGAIN:
                SetUiWindowPromptChoices(core->ui_state.Get(), gText_Frisbee_PlayAgain,
                    gText_Frisbee_Yes, gText_Frisbee_No, nullptr, nullptr, nullptr);
                core->dialogue_phase = DIALOGUE_WAIT_FOR_CHOICE;
                break;
            case ROUND_ANNOUNCE_DOG_REFUSAL:
                SetUiWindowText(core->ui_state.Get(), gText_Frisbee_DogNoLongerWantsToPlay);
                break;
            case ROUND_FOUND_ITEM:
                SetUiWindowTextWithVariables(core->ui_state.Get(), gText_Frisbee_FoundItem, &core->text_variables);
                break;
            case ROUND_FOUND_NOTHING:
                SetUiWindowText(core->ui_state.Get(), gText_Frisbee_FoundNothing);
                break;
            }
        }
        break;
    case 1:
    case 2:
    case 4:
    case 5:
    case 6:
        break;
    }
}

static inline u32 const * LargerDmaQueueCount(u32 const * first, u32 const * second)
{
    if (*first < *second)
        return second;
    return first;
}

static inline void * AllocateFrisbeeDmaStorage(u32 bytes)
{
    void * storage = malloc(bytes);
    if (storage == nullptr)
        storage = RetryMemoryAllocation(bytes);
    return storage;
}

static inline DmaTransferDescriptor * AllocateFrisbeeDmaDescriptors(u32 count)
{
    return count != 0 ? static_cast<DmaTransferDescriptor *>(AllocateFrisbeeDmaStorage(count * sizeof(DmaTransferDescriptor))) : nullptr;
}

static inline DmaTransferDescriptor * CopyFrisbeeDmaDescriptors(DmaTransferDescriptor * first, DmaTransferDescriptor * last, DmaTransferDescriptor * result)
{
    for (; first != last; first++, result++)
    {
        std::construct(result, *first);
    }
    return result;
}

static inline DmaTransferDescriptor * FillFrisbeeDmaDescriptors(u32 count, DmaTransferDescriptor * first, DmaTransferDescriptor const * transfer)
{
    for (; count != 0; count--, first++)
    {
        std::construct(first, *transfer);
    }
    return first;
}

static inline void FreeFrisbeeDmaStorage(DmaTransferDescriptor * storage)
{
    if (storage != nullptr)
        free(storage);
}

static inline void GrowFrisbeeDmaQueue(HardwareDmaQueue * queue, DmaTransferDescriptor * old_end, u32 count, const DmaTransferDescriptor * transfer)
{
    u32 old_size = queue->last - queue->first;
    u32 new_size = old_size + *LargerDmaQueueCount(&old_size, &count);
    DmaTransferDescriptor * replacement = AllocateFrisbeeDmaDescriptors(new_size);
    DmaTransferDescriptor * replacement_end;
    // Keep the new array cursor separate during the legacy allocator copy.
    do
    {
        replacement_end = replacement;
    } while (0);
    do
    {
        do
        {
            replacement_end = CopyFrisbeeDmaDescriptors(queue->first, old_end, replacement_end);
        } while (0);
    } while (0);
    if (count == 1)
    {
        std::construct(replacement_end, *transfer);
        replacement_end++;
    }
    else
    {
        // Preserve the fill cursor when the grow operation inserts several entries.
        do
        {
            replacement_end = FillFrisbeeDmaDescriptors(count, replacement_end, transfer);
        } while (0);
    }
    {
        DmaTransferDescriptor * previous_end = queue->last;
        std::destroy(queue->first, previous_end);
    }
    FreeFrisbeeDmaStorage(queue->first);
    {
        DmaTransferDescriptor * capacity_end;
        // Calculate the allocation end before replacing the queue pointers.
        do
        {
            capacity_end = replacement + new_size;
        } while (0);
        queue->first = replacement;
        queue->last = replacement_end;
        queue->allocation.end = capacity_end;
    }
}

static inline void AppendFrisbeeDmaTransfer(HardwareDmaQueue * queue, const DmaTransferDescriptor * transfer)
{
    const DmaTransferDescriptor * descriptor = transfer;
    if (queue->last != queue->allocation.end)
    {
        // Keep the appended descriptor live until placement construction completes.
        do
        {
            do
            {
                std::construct(queue->last, *descriptor);
            } while (0);
        } while (0);
        queue->last++;
    }
    else
    {
        GrowFrisbeeDmaQueue(queue, queue->last, 1, descriptor);
    }
}

static inline i32 ReadFrisbeeUpdatePaletteIndex(u8 * storage)
{
    return GetObjPaletteBank(reinterpret_cast<ObjPaletteCollectionEntry *>(storage),
        *reinterpret_cast<u32 *>(storage + offsetof(ObjPaletteCollectionEntry, handle)));
}

static inline i32 ReadFrisbeeUpdateTileIndex(u8 * storage)
{
    return GetObjTileIndex(reinterpret_cast<ObjTileCollectionEntry *>(storage),
        *reinterpret_cast<u32 *>(storage + offsetof(ObjTileCollectionEntry, handle)));
}

static inline void SetFrisbeeAnimationId(i16 * animation_id, i32 value)
{
    *animation_id = value;
}

static inline void SetFrisbeeFlightDistance(i32 * destination, i32 * distance, i32 margin)
{
    *destination = *distance + margin;
}

static inline void SetFrisbeeDogPoseAndSpeed(u8 * state_bytes, i16 * animation_id, i32 speed, i32 pose)
{
    *animation_id = pose;
    *reinterpret_cast<i32 *>(state_bytes + offsetof(FrisbeeCore, dog_speed)) = speed;
}

static inline void SetFrisbeeDogPoseAndMovement(u8 * state_bytes, i16 * animation_id, u16 flags, i32 pose)
{
    *animation_id = pose;
    *reinterpret_cast<i16 *>(state_bytes + offsetof(FrisbeeCore, dog_movement_flags)) = flags;
}

static inline void AdvanceFrisbeeAnimation(i32 * flags, void * resource)
{
    *flags = UpdateIndexedResourceHandle(reinterpret_cast<IndexedResourceHandle *>(resource)).value;
}

typedef void (*FrisbeeRewardGroupEntry)(IndexedResourceGroupResult *, void *, i32);
extern "C" void ReadFrisbeeRewardGroupViaR3(IndexedResourceGroupResult *, void *, i32, FrisbeeRewardGroupEntry) asm("_call_via_r3");
static inline void ReadFrisbeeRewardGroup(IndexedResourceGroupResult * out, void * provider, i32 index, FrisbeeRewardGroupEntry const * target)
{
    // Set the return address before reading the virtual method entry.
    register IndexedResourceGroupResult * destination asm("r0") = out;
    register FrisbeeRewardGroupEntry entry asm("r3");
    asm("ldr %0, %2" : "=l"(entry) : "l"(destination), "m"(*target));
    ReadFrisbeeRewardGroupViaR3(destination, provider, index, entry);
}

extern "C" Article * ConstructFrisbeeRewardArticle(Article *, u32) asm("__7ArticleUi");
extern "C" i32 SelectFrisbeeThrowResult(FrisbeeCore *);

// Loading through byte-based member addresses preserves the legacy compiler's
// Thumb addressing and access widths. The offsets follow the actual scene layout.
#define FRISBEE_ROUND_FIELD(type, member) \
    (*reinterpret_cast<type *>(state_bytes + offsetof(FrisbeeCore, member)))

#define FRISBEE_ROUND_SPRITE_FIELD(type, sprite, member) \
    (*reinterpret_cast<type *>(state_bytes + offsetof(FrisbeeCore, sprite) + offsetof(FrisbeeSpriteState, member)))

extern "C" i32 UpdateFrisbeeRound(FrisbeeCore * core)
{
    u8 * state_bytes = reinterpret_cast<u8 *>(core);
    // The provider constructs this resource group in the caller-supplied return slot.
    u8 group_return_storage[sizeof(IndexedResourceGroupResult)] ALIGN(4);
    DmaTransferDescriptor transfer;
    u8 article_storage[sizeof(Article)] ALIGN(4);
    i32 round_finished = 0;
    if (core->pause_flags & 1)
    {
        return 0;
    }
    switch (FRISBEE_ROUND_FIELD(i16, round_action_phase))
    {
        case 0:
            ResolveIndexedResourceHandle(reinterpret_cast<IndexedResourceHandle *>(state_bytes + offsetof(FrisbeeCore, sprite_200)), 0x8A);
            FRISBEE_ROUND_FIELD(i16, round_action_phase)++;
            break;
        case 2:
            ResolveIndexedResourceHandle(reinterpret_cast<IndexedResourceHandle *>(state_bytes + offsetof(FrisbeeCore, sprite_200)), 0x8A);
            break;
        case 4:
            FRISBEE_ROUND_FIELD(i32, power_gauge_velocity) = 0x4000;
            FRISBEE_ROUND_FIELD(i32, power_gauge_acceleration) = 0x1000;
            FRISBEE_ROUND_FIELD(i16, power_gauge_sweep_count) = 0;
            ResolveIndexedResourceHandle(reinterpret_cast<IndexedResourceHandle *>(state_bytes + offsetof(FrisbeeCore, sprite_200)), 0x92);
            FRISBEE_ROUND_FIELD(i16, round_action_phase)++;
            break;
        case 5:
            {
                i16 cursor_y = FRISBEE_ROUND_FIELD(i16, power_gauge_cursor_y);
                FRISBEE_ROUND_FIELD(i16, previous_power_gauge_cursor_y) = cursor_y;
            }
            FRISBEE_ROUND_FIELD(i32, power_gauge_velocity) +=
                FRISBEE_ROUND_FIELD(i32, power_gauge_acceleration);
            if (FRISBEE_ROUND_FIELD(i32, power_gauge_velocity) > 0x30000)
            {
                FRISBEE_ROUND_FIELD(i32, power_gauge_velocity) = 0x30000;
            }
            FRISBEE_ROUND_FIELD(i16, power_gauge_cursor_y) -=
                (FRISBEE_ROUND_FIELD(i32, power_gauge_velocity) >> 16);
            if (FRISBEE_ROUND_FIELD(i16, power_gauge_cursor_y) < 48)
            {
                FRISBEE_ROUND_FIELD(i16, power_gauge_cursor_y) = 143;
                FRISBEE_ROUND_FIELD(i32, power_gauge_velocity) = 0x4000;
                FRISBEE_ROUND_FIELD(i32, power_gauge_acceleration) = 0x1000;
                FRISBEE_ROUND_FIELD(i16, power_gauge_sweep_count)++;
            }
            if (FRISBEE_ROUND_FIELD(i16, round_phase) == 16)
            {
                i16 previous_y = FRISBEE_ROUND_FIELD(i16, previous_power_gauge_cursor_y);
                i16 new_y = FRISBEE_ROUND_FIELD(i16, power_gauge_cursor_y);
                i16 sweep_distance;
                if (previous_y < FRISBEE_ROUND_FIELD(i16, power_gauge_cursor_y))
                {
                    new_y = 48;
                }
                sweep_distance = previous_y - new_y;
                if (sweep_distance > 1)
                {
                    new_y = new_y + (rand() >> 8) % sweep_distance;
                    if (new_y < 48)
                    {
                        new_y = 48;
                    }
                }
                FRISBEE_ROUND_FIELD(i16, power_gauge_cursor_y) = new_y;
                FRISBEE_ROUND_FIELD(i16, round_action_phase) = 7;
            }
            break;
        case 7:
            if ((i8)(FRISBEE_ROUND_SPRITE_FIELD(u8, sprite_200, animation_update) << 5) < 0)
            {
                ResolveIndexedResourceHandle(reinterpret_cast<IndexedResourceHandle *>(state_bytes + offsetof(FrisbeeCore, sprite_200)), 0x96);
                FRISBEE_ROUND_FIELD(u8, throw_animation_groups) = 0;
                FRISBEE_ROUND_FIELD(i16, round_action_phase)++;
            }
            break;
        case 8:
            if ((i8)(FRISBEE_ROUND_SPRITE_FIELD(u8, sprite_200, animation_update) << 6) < 0)
            {
                if (++FRISBEE_ROUND_FIELD(u8, throw_animation_groups) == 3)
                {
                    FRISBEE_ROUND_FIELD(i32, disc_x) = 0x500000;
                    FRISBEE_ROUND_FIELD(i32, disc_y) = 0x440000;
                    if (FRISBEE_ROUND_FIELD(i16, power_gauge_cursor_y) == 48)
                    {
                        FRISBEE_ROUND_FIELD(i32, throw_distance) = 999;
                    }
                    else
                    {
                        FRISBEE_ROUND_FIELD(i32, throw_distance) =
                            (143 - FRISBEE_ROUND_FIELD(i16, power_gauge_cursor_y)) * 10 + (rand() >> 8) % 10;
                    }
                    FRISBEE_ROUND_FIELD(i16, throw_outcome) = static_cast<i16>(SelectFrisbeeThrowResult(reinterpret_cast<FrisbeeCore *>(state_bytes)));
                    i32 disc_travel_margin;
                    if (FRISBEE_ROUND_FIELD(i32, throw_distance) == 0)
                    {
                        disc_travel_margin = -10;
                    }
                    else if (FRISBEE_ROUND_FIELD(i32, throw_distance) <= 219)
                    {
                        disc_travel_margin = 16;
                    }
                    else if (FRISBEE_ROUND_FIELD(i32, throw_distance) <= 699)
                    {
                        disc_travel_margin = 32;
                    }
                    else
                    {
                        disc_travel_margin = 48;
                    }
                    SetFrisbeeFlightDistance(
                        &FRISBEE_ROUND_FIELD(i32, disc_flight_distance),
                        &FRISBEE_ROUND_FIELD(i32, throw_distance), disc_travel_margin + 16);
                    FRISBEE_ROUND_FIELD(i32, throw_distance) <<= 16;
                    FRISBEE_ROUND_FIELD(i32, disc_flight_distance) <<= 16;
                    FRISBEE_ROUND_FIELD(i32, disc_progress_decay) = 0x200;
                    FRISBEE_ROUND_FIELD(i32, disc_progress_step) =
                        Sqrt((FRISBEE_ROUND_FIELD(i32, disc_flight_distance) >> 8) * 4) << 8;
                    FRISBEE_ROUND_FIELD(i32, dog_target_speed) =
                        (FRISBEE_ROUND_FIELD(i32, disc_progress_step) >> 3) * 5;
                    if (FRISBEE_ROUND_FIELD(i32, dog_target_speed) < 0x10000)
                    {
                        FRISBEE_ROUND_FIELD(i32, dog_target_speed) = 0x10000;
                    }
                    FRISBEE_ROUND_FIELD(i32, dog_initial_target_speed) =
                        FRISBEE_ROUND_FIELD(i32, dog_target_speed);
                    FRISBEE_ROUND_FIELD(i32, disc_descent_end_progress) =
                        FRISBEE_ROUND_FIELD(i32, disc_flight_distance) >> 2;
                    i32 interval_divisor;
                    if (FRISBEE_ROUND_FIELD(i32, disc_flight_distance) > 0x12C0000)
                    {
                        interval_divisor = 16;
                    }
                    else if (FRISBEE_ROUND_FIELD(i32, disc_flight_distance) > 0xC80000)
                    {
                        interval_divisor = 12;
                    }
                    else
                    {
                        interval_divisor = 8;
                    }
                    FRISBEE_ROUND_FIELD(i32, disc_descent_interval) =
                        FRISBEE_ROUND_FIELD(i32, disc_descent_end_progress) / interval_divisor;
                    FRISBEE_ROUND_FIELD(i32, disc_next_descent_progress) =
                        FRISBEE_ROUND_FIELD(i32, disc_descent_interval);
                    FRISBEE_ROUND_FIELD(i32, disc_next_rise_progress) =
                        FRISBEE_ROUND_FIELD(i32, disc_descent_end_progress) * 3;
                    if (FRISBEE_ROUND_FIELD(i16, throw_outcome) != 2)
                    {
                        FRISBEE_ROUND_FIELD(i32, disc_rise_interval) =
                            FRISBEE_ROUND_FIELD(i32, disc_descent_end_progress) / (interval_divisor + 12);
                    }
                    else
                    {
                        FRISBEE_ROUND_FIELD(i32, disc_next_rise_progress) +=
                            FRISBEE_ROUND_FIELD(i32, disc_descent_end_progress) >> 1;
                        FRISBEE_ROUND_FIELD(i32, disc_rise_interval) =
                            (FRISBEE_ROUND_FIELD(i32, disc_descent_end_progress) -
                             (FRISBEE_ROUND_FIELD(i32, disc_descent_end_progress) >> 1)) /
                            (interval_divisor + 12);
                    }
                    reinterpret_cast<HardwareMusicPlayerSlot *>(state_bytes + offsetof(FrisbeeCore, music_player_2))->Start(AUDIO_SFX_DOCTOR_EXAMINATION);
                    FRISBEE_ROUND_FIELD(i32, disc_flight_progress) = 0;
                    i16 * phase = &FRISBEE_ROUND_FIELD(i16, disc_phase);
                    asm("" : : "l"(phase));
                    register u8 visible asm("r2") = 1;
                    asm("" : : "l"(visible));
                    *phase = 1;
                    FRISBEE_ROUND_SPRITE_FIELD(u8, sprite_318, visible) = visible;
                }
            }
            if ((i8)(FRISBEE_ROUND_SPRITE_FIELD(u8, sprite_200, animation_update) << 5) < 0)
            {
                ResolveIndexedResourceHandle(reinterpret_cast<IndexedResourceHandle *>(state_bytes + offsetof(FrisbeeCore, sprite_200)), 0x195);
                FRISBEE_ROUND_FIELD(i16, round_action_phase)++;
            }
            break;
        case 9:
            break;
    }
    switch (FRISBEE_ROUND_FIELD(i16, disc_phase))
    {
        case 1:
            FRISBEE_ROUND_FIELD(i32, disc_flight_progress) +=
                FRISBEE_ROUND_FIELD(i32, disc_progress_step);
            FRISBEE_ROUND_FIELD(i32, disc_x) =
                FRISBEE_ROUND_FIELD(i32, disc_flight_progress) + 0x500000;
            if (FRISBEE_ROUND_FIELD(i32, disc_flight_progress) <
                FRISBEE_ROUND_FIELD(i32, disc_descent_end_progress))
            {
                if (FRISBEE_ROUND_FIELD(i32, disc_flight_progress) >
                    FRISBEE_ROUND_FIELD(i32, disc_next_descent_progress))
                {
                    FRISBEE_ROUND_FIELD(i32, disc_y) -= 0x10000;
                    FRISBEE_ROUND_FIELD(i32, disc_next_descent_progress) +=
                        FRISBEE_ROUND_FIELD(i32, disc_descent_interval);
                }
            }
            else if (
                FRISBEE_ROUND_FIELD(i32, disc_flight_progress) >=
                FRISBEE_ROUND_FIELD(i32, disc_next_rise_progress))
            {
                FRISBEE_ROUND_FIELD(i32, disc_y) += 0x10000;
                FRISBEE_ROUND_FIELD(i32, disc_next_rise_progress) +=
                    FRISBEE_ROUND_FIELD(i32, disc_rise_interval);
                if ((FRISBEE_ROUND_FIELD(i32, disc_y) >> 16) > 80)
                {
                    FRISBEE_ROUND_FIELD(i32, disc_y) = 0x500000;
                    if (FRISBEE_ROUND_FIELD(i16, disc_landing_effect_started) == 0)
                    {
                        FRISBEE_ROUND_SPRITE_FIELD(u8, sprite_388, visible) = 1;
                        FRISBEE_ROUND_FIELD(i16, disc_landing_effect_started) = 1;
                    }
                }
            }
            FRISBEE_ROUND_FIELD(i32, disc_progress_step) -=
                FRISBEE_ROUND_FIELD(i32, disc_progress_decay);
            if (FRISBEE_ROUND_FIELD(i32, disc_progress_step) < 0)
            {
                FRISBEE_ROUND_FIELD(i32, disc_progress_step) = 0;
                FRISBEE_ROUND_FIELD(i16, disc_phase) = 0;
            }
            break;
        case 0:
            ResolveIndexedResourceHandle(reinterpret_cast<IndexedResourceHandle *>(state_bytes + offsetof(FrisbeeCore, sprite_318)), 0xC9);
            break;
        case 2:
        {
            i32 anim;
            FRISBEE_ROUND_FIELD(i32, disc_x) = FRISBEE_ROUND_FIELD(i32, dog_x);
            FRISBEE_ROUND_FIELD(i32, disc_y) = FRISBEE_ROUND_FIELD(i32, dog_y);
            anim = 0xB9;
            switch (FRISBEE_ROUND_FIELD(i16, dog_animation_id))
            {
                case 0x34C:
                    anim = 0xB9;
                    break;
                case 0x34F:
                    anim = 0xBC;
                    break;
                case 0x33F:
                    anim = 0xB0;
                    break;
                case 0x367:
                    anim = 0xC0;
                    break;
                case 0x36B:
                    anim = 0xC4;
                    break;
                case 0x36F:
                    anim = 0xC8;
                    break;
            }
            ResolveIndexedResourceHandle(reinterpret_cast<IndexedResourceHandle *>(state_bytes + offsetof(FrisbeeCore, sprite_318)), anim);
            break;
        }
    }
    if (FRISBEE_ROUND_FIELD(i16, previous_dog_animation_id) !=
        FRISBEE_ROUND_FIELD(i16, dog_animation_id))
    {
        ResolveIndexedResourceHandle(reinterpret_cast<IndexedResourceHandle *>(state_bytes + offsetof(FrisbeeCore, sprite_238)), FRISBEE_ROUND_FIELD(i16, dog_animation_id));
        FRISBEE_ROUND_FIELD(i16, previous_dog_animation_id) =
            FRISBEE_ROUND_FIELD(i16, dog_animation_id);
    }
    if (FRISBEE_ROUND_FIELD(u16, dog_movement_flags) & 1)
    {
        if (FRISBEE_ROUND_FIELD(i32, dog_x) >
            FRISBEE_ROUND_FIELD(i32, disc_x) - 0x100000)
        {
            FRISBEE_ROUND_FIELD(i32, dog_speed) -=
                FRISBEE_ROUND_FIELD(i32, dog_target_speed) >> 4;
            if (FRISBEE_ROUND_FIELD(i32, dog_speed) <
                FRISBEE_ROUND_FIELD(i32, dog_target_speed) >> 1)
            {
                FRISBEE_ROUND_FIELD(i32, dog_speed) =
                    FRISBEE_ROUND_FIELD(i32, dog_target_speed) >> 1;
            }
        }
        else
        {
            FRISBEE_ROUND_FIELD(i32, dog_speed) +=
                FRISBEE_ROUND_FIELD(i32, dog_target_speed) >> 4;
            if (FRISBEE_ROUND_FIELD(i32, dog_speed) >
                FRISBEE_ROUND_FIELD(i32, dog_target_speed))
            {
                FRISBEE_ROUND_FIELD(i32, dog_speed) =
                    FRISBEE_ROUND_FIELD(i32, dog_target_speed);
            }
        }
        FRISBEE_ROUND_FIELD(i32, dog_x) += FRISBEE_ROUND_FIELD(i32, dog_speed);
        {
            i16 y = (FRISBEE_ROUND_FIELD(i32, dog_x) >> 16) - 96;
            FRISBEE_ROUND_FIELD(i16, best_distance) = y;
        }
        if (FRISBEE_ROUND_FIELD(i16, best_distance) >
            (FRISBEE_ROUND_FIELD(i32, throw_distance) >> 16))
        {
            FRISBEE_ROUND_FIELD(i16, best_distance) =
                (FRISBEE_ROUND_FIELD(i32, throw_distance) >> 16);
        }
        FRISBEE_ROUND_SPRITE_FIELD(u8, sprite_350, visible) = 1;
    }
    else
    {
        FRISBEE_ROUND_SPRITE_FIELD(u8, sprite_350, visible) = 0;
    }
    switch (FRISBEE_ROUND_FIELD(i16, dog_action_phase))
    {
        case 0:
            switch (FRISBEE_ROUND_FIELD(i16, throw_outcome))
            {
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                case 8:
                    FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 1;
                    break;
                case 6:
                    SetFrisbeeDogPoseAndMovement(state_bytes, &FRISBEE_ROUND_FIELD(i16, dog_animation_id), 0, 0x33B);
                    FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 60;
                    FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 8;
                    break;
                case 7:
                    FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 60;
                    FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 13;
                    break;
            }
            break;
        case 1:
            if (FRISBEE_ROUND_FIELD(i32, disc_x) - 0x100000 >
                FRISBEE_ROUND_FIELD(i32, dog_x))
            {
                SetFrisbeeDogPoseAndSpeed(state_bytes, &FRISBEE_ROUND_FIELD(i16, dog_animation_id), 0, 0x343);
                FRISBEE_ROUND_FIELD(i16, dog_movement_flags) = 3;
                switch (FRISBEE_ROUND_FIELD(i16, throw_outcome))
                {
                    case 1:
                        FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 0;
                        FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 2;
                        break;
                    case 2:
                        FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 0;
                        FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 5;
                        break;
                    case 3:
                        if (FRISBEE_ROUND_FIELD(i32, throw_distance) <= 0xDBFFFF)
                        {
                            FRISBEE_ROUND_FIELD(i32, throw_distance) =
                                FRISBEE_ROUND_FIELD(i32, throw_distance) > 0x13FFFF
                                ? FRISBEE_ROUND_FIELD(i32, throw_distance) - 0x140000
                                : 0;
                        }
                        if (FRISBEE_ROUND_FIELD(i32, throw_distance) <= 0x13FFFF)
                        {
                            FRISBEE_ROUND_FIELD(i32, dog_target_speed) -=
                                FRISBEE_ROUND_FIELD(i32, disc_progress_step) >> 3;
                        }
                        else
                        {
                            FRISBEE_ROUND_FIELD(i32, dog_target_speed) -=
                                FRISBEE_ROUND_FIELD(i32, disc_progress_step) >> 4;
                        }
                        FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 10;
                        break;
                    case 4:
                        FRISBEE_ROUND_FIELD(i32, throw_distance) =
                            FRISBEE_ROUND_FIELD(i32, throw_distance) > 0x3BFFFF
                            ? FRISBEE_ROUND_FIELD(i32, throw_distance) - 0x1E0000
                            : 0;
                        FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 5;
                        break;
                    case 5:
                    case 8:
                        FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 7;
                        break;
                }
            }
            break;
        case 2:
            if (FRISBEE_ROUND_FIELD(i32, dog_x) - 0x600000 >=
                FRISBEE_ROUND_FIELD(i32, throw_distance))
            {
                FRISBEE_ROUND_FIELD(i32, dog_x) =
                    FRISBEE_ROUND_FIELD(i32, throw_distance) + 0x600000;
                FRISBEE_ROUND_FIELD(i32, dog_speed) =
                    FRISBEE_ROUND_FIELD(i32, dog_target_speed) >> 1;
                FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 60;
                FRISBEE_ROUND_FIELD(i16, dog_movement_flags) = 0;
                SetFrisbeeAnimationId(&FRISBEE_ROUND_FIELD(i16, dog_animation_id), 0x33F);
                FRISBEE_ROUND_FIELD(i16, disc_phase) = 2;
                FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 3;
            }
            else
            {
                if ((++FRISBEE_ROUND_FIELD(i32, dog_action_timer) & 0x3F) == 0 && (rand() & 1))
                {
                    reinterpret_cast<HardwareMusicPlayerSlot *>(state_bytes + offsetof(FrisbeeCore, music_player_2))->Start(AUDIO_SFX_DOG_BARK);
                }
            }
            break;
        case 3:
            FRISBEE_ROUND_FIELD(i32, dog_x) +=
                FRISBEE_ROUND_FIELD(i32, dog_speed);
            if (--FRISBEE_ROUND_FIELD(i32, dog_action_timer) < 0)
            {
                SetFrisbeeAnimationId(&FRISBEE_ROUND_FIELD(i16, dog_animation_id), 0x34F);
                FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 4;
            }
            break;
        case 4:
            round_finished = 1;
            break;
        case 5:
            if (FRISBEE_ROUND_FIELD(i32, dog_x) - 0x600000 >=
                FRISBEE_ROUND_FIELD(i32, throw_distance) - 0x100000)
            {
                reinterpret_cast<HardwareMusicPlayerSlot *>(state_bytes + offsetof(FrisbeeCore, music_player_2))->Start(AUDIO_SFX_DOG_BARK);
                FRISBEE_ROUND_FIELD(i32, dog_jump_velocity) = 0x10000;
                FRISBEE_ROUND_FIELD(i16, dog_action_phase)++;
            }
            else
            {
                if ((++FRISBEE_ROUND_FIELD(i32, dog_action_timer) & 0x3F) == 0 && (rand() & 1))
                {
                    reinterpret_cast<HardwareMusicPlayerSlot *>(state_bytes + offsetof(FrisbeeCore, music_player_2))->Start(AUDIO_SFX_DOG_BARK);
                }
            }
            break;
        case 6:
        {
            i32 v;
            FRISBEE_ROUND_FIELD(i32, dog_y) -=
                FRISBEE_ROUND_FIELD(i32, dog_jump_velocity);
            v = FRISBEE_ROUND_FIELD(i32, dog_jump_velocity) - 0x1000;
            FRISBEE_ROUND_FIELD(i32, dog_jump_velocity) = v;
            if (FRISBEE_ROUND_FIELD(i32, dog_y) > 0x4FFFFF)
            {
                if (FRISBEE_ROUND_FIELD(i16, throw_outcome) == 2)
                {
                    FRISBEE_ROUND_FIELD(i32, dog_y) = 0x500000;
                    FRISBEE_ROUND_FIELD(i32, dog_jump_velocity) = 0;
                    FRISBEE_ROUND_FIELD(i32, dog_speed) =
                        FRISBEE_ROUND_FIELD(i32, dog_target_speed) >> 1;
                    FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 60;
                    FRISBEE_ROUND_FIELD(i16, dog_movement_flags) = 0;
                    SetFrisbeeAnimationId(&FRISBEE_ROUND_FIELD(i16, dog_animation_id), 0x33F);
                    FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 3;
                }
                else
                {
                    SetFrisbeeDogPoseAndMovement(state_bytes, &FRISBEE_ROUND_FIELD(i16, dog_animation_id), 0, 0x33B);
                    FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 60;
                    FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 12;
                }
            }
            else if (v > 0x8000)
            {
                SetFrisbeeAnimationId(&FRISBEE_ROUND_FIELD(i16, dog_animation_id), 0x367);
            }
            else if (v < -0x8000)
            {
                SetFrisbeeAnimationId(&FRISBEE_ROUND_FIELD(i16, dog_animation_id), 0x36F);
            }
            else
            {
                FRISBEE_ROUND_FIELD(u16, dog_movement_flags) &= 0xFFFD;
                SetFrisbeeAnimationId(&FRISBEE_ROUND_FIELD(i16, dog_animation_id), 0x36B);
                if (FRISBEE_ROUND_FIELD(i16, throw_outcome) == 2)
                {
                    FRISBEE_ROUND_FIELD(i16, disc_phase) = 2;
                }
            }
            break;
        }
        case 7:
            if (FRISBEE_ROUND_FIELD(i32, dog_x) - 0x600000 > 0xC7FFFF)
            {
                if (FRISBEE_ROUND_FIELD(i32, dog_speed) == 0)
                {
                    SetFrisbeeAnimationId(&FRISBEE_ROUND_FIELD(i16, dog_animation_id), 0x33B);
                    FRISBEE_ROUND_FIELD(i16, dog_movement_flags) = 0;
                    FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 60;
                    FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 8;
                }
                else
                {
                    SetFrisbeeAnimationId(&FRISBEE_ROUND_FIELD(i16, dog_animation_id), 0x33F);
                    FRISBEE_ROUND_FIELD(i32, dog_target_speed) -=
                        FRISBEE_ROUND_FIELD(i32, dog_initial_target_speed) >> 6;
                    if (FRISBEE_ROUND_FIELD(i32, dog_target_speed) < 0)
                    {
                        FRISBEE_ROUND_FIELD(i32, dog_target_speed) = 0;
                    }
                }
            }
            else
            {
                if ((++FRISBEE_ROUND_FIELD(i32, dog_action_timer) & 0x3F) == 0 && (rand() & 1))
                {
                    reinterpret_cast<HardwareMusicPlayerSlot *>(state_bytes + offsetof(FrisbeeCore, music_player_2))->Start(AUDIO_SFX_DOG_BARK);
                }
            }
            break;
        case 8:
            if (--FRISBEE_ROUND_FIELD(i32, dog_action_timer) < 0)
            {
                if (FRISBEE_ROUND_FIELD(i16, throw_outcome) != 8)
                {
                    FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 60;
                    SetFrisbeeAnimationId(&FRISBEE_ROUND_FIELD(i16, dog_animation_id), ANIMATION_FARM_DOG_IDLE);
                    FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 9;
                }
                else
                {
                    FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 30;
                    SetFrisbeeAnimationId(&FRISBEE_ROUND_FIELD(i16, dog_animation_id), ANIMATION_FARM_DOG_IDLE);
                    FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 14;
                    ResolveIndexedResourceHandle(reinterpret_cast<IndexedResourceHandle *>(state_bytes + offsetof(FrisbeeCore, sprite_3F8)), 2);
                    FRISBEE_ROUND_SPRITE_FIELD(u8, sprite_3F8, visible) = 1;
                }
            }
            break;
        case 9:
            if (--FRISBEE_ROUND_FIELD(i32, dog_action_timer) < 0)
            {
                FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 0;
                round_finished = 1;
            }
            break;
        case 10:
            if (FRISBEE_ROUND_FIELD(i32, dog_x) - 0x600000 >=
                FRISBEE_ROUND_FIELD(i32, throw_distance))
            {
                FRISBEE_ROUND_FIELD(i32, dog_speed) = 0x8000;
                FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 30;
                if ((FRISBEE_ROUND_FIELD(i32, throw_distance) >> 16) < 20)
                {
                    FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 15;
                }
                FRISBEE_ROUND_FIELD(i16, dog_movement_flags) = 0;
                SetFrisbeeAnimationId(&FRISBEE_ROUND_FIELD(i16, dog_animation_id), 0x33F);
                FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 11;
            }
            else
            {
                if ((++FRISBEE_ROUND_FIELD(i32, dog_action_timer) & 0x3F) == 0 && (rand() & 1))
                {
                    reinterpret_cast<HardwareMusicPlayerSlot *>(state_bytes + offsetof(FrisbeeCore, music_player_2))->Start(AUDIO_SFX_DOG_BARK);
                }
            }
            break;
        case 11:
            FRISBEE_ROUND_FIELD(i32, dog_x) +=
                FRISBEE_ROUND_FIELD(i32, dog_speed);
            if (--FRISBEE_ROUND_FIELD(i32, dog_action_timer) < 0)
            {
                FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 60;
                SetFrisbeeAnimationId(&FRISBEE_ROUND_FIELD(i16, dog_animation_id), 0x347);
                FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 12;
            }
            break;
        case 12:
            if (--FRISBEE_ROUND_FIELD(i32, dog_action_timer) < 0)
            {
                FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 60;
                SetFrisbeeAnimationId(&FRISBEE_ROUND_FIELD(i16, dog_animation_id), ANIMATION_FARM_DOG_IDLE);
                FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 13;
            }
            break;
        case 13:
            if (--FRISBEE_ROUND_FIELD(i32, dog_action_timer) < 0)
            {
                FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 0;
                if (FRISBEE_ROUND_FIELD(i16, disc_phase) == 0)
                {
                    round_finished = 1;
                }
            }
            break;
        case 14:
            if (--FRISBEE_ROUND_FIELD(i32, dog_action_timer) < 0)
            {
                FRISBEE_ROUND_SPRITE_FIELD(u8, sprite_3F8, visible) = 0;
                FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 30;
                SetFrisbeeAnimationId(&FRISBEE_ROUND_FIELD(i16, dog_animation_id), ANIMATION_FARM_DOG_IDLE);
                FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 15;
            }
            break;
        case 15:
            if (--FRISBEE_ROUND_FIELD(i32, dog_action_timer) < 0)
            {
                FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 60;
                SetFrisbeeAnimationId(&FRISBEE_ROUND_FIELD(i16, dog_animation_id), 0x344);
                FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 16;
            }
            break;
        case 16:
            if (--FRISBEE_ROUND_FIELD(i32, dog_action_timer) < 0)
            {
                if ((rand() >> 4) & 1)
                {
                    // Keep the two DMA pointers in their original stack slots through the icon load.
                    IndexedResourcePaletteRange * palette_range;
                    IndexedResourceTileRange * tile_range;
                    DmaTransferDescriptor * descriptor;
                    i32 ticket = (rand() >> 4) % 100;
                    i32 reward_index = ARRAY_COUNT(gAnimalFestivalRewardArticleIds) - 1;
                    i32 weight_index = 0;
                    u8 const * weights = gAnimalFestivalRewardChanceWeights;
                    Article * article = reinterpret_cast<Article *>(article_storage);
                    IndexedResourceResult * resolved_entries = reinterpret_cast<IndexedResourceResult *>(
                        state_bytes + offsetof(FrisbeeCore, sprite_430) + offsetof(IndexedResourceHandle, resolved_resource));
                    // Form the palette range address before the resource group call.
                    do
                    {
                        palette_range = &reinterpret_cast<IndexedResourceGroupResult *>(group_return_storage)->palettes;
                    } while (0);
                    descriptor = &transfer;
                    tile_range = &reinterpret_cast<IndexedResourceGroupResult *>(group_return_storage)->tiles;
                    if (ticket < weights[weight_index])
                    {
                        reward_index = weight_index;
                    }
                    else
                    {
                        // Keep the initial weight check separate from the repeat path.
                    subtract_reward_weight:
                        ticket -= gAnimalFestivalRewardChanceWeights[weight_index];
                        weight_index++;
                        if (weight_index < static_cast<i32>(ARRAY_COUNT(gAnimalFestivalRewardChanceWeights)))
                        {
                            if (ticket >= gAnimalFestivalRewardChanceWeights[weight_index])
                            {
                                goto subtract_reward_weight;
                            }
                            reward_index = weight_index;
                        }
                    }
                    i32 article_id = gAnimalFestivalRewardArticleIds[reward_index];
                    (*reinterpret_cast<i16 *>(state_bytes + offsetof(FrisbeeCore, text_variables) + offsetof(FrisbeeTextVariables, article_id))) = article_id;
                    reinterpret_cast<Rucksack *>(
                        *reinterpret_cast<u8 **>(state_bytes + offsetof(FrisbeeCore, save)) + offsetof(GameStateSaveImage, farmer) + offsetof(Farmer, rucksack))
                        ->AddAmountOfArticle(article_id, 1);
                    u8 * reward_handle = state_bytes + offsetof(FrisbeeCore, sprite_430);
                    ConstructFrisbeeRewardArticle(article, article_id);
                    ResolveIndexedResourceHandle(reinterpret_cast<IndexedResourceHandle *>(reward_handle), article->GetIconId());
                    void ** provider = *reinterpret_cast<void ***>(reward_handle);
                    FrisbeeRewardGroupEntry const * const vtable = reinterpret_cast<FrisbeeRewardGroupEntry const *>(*provider);
                    // Read the vtable before computing the resource group index.
                    asm("" : : "l"(vtable));
                    ReadFrisbeeRewardGroup(
                        reinterpret_cast<IndexedResourceGroupResult *>(group_return_storage), provider,
                        (*resolved_entries)[*reinterpret_cast<u16 *>(
                            reward_handle + offsetof(IndexedResourceHandle, current_entry_index))].group_index,
                        &vtable[4]);
                    HardwareDmaQueue * palette_queue = GetHardwareDmaQueue(reinterpret_cast<HardwareCoreState * const *>(state_bytes));
                    void const * source = reinterpret_cast<IndexedResourceGroupResult *>(group_return_storage)->palettes.data;
                    i32 slot_index = ReadFrisbeeUpdatePaletteIndex(state_bytes + offsetof(FrisbeeCore, palette_4F8));
                    u16 byte_count = reinterpret_cast<IndexedResourceGroupResult *>(group_return_storage)->palettes.data != 0 ? palette_range->byte_count : 0;
                    {
                        HardwareDmaQueue * active_queue;
                        i32 destination_address;
                        // Keep the queue pointer live across the descriptor setup.
                        do
                        {
                            do
                            {
                                do
                                {
                                    active_queue = palette_queue;
                                } while (0);
                            } while (0);
                        } while (0);
                        destination_address = (slot_index * TILE_SIZE_4BPP) + OBJ_PLTT;
                        transfer.SetCopy(source, reinterpret_cast<void *>(destination_address), byte_count);
                        AppendFrisbeeDmaTransfer(active_queue, descriptor);
                    }
                    HardwareDmaQueue * tile_queue = GetHardwareDmaQueue(reinterpret_cast<HardwareCoreState * const *>(state_bytes));
                    source = reinterpret_cast<IndexedResourceGroupResult *>(group_return_storage)->tiles.data;
                    slot_index = ReadFrisbeeUpdateTileIndex(state_bytes + offsetof(FrisbeeCore, tiles_4F0));
                    byte_count = reinterpret_cast<IndexedResourceGroupResult *>(group_return_storage)->tiles.data != 0 ? tile_range->byte_count : 0;
                    {
                        HardwareDmaQueue * active_queue;
                        i32 destination_address;
                        // Keep the queue pointer live across the descriptor setup.
                        do
                        {
                            do
                            {
                                do
                                {
                                    active_queue = tile_queue;
                                } while (0);
                            } while (0);
                        } while (0);
                        destination_address = (slot_index * TILE_SIZE_4BPP) + OBJ_VRAM0;
                        transfer.SetCopy(source, reinterpret_cast<void *>(destination_address), byte_count);
                        AppendFrisbeeDmaTransfer(active_queue, descriptor);
                    }
                    FRISBEE_ROUND_SPRITE_FIELD(u8, sprite_430, visible) = 1;
                }
                else
                {
                    FRISBEE_ROUND_FIELD(i16, throw_outcome) = 9;
                }
                FRISBEE_ROUND_FIELD(i16, reward_icon_rise) = 0;
                FRISBEE_ROUND_FIELD(i32, dog_action_timer) = 30;
                SetFrisbeeAnimationId(&FRISBEE_ROUND_FIELD(i16, dog_animation_id), ANIMATION_FARM_DOG_IDLE);
                FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 17;
            }
            break;
        case 17:
            if (FRISBEE_ROUND_FIELD(i32, dog_action_timer) & 1)
            {
                FRISBEE_ROUND_FIELD(i16, reward_icon_rise)++;
            }
            if (--FRISBEE_ROUND_FIELD(i32, dog_action_timer) < 0)
            {
                FRISBEE_ROUND_FIELD(i16, dog_action_phase) = 4;
                round_finished = 1;
            }
            break;
    }
    {
        i16 dog_position = (FRISBEE_ROUND_FIELD(i32, dog_x) >> 16);
        if (dog_position - FRISBEE_ROUND_FIELD(u16, course_scroll_x) > 127)
        {
            FRISBEE_ROUND_FIELD(i16, course_scroll_x) = dog_position - 128;
        }
    }
    AdvanceFrisbeeAnimation(
        &FRISBEE_ROUND_SPRITE_FIELD(i32, sprite_200, animation_update),
        state_bytes + offsetof(FrisbeeCore, sprite_200));
    AdvanceFrisbeeAnimation(
        &FRISBEE_ROUND_SPRITE_FIELD(i32, sprite_238, animation_update),
        state_bytes + offsetof(FrisbeeCore, sprite_238));
    if (FRISBEE_ROUND_SPRITE_FIELD(u8, sprite_318, visible) == 1)
    {
        AdvanceFrisbeeAnimation(
            &FRISBEE_ROUND_SPRITE_FIELD(i32, sprite_318, animation_update),
            state_bytes + offsetof(FrisbeeCore, sprite_318));
    }
    if (FRISBEE_ROUND_SPRITE_FIELD(u8, sprite_350, visible) == 1)
    {
        AdvanceFrisbeeAnimation(
            &FRISBEE_ROUND_SPRITE_FIELD(i32, sprite_350, animation_update),
            state_bytes + offsetof(FrisbeeCore, sprite_350));
    }
    if (FRISBEE_ROUND_SPRITE_FIELD(u8, sprite_388, visible) == 1)
    {
        AdvanceFrisbeeAnimation(
            &FRISBEE_ROUND_SPRITE_FIELD(i32, sprite_388, animation_update),
            state_bytes + offsetof(FrisbeeCore, sprite_388));
        if ((i8)(FRISBEE_ROUND_SPRITE_FIELD(u8, sprite_388, animation_update) << 5) < 0)
        {
            FRISBEE_ROUND_SPRITE_FIELD(u8, sprite_388, visible) = 0;
        }
    }
    if (FRISBEE_ROUND_SPRITE_FIELD(u8, sprite_3F8, visible) == 1)
    {
        AdvanceFrisbeeAnimation(
            &FRISBEE_ROUND_SPRITE_FIELD(i32, sprite_3F8, animation_update),
            state_bytes + offsetof(FrisbeeCore, sprite_3F8));
    }
    return round_finished;
}

extern "C" int rand();
extern "C" i32 __modsi3(i32, i32);
extern "C" i32 __divsi3(i32 dividend, i32 divisor);

extern "C" int rand();
extern "C" i32 __modsi3(i32, i32);
extern "C" i32 __divsi3(i32 dividend, i32 divisor);

extern "C" int rand();
extern "C" i32 __modsi3(i32, i32);
extern "C" i32 __divsi3(i32 dividend, i32 divisor);

extern "C" int rand();
extern "C" i32 __modsi3(i32, i32);
extern "C" i32 __divsi3(i32 dividend, i32 divisor);

extern "C" int rand();
extern "C" i32 __modsi3(i32, i32);
extern "C" i32 __divsi3(i32 dividend, i32 divisor);

extern "C" int rand();
extern "C" i32 __modsi3(i32, i32);
extern "C" i32 __divsi3(i32 dividend, i32 divisor);

extern "C" int rand();
extern "C" i32 __modsi3(i32, i32);
extern "C" i32 __divsi3(i32 dividend, i32 divisor);

extern "C" int rand();
extern "C" i32 __modsi3(i32, i32);
extern "C" i32 __divsi3(i32 dividend, i32 divisor);

extern "C" int rand();
extern "C" i32 __modsi3(i32, i32);
extern "C" i32 __divsi3(i32 dividend, i32 divisor);
#undef FRISBEE_ROUND_SPRITE_FIELD
#undef FRISBEE_ROUND_FIELD

extern "C" int rand();
extern "C" i32 __modsi3(i32, i32);
extern "C" i32 __divsi3(i32 dividend, i32 divisor);

extern "C" int rand();
extern "C" i32 __modsi3(i32, i32);
extern "C" i32 __divsi3(i32 dividend, i32 divisor);

extern "C" i32 SelectFrisbeeThrowResult(FrisbeeCore * core)
{
    u16 cursor_band;
    i32 result = 0;
    if (!core->contest) {
        u16 affection_band;
        if (core->dog_affection != 0)
            affection_band = __divsi3(core->dog_affection - 1, 50);
        else
            affection_band = 0;

        cursor_band = affection_band;
        u8 daily_throws = core->daily_throw_count;
        u32 throw_band = 5;
        if (daily_throws <= 5)
            throw_band = daily_throws;
        i32 refusal = gFrisbeePracticeRefusalChance[(i16)cursor_band][throw_band];
        if (refusal > __modsi3(rand(), 100)) {
            core->daily_throw_count = 5;
            return 6;
        }
    }

    if (core->power_gauge_cursor_y == 143)
        return 7;

    i32 cursor = core->power_gauge_cursor_y;
    i32 endpoint;
    do {
        endpoint = core->power_gauge_endpoint_y;
    } while (0);
    i16 success;
    if (cursor > endpoint)
        success = 100;
    else if (cursor > endpoint - 8)
        do {
            success = 70;
        } while (0);
    else {
        i32 short_cutoff = endpoint - 16;
        do {
            success = 0;
        } while (0);
        if (cursor > short_cutoff)
            success = 30;
    }

    cursor_band = (core->power_gauge_cursor_y - 48) / 8;
    u16 skill_band;
    if (core->dog_gauge_limit != 0)
        skill_band = __divsi3(core->dog_gauge_limit - 1, 25) + 1;
    else
        skill_band = 0;

    if (success > __modsi3(rand(), 100)) {
        switch (gFrisbeeThrowPassedRollOutcomes[(i16)cursor_band][(i16)skill_band]) {
        case 1:
            result = 1;
            break;
        case 2:
            result = 2;
            break;
        case 3: {
            i32 roll = __modsi3(rand(), 100);
            result = 2;
            if (roll < 70)
                result = 1;
            break;
        }
        }

        if (!core->contest && core->save->farmer.rucksack.GetFirstFreeItemSlot() != (u32)-1 &&
            core->throw_distance >= 300 && core->dog_gauge_limit > 100 && __modsi3(rand(), 100) < 5)
            result = 8;
    } else {
        switch (gFrisbeeThrowFailedRollOutcomes[(i16)cursor_band][(i16)skill_band]) {
        case 1:
            result = 3;
            break;
        case 2:
            result = 5;
            break;
        case 3: {
            i32 roll = __modsi3(rand(), 100);
            result = 4;
            if (roll < 70)
                result = 3;
            break;
        }
        }
    }
    return result;
}


extern "C" void LoadFrisbeeBackground(FrisbeeCore * core)
{
    FillHardwareDma3(0, &BG_CHAR_BLOCKS[1][BG_CHAR_SIZE - TILE_SIZE_4BPP], TILE_SIZE_4BPP);
    FillHardwareDma3(~0u, BG_SCREEN_BLOCKS[28], BG_SCREEN_SIZE);
    FillHardwareDma3(~0u, BG_SCREEN_BLOCKS[29], BG_SCREEN_SIZE);
    FillHardwareDma3(~0u, BG_SCREEN_BLOCKS[30], BG_SCREEN_SIZE);
    Unpack(gFrisbeeBackgroundTilemap, core->background_tilemap);
    CopyHardwareDma3(core->background_tilemap, BG_SCREEN_BLOCKS[28], sizeof(core->background_tilemap));
    CopyHardwareDma3(core->background_tilemap, BG_SCREEN_BLOCKS[29], 0xC0);
    Unpack(gFrisbeeOverlayTilemap, core->background_tilemap);
    Unpack(gFrisbeeOverlayTopTilemap, core->background_tilemap);
    Unpack(gBeachBackgroundTiles, BG_CHAR_BLOCKS[0]);
    // Retail copies all BG banks, including 352 bytes beyond this palette.
    CopyHardwareDma3(gFrisbeeBackgroundPalettes, BG_PLTT_BANKS[0], BG_PLTT_SIZE);
    Unpack(gFrisbeeBackgroundAnimationTiles, core->background_animation_tiles);
    HardwareCoreState * const * context = &core->state;
    GetHardwareDisplayState(context)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON);
    GetHardwareDisplayState(context)->SetBackgroundFlags(3,
        BGCNT_PRIORITY(3) | BGCNT_MOSAIC | BGCNT_SCREENBASE(28));
    GetHardwareDisplayState(context)->SetBackgroundFlags(2,
        BGCNT_PRIORITY(2) | BGCNT_MOSAIC | BGCNT_SCREENBASE(29));
    GetHardwareDisplayState(context)->SetBackgroundFlags(1,
        BGCNT_PRIORITY(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(30));
    GetHardwareDisplayState(context)->SetHorizontalOffset(1, 0);
    GetHardwareDisplayState(context)->SetVerticalOffset(1, 0);
    GetHardwareDisplayState(context)->SetHorizontalOffset(2, 0);
    GetHardwareDisplayState(context)->SetVerticalOffset(2, 0);
    GetHardwareDisplayState(context)->SetHorizontalOffset(3, 0);
    GetHardwareDisplayState(context)->SetVerticalOffset(3, 0);
}


void FrisbeeCore::UpdatePowerGauge(i32 power)
{
    i32 row = 17;
    while (power > 0) {
        background_tilemap[row][2] = 0x3046;
        background_tilemap[row][3] = 0x3047;
        power -= 25;
        --row;
    }
    power_gauge_endpoint_y = row * 8 + 8;
    background_tilemap[row][2] = 0x304A;
    background_tilemap[row][3] = 0x304B;
    --row;
    background_tilemap[row][2] = 0x3048;
    background_tilemap[row][3] = 0x3049;
    --row;
    for (; row > 5; --row) {
        background_tilemap[row][2] = 0x3044;
        background_tilemap[row][3] = 0x3045;
    }
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&this->state), background_tilemap,
        BG_SCREEN_BLOCKS[30], sizeof(background_tilemap));
}

extern "C" void InitializeFrisbeeInterfaceResources(FrisbeeCore * core)
{
    IndexedResourceGroupResult group;

    group = core->sprite_238.resource.GetGroupData();
    CopyHardwareDma3(group.palettes.data,
        OBJ_PLTT_BANKS[core->palette_470.GetIndex()], group.palettes.GetByteCount());

    group = core->sprite_270.resource.GetGroupData();
    CopyHardwareDma3(group.palettes.data,
        OBJ_PLTT_BANKS[core->interface_sprite_palette.GetIndex()], group.palettes.GetByteCount());
    {
        i32 tile_offset = 0;
        for (i32 group_index = 0; group_index < FRISBEE_INTERFACE_GROUP_COUNT; ++group_index) {
            ResolveIndexedResourceHandle(&core->sprite_270.resource, group_index);
            group = core->sprite_270.resource.GetGroupData();
            core->interface_sprite_tile_offsets[group_index] = tile_offset;
            CopyHardwareDma3(group.tiles.data,
                OBJ_VRAM_TILES[core->interface_sprite_tiles.GetTileIndex() + tile_offset],
                group.tiles.GetByteCount());
            // Weight the running tile offset so agbcp keeps it in a low register.
            THUMB_REGISTER_SCOPE(1, tile_offset += group.tiles.GetByteCount() / TILE_SIZE_4BPP);
        }
    }

    group = core->sprite_2A8.resource.GetGroupData();
    CopyHardwareDma3(group.palettes.data,
        OBJ_PLTT_BANKS[core->palette_490.GetIndex()], group.palettes.GetByteCount());
    {
        i32 tile_offset = 0;
        for (i32 animation = 0; animation < 3; ++animation) {
            group = core->direction_arrow_archive.GetGroupData(animation);
            CopyHardwareDma3(group.tiles.data,
                OBJ_VRAM_TILES[core->tiles_488.GetTileIndex() + tile_offset],
                group.tiles.GetByteCount());
            u32 const tile_count = group.tiles.GetByteCount() / TILE_SIZE_4BPP;
            // Keep the arrow tile offset in a low register across the group load.
            THUMB_REGISTER_SCOPE(1, tile_offset += tile_count);
        }
    }

    ResolveIndexedResourceHandle(&core->sprite_2E0.resource, ANIMATION_ID_2330);
    group = core->sprite_2E0.resource.GetGroupData();
    {
        IndexedResourcePaletteRange const & palettes = group.palettes;
        CopyHardwareDma3(palettes.data,
            OBJ_PLTT_BANKS[core->palette_4B0.GetIndex()], palettes.GetByteCount());

        IndexedResourceTileRange const & tiles = group.tiles;
        CopyHardwareDma3(tiles.data,
            OBJ_VRAM_TILES[core->tiles_4A8.GetTileIndex()], tiles.GetByteCount());
    }

    ResolveIndexedResourceHandle(&core->sprite_2E0.resource, ANIMATION_ID_2331);
    group = core->sprite_2E0.resource.GetGroupData();
    CopyHardwareDma3(group.tiles.data,
        OBJ_VRAM_TILES[core->tiles_4A8.GetTileIndex() + 2], group.tiles.GetByteCount());

    group = core->sprite_318.resource.GetGroupData();
    CopyHardwareDma3(group.palettes.data,
        OBJ_PLTT_BANKS[core->palette_4C0.GetIndex()], group.palettes.GetByteCount());
    core->sprite_318.visible = 0;

    group = core->sprite_350.resource.GetGroupData();
    CopyHardwareDma3(group.palettes.data,
        OBJ_PLTT_BANKS[core->palette_4D8.GetIndex()], group.palettes.GetByteCount());

    if (core->contest == 1) {
        i32 const contestant_count = ARRAY_COUNT(gFrisbeeContestantPaletteResourceIds);
        for (i32 contestant = 0; contestant < contestant_count; ++contestant) {
            core->sprite_tiles[contestant].palette.Reset();
            ResolveIndexedResourceHandle(&core->sprite_3C0.resource,
                gFrisbeeContestantPaletteResourceIds[contestant]);
            group = core->sprite_3C0.resource.GetGroupData();
            CopyHardwareDma3(group.palettes.data,
                OBJ_PLTT_BANKS[core->sprite_tiles[contestant].palette.GetIndex()],
                group.palettes.GetByteCount());
            CopyHardwareDma3(group.tiles.data,
                OBJ_VRAM_TILES[core->sprite_tiles[contestant].tiles.GetTileIndex()],
                group.tiles.GetByteCount());
        }

        i16 position = 40;
        i32 const marker_count = ARRAY_COUNT(core->contest_markers);
        for (i32 index = 0; index < marker_count; ++index) {
            FrisbeeContestMarker & marker = core->contest_markers[index];
            i32 const distance =
                (index & 1 ? ((rand() >> 8) & 1) + 1 : ((rand() >> 8) & 3) + 4) * 24;
            marker.position = position + distance;
            position = marker.position;
            marker.kind = index % contestant_count;
        }
    } else {
        core->palette_4E8.Reset();
        group = core->sprite_3F8.resource.GetGroupData();
        CopyHardwareDma3(group.palettes.data,
            OBJ_PLTT_BANKS[core->palette_4E8.GetIndex()], group.palettes.GetByteCount());
        CopyHardwareDma3(group.tiles.data,
            OBJ_VRAM_TILES[core->tiles_4E0.GetTileIndex()], group.tiles.GetByteCount());
        core->sprite_3F8.visible = 0;

        core->palette_4F8.Reset();
        core->sprite_430.visible = 0;
    }
}

extern "C" i32 UpdateFrisbeeDrawResource(void *) asm("UpdateIndexedResourceHandle");
extern "C" void SetFrisbeeDrawAnimation(void *, i32) asm("ResolveIndexedResourceHandle");
static void DrawFrisbeePaletteMappedSprites(
    FrisbeeCore *, HardwareSpriteOamRecord const *, u32, IndexedResourceSpriteParameters const *,
    FrisbeePalettePairTiles *);
extern "C" void DrawFrisbeeDistanceHudAtNativeEntry(void *) asm("DrawFrisbeeDistanceInterface");
// This ABI entry preserves the copy emitted for the original virtual aggregate return.
extern "C" void * CopyFrisbeeGroupReturnSlot(void *, void const *, unsigned long) asm("memcpy");
// The result of a resource lookup is copied out before this slot is reused for DMA.
struct FrisbeeDrawWorkspace
{
    u8 storage[sizeof(IndexedResourceGroupResult)];
} ALIGN(4);
extern "C" void ReadFrisbeeArchiveGroup(FrisbeeDrawWorkspace *, void *, i32) asm("GetGroupData__C22IndexedResourceArchiveUi");
static inline DmaTransferDescriptor * SetFrisbeeDrawTransfer(DmaTransferDescriptor * transfer, void * source, i32 destination, i32 byte_count)
{
    transfer->SetCopy(source, reinterpret_cast<void *>(destination), byte_count);
    return transfer;
}
static inline void QueueFrisbeeDrawTransfer(
    DmaTransferDescriptor * transfer, HardwareDmaQueue * pending_queue, void * source, u32 slot_index, u32 byte_count, i32 base)
{
    HardwareDmaQueue * queue = pending_queue;
    queue->PushBack(*SetFrisbeeDrawTransfer(transfer, source, (slot_index * TILE_SIZE_4BPP) + base, byte_count));
}
static inline DmaTransferDescriptor * SetFrisbeePaletteHalfTransfer(DmaTransferDescriptor * transfer, void * source, u32 slot_index, i32 base, i32 byte_count)
{
    transfer->SetCopy(source, reinterpret_cast<void *>((slot_index * TILE_SIZE_4BPP) + base), byte_count);
    return transfer;
}
static inline void QueueFrisbeePaletteHalf(
    DmaTransferDescriptor * transfer, HardwareDmaQueue * pending_queue, u8 * source, u32 offset, u32 slot_index, u32 byte_count, i32 base)
{
    HardwareDmaQueue * queue = pending_queue;
    queue->PushBack(*SetFrisbeePaletteHalfTransfer(transfer, source + offset, slot_index, base, byte_count));
}
typedef void (*FrisbeeGroupEntry)(FrisbeeDrawWorkspace *, void *, u16);
extern "C" void ReadFrisbeeGroupThroughVTable(FrisbeeDrawWorkspace *, void *, u16, FrisbeeGroupEntry) asm("_call_via_r3");
// Form the return slot before fetching the virtual entry, preserving the native call sequence.
static inline void CallFrisbeeGroupEntry(FrisbeeDrawWorkspace * workspace, void * provider, u16 entry_offset, FrisbeeGroupEntry * target)
{
    register FrisbeeDrawWorkspace * destination asm("r0") = workspace;
    register FrisbeeGroupEntry entry asm("r3");
    asm("ldr %0, %2" : "=l"(entry) : "l"(destination), "m"(*target));
    ReadFrisbeeGroupThroughVTable(destination, provider, entry_offset, entry);
}
static inline void ReadFrisbeeSpriteGroupInto(FrisbeeDrawWorkspace * workspace, u8 * draw_storage, u8 * resource_storage, u32 entry_offset)
{
    void * provider = *(void **)resource_storage;
    u8 * vtable = *(u8 **)provider;
    u32 entry_index = *reinterpret_cast<u16 *>(resource_storage + offsetof(IndexedResourceHandle, current_entry_index));
    u8 ** entries = (u8 **)(draw_storage + entry_offset);
    u32 byte_offset = entry_index * sizeof(IndexedResourceEntry);
    CallFrisbeeGroupEntry(workspace, provider, *(u16 *)(*entries + byte_offset), (FrisbeeGroupEntry *)(vtable + 4 * sizeof(FrisbeeGroupEntry)));
}
static inline u32 ReadFrisbeeSpriteGroupIndex(u8 * draw_storage, u8 * resource_storage, u32 entry_offset)
{
    u32 entry_index = *reinterpret_cast<u16 *>(resource_storage + offsetof(IndexedResourceHandle, current_entry_index));
    u8 ** entries = (u8 **)(draw_storage + entry_offset);
    u32 byte_offset = entry_index * sizeof(IndexedResourceEntry);
    return *(u16 *)(*entries + byte_offset);
}
static inline u8 * FrisbeeSpriteStorage(u8 * draw_storage, u32 entry_offset)
{
    return draw_storage + entry_offset;
}
static inline i32 FrisbeePaletteIndex(u8 * resource_storage)
{
    return GetObjPaletteBank(
        reinterpret_cast<ObjPaletteCollectionEntry *>(resource_storage),
        *reinterpret_cast<u32 *>(resource_storage + offsetof(ObjPaletteCollectionEntry, handle)));
}
static inline i32 FrisbeeTileIndex(u8 * resource_storage)
{
    return GetObjTileIndex(
        reinterpret_cast<ObjTileCollectionEntry *>(resource_storage), *reinterpret_cast<u32 *>(resource_storage + offsetof(ObjTileCollectionEntry, handle)));
}
static inline IndexedResourceGroupResult const & FrisbeeReturnedGroup(FrisbeeDrawWorkspace const & workspace)
{
    return *reinterpret_cast<IndexedResourceGroupResult const *>(workspace.storage);
}

static inline HardwareCoreState * const * FrisbeeDrawStateSlot(u8 * draw_storage)
{
    // The native hardware accessors take the state pointer at the start of the context.
    return reinterpret_cast<HardwareCoreState * const *>(draw_storage);
}

static inline void DrawFrisbeeSpriteGroup(u8 * draw_storage, IndexedResourceGroupResult const & group, IndexedResourceSpriteParameters const & parameters)
{
    HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(FrisbeeDrawStateSlot(draw_storage));
    HardwareSpriteOamRecord * sprites = group.sprites.Data();
    u32 count = sprites ? group.sprites.count : 0;
    DrawIndexedResourceSprites(buffer, sprites, count, &parameters);
}
extern "C" void DrawFrisbeeRound(FrisbeeCore * core)
{
    u8 * draw_storage = reinterpret_cast<u8 *>(core);
    IndexedResourceSpriteParameters parameters;
    IndexedResourceGroupResult group;
    FrisbeeDrawWorkspace workspace;
    u8 * tile_storage;
    if ((core->pause_flags & 3) == 3)
    {
        ReadFrisbeeArchiveGroup(&workspace, draw_storage + offsetof(FrisbeeCore, pause_banner_archive), 0);
        group = FrisbeeReturnedGroup(workspace);
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(FrisbeeDrawStateSlot(draw_storage));
            void * source_data = group.tiles.data;
            u32 slot_index = FrisbeeTileIndex(draw_storage + offsetof(FrisbeeCore, tiles_498));
            QueueFrisbeeDrawTransfer(
                reinterpret_cast<DmaTransferDescriptor *>(workspace.storage), queue, source_data, slot_index, group.tiles.GetByteCount(), OBJ_VRAM0);
        }
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(FrisbeeDrawStateSlot(draw_storage));
            void * source_data = group.palettes.data;
            u32 slot_index = FrisbeePaletteIndex(draw_storage + offsetof(FrisbeeCore, palette_4A0));
            QueueFrisbeeDrawTransfer(
                reinterpret_cast<DmaTransferDescriptor *>(workspace.storage), queue, source_data, slot_index, group.palettes.GetByteCount(), OBJ_PLTT);
        }
        parameters.x = 64;
        parameters.y = 64;
        parameters.palette_offset = FrisbeePaletteIndex(draw_storage + offsetof(FrisbeeCore, palette_4A0));
        parameters.tile_offset = FrisbeeTileIndex(draw_storage + offsetof(FrisbeeCore, tiles_498));
        parameters.priority = 2;
        parameters.mosaic = 1;
        DrawFrisbeeSpriteGroup(draw_storage, group, parameters);
    }
    i32 banner = (*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, round_banner)));
    if (banner != FRISBEE_ROUND_BANNER_NONE)
    {
        switch (banner)
        {
            case FRISBEE_ROUND_BANNER_START:
                ReadFrisbeeArchiveGroup(&workspace, draw_storage + (offsetof(FrisbeeCore, start_banner_archive)), 0);
                group = FrisbeeReturnedGroup(workspace);
                if ((*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, loaded_round_banner))) != FRISBEE_ROUND_BANNER_START)
                {
                    {
                        HardwareDmaQueue * queue = GetHardwareDmaQueue(FrisbeeDrawStateSlot(draw_storage));
                        void * source_data = group.tiles.data;
                        u32 slot_index = FrisbeeTileIndex(draw_storage + offsetof(FrisbeeCore, tiles_498));
                        QueueFrisbeeDrawTransfer(
                            reinterpret_cast<DmaTransferDescriptor *>(workspace.storage), queue, source_data, slot_index, group.tiles.GetByteCount(),
                            OBJ_VRAM0);
                    }
                    {
                        HardwareDmaQueue * queue = GetHardwareDmaQueue(FrisbeeDrawStateSlot(draw_storage));
                        void * source_data = group.palettes.data;
                        u32 slot_index = FrisbeePaletteIndex(draw_storage + offsetof(FrisbeeCore, palette_4A0));
                        QueueFrisbeeDrawTransfer(
                            reinterpret_cast<DmaTransferDescriptor *>(workspace.storage), queue, source_data, slot_index, group.palettes.GetByteCount(),
                            OBJ_PLTT);
                    }
                    (*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, loaded_round_banner))) = FRISBEE_ROUND_BANNER_START;
                }
                break;
            case FRISBEE_ROUND_BANNER_MISS:
                ReadFrisbeeArchiveGroup(&workspace, draw_storage + (offsetof(FrisbeeCore, miss_banner_archive)), 0);
                group = FrisbeeReturnedGroup(workspace);
                if ((*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, loaded_round_banner))) != FRISBEE_ROUND_BANNER_MISS)
                {
                    {
                        HardwareDmaQueue * queue = GetHardwareDmaQueue(FrisbeeDrawStateSlot(draw_storage));
                        void * source_data = group.tiles.data;
                        u32 slot_index = FrisbeeTileIndex(draw_storage + offsetof(FrisbeeCore, tiles_498));
                        QueueFrisbeeDrawTransfer(
                            reinterpret_cast<DmaTransferDescriptor *>(workspace.storage), queue, source_data, slot_index, group.tiles.GetByteCount(),
                            OBJ_VRAM0);
                    }
                    {
                        HardwareDmaQueue * queue = GetHardwareDmaQueue(FrisbeeDrawStateSlot(draw_storage));
                        void * source_data = group.palettes.data;
                        u32 slot_index = FrisbeePaletteIndex(draw_storage + offsetof(FrisbeeCore, palette_4A0));
                        QueueFrisbeeDrawTransfer(
                            reinterpret_cast<DmaTransferDescriptor *>(workspace.storage), queue, source_data, slot_index, group.palettes.GetByteCount(),
                            OBJ_PLTT);
                    }
                    (*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, loaded_round_banner))) = FRISBEE_ROUND_BANNER_MISS;
                }
                break;
            case FRISBEE_ROUND_BANNER_GOOD:
                ReadFrisbeeArchiveGroup(&workspace, draw_storage + (offsetof(FrisbeeCore, good_banner_archive)), 0);
                group = FrisbeeReturnedGroup(workspace);
                if ((*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, loaded_round_banner))) != FRISBEE_ROUND_BANNER_GOOD)
                {
                    {
                        HardwareDmaQueue * queue = GetHardwareDmaQueue(FrisbeeDrawStateSlot(draw_storage));
                        void * source_data = group.tiles.data;
                        u32 slot_index = FrisbeeTileIndex(draw_storage + offsetof(FrisbeeCore, tiles_498));
                        QueueFrisbeeDrawTransfer(
                            reinterpret_cast<DmaTransferDescriptor *>(workspace.storage), queue, source_data, slot_index, group.tiles.GetByteCount(),
                            OBJ_VRAM0);
                    }
                    {
                        HardwareDmaQueue * queue = GetHardwareDmaQueue(FrisbeeDrawStateSlot(draw_storage));
                        void * source_data = group.palettes.data;
                        u32 slot_index = FrisbeePaletteIndex(draw_storage + offsetof(FrisbeeCore, palette_4A0));
                        QueueFrisbeeDrawTransfer(
                            reinterpret_cast<DmaTransferDescriptor *>(workspace.storage), queue, source_data, slot_index, group.palettes.GetByteCount(),
                            OBJ_PLTT);
                    }
                    (*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, loaded_round_banner))) = FRISBEE_ROUND_BANNER_GOOD;
                }
                break;
        }
        parameters.x = 64;
        parameters.y = 64;
        parameters.palette_offset = FrisbeePaletteIndex(draw_storage + offsetof(FrisbeeCore, palette_4A0));
        parameters.tile_offset = FrisbeeTileIndex(draw_storage + offsetof(FrisbeeCore, tiles_498));
        parameters.priority = 2;
        parameters.mosaic = 1;
        DrawFrisbeeSpriteGroup(draw_storage, group, parameters);
    }
    DrawFrisbeeDistanceHudAtNativeEntry(draw_storage);
    {
        u32 * animation_status = (u32 *)(draw_storage + (offsetof(FrisbeeCore, sprite_2A8) + offsetof(FrisbeeSpriteState, animation_update)));
        u8 * resource_storage = draw_storage + offsetof(FrisbeeCore, sprite_2A8);
        *animation_status = UpdateFrisbeeDrawResource(resource_storage);
        ReadFrisbeeSpriteGroupInto(
            &workspace, draw_storage, resource_storage, (offsetof(FrisbeeCore, sprite_2A8) + offsetof(IndexedResourceHandle, resolved_resource)));
        CopyFrisbeeGroupReturnSlot(&workspace, &workspace, sizeof(IndexedResourceGroupResult));
        group = FrisbeeReturnedGroup(workspace);
        parameters = *(IndexedResourceSpriteParameters *)(draw_storage + (offsetof(FrisbeeCore, sprite_2A8) + offsetof(FrisbeeSpriteState, parameters)));
        parameters.x = 24;
        parameters.y = (*reinterpret_cast<u16 *>(draw_storage + offsetof(FrisbeeCore, power_gauge_cursor_y)));
        parameters.priority = 2;
        parameters.palette_offset = FrisbeePaletteIndex(draw_storage + offsetof(FrisbeeCore, palette_490));
        parameters.tile_offset = FrisbeeTileIndex(draw_storage + offsetof(FrisbeeCore, tiles_488)) +
            ReadFrisbeeSpriteGroupIndex(
                draw_storage, resource_storage, (offsetof(FrisbeeCore, sprite_2A8) + offsetof(IndexedResourceHandle, resolved_resource))) *
                2;
        parameters.mosaic = 1;
        DrawFrisbeeSpriteGroup(draw_storage, group, parameters);
    }
    if ((*(u8 *)(draw_storage + (offsetof(FrisbeeCore, contest)))) == 1)
    {
        {
            i32 marker_index;
            for (marker_index = 0; marker_index < 16; marker_index++)
            {
                FrisbeeContestMarker const * marker =
                    reinterpret_cast<FrisbeeContestMarker const *>(draw_storage + offsetof(FrisbeeCore, contest_markers)) + marker_index;
                SetFrisbeeDrawAnimation(
                    FrisbeeSpriteStorage(draw_storage, offsetof(FrisbeeCore, sprite_3C0)), gFrisbeeContestantPaletteResourceIds[marker->kind]);
                ReadFrisbeeSpriteGroupInto(
                    &workspace, draw_storage, FrisbeeSpriteStorage(draw_storage, offsetof(FrisbeeCore, sprite_3C0)),
                    (offsetof(FrisbeeCore, sprite_3C0) + offsetof(IndexedResourceHandle, resolved_resource)));
                CopyFrisbeeGroupReturnSlot(&workspace, &workspace, sizeof(IndexedResourceGroupResult));
                group = FrisbeeReturnedGroup(workspace);
                parameters =
                    *(IndexedResourceSpriteParameters *)(draw_storage + (offsetof(FrisbeeCore, sprite_3C0) + offsetof(FrisbeeSpriteState, parameters)));
                parameters.x = marker->position - (*reinterpret_cast<u16 *>(draw_storage + offsetof(FrisbeeCore, course_scroll_x)));
                if ((u16)(parameters.x + 24) <= 272)
                {
                    parameters.y = 144;
                    parameters.priority = 2;
                    parameters.tile_offset = FrisbeeTileIndex(draw_storage + marker->kind * sizeof(FrisbeeSpriteTiles) + offsetof(FrisbeeCore, sprite_tiles));
                    parameters.palette_offset = FrisbeePaletteIndex(
                        draw_storage + marker->kind * sizeof(FrisbeeSpriteTiles) +
                        (offsetof(FrisbeeCore, sprite_tiles) + offsetof(FrisbeeSpriteTiles, palette)));
                    parameters.mosaic = 1;
                    DrawFrisbeeSpriteGroup(draw_storage, group, parameters);
                    SetFrisbeeDrawAnimation(draw_storage + offsetof(FrisbeeCore, sprite_2E0), ANIMATION_ID_2331);
                    ReadFrisbeeSpriteGroupInto(
                        &workspace, draw_storage, draw_storage + offsetof(FrisbeeCore, sprite_2E0),
                        (offsetof(FrisbeeCore, sprite_2E0) + offsetof(IndexedResourceHandle, resolved_resource)));
                    CopyFrisbeeGroupReturnSlot(&workspace, &workspace, sizeof(IndexedResourceGroupResult));
                    group = FrisbeeReturnedGroup(workspace);
                    parameters =
                        *(IndexedResourceSpriteParameters *)(draw_storage + (offsetof(FrisbeeCore, sprite_2E0) + offsetof(FrisbeeSpriteState, parameters)));
                    parameters.x = marker->position - (*reinterpret_cast<u16 *>(draw_storage + offsetof(FrisbeeCore, course_scroll_x)));
                    parameters.y = 144;
                    parameters.priority = 2;
                    parameters.tile_offset = FrisbeeTileIndex(draw_storage + offsetof(FrisbeeCore, tiles_4A8)) + 2;
                    parameters.palette_offset = FrisbeePaletteIndex(draw_storage + offsetof(FrisbeeCore, palette_4B0));
                    parameters.mosaic = 1;
                    DrawFrisbeeSpriteGroup(draw_storage, group, parameters);
                }
            }
        }
    }
    if ((*reinterpret_cast<u16 *>(draw_storage + offsetof(FrisbeeCore, course_scroll_x))) <= 255)
    {
        ReadFrisbeeSpriteGroupInto(
            &workspace, draw_storage, draw_storage + offsetof(FrisbeeCore, sprite_200),
            (offsetof(FrisbeeCore, sprite_200) + offsetof(IndexedResourceHandle, resolved_resource)));
        CopyFrisbeeGroupReturnSlot(&workspace, &workspace, sizeof(IndexedResourceGroupResult));
        group = FrisbeeReturnedGroup(workspace);
        parameters = *(IndexedResourceSpriteParameters *)(draw_storage + (offsetof(FrisbeeCore, sprite_200) + offsetof(FrisbeeSpriteState, parameters)));
        parameters.x = 64 - (*reinterpret_cast<u16 *>(draw_storage + offsetof(FrisbeeCore, course_scroll_x)));
        parameters.y = 80;
        parameters.priority = 2;
        tile_storage = draw_storage + offsetof(FrisbeeCore, palette_pair_tiles);
        parameters.tile_offset = FrisbeeTileIndex(tile_storage);
        parameters.palette_offset =
            FrisbeePaletteIndex(draw_storage + (offsetof(FrisbeeCore, palette_pair_tiles) + offsetof(FrisbeePalettePairTiles, palettes)));
        parameters.mosaic = 1;
        if ((static_cast<u32>(*reinterpret_cast<u8 *>(draw_storage + ((offsetof(FrisbeeCore, sprite_200) + offsetof(FrisbeeSpriteState, animation_update)))))
             << 30) >>
            31)
        {
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(FrisbeeDrawStateSlot(draw_storage));
                void * source_data = group.tiles.data;
                u32 slot_index = FrisbeeTileIndex(tile_storage);
                QueueFrisbeeDrawTransfer(
                    reinterpret_cast<DmaTransferDescriptor *>(workspace.storage), queue, source_data, slot_index, group.tiles.GetByteCount(), OBJ_VRAM0);
            }
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(FrisbeeDrawStateSlot(draw_storage));
                void * source_data = group.palettes.data;
                u32 slot_index = FrisbeePaletteIndex(draw_storage + (offsetof(FrisbeeCore, palette_pair_tiles) + offsetof(FrisbeePalettePairTiles, palettes)));
                QueueFrisbeeDrawTransfer(
                    reinterpret_cast<DmaTransferDescriptor *>(workspace.storage), queue, source_data, slot_index, group.palettes.GetByteCount() >> 1, OBJ_PLTT);
            }
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(FrisbeeDrawStateSlot(draw_storage));
                u8 * palette_source;
                u32 h;
                u32 slot_index;
                palette_source = (u8 *)group.palettes.GetData();
                h = group.palettes.GetByteCount() >> 1;
                slot_index = FrisbeePaletteIndex(
                    draw_storage + (offsetof(FrisbeeCore, palette_pair_tiles) + offsetof(FrisbeePalettePairTiles, palettes) + sizeof(FrisbeePaletteSlot)));
                QueueFrisbeePaletteHalf(
                    reinterpret_cast<DmaTransferDescriptor *>(workspace.storage), queue, palette_source, h, slot_index, group.palettes.GetByteCount() >> 1,
                    OBJ_PLTT);
            }
        }
        {
            void * archive_sprites = group.sprites.data;
            void * sprites = archive_sprites;
            u32 sprite_count = 0;
            if (sprites)
                sprite_count = group.sprites.count;
            DrawFrisbeePaletteMappedSprites(
                reinterpret_cast<FrisbeeCore *>(draw_storage), reinterpret_cast<HardwareSpriteOamRecord const *>(sprites), sprite_count, &parameters,
                reinterpret_cast<FrisbeePalettePairTiles *>(draw_storage + offsetof(FrisbeeCore, palette_pair_tiles)));
        }
    }
    {
        u32 visible = (*(u8 *)(draw_storage + ((offsetof(FrisbeeCore, sprite_350) + offsetof(FrisbeeSpriteState, visible)))));
        if (visible == 1)
        {
            ReadFrisbeeSpriteGroupInto(&workspace, draw_storage, draw_storage + (offsetof(FrisbeeCore, sprite_350)), (offsetof(FrisbeeCore, sprite_350)) + 4);
            CopyFrisbeeGroupReturnSlot(&workspace, &workspace, sizeof(IndexedResourceGroupResult));
            group = FrisbeeReturnedGroup(workspace);
            parameters = *(IndexedResourceSpriteParameters *)(draw_storage + (offsetof(FrisbeeCore, sprite_350)) + offsetof(FrisbeeSpriteState, parameters));
            parameters.x = ((*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, dog_x))) >> 16) -
                (*reinterpret_cast<u16 *>(draw_storage + offsetof(FrisbeeCore, course_scroll_x)));
            parameters.y = (*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, dog_y))) >> 16;
            parameters.priority = 2;
            tile_storage = draw_storage + (offsetof(FrisbeeCore, tiles_4C8));
            parameters.tile_offset = FrisbeeTileIndex(tile_storage);
            parameters.palette_offset = FrisbeePaletteIndex(draw_storage + (offsetof(FrisbeeCore, palette_4D8)));
            parameters.mosaic = 1;
            if ((static_cast<u32>(
                     *reinterpret_cast<u8 *>(draw_storage + ((offsetof(FrisbeeCore, sprite_350) + offsetof(FrisbeeSpriteState, animation_update)))))
                 << 30) >>
                31)
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(FrisbeeDrawStateSlot(draw_storage));
                void * source_data = group.tiles.data;
                u32 slot_index = FrisbeeTileIndex(tile_storage);
                QueueFrisbeeDrawTransfer(
                    reinterpret_cast<DmaTransferDescriptor *>(workspace.storage), queue, source_data, slot_index, group.tiles.GetByteCount(), OBJ_VRAM0);
            }
            DrawFrisbeeSpriteGroup(draw_storage, group, parameters);
        }
    }
    ReadFrisbeeSpriteGroupInto(
        &workspace, draw_storage, draw_storage + offsetof(FrisbeeCore, sprite_238),
        (offsetof(FrisbeeCore, sprite_238) + offsetof(IndexedResourceHandle, resolved_resource)));
    CopyFrisbeeGroupReturnSlot(&workspace, &workspace, sizeof(IndexedResourceGroupResult));
    group = FrisbeeReturnedGroup(workspace);
    parameters = *(IndexedResourceSpriteParameters *)(draw_storage + (offsetof(FrisbeeCore, sprite_238) + offsetof(FrisbeeSpriteState, parameters)));
    parameters.x = ((*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, dog_x))) >> 16) -
        (*reinterpret_cast<u16 *>(draw_storage + offsetof(FrisbeeCore, course_scroll_x)));
    parameters.y = (*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, dog_y))) >> 16;
    parameters.priority = 2;
    tile_storage = draw_storage + offsetof(FrisbeeCore, tiles_468);
    parameters.tile_offset = FrisbeeTileIndex(tile_storage);
    parameters.palette_offset = FrisbeePaletteIndex(draw_storage + offsetof(FrisbeeCore, palette_470));
    parameters.mosaic = 1;
    if ((static_cast<u32>(*reinterpret_cast<u8 *>(draw_storage + ((offsetof(FrisbeeCore, sprite_238) + offsetof(FrisbeeSpriteState, animation_update)))))
         << 30) >>
        31)
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(FrisbeeDrawStateSlot(draw_storage));
        void * source_data = group.tiles.data;
        u32 slot_index = FrisbeeTileIndex(tile_storage);
        QueueFrisbeeDrawTransfer(
            reinterpret_cast<DmaTransferDescriptor *>(workspace.storage), queue, source_data, slot_index, group.tiles.GetByteCount(), OBJ_VRAM0);
    }
    DrawFrisbeeSpriteGroup(draw_storage, group, parameters);
    {
        u32 visible = (*(u8 *)(draw_storage + ((offsetof(FrisbeeCore, sprite_3F8) + offsetof(FrisbeeSpriteState, visible)))));
        if (visible == 1)
        {
            ReadFrisbeeSpriteGroupInto(&workspace, draw_storage, draw_storage + (offsetof(FrisbeeCore, sprite_3F8)), (offsetof(FrisbeeCore, sprite_3F8)) + 4);
            CopyFrisbeeGroupReturnSlot(&workspace, &workspace, sizeof(IndexedResourceGroupResult));
            group = FrisbeeReturnedGroup(workspace);
            parameters = *(IndexedResourceSpriteParameters *)(draw_storage + (offsetof(FrisbeeCore, sprite_3F8)) + offsetof(FrisbeeSpriteState, parameters));
            parameters.x = ((*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, dog_x))) >> 16) -
                (*reinterpret_cast<u16 *>(draw_storage + offsetof(FrisbeeCore, course_scroll_x))) - 8;
            parameters.y = ((*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, dog_y))) >> 16) - 24;
            parameters.priority = 2;
            tile_storage = draw_storage + (offsetof(FrisbeeCore, tiles_4E0));
            parameters.tile_offset = FrisbeeTileIndex(tile_storage);
            parameters.palette_offset = FrisbeePaletteIndex(draw_storage + (offsetof(FrisbeeCore, palette_4E8)));
            parameters.mosaic = 1;
            if ((static_cast<u32>(
                     *reinterpret_cast<u8 *>(draw_storage + ((offsetof(FrisbeeCore, sprite_3F8) + offsetof(FrisbeeSpriteState, animation_update)))))
                 << 30) >>
                31)
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(FrisbeeDrawStateSlot(draw_storage));
                void * source_data = group.tiles.data;
                u32 slot_index = FrisbeeTileIndex(tile_storage);
                QueueFrisbeeDrawTransfer(
                    reinterpret_cast<DmaTransferDescriptor *>(workspace.storage), queue, source_data, slot_index, group.tiles.GetByteCount(), OBJ_VRAM0);
            }
            DrawFrisbeeSpriteGroup(draw_storage, group, parameters);
        }
    }
    {
        u32 visible = (*(u8 *)(draw_storage + ((offsetof(FrisbeeCore, sprite_430) + offsetof(FrisbeeSpriteState, visible)))));
        if (visible == 1)
        {
            ReadFrisbeeSpriteGroupInto(&workspace, draw_storage, draw_storage + (offsetof(FrisbeeCore, sprite_430)), (offsetof(FrisbeeCore, sprite_430)) + 4);
            CopyFrisbeeGroupReturnSlot(&workspace, &workspace, sizeof(IndexedResourceGroupResult));
            group = FrisbeeReturnedGroup(workspace);
            parameters = *(IndexedResourceSpriteParameters *)(draw_storage + (offsetof(FrisbeeCore, sprite_430)) + offsetof(FrisbeeSpriteState, parameters));
            parameters.x = ((*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, dog_x))) >> 16) -
                (*reinterpret_cast<u16 *>(draw_storage + offsetof(FrisbeeCore, course_scroll_x)));
            parameters.y = ((*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, dog_y))) >> 16) -
                ((*reinterpret_cast<u16 *>(draw_storage + offsetof(FrisbeeCore, reward_icon_rise))) + 8);
            parameters.priority = 2;
            tile_storage = draw_storage + (offsetof(FrisbeeCore, tiles_4F0));
            parameters.tile_offset = FrisbeeTileIndex(tile_storage);
            parameters.palette_offset = FrisbeePaletteIndex(draw_storage + (offsetof(FrisbeeCore, palette_4F8)));
            parameters.mosaic = 1;
            if ((static_cast<u32>(
                     *reinterpret_cast<u8 *>(draw_storage + ((offsetof(FrisbeeCore, sprite_430) + offsetof(FrisbeeSpriteState, animation_update)))))
                 << 30) >>
                31)
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(FrisbeeDrawStateSlot(draw_storage));
                void * source_data = group.tiles.data;
                u32 slot_index = FrisbeeTileIndex(tile_storage);
                QueueFrisbeeDrawTransfer(
                    reinterpret_cast<DmaTransferDescriptor *>(workspace.storage), queue, source_data, slot_index, group.tiles.GetByteCount(), OBJ_VRAM0);
            }
            DrawFrisbeeSpriteGroup(draw_storage, group, parameters);
        }
    }
    {
        u32 visible = (*(u8 *)(draw_storage + ((offsetof(FrisbeeCore, sprite_388) + offsetof(FrisbeeSpriteState, visible)))));
        if (visible == 1)
        {
            ReadFrisbeeSpriteGroupInto(&workspace, draw_storage, draw_storage + (offsetof(FrisbeeCore, sprite_388)), (offsetof(FrisbeeCore, sprite_388)) + 4);
            CopyFrisbeeGroupReturnSlot(&workspace, &workspace, sizeof(IndexedResourceGroupResult));
            group = FrisbeeReturnedGroup(workspace);
            parameters = *(IndexedResourceSpriteParameters *)(draw_storage + (offsetof(FrisbeeCore, sprite_388)) + offsetof(FrisbeeSpriteState, parameters));
            parameters.x = ((*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, disc_x))) >> 16) -
                (*reinterpret_cast<u16 *>(draw_storage + offsetof(FrisbeeCore, course_scroll_x)));
            parameters.y = (*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, disc_y))) >> 16;
            parameters.priority = 2;
            tile_storage = draw_storage + (offsetof(FrisbeeCore, tiles_4D0));
            parameters.tile_offset = FrisbeeTileIndex(tile_storage);
            parameters.palette_offset = FrisbeePaletteIndex(draw_storage + (offsetof(FrisbeeCore, palette_4D8)));
            parameters.mosaic = 1;
            if ((static_cast<u32>(
                     *reinterpret_cast<u8 *>(draw_storage + ((offsetof(FrisbeeCore, sprite_388) + offsetof(FrisbeeSpriteState, animation_update)))))
                 << 30) >>
                31)
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(FrisbeeDrawStateSlot(draw_storage));
                void * source_data = group.tiles.data;
                u32 slot_index = FrisbeeTileIndex(tile_storage);
                QueueFrisbeeDrawTransfer(
                    reinterpret_cast<DmaTransferDescriptor *>(workspace.storage), queue, source_data, slot_index, group.tiles.GetByteCount(), OBJ_VRAM0);
            }
            DrawFrisbeeSpriteGroup(draw_storage, group, parameters);
        }
    }
    {
        u32 visible = (*(u8 *)(draw_storage + ((offsetof(FrisbeeCore, sprite_318) + offsetof(FrisbeeSpriteState, visible)))));
        if (visible == 1)
        {
            ReadFrisbeeSpriteGroupInto(&workspace, draw_storage, draw_storage + (offsetof(FrisbeeCore, sprite_318)), (offsetof(FrisbeeCore, sprite_318)) + 4);
            CopyFrisbeeGroupReturnSlot(&workspace, &workspace, sizeof(IndexedResourceGroupResult));
            group = FrisbeeReturnedGroup(workspace);
            parameters = *(IndexedResourceSpriteParameters *)(draw_storage + (offsetof(FrisbeeCore, sprite_318)) + offsetof(FrisbeeSpriteState, parameters));
            parameters.x = ((*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, disc_x))) >> 16) -
                (*reinterpret_cast<u16 *>(draw_storage + offsetof(FrisbeeCore, course_scroll_x)));
            parameters.y = (*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, disc_y))) >> 16;
            parameters.priority = 2;
            tile_storage = draw_storage + (offsetof(FrisbeeCore, tiles_4B8));
            parameters.tile_offset = FrisbeeTileIndex(tile_storage);
            parameters.palette_offset = FrisbeePaletteIndex(draw_storage + (offsetof(FrisbeeCore, palette_4C0)));
            parameters.mosaic = 1;
            if ((static_cast<u32>(
                     *reinterpret_cast<u8 *>(draw_storage + ((offsetof(FrisbeeCore, sprite_318) + offsetof(FrisbeeSpriteState, animation_update)))))
                 << 30) >>
                31)
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(FrisbeeDrawStateSlot(draw_storage));
                void * source_data = group.tiles.data;
                u32 slot_index = FrisbeeTileIndex(tile_storage);
                QueueFrisbeeDrawTransfer(
                    reinterpret_cast<DmaTransferDescriptor *>(workspace.storage), queue, source_data, slot_index, group.tiles.GetByteCount(), OBJ_VRAM0);
            }
            DrawFrisbeeSpriteGroup(draw_storage, group, parameters);
        }
    }
    if ((*reinterpret_cast<u16 *>(draw_storage + offsetof(FrisbeeCore, course_scroll_x))) <= 255)
    {
        SetFrisbeeDrawAnimation(draw_storage + offsetof(FrisbeeCore, sprite_2E0), ANIMATION_ID_2331);
        ReadFrisbeeSpriteGroupInto(
            &workspace, draw_storage, draw_storage + offsetof(FrisbeeCore, sprite_2E0),
            (offsetof(FrisbeeCore, sprite_2E0) + offsetof(IndexedResourceHandle, resolved_resource)));
        CopyFrisbeeGroupReturnSlot(&workspace, &workspace, sizeof(IndexedResourceGroupResult));
        group = FrisbeeReturnedGroup(workspace);
        parameters = *(IndexedResourceSpriteParameters *)(draw_storage + (offsetof(FrisbeeCore, sprite_2E0) + offsetof(FrisbeeSpriteState, parameters)));
        parameters.x = 64 - (*reinterpret_cast<u16 *>(draw_storage + offsetof(FrisbeeCore, course_scroll_x)));
        parameters.y = 80;
        parameters.priority = 2;
        parameters.tile_offset = FrisbeeTileIndex(draw_storage + offsetof(FrisbeeCore, tiles_4A8)) + 2;
        parameters.palette_offset = FrisbeePaletteIndex(draw_storage + offsetof(FrisbeeCore, palette_4B0));
        parameters.mosaic = 1;
        DrawFrisbeeSpriteGroup(draw_storage, group, parameters);
    }
    SetFrisbeeDrawAnimation(draw_storage + offsetof(FrisbeeCore, sprite_2E0), ANIMATION_ID_2330);
    {
        // Retain this group's destination across the native return call.
        IndexedResourceGroupResult * group_destination = &group;
        ReadFrisbeeSpriteGroupInto(
            &workspace, draw_storage, draw_storage + offsetof(FrisbeeCore, sprite_2E0),
            offsetof(FrisbeeCore, sprite_2E0) + offsetof(IndexedResourceHandle, resolved_resource));
        CopyFrisbeeGroupReturnSlot(&workspace, &workspace, sizeof(IndexedResourceGroupResult));
        *group_destination = FrisbeeReturnedGroup(workspace);
    }
    parameters = *(IndexedResourceSpriteParameters *)(draw_storage + (offsetof(FrisbeeCore, sprite_2E0) + offsetof(FrisbeeSpriteState, parameters)));
    parameters.x = ((*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, dog_x))) >> 16) -
        (*reinterpret_cast<u16 *>(draw_storage + offsetof(FrisbeeCore, course_scroll_x)));
    parameters.y = 80;
    parameters.priority = 2;
    parameters.tile_offset = FrisbeeTileIndex(draw_storage + offsetof(FrisbeeCore, tiles_4A8));
    parameters.palette_offset = FrisbeePaletteIndex(draw_storage + offsetof(FrisbeeCore, palette_4B0));
    parameters.mosaic = 1;
    DrawFrisbeeSpriteGroup(draw_storage, group, parameters);
    {
        u32 visible = (*(u8 *)(draw_storage + ((offsetof(FrisbeeCore, sprite_318) + offsetof(FrisbeeSpriteState, visible)))));
        if (visible == 1)
        {
            SetFrisbeeDrawAnimation(draw_storage + offsetof(FrisbeeCore, sprite_2E0), ANIMATION_ID_2330);
            ReadFrisbeeSpriteGroupInto(
                &workspace, draw_storage, draw_storage + offsetof(FrisbeeCore, sprite_2E0),
                (offsetof(FrisbeeCore, sprite_2E0) + offsetof(IndexedResourceHandle, resolved_resource)));
            CopyFrisbeeGroupReturnSlot(&workspace, &workspace, sizeof(IndexedResourceGroupResult));
            group = FrisbeeReturnedGroup(workspace);
            parameters = *(IndexedResourceSpriteParameters *)(draw_storage + (offsetof(FrisbeeCore, sprite_2E0) + offsetof(FrisbeeSpriteState, parameters)));
            parameters.x = ((*reinterpret_cast<i32 *>(draw_storage + offsetof(FrisbeeCore, disc_x))) >> 16) -
                (*reinterpret_cast<u16 *>(draw_storage + offsetof(FrisbeeCore, course_scroll_x)));
            parameters.y = 80;
            parameters.priority = 2;
            parameters.tile_offset = FrisbeeTileIndex(draw_storage + offsetof(FrisbeeCore, tiles_4A8));
            parameters.palette_offset = FrisbeePaletteIndex(draw_storage + offsetof(FrisbeeCore, palette_4B0));
            parameters.mosaic = 1;
            DrawFrisbeeSpriteGroup(draw_storage, group, parameters);
        }
    }
}

void DrawFrisbeePaletteMappedSprites(FrisbeeCore * core, HardwareSpriteOamRecord const * sprites,
    u32 count, IndexedResourceSpriteParameters const * parameters, FrisbeePalettePairTiles * resources)
{
    HardwareSpriteOamRecord const * cursor = sprites;
    HardwareSpriteOamRecord const * end = cursor + count;
    for (; cursor != end; ++cursor)
    {
        HardwareSpriteOamRecord sprite = *cursor;
        i32 x = static_cast<i16>(sprite.x);
        i32 y = static_cast<i16>(sprite.y);
        u32 const shape = sprite.shape;
        u32 const size = sprite.size;
        i32 width, height;
        if (shape == ST_OAM_SQUARE)
        {
            height = 8 << size;
            width = height;
        }
        else
        {
            u32 const long_side = 8 << (((size + 1) >> 1) + 1);
            u32 const short_side = size == ST_OAM_SIZE_1 ? 8 : long_side >> 1;
            if (shape != ST_OAM_H_RECTANGLE)
            {
                height = long_side;
                width = short_side;
            }
            else
            {
                height = short_side;
                width = long_side;
            }
        }
        if (parameters->flips & 1)
        {
            x = -(x + width);
            sprite.horizontal_flip ^= 1;
        }
        if (parameters->flips & 2)
        {
            y = -(y + height);
            sprite.vertical_flip ^= 1;
        }
        x += parameters->x;
        y += parameters->y;
        if (x + width <= 0 || x > 239 || y + height <= 0 || y > 159)
            continue;

        sprite.x = x;
        sprite.y = y;
        sprite.palette_bank = resources->palettes[sprite.palette_bank].GetIndex();
        sprite.tile_index += parameters->tile_offset;
        sprite.priority = parameters->priority;
        sprite.object_mode = parameters->object_mode;
        sprite.affine_mode = parameters->affine_mode;
        sprite.mosaic = parameters->mosaic;

        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        u32 sprite_index = buffer->sprite_count;
        if (sprite_index < ARRAY_COUNT(buffer->sprites))
        {
            HardwareSpriteOamSlot * destination = &buffer->sprites[sprite_index];
            // Leave the affine coefficient stored in the hardware slot intact.
            memcpy(destination, &sprite, offsetof(HardwareSpriteOamRecord, affine_coefficient));
            buffer->sprite_count = sprite_index + 1;
        }
    }
}

EC void DrawFrisbeeInterfaceSprite(FrisbeeCore * core, i32 x, i32 y, u32 index);
EC void DrawFrisbeeDistance(FrisbeeCore * core, i32 x, i32 y, i32 distance, u32 compact);

EC void DrawFrisbeeDistanceInterface(FrisbeeCore * core)
{
    DrawFrisbeeDistance(core, 8, 12, core->best_distance, false);
    DrawFrisbeeInterfaceSprite(core, 64, 20, 11);
    if (!core->contest) {
        if (core->visible_distance_flags & 1) {
#if defined(REGION_DE)
            DrawFrisbeeInterfaceSprite(core, 158, 16, 26);
#elif defined(REGION_JP) || defined(REGION_US) || defined(REGION_EU)
            DrawFrisbeeInterfaceSprite(core, 160, 16, 26);
#endif
            DrawFrisbeeDistance(core, 192, 16, core->last_distance, true);
            DrawFrisbeeInterfaceSprite(core, 224, 16, 23);
        }
    } else {
        if (core->visible_distance_flags & 2) {
            DrawFrisbeeInterfaceSprite(core, 160, 8, 24);
            DrawFrisbeeDistance(core, 192, 8, core->first_throw_distance, true);
            DrawFrisbeeInterfaceSprite(core, 224, 8, 23);
        }
        if (core->visible_distance_flags & 4) {
            DrawFrisbeeInterfaceSprite(core, 160, 24, 25);
            DrawFrisbeeDistance(core, 192, 22, core->second_throw_distance, true);
            DrawFrisbeeInterfaceSprite(core, 224, 22, 23);
        }
    }
    ++core->distance_flash_timer;
    if ((core->distance_flash_timer & 15) == 0)
        core->visible_distance_flags ^= core->distance_flash_mask;
}

EC void DrawFrisbeeDistance(FrisbeeCore * core, i32 x, i32 y, i32 distance, u32 compact)
{
    i32 divisor = 100;
    struct DigitLayout {
        u32 first_digit;
        i32 advance;
    };
    const DigitLayout layout = { compact ? 12 : 0, compact == 0 ? 16 : 8 };
    const u32 first_digit = layout.first_digit;
    const i32 advance = layout.advance;

    do {
        const i32 digit = distance / divisor;
        DrawFrisbeeInterfaceSprite(core, x, y, digit + first_digit);
        x += advance;
        distance -= digit * divisor;
        divisor /= 10;
        if (divisor == 1) {
            DrawFrisbeeInterfaceSprite(core, x, y + advance, first_digit + 10);
            x += 8;
        }
    } while (divisor > 0);
}

EC void DrawFrisbeeInterfaceSprite(FrisbeeCore * core, i32 x, i32 y, u32 index)
{
    IndexedResourceSpriteParameters parameters;
    IndexedResourceGroupResult group = core->interface_archive.GetGroupData(index);
    parameters.x = x;
    parameters.y = y;
    parameters.palette_offset = core->interface_sprite_palette.GetIndex();
    parameters.tile_offset = core->interface_sprite_tiles.GetTileIndex()
        + core->interface_sprite_tile_offsets[index];
    parameters.priority = 1;
    parameters.mosaic = 1;
    HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
    DrawIndexedResourceSprites(buffer, group.sprites.Data(), group.sprites.Count(), &parameters);
}
