#ifndef PLAYER_ACTOR_HH
#define PLAYER_ACTOR_HH

#include "player_actor_lifetimes.hh"
#include "fishing.hh"

// Verified player actor interface and payload through the update-state byte.
// Unrecovered action bodies are retained as assembly in player_actor.cc.
// Native allocation and initialization include the trailing bytes through +0xC5.
// The untouched +0x30 word still has unknown declaration ownership.
// The player owns this native catch record; this interface only borrows it.
struct PlayerOffset {
    i32 x;
    i32 y;
};

struct RucksackItem;
struct Article;
struct Food;
struct Product;
struct GameStateSaveImage;
struct Farmer;
struct MapTerrainView;
struct AnimalActor;
typedef bool (AnimalActor::*AnimalInteractionPredicate)() const;
enum PlayerToolActionKind {
    PLAYER_TOOL_ACTION_SICKLE = 0,
    PLAYER_TOOL_ACTION_AXE = 1,
    PLAYER_TOOL_ACTION_WATERING_CAN = 2,
    PLAYER_TOOL_ACTION_HOE = 3,
    PLAYER_TOOL_ACTION_HAMMER = 4,
    PLAYER_TOOL_ACTION_FISHING_ROD = 5,
    PLAYER_TOOL_ACTION_COW_POTION = 6,
    PLAYER_TOOL_ACTION_SHEEP_POTION = 7,
    PLAYER_TOOL_ACTION_SEEDS = 8,
    PLAYER_TOOL_ACTION_BRUSH = 9,
    PLAYER_TOOL_ACTION_MILKER = 10,
    PLAYER_TOOL_ACTION_CLIPPERS = 11,
    PLAYER_TOOL_ACTION_BELL = 12,
    PLAYER_TOOL_ACTION_MEDICINE = 13,
    PLAYER_TOOL_ACTION_SPECIAL = 14,
    PLAYER_TOOL_ACTION_NONE = 15,
};

enum PlayerConditionAction {
    PLAYER_CONDITION_STAMINA_HALF = 36,
    PLAYER_CONDITION_STAMINA_FIFTH = 37,
    PLAYER_CONDITION_STAMINA_TWENTIETH = 38,
    PLAYER_CONDITION_STAMINA_EMPTY = 39,
    PLAYER_CONDITION_FATIGUE_HALF = 40,
    PLAYER_CONDITION_FATIGUE_HIGH = 41,
    PLAYER_CONDITION_FATIGUE_MAX = 42,
};

// Q16 offsets, planar velocity and vertical motion of the held graphic.
// The native renderer accepts state 1; retain the full stored state byte.
struct PlayerHeldGraphic
{
    u8 state;
    u8 shadow_visible;
    i32 x_offset;
    i32 y_offset;
    i32 x_velocity;
    i32 y_velocity;
    i32 height;
    i32 vertical_velocity;

    PlayerHeldGraphic()
        : state(0), shadow_visible(0), x_offset(0), y_offset(0),
          x_velocity(0), y_velocity(0), height(0), vertical_velocity(0) {}

    void SetPosition(i32 x, i32 y, i32 z)
    {
        x_offset = x;
        y_offset = y;
        height = z;
    }

    void SetVelocity(i32 x, i32 y, i32 z)
    {
        x_velocity = x;
        y_velocity = y;
        vertical_velocity = z;
    }
};

#pragma interface "player_actor.hh"

