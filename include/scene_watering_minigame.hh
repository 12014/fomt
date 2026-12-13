#ifndef SCENE_WATERING_MINIGAME_HH
#define SCENE_WATERING_MINIGAME_HH

#include "hardware_blend_owner.hh"
#include "scene.hh"
#include "ui_state.hh"
#include "hardware_context.hh"
#include "hardware_sound.hh"
#include "hardware_blend.hh"
#include "resource_handle.hh"
#include "new_game_ui.hh"
#include "sprite_oam.h"

struct WateringMinigameCellPosition {
    u8 x;
    u8 y;
};

struct HarvestSpriteWateringSetup {
    HarvestSpriteWateringSetup() : sprite_variant(3), experience(15) {}
    u32 sprite_variant;
    u8 experience;
};

struct WateringMinigameHandleOwner {
    IndexedResourceHandle * value;
    WateringMinigameHandleOwner() : value(nullptr) {}
    ~WateringMinigameHandleOwner() { delete value; }
};

struct WateringMinigameParametersOwner {
    IndexedResourceSpriteParameters * value;
    WateringMinigameParametersOwner() : value(nullptr) {}
    ~WateringMinigameParametersOwner() { delete value; }
};

struct WateringMinigameArchiveOwner {
    IndexedResourceArchive * value;
    WateringMinigameArchiveOwner(IndexedResourceArchive * archive) : value(archive) {}
    ~WateringMinigameArchiveOwner() { delete value; }
};

// The native constructor visits twelve independent handles in this order.
// Default construction and reverse destruction follow those real members.
#pragma interface "scene_watering_minigame.hh"
struct WateringMinigameTileHandles {
    WateringMinigameTileHandles();
    ~WateringMinigameTileHandles();
    ObjTileCollectionEntry timer;
    ObjTileCollectionEntry round_banner;
    ObjTileCollectionEntry cell_effect;
    ObjTileCollectionEntry seedlings;
    ObjTileCollectionEntry soil;
    ObjTileCollectionEntry golden_swirl;
    ObjTileCollectionEntry emotion_bubble;
    ObjTileCollectionEntry result_banner;
    ObjTileCollectionEntry player;
    ObjTileCollectionEntry actor_shadow;
    ObjTileCollectionEntry result_score;
    ObjTileCollectionEntry result_actor;
};

#pragma interface "scene_watering_minigame.hh"
// The native constructor calls HardwareContext, stores this class's vptr at
// +4, and owns the resources declared below. Unrecovered RAM fields remain
// explicit unknown storage. Owned members reproduce the native cleanup order.
struct HarvestSpriteWateringCore;

struct HarvestSpriteWateringUiScene : AScene {
    HarvestSpriteWateringUiScene(HarvestSpriteWateringSetup const & setup);
    virtual ~HarvestSpriteWateringUiScene();
    virtual SceneTransitionOwner Run();
    bool Succeeded();
    u32 GetScore();
    HarvestSpriteWateringCore * core;
};

struct WateringMinigamePlant {
    u8 end_of_list;
    u8 watered;
    u8 cell_index;
    u8 unk_03;
};

// Each of the 25 cells keeps separate watered/sparkle animation flags.
struct WateringMinigameCellAnimationState {
    u8 watered;
    u8 sparkling;
    u8 unk_02[2];
};

struct HarvestSpriteWateringCore : HardwareContext {
    enum {
        GRID_WIDTH = 5,
        NUM_PLANT_SLOTS = 15,
    };

    enum MotionState {
        MOTION_LEFT = 4,
        MOTION_RIGHT = 5,
        MOTION_UP = 6,
        MOTION_DOWN = 7,
        MOTION_WATER = 8,
        MOTION_WATER_MISS = 9,
    };

    HarvestSpriteWateringCore(HarvestSpriteWateringSetup const & setup);
    bool Succeeded();
    SceneTransitionOwner Run();
    void PrepareDisplay();
    WateringMinigameCellPosition GetCellPosition(u8 index);
    void TogglePause();
    void ResetState();
    void ConfigureDifficulty();
    void UpdateDirection();
    void HandleWateringInput();
    void UpdateMotion();
    void FinishRound();

