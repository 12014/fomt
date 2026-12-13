#ifndef SCENE_CHICKEN_FESTIVAL_HH
#define SCENE_CHICKEN_FESTIVAL_HH

#include "hardware_blend_owner.hh"
#include "scene.hh"
#include "utility/fixed_str.hh"
#include "hardware_context.hh"
#include "hardware_sound.hh"
#include "hardware_blend.hh"
#include "scene.hh"
#include "ui_state.hh"
#include "resource_handle.hh"
#include "new_game_ui.hh"

struct GameStateSaveImage;

// The festival reserves palette banks only after all owners have been constructed.
struct ChickenFestivalPaletteSlot : ObjPaletteCollectionEntry {
    ChickenFestivalPaletteSlot() : ObjPaletteCollectionEntry(false) {}
};

struct ChickenFestivalResourceHandleOwner {
    ChickenFestivalResourceHandleOwner() : value(nullptr) {}

    IndexedResourceHandle * value;
    IndexedResourceHandle * Get() const { return value; }
    ChickenFestivalResourceHandleOwner & operator=(IndexedResourceHandle * input)
    {
        if (input != value)
            delete value;
        value = input;
        return *this;
    }

    ~ChickenFestivalResourceHandleOwner() { delete value; }
};

struct ChickenFestivalSpriteParametersOwner {
    ChickenFestivalSpriteParametersOwner() : value(nullptr) {}

    IndexedResourceSpriteParameters * value;
    IndexedResourceSpriteParameters * Get() const { return value; }
    ChickenFestivalSpriteParametersOwner & operator=(IndexedResourceSpriteParameters * input)
    {
        if (input != value)
            delete value;
        value = input;
        return *this;
    }

    ~ChickenFestivalSpriteParametersOwner() { delete value; }
};

struct ChickenFestivalArchiveOwner {
    ChickenFestivalArchiveOwner(IndexedResourceArchive * pointer) : value(pointer) {}

    IndexedResourceArchive * value;
    ~ChickenFestivalArchiveOwner() { delete value; }
};


#pragma interface "scene_chicken_festival.hh"

// Copied into the minigame's participant records. The old ARM ABI rounds
// FixedStr<12> to 16 bytes; year and affection are scalar byte fields.
struct ChickenFestivalEntrant {
    ChickenFestivalEntrant();
    FixedStr<12> name;
    u8 year;
    u8 affection;
};


struct PACKED ChickenFestivalSlotPresentation {
    char name[13];
    u8 effect_active;
};

// Per-slot record of the minigame's 0x40-byte stride array at +0x6C.
// Offsets proven by SetSlotState2 (+0x00 state, +0x08 direction) and
// func_080B97FC (+0x14 flags, seen at +0x80 for slot 0 and +0xC0 for slot 1).
struct ChickenFestivalSlot {
    enum Direction {
        DIRECTION_LEFT = 0,
        DIRECTION_DOWN = 1,
        DIRECTION_RIGHT = 2,
        DIRECTION_UP = 3,
    };
    void Move();

    u32 state;                    /* +0x00 */
    u32 cached_state;             /* +0x04 */
    u32 direction;                /* +0x08 */
    u32 cached_direction;         /* +0x0C */
    u32 action_choice;            /* +0x10 */
    u32 flags;                    /* +0x14 */
    i32 ring_boundary_result;      /* +0x18 */
    u8 unk_1C;                    /* +0x1C */
    u8 unk_1D;                    /* +0x1D */
    u16 y_q8;                     /* +0x1E, Q8.8 position */
    u16 x_q8;                     /* +0x20, Q8.8 position */
    u8 affection;                 /* +0x22 */
    u8 movement_step;             /* +0x23, Q8.8 increment */
    u8 unk_24[2];                 /* +0x24 */
    u8 unk_26;                    /* +0x26 */
    u8 ai_turn_ticks;             /* +0x27 */
    u8 ai_action_ticks;           /* +0x28 */
    u8 unk_29;                    /* +0x29 */
    u16 unk_2A;                   /* +0x2A, resolved offset */
    u8 unk_2C[3];                 /* +0x2C, +0x2D used by the phase updater */
    u8 unk_2F;                    /* +0x2F */
    u8 unk_30;                    /* +0x30 */
    u8 unk_31;                    /* +0x31 */
    ChickenFestivalSlotPresentation presentation; /* +0x32 */
};

extern "C" void UpdateChickenFestivalState5Offset(ChickenFestivalSlot *);

struct PACKED ChickenFestivalResponseThresholds {
    u8 high_affection;
    u8 low_affection;
};

struct ChickenFestivalMinigameCore;

struct ChickenFestivalMinigameScene : AScene {
    ChickenFestivalMinigameScene(ChickenFestivalEntrant const & entrant);
    virtual ~ChickenFestivalMinigameScene();
    virtual SceneTransitionOwner Run();
    bool HasWon() const;