struct PlayerActor : PlayerActorBase {
    PlayerActor(GameObject * world, GameStateSaveImage * save);
    virtual ~PlayerActor();
    virtual void Update(EntityUpdateContext const & context);
    virtual Box GetBox() const;
    virtual EntityVisualController * CreateVisualController();
    virtual void vfunc_10();
    virtual void UpdateWhileSuspended(EntityUpdateContext const & context);
    virtual void SuspendNormalUpdates();
    virtual void ResumeNormalUpdates();
    // Shadow values other than 0 and 1 leave the existing flag unchanged.
    void SetHeldGraphic(u32 resource_index, i32 shadow);
    void ShowSelectedToolGraphic();
    void RefreshHeldItemGraphic();
    void HideHeldGraphic();
    Product GetHeldProduct() const;
    u32 GetToolFatiguePenalty() const;
    void BeginToolUse();
    void AdvanceToolCharge();
    void InitializeToolCharge();
    void UpdateEmoteInput(HardwareInputState * input);
    void UpdateToolSelectionInput(HardwareInputState * input);
    void SelectNearestAnimal(AnimalInteractionPredicate predicate);
    AnimalActor * GetSelectedAnimal() const;
    void OrientOffset(PlayerOffset & offset, i32 facing) const;
    void PickUpDog();
    void PickUpChicken(u8 slot);
    void PickUpBasket();
    void PickUpActorGraphic(u16 graphic_index);
    void PickUpRucksackItem(RucksackItem const & item, bool wrapped);
    void CycleRucksackWhileHolding(bool front);
    void CycleRucksackWhileEmptyHanded(bool front);
    void StoreHeldItemInRucksack();
    bool IsSelectedToolCursed() const;
    void CycleSelectedTool(bool front);
    void UpdateAction(HardwareInputState * input, bool minute_advanced);
    u32 SelectActionAnimation();
    PlayerHeldGraphic * GetHeldGraphic();
    u32 IsActionTargetEntityId(u32 entity_id) const;
    bool IsOnOverworld() const;
    /* vt+3C */ virtual u8 vfunc_3C() const;
    /* vt+40 */ virtual bool IsRidingHorse() const;
    /* vt+44 */ virtual bool IsHoldingTool();
    /* vt+48 */ virtual bool TryShipHeldItem();
    /* vt+4C */ virtual void ThrowHeldItem();
    /* vt+50 */ virtual void UseHeldItem();
    /* vt+54 */ virtual void ClearHeldItem();
    /* vt+58 */ virtual void EatFood(Food const & food);
    /* vt+5C */ virtual bool SetHeldItem(RucksackItem const & item, bool wrapped);
    /* vt+60 */ virtual bool GiveBasket();
    /* vt+64 */ virtual bool ChangeStaminaAndFatigue(MaryStaminaDelta stamina_delta,
        MaryFatigueDelta fatigue_delta);
    /* vt+68 */ virtual void BeginHoldingActorGraphic(u16 animation_id);
    // Paired player hooks prepare and restore direct script animation control.
    /* vt+6C */ virtual void PrepareForScriptedAnimation();
    /* vt+70 */ virtual void RestoreAfterScriptedAnimation();
    /* vt+74 */ virtual void ShowHoldingTool(MaryItemToolId tool_id);
    /* vt+78 */ virtual MaryAnimalSlotIndex GetInteractingAnimalIndex();
    /* vt+7C */ virtual void ObtainMysticBerry();
    /* vt+80 */ virtual void ObtainPowerBerry();
    /* vt+84 */ virtual MaryHeldItemKind GetPresentedItemKind();
    /* vt+88 */ virtual i32 GetPresentedItemId();
    /* vt+8C */ virtual i32 IsPresentedItemGiftWrapped();
    /* vt+90 */ virtual FishingCatchResult const * GetCaughtFish();
    // Native byte getter at +0xC1; its gameplay role remains unknown.
    /* vt+94 */ virtual u8 vfunc_94() const;
    // World clock guard, distinct from the player update-suspension byte.
    /* vt+98 */ virtual bool IsClockPausedByAction();
    /* vt+9C */ virtual void SetUpdateSuspended(u8 suspended);
    /* vt+A0 */ virtual u8 GetUpdateSuspended() const;
    /* vt+A4 */ virtual void vfunc_A4();
    /* vt+A8 */ virtual void EnterHotSpringBathingState();
    /* vt+AC */ virtual void ExitHotSpringBathingState();
    u32 FindUnblockedTerrainStepX(MapTerrainView const & map, Box const & bounds,
        i32 step, u32 max_steps);
    u32 FindUnblockedTerrainStepY(MapTerrainView const & map, Box const & bounds,
        i32 step, u32 max_steps);
    u32 GetMaxWateringCanCapacity() const;

    u8 unk_30[4];
    GameStateSaveImage * save_image;
    Farmer * farmer;
    inline bool IsHoldingActorGraphic() const;

    u8 action_state;
    u8 action_timer;
    u8 movement_mode;
    u8 tool_action_kind;
    u8 tool_charge_level;
    u8 tool_charge_count;
    u8 tool_charge_frames;
    u8 unk_43;
    u16 tool_action_animation;
    u8 unk_46[2];
    // Only the active tool uses its targeting view.
    union ToolTarget {
        struct {
            u8 const * ranks;
            u8 rank;
            u8 last_rank;
            u8 swing_step;
            u8 swing_limit;
        } spiral;
        struct {
            i8 first_column;
            i8 first_row;
            // The sweep advances these counters within the packed coordinate word.
            u8 column : 8;
            u8 row : 8;
            u8 columns;
            u8 rows;
        } rectangle;
        struct {
            u8 column;
            u8 end_column;
            u8 active_rows[5];
        } hoe;
    } tool_target;
    u16 hoe_coins;
    bool hoe_power_berry;
    u8 unk_53;
    u16 fishing_elapsed_frames;
    u8 unk_56[2];
    FishingAttemptParameters fishing_attempt;
    FishingCatchResult caught_fish;
    bool action_had_effect;
    u8 whistle_targets;
    bool holding_tool;
    u16 tool_icon_override;
    u8 unk_7E[2];
    i32 action_move_speed_q16;
    // Destination along the facing axis for the farm-field jump.
    i16 field_jump_landing_pixel;
    u8 unk_86[2];
    PlayerHeldGraphic held_graphic;
    u8 unk_A4;
    u8 unk_A5;
    u16 empty_handed_idle_frames;
    MaryHeldItemKind presented_item_kind;
    i32 presented_item_id;
    bool presented_item_wrapped;
    u8 interacting_animal_index;
    u8 selected_animal_entity_id;
    u8 animal_push_timeout;
    u8 animal_push_duration;
    u8 unk_B5[0xB8 - 0xB5];
    // Reapply this velocity until the mounting animation finishes.
    i32 mounting_velocity_x_q16;
    i32 mounting_velocity_y_q16;
    u8 action_active;
    u8 unk_C1;
    u8 update_suspended;
    u8 condition_action;
    u8 footstep_frames;
    u8 item_landing_input_delay;

private:
    PlayerActor();
};