    // Four-by-two tile buffers: one timer and the result rows.
    // Drawing starts at +4 in each 0x104-byte buffer; the prefix stays unk.
    NewGameTextTileBuffer<4> timer_tiles;
    UiTextTileBuffer4x2 result_tiles[4];
    GameSceneTalkWindowOwner ui_state;
    WateringMinigameArchiveOwner start_banner_archive;
    WateringMinigameArchiveOwner pause_banner_archive;
    WateringMinigameArchiveOwner golden_swirl_archive;
    WateringMinigameArchiveOwner actor_archive;
    WateringMinigameArchiveOwner soil_tile_archive;
    WateringMinigameArchiveOwner seedling_archive;
    WateringMinigameArchiveOwner emotion_bubble_archive;
    WateringMinigameArchiveOwner clear_banner_archive;
    WateringMinigameArchiveOwner miss_banner_archive;
    HardwareBlendOwner blend;
    HardwareSpriteOamEntry timer_sprite;
    // Resource handles and drawing parameters own separate allocations. Groups borrow archive data.
    WateringMinigameHandleOwner sprite_550_handle;
    WateringMinigameParametersOwner sprite_550_parameters;
    IndexedResourceGroupResult sprite_550_group;
    WateringMinigameHandleOwner sprite_578_handle;
    WateringMinigameParametersOwner sprite_578_parameters;
    IndexedResourceGroupResult sprite_578_group;
    WateringMinigameHandleOwner sprite_5A0_handle;
    WateringMinigameParametersOwner sprite_5A0_parameters;
    IndexedResourceGroupResult sprite_5A0_group;
    WateringMinigameHandleOwner actor_shadow_handle;
    WateringMinigameParametersOwner actor_shadow_parameters;
    IndexedResourceGroupResult actor_shadow_group;
    WateringMinigameHandleOwner sprite_5F0_handle;
    WateringMinigameParametersOwner sprite_5F0_parameters;
    IndexedResourceGroupResult sprite_5F0_group;
    WateringMinigameHandleOwner sprites_618_handle;
    WateringMinigameParametersOwner sprites_618_parameters[25];
    IndexedResourceGroupResult sprites_618_group;
    WateringMinigameHandleOwner sprites_6A0_handle;
    WateringMinigameParametersOwner sprites_6A0_parameters[25];
    IndexedResourceGroupResult sprites_6A0_group;
    WateringMinigameHandleOwner sprite_728_handle;
    WateringMinigameParametersOwner sprite_728_parameters;
    IndexedResourceGroupResult sprite_728_group;
    WateringMinigameHandleOwner result_banner_handle;
    WateringMinigameParametersOwner result_banner_parameters;
    IndexedResourceGroupResult result_banner_group;
    HardwareSpriteOamEntry result_sprites[4];
    WateringMinigameHandleOwner sprite_798_handle;
    WateringMinigameParametersOwner sprite_798_parameters;
    IndexedResourceGroupResult sprite_798_group;
    WateringMinigameHandleOwner sprite_7C0_handle;
    WateringMinigameParametersOwner sprite_7C0_parameters;
    IndexedResourceGroupResult sprite_7C0_group;
    WateringMinigameHandleOwner sprite_7E8_handle;
    WateringMinigameParametersOwner sprite_7E8_parameters;
    IndexedResourceGroupResult sprite_7E8_group;
    HardwareMusicPlayerSlot music_player_0;
    HardwareMusicPlayerSlot music_player_1;
    HardwareMusicPlayerSlot music_player_2;
    HardwareMusicPlayerSlot music_player_3;
    HardwareMusicPlayerSlot music_player_4;
    HardwareSoundVSyncCommand sound_vsync;
    HardwareSoundMainCommand sound_main;
    WateringMinigameTileHandles tiles;
    u32 phase;
    u32 unk_8A0;
    u32 animations_paused;
    u32 result_phase;
    u32 unk_8AC;
    u32 difficulty_index;
    u8 sprite_x;
    u8 sprite_y;
    u8 cursor_column;
    u8 cursor_row;
    i8 cell_offset_x;
    i8 cell_offset_y;
    u8 unk_8BA[2];
    i32 motion_state;
    u32 watering_motion_state;
    u8 direction_changed;
    u8 show_cell_effect;
    u8 unk_8C6[2];
    WateringMinigamePlant plants[NUM_PLANT_SLOTS];
    WateringMinigameCellAnimationState cell_animations[GRID_WIDTH * GRID_WIDTH];
    u8 input_enabled;
    u8 watering_order_broken;
    bool succeeded;
    u8 show_score_summary;
    u8 unk_96C;
    u8 show_result_banner;
    u8 total_watering_attempt_count;
    u8 watering_attempt_count;
    u8 ordered_watering_count;
    u8 unk_971[3];
    i32 score;
    u8 mistake_count;
    u8 watering_frame;
    u8 miss_frame;
    u8 seconds_remaining;
    u8 target_score;
    u8 cell_effect_x;
    u8 cell_effect_y;
    u8 watered_count;
    u32 sprite_variant;
    u32 instruction_portrait_index;
    u8 experience;
};