    ChickenFestivalMinigameCore * core;
};

// Native allocation and constructor/destructor accesses verify this layout.
// Unrecovered fields remain RAM storage, not fabricated semantic objects.
struct ChickenFestivalMinigameCore : HardwareContext {
    ChickenFestivalMinigameCore(ChickenFestivalEntrant const & entrant);
    bool HasWon() const;
    SceneTransitionOwner Run();
    void PrepareDisplay();
    void UpdateParticipantSlots();
    u16 GetSpriteAnimationIndex(i32 kind, u32 index, u32 frame) const;
    void ResetRun();
    void SelectRoundOpponent();
    u8 GetRelativeTargetDirection(u8 origin, u8 target) const;
    void PrepareRoundDisplay();
    void SetSlotState2(u8 index);
    void SetSlotState4(u8 index);
    void UpdateRoundPreview();
    void UpdateRoundIntroduction();
    void UpdateActiveRound();
    void UpdateRoundResult();

    FixedStr<99> winner_message;
    ChickenFestivalSlot slots[2];
    // Each participant's twelve name bytes are drawn in three four-byte parts.
    NewGameTextTileBuffer<4> name_tiles[6];
    HardwareMusicPlayerSlot music_player_0;
    HardwareMusicPlayerSlot music_player_1;
    HardwareMusicPlayerSlot music_player_2;
    HardwareMusicPlayerSlot music_player_3;
    HardwareMusicPlayerSlot music_player_4;
    GameSceneTalkWindowOwner ui_state;
    ObjPaletteCollectionEntry palette_71C;
    ObjPaletteCollectionEntry palette_724;
    ChickenFestivalPaletteSlot palettes_72C[2];
    ChickenFestivalPaletteSlot palettes_73C[8];
    ChickenFestivalArchiveOwner archive_77C;
    ChickenFestivalArchiveOwner archive_780;
    ChickenFestivalArchiveOwner archive_784;
    ChickenFestivalArchiveOwner archive_788;
    ChickenFestivalArchiveOwner archive_78C;
    ChickenFestivalArchiveOwner archive_790;
    ChickenFestivalArchiveOwner archive_794;
    ChickenFestivalArchiveOwner archive_798;
    ChickenFestivalArchiveOwner archive_79C;
    HardwareBlendOwner blend;
    ChickenFestivalResourceHandleOwner handles_7A4[2];
    ChickenFestivalSpriteParametersOwner parameters_7AC[2];
    ChickenFestivalResourceHandleOwner handles_7B4[5];
    ChickenFestivalSpriteParametersOwner parameters_7C8[5];
    IndexedResourceGroupResult groups_7DC[5];
    ChickenFestivalResourceHandleOwner handles_87C[2];
    ChickenFestivalSpriteParametersOwner parameters_884[2];
    IndexedResourceGroupResult groups_88C[2];
    // Each handle and parameter block is owned separately. Resource groups borrow archive data.
    ChickenFestivalResourceHandleOwner sprite_8CC_handle;
    ChickenFestivalSpriteParametersOwner sprite_8CC_parameters;
    IndexedResourceGroupResult sprite_8CC_group;
    ChickenFestivalResourceHandleOwner sprite_8F4_handle;
    ChickenFestivalSpriteParametersOwner sprite_8F4_parameters;
    IndexedResourceGroupResult sprite_8F4_group;
    ChickenFestivalResourceHandleOwner handles_91C[2];
    ChickenFestivalSpriteParametersOwner parameters_924[2];
    IndexedResourceGroupResult groups_92C[2];
    ChickenFestivalResourceHandleOwner sprite_96C_handle;
    ChickenFestivalSpriteParametersOwner sprite_96C_parameters;
    IndexedResourceGroupResult sprite_96C_group;
    ChickenFestivalResourceHandleOwner sprite_994_handle;
    ChickenFestivalSpriteParametersOwner sprite_994_parameters;
    IndexedResourceGroupResult sprite_994_group;
    ChickenFestivalResourceHandleOwner sprite_9BC_handle;
    ChickenFestivalSpriteParametersOwner sprite_9BC_parameters;
    IndexedResourceGroupResult sprite_9BC_group;
    ChickenFestivalResourceHandleOwner handle_9E4;
    ChickenFestivalSpriteParametersOwner parameters_9E8[2];
    IndexedResourceGroupResult groups_9F0[2];
    ChickenFestivalResourceHandleOwner handle_A30;
    ChickenFestivalSpriteParametersOwner parameters_A34[2];
    IndexedResourceGroupResult groups_A3C[2];
    ChickenFestivalResourceHandleOwner sprite_A7C_handle;
    ChickenFestivalSpriteParametersOwner sprite_A7C_parameters;
    IndexedResourceGroupResult sprite_A7C_group;
    ChickenFestivalResourceHandleOwner handle_AA4;
    IndexedResourceGroupResult group_AA8;
    ChickenFestivalResourceHandleOwner handle_AC8;
    IndexedResourceGroupResult group_ACC;
    ChickenFestivalSpriteParametersOwner parameters_AEC[10];
    i32 phase;
    i32 round_index;
    ChickenFestivalEntrant player_entrant;
    bool won;
    u8 paused;
    bool finished;
    u8 unk_B33[0xB35 - 0xB33];
    char name_part[5];
    u8 opponent_response_ticks;        /* +0xB3A */
    u8 unk_B3B[2];            /* +0xB3B */
    u8 opponent_indices[3];   /* +0xB3D */
    // The arena renderer resolves a new animation when a requested frame changes.
    u32 round_sprite_frames[2];        /* +0xB40 */
    u32 cached_round_sprite_frames[2]; /* +0xB48 */
    u32 match_sprite_frame;            /* +0xB50 */
    u32 cached_match_sprite_frame;     /* +0xB54 */
    u8 starting_round;
    u8 unk_B59;
    u8 opponent_response_interval;     /* +0xB5A */
    u8 ai_turn_interval;       /* +0xB5B */
    u8 cone_radii[2];            /* +0xB5C */
    u8 default_movement_step;    /* +0xB5E */
    u8 unk_B5F;
    u16 unk_B60;
    u16 unk_B62;
    u16 unk_B64;
    u16 unk_B66;
    u16 unk_B68;
    ChickenFestivalResponseThresholds response_thresholds[4]; /* +0xB6A */
    u16 cone_half_angle;        /* +0xB72 */
    u8 unk_B74;
    u8 unk_B75;
    u8 unk_B76;
    u8 unk_B77;
};




