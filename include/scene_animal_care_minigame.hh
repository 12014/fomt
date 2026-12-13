#ifndef SCENE_ANIMAL_CARE_MINIGAME_HH
#define SCENE_ANIMAL_CARE_MINIGAME_HH

#include "hardware_blend_owner.hh"
#include "scene.hh"
#include "ui_state.hh"
#include "hardware_context.hh"
#include "hardware_sound.hh"
#include "hardware_blend.hh"
#include "resource_handle.hh"
#include "new_game_ui.hh"
#include "sprite_oam.h"

struct HarvestSpriteAnimalCareSetup {
    HarvestSpriteAnimalCareSetup() : sprite_variant(2), experience(18) {}
    u32 sprite_variant;
    u8 experience;
};

struct AnimalCareMinigameResourceHandleOwner {
    IndexedResourceHandle * value;
    AnimalCareMinigameResourceHandleOwner() : value(nullptr) {}
    IndexedResourceHandle * Get() const { return value; }
    void Reset(IndexedResourceHandle * replacement)
    {
        if (replacement != value)
            delete value;
        value = replacement;
    }
    ~AnimalCareMinigameResourceHandleOwner() { delete value; }
};

struct AnimalCareMinigameSpriteParametersOwner {
    IndexedResourceSpriteParameters * value;
    AnimalCareMinigameSpriteParametersOwner() : value(nullptr) {}
    void Reset(IndexedResourceSpriteParameters * replacement)
    {
        if (replacement != value)
            delete value;
        value = replacement;
    }
    ~AnimalCareMinigameSpriteParametersOwner() { delete value; }
};

struct AnimalCareMinigameArchiveOwner {
    IndexedResourceArchive * value;
    AnimalCareMinigameArchiveOwner(IndexedResourceArchive * archive) : value(archive) {}
    ~AnimalCareMinigameArchiveOwner() { delete value; }
};

// Native construction and cleanup visit these eleven handles individually.
struct AnimalCareMinigameTileHandles {
    AnimalCareMinigameTileHandles() {}
    ~AnimalCareMinigameTileHandles();
    ObjTileCollectionEntry timer;
    ObjTileCollectionEntry unk_08;
    ObjTileCollectionEntry unk_10;
    ObjTileCollectionEntry unk_18;
    ObjTileCollectionEntry unk_20;
    ObjTileCollectionEntry unk_28;
    ObjTileCollectionEntry unk_30;
    ObjTileCollectionEntry unk_38;
    ObjTileCollectionEntry unk_40;
    ObjTileCollectionEntry unk_48;
    ObjTileCollectionEntry unk_50;
};

#pragma interface "scene_animal_care_minigame.hh"
struct HarvestSpriteAnimalCareCore;

// The UI methods below still have native implementations with these actual ABIs.
struct HarvestSpriteAnimalCareUiScene : AScene {
    HarvestSpriteAnimalCareUiScene(HarvestSpriteAnimalCareSetup const & setup);
    virtual ~HarvestSpriteAnimalCareUiScene();
    virtual SceneTransitionOwner Run();
    bool Succeeded();
    u32 GetScore();
    HarvestSpriteAnimalCareCore * core;
};

enum AnimalCareChickenPhase {
    ANIMAL_CARE_CHICKEN_IDLE = 0,
    ANIMAL_CARE_CHICKEN_WAITING = 1,
    ANIMAL_CARE_CHICKEN_HUNGRY = 2,
    ANIMAL_CARE_CHICKEN_ENTERING = 3,
    ANIMAL_CARE_CHICKEN_LEAVING = 4,
    ANIMAL_CARE_CHICKEN_OUTSIDE = 5,
    ANIMAL_CARE_CHICKEN_REENTRY_DELAY = 6,
};

enum AnimalCareFeedState {
    ANIMAL_CARE_FEED_IDLE = 0,
    ANIMAL_CARE_FEED_REQUESTED = 1,
    ANIMAL_CARE_FEED_HIDDEN = 2,
};

// The native constructor calls HardwareContext, stores this class's vptr at
// +4, and owns the resources declared below. Unrecovered RAM fields remain
// explicit unknown storage. Owned members reproduce the native cleanup order.
struct HarvestSpriteAnimalCareCore : HardwareContext {
    HarvestSpriteAnimalCareCore(HarvestSpriteAnimalCareSetup const & setup);
    bool Succeeded();
    SceneTransitionOwner Run();
    void RunInstructions();
    void WaitForStart();
    void ResetState();
    void ConfigureDifficulty();