Box GetMountedPlayerBounds(i32 x, i32 y);

struct Tool;

// Crop ids produced by the sowing routine. The original fallback is weeds.
enum SeedCropId {
    SEED_CROP_TURNIP = 0,
    SEED_CROP_POTATO = 1,
    SEED_CROP_CUCUMBER = 2,
    SEED_CROP_STRAWBERRY = 3,
    SEED_CROP_CABBAGE = 4,
    SEED_CROP_TOMATO = 5,
    SEED_CROP_CORN = 6,
    SEED_CROP_ONION = 7,
    SEED_CROP_PUMPKIN = 8,
    SEED_CROP_PINEAPPLE = 9,
    SEED_CROP_EGGPLANT = 10,
    SEED_CROP_CARROT = 11,
    SEED_CROP_SWEET_POTATO = 12,
    SEED_CROP_SPINACH = 13,
    SEED_CROP_GREEN_PEPPER = 14,
    SEED_CROP_MOON_DROP = 15,
    SEED_CROP_PINK_CAT = 16,
    SEED_CROP_MAGIC_BLUE = 17,
    SEED_CROP_MAGIC_RED = 18,
    SEED_CROP_TOY_FLOWER = 19,
    SEED_CROP_GRASS = 20,
    SEED_CROP_WEEDS = 21,
};

EXTERN_C
SeedCropId GetCropForSeed(int tool_id);
u32 AccumulateMaxWateringCanTier(u32 max_tier, Tool const & tool);
EXTERN_C_END

EXTERN_C
void UpdatePlayerPedometer(PlayerActor const & player);
bool IsActorTerrainBlocked(AActorEntity const & actor);
void CheckPlayerCollectionEvents(PlayerActor const & player);
// Front-facing rectangle used by actor interaction and range selection.
// Invalid directions produce the original zero rectangle.
Box GetActorInteractionBounds(AActorEntity const & actor, i32 facing);
EXTERN_C_END

struct PlayerToolActionParameters
{
    u16 animation;
    u16 sound;
    i8 stamina_delta;
    i8 cursed_stamina_delta;
    u8 unk_06;
    u8 unk_07;
};

extern "C" char const gText_NotAvailable[];
extern "C" u32 const gPlayerCollisionEntitySlots[];
extern "C" u32 const gRunningPlayerCollisionEntitySlots[];
extern "C" u16 const gPlayerToolChargeAnimations[6][7];
extern "C" PlayerToolActionParameters const gPlayerToolActionParameters[6][7];
extern "C" AnimalInteractionPredicate const gAnimalToolHitPredicate;
extern "C" u8 const gPlayerToolEffectReachByChargeLevel[];
extern "C" u8 const gPlayerFootstepIntervalsByMovementMode[];
extern "C" AnimalInteractionPredicate const gCowMiraclePotionPredicate;
extern "C" AnimalInteractionPredicate const gSheepMiraclePotionPredicate;
extern "C" AnimalInteractionPredicate const gAnimalBrushPredicate;
extern "C" AnimalInteractionPredicate const gAnimalMilkPredicate;
extern "C" AnimalInteractionPredicate const gAnimalShearPredicate;
extern "C" AnimalInteractionPredicate const gAnimalMedicinePredicate;
extern "C" u8 const gWateringCanCapacityByTier[];
extern "C" u32 const gSpringMineCollectionProducts[9];
extern "C" u32 const gLakeMineCollectionProducts[14];
extern "C" i32 const gPlayerSpritePaletteKinds[3];
extern "C" i32 const gFarmingTutorialPlayerSpritePaletteKinds[];
extern "C" u8 const gPlayerToolSpiralRanks[][15];

extern char const gCppRuntimeError_AnimalDataSecond[];

#endif // PLAYER_ACTOR_HH