extern "C" void UpdateChickenFestivalOpponentResponse(ChickenFestivalMinigameCore *);
extern "C" void func_080B9428(ChickenFestivalMinigameCore *);

extern "C" void UpdateChickenFestivalAttack(ChickenFestivalMinigameCore *, u8 index, u8 target_index);
extern "C" void ResolveChickenFestivalClash(ChickenFestivalMinigameCore *);

extern "C" void SelectChickenFestivalParticipantAction(ChickenFestivalSlot *);
extern "C" void UpdateChickenFestivalParticipantAction(ChickenFestivalMinigameCore *, u8 index);
extern "C" void ResetChickenFestivalParticipants(ChickenFestivalMinigameCore *);

extern "C" bool IsChickenFestivalTargetInCone(ChickenFestivalMinigameCore const *,
    u16 origin_y, u16 origin_x, i32 direction, u16 target_y, u16 target_x,
    u8 radius, u16 half_angle);


enum
{
    CHICKEN_FESTIVAL_CONTESTANT_NAME_COUNT = 20,
    CHICKEN_FESTIVAL_CONTESTANT_NAME_WIDTH = 13,
};

extern char const gText_ChickenFestival_EmptyEntrantName[];
// Contestant names have twenty fixed-width thirteen-byte rows.
extern char const gText_ChickenFestival_ContestantNames[CHICKEN_FESTIVAL_CONTESTANT_NAME_COUNT][CHICKEN_FESTIVAL_CONTESTANT_NAME_WIDTH];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_SemiFinalsAnnouncement[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_FinalRoundAnnouncement[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_ExplanationQuestion[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_ExplanationNo[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_ExplanationYes[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_RoundOneStart[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_SemiFinalsStart[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_FinalsStart[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_Start[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_Stop[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_WinnerSuffix[];
extern u16 const gUnk_HarvestSpriteMiniGameChickenFestivalValues[4][6];
extern u8 const gUnk_HarvestSpriteMiniGameChickenFestivalOffsets[4];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_UnderstandQuestion[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_UnderstandYes[];
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_UnderstandAgain[];
#endif
#if defined(REGION_DE)
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_RoundOneStart_2[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_SemiFinalsStart_2[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_FinalsStart_2[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_Start_2[];
#endif
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_Introduction[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_Rules[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_Encouragement[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_CautionAtRingEdge[];
extern char const gText_HarvestSpriteMiniGame_ChickenFestival_CautionLeavingRing[];
struct ChickenFestivalDecorationPosition {
    u32 x;
    u32 y;
};

extern ChickenFestivalDecorationPosition const gChickenFestivalArenaDecorationPositions[8];
extern u16 const gUnk_080BB890FirstValues[5];
extern u16 const gUnk_080BB890TableValues[4][4];
extern u16 const gUnk_080BB890LastValues[3];
extern ChickenFestivalDecorationPosition const gChickenFestivalResultDecorationPositions[8];


EXTERN_C
void ShowChickenFestivalInstruction(ChickenFestivalMinigameCore * core, u32 instruction);
EXTERN_C_END

#endif // SCENE_CHICKEN_FESTIVAL_HH