    // Four-by-two tile buffers: one timer and the result rows.
    // Drawing starts at +4 in each 0x104-byte buffer; the prefix stays unk.
    NewGameTextTileBuffer<4> timer_tiles;
    UiTextTileBuffer4x2 result_tiles[3];
    GameSceneTalkWindowOwner ui_state;
    AnimalCareMinigameArchiveOwner start_banner_archive;
    AnimalCareMinigameArchiveOwner pause_banner_archive;
    AnimalCareMinigameArchiveOwner golden_swirl_archive;
    AnimalCareMinigameArchiveOwner actor_archive;
    AnimalCareMinigameArchiveOwner feed_archive;
    AnimalCareMinigameArchiveOwner emotion_bubble_archive;
    AnimalCareMinigameArchiveOwner clear_banner_archive;
    AnimalCareMinigameArchiveOwner miss_banner_archive;
    HardwareBlendOwner blend;
    HardwareSpriteOamEntry timer_sprite;
    HardwareSpriteOamEntry result_sprites[3];
    // Resource handles and drawing parameters own separate allocations. Groups borrow archive data.
    AnimalCareMinigameResourceHandleOwner sprite_460_handle;
    AnimalCareMinigameSpriteParametersOwner sprite_460_parameters;
    IndexedResourceGroupResult sprite_460_group;
    AnimalCareMinigameResourceHandleOwner sprite_488_handle;
    AnimalCareMinigameSpriteParametersOwner sprite_488_parameters;
    IndexedResourceGroupResult sprite_488_group;
    AnimalCareMinigameResourceHandleOwner sprite_4B0_handle;
    AnimalCareMinigameSpriteParametersOwner sprite_4B0_parameters;
    IndexedResourceGroupResult sprite_4B0_group;
    AnimalCareMinigameResourceHandleOwner sprite_4D8_handle;
    AnimalCareMinigameSpriteParametersOwner sprite_4D8_parameters;
    IndexedResourceGroupResult sprite_4D8_group;
    AnimalCareMinigameResourceHandleOwner sprite_500_handle;
    AnimalCareMinigameSpriteParametersOwner sprite_500_parameters;
    IndexedResourceGroupResult sprite_500_group;
    AnimalCareMinigameResourceHandleOwner sprite_528_handle;
    AnimalCareMinigameSpriteParametersOwner sprite_528_parameters;
    IndexedResourceGroupResult sprite_528_group;
    AnimalCareMinigameResourceHandleOwner handles_550[5];
    AnimalCareMinigameSpriteParametersOwner parameters_564[5];
    IndexedResourceGroupResult groups_578[5];
    AnimalCareMinigameResourceHandleOwner handles_618[5];
    AnimalCareMinigameSpriteParametersOwner parameters_62C[5];
    IndexedResourceGroupResult groups_640[5];
    AnimalCareMinigameSpriteParametersOwner parameters_6E0[5];
    AnimalCareMinigameResourceHandleOwner handles_6F4[5];
    AnimalCareMinigameSpriteParametersOwner parameters_708[5];
    IndexedResourceGroupResult groups_71C[5];
    AnimalCareMinigameResourceHandleOwner sprite_7BC_handle;
    AnimalCareMinigameSpriteParametersOwner sprite_7BC_parameters;
    IndexedResourceGroupResult sprite_7BC_group;
    AnimalCareMinigameResourceHandleOwner sprite_7E4_handle;
    AnimalCareMinigameSpriteParametersOwner sprite_7E4_parameters;
    IndexedResourceGroupResult sprite_7E4_group;
    HardwareMusicPlayerSlot music_player_0;
    HardwareMusicPlayerSlot music_player_1;
    HardwareMusicPlayerSlot music_player_2;
    HardwareMusicPlayerSlot music_player_3;
    HardwareMusicPlayerSlot music_player_4;
    HardwareSoundVSyncCommand sound_vsync;
    HardwareSoundMainCommand sound_main;
    u32 phase;
    u32 animations_paused;
    u32 result_phase;
    i32 selection_index;      /* +0x844, indexes the husbandry selection values */
    AnimalCareChickenPhase chicken_phases[5];
    i32 timers[5];            /* +0x85C, state timer per slot (1..2 means running) */
    AnimalCareFeedState feed_states[5];
    u32 feed_slot_index;          /* +0x884, feeding slot index (5 = none) */
    AnimalCareMinigameTileHandles tiles;
    u8 feed_cursor_x;           /* +0x8E0, horizontal position of the feeding cursor */
    u8 chicken_y[5];
    u16 wait_intervals[5];
    u16 chicken_phase_frames[5];
    u8 feed_action_frames;               /* +0x8FA */
    u8 unk_8FB;               /* +0x8FB */
    u16 chicken_reentry_frames[5];
    u8 counters[5];           /* +0x906, counts up to 0x3C */
    u8 seconds_remaining;
    // The round subtracts the five initial arrivals before displaying the count.
    u8 feeds_counted;
    u8 feeding_mistakes;
    u8 target_score;
    u8 unk_90F;
    i32 score;
    u8 feed_action_ready;               /* +0x914 */
    bool needs_wait_interval[5];
    u8 chicken_graphics_dirty[5];
    u8 phase_flags[5];        /* +0x91F, set when a counter wraps */
    u8 feed_count_pending[5];
    u8 animation_dirty;
    u8 show_score_summary;
    u8 show_result_sprite;
    bool succeeded;
    u8 unk_92D[0x930 - 0x92D];
    u32 sprite_variant;
    u32 instruction_portrait_index;
    u8 experience;
};