struct WateringMinigameDifficulty {
    u8 unk_00;
    u8 plant_count;
    u16 unk_02;
};
extern WateringMinigameDifficulty const gWateringMinigameDifficulties[8];
extern "C" void UpdateWateringCountdown(HarvestSpriteWateringCore * core, i32 frame);
extern char const gText_HarvestSpriteMiniGame_Watering_ExplanationQuestion[];
extern char const gText_HarvestSpriteMiniGame_Watering_Yes[];
extern char const gText_HarvestSpriteMiniGame_Watering_No[];
extern char const gText_HarvestSpriteMiniGame_Watering_Introduction[];
extern char const gText_HarvestSpriteMiniGame_Watering_Instructions[];
extern char const gText_HarvestSpriteMiniGame_Watering_SuccessInstructions[];
extern char const gText_HarvestSpriteMiniGame_Watering_MistakeWarning[];
extern char const gText_HarvestSpriteMiniGame_Watering_UnderstandQuestion[];
extern char const gText_HarvestSpriteMiniGame_Watering_UnderstandYes[];
extern char const gText_HarvestSpriteMiniGame_Watering_UnderstandAgain[];
extern char const gText_HarvestSpriteMiniGame_Watering_Start[];
extern char const gText_HarvestSpriteMiniGame_Watering_ScorePrefix[];
#if defined(REGION_US) || defined(REGION_EU)
extern char const gText_HarvestSpriteMiniGame_Watering_ScoreResultPrefix[];
#endif
extern char const gText_HarvestSpriteMiniGame_Watering_ScoreResultSuffix[];
extern char const gText_HarvestSpriteMiniGame_Watering_ScoreSummary[];
extern u16 const gWateringSpriteMotionResourceIndices[10];
extern u16 const gWateringInstructionPortraits[7];

extern u8 const gMinigamePauseBannerArchive[];

extern u8 const gMinigameStartBannerArchive[];
extern u8 const gMinigameGoldenSwirlArchive[];
extern u8 const gWateringMinigameSoilTileArchive[];
extern u8 const gWateringMinigameSeedlingArchive[];
extern u8 const gCharacterEmotionBubbleArchive[];
extern u8 const gMinigameClearBannerArchive[];
extern u8 const gMinigameMissBannerArchive[];


extern "C" void LoadWateringMinigameGraphics(HarvestSpriteWateringCore * core);
extern u8 const gWateringMinigameBg2TilemapLz[];
extern u8 const gWateringMinigameBg1TilemapLz[];
extern u8 const gWateringMinigameBgTilesLz[];
extern u16 const gWateringMinigameBgPalettes[];

#endif // SCENE_WATERING_MINIGAME_HH