struct AnimalCareSpritePosition {
    u32 x;
    u32 y;
};

extern u32 const gAnimalCareInitialSpriteXPositions[5];
extern AnimalCareSpritePosition const gAnimalCareInitialFeedPositions[5];
extern u32 const gUnk_080B0BB8FirstValues[5];
extern u32 const gUnk_080B0BB8SecondValues[5];
extern char const gText_HarvestSpriteMiniGame_AnimalHusbandry_ExplanationQuestion[];
extern char const gText_HarvestSpriteMiniGame_AnimalHusbandry_Yes[];
extern char const gText_HarvestSpriteMiniGame_AnimalHusbandry_No[];
extern char const gText_HarvestSpriteMiniGame_AnimalHusbandry_Introduction[];
extern char const gText_HarvestSpriteMiniGame_AnimalHusbandry_FeedingInstructions[];
extern char const gText_HarvestSpriteMiniGame_AnimalHusbandry_ChickenBehaviorInstructions[];
extern char const gText_HarvestSpriteMiniGame_AnimalHusbandry_WatchInstructions[];
extern char const gText_HarvestSpriteMiniGame_AnimalHusbandry_UnderstandQuestion[];
extern char const gText_HarvestSpriteMiniGame_AnimalHusbandry_UnderstandYes[];
extern char const gText_HarvestSpriteMiniGame_AnimalHusbandry_UnderstandAgain[];
extern char const gText_HarvestSpriteMiniGame_AnimalHusbandry_Start[];
extern char const gText_HarvestSpriteMiniGame_AnimalHusbandry_ScorePrefix[];
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
extern char const gText_HarvestSpriteMiniGame_AnimalHusbandry_ScoreResultPrefix[];
#endif
extern char const gText_HarvestSpriteMiniGame_AnimalHusbandry_ScoreResultSuffix[];
extern char const gText_HarvestSpriteMiniGame_AnimalHusbandry_ScoreSummary[];
extern u8 const gAnimalCareFeedSlotXPositions[5];
extern u16 const gAnimalCareSpriteSelectionResourceIndices[4];

extern "C" void UpdateAnimalCareCountdown(HarvestSpriteAnimalCareCore * core, i32 frame);
extern "C" void ApplyAnimalCareFeedAction(HarvestSpriteAnimalCareCore * core);
extern "C" void UpdateAnimalCareInput(HarvestSpriteAnimalCareCore * core);
extern "C" void ToggleAnimalCareAnimationPause(HarvestSpriteAnimalCareCore * core);
extern "C" void PauseAnimalCareAnimations(HarvestSpriteAnimalCareCore * core);
extern "C" void ResumeAnimalCareAnimations(HarvestSpriteAnimalCareCore * core);

extern "C" u16 GetAnimalCareSpriteResourceIndex(HarvestSpriteAnimalCareCore * self);
extern u16 const gAnimalCareFeedResourceIndices[3];
extern u16 const gAnimalCareChickenResourceIndices[5];
extern u16 const gAnimalCareTimerResourceIndices[3];
extern u16 const gAnimalCareInstructionPortraits[7];


extern "C" void LoadAnimalCareMinigameGraphics(HarvestSpriteAnimalCareCore * core);
extern u8 const gUiResourcePageMap0[];
extern u8 const gUiResourcePageMap1[];
extern u8 const gUiResourcePageTiles[];
extern u16 const gUiResourcePagePalette[];

#endif // SCENE_ANIMAL_CARE_MINIGAME_HH
