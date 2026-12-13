#include "entity_auxiliary_sprites.hh"
#include "world_prop_entities.hh"

#include "money_account.hh"
#include "rucksack.hh"
#include "prelude.h"
#include "map_terrain.hh"
#include "player_actor.hh"
#include "animal_actor.hh"
#include "npc_entity.hh"
#include "hardware_input.hh"
#include "farming_tutorial_player.hh"
#include "farming_tutorial_world.hh"
#include "entity_actor.hh"
#include "fomt_constants.hh"
#include "map_data.hh"
#include "item.hh"
#include "mine_item_codes.h"
#include <stdlib.h>
#include "game_state.hh"
#include "entity_ui.hh"
#include <string.h>
#include "game_scene.hh"
#include "game_scene_actions.hh"
#include "game_scene_script_queue.hh"
#include "farmer.hh"
#include "thumb_register_scope.h"
#include <new>

#include "data/scripts/fomt_scripts.mary.h"

inline void PlayerSpriteSlots::Push(PlayerSpriteSlot const & slot)
{
        if (count < CAPACITY) {
            new (End()) PlayerSpriteSlot(slot);
            ++count;
        }
    }

#include FOMT_TEXT_INCLUDE(player_actor.cc)

// This contiguous block immediately precedes the existing Entity-UI data.
// Native callers establish the widths and offsets below; unresolved fields keep
// their original gUnk names instead of receiving speculative game meanings.

extern "C" u32 const gPlayerCollisionEntitySlots[] ALIGN(4) = {
    0x00000001, 0x00000002, 0x00000003, 0x00000004, 0x00000005,
    0x00000006, 0x00000007, 0x00000008, 0x00000009, 0x0000000A,
    0x0000000B, 0x0000000C, 0x0000000D, 0x0000000E, 0x0000000F,
    0x00000010, 0x00000011, 0x00000012, 0x00000013, 0x00000014,
    0x00000015, 0x00000016, 0x00000017, 0x00000018, 0x00000019,
    0x0000001A, 0x0000001B, 0x0000001C, 0x0000001D, 0x0000001E,
    0x0000001F, 0x00000020, 0x00000021, 0x00000022, 0x00000023,
    0x0000002C, 0x00000036, 0x00000037, 0x00000038, 0x00000039,
    0x0000003A, 0x0000003B, 0x0000003C, 0x0000003D, 0x0000003E,
    0x0000003F, 0x00000040, 0x00000041, 0x00000042, 0x00000043,
    0x00000044, 0x00000045, 0x00000046, 0x00000047, 0x00000048,
    0x00000049, 0x0000004A, 0x00000058, 0x00000059, 0x0000005A,
};

extern "C" u32 const gRunningPlayerCollisionEntitySlots[] ALIGN(1) = {
    0x0000002C, 0x00000036, 0x00000037, 0x00000038, 0x00000039,
    0x0000003A, 0x0000003B, 0x0000003C, 0x0000003D, 0x0000003E,
    0x0000003F, 0x00000040, 0x00000041, 0x00000042, 0x00000043,
    0x00000044, 0x00000045, 0x0000004A, 0x00000058, 0x00000059,
    0x0000005A,
};

extern "C" u16 const gPlayerToolChargeAnimations[6][7] ALIGN(1) = {
    { 0x0166, 0x016A, 0x016E, 0x0172, 0x0176, 0x017A, 0x017E },
    { 0x001A, 0x001E, 0x0022, 0x0026, 0x002A, 0x002E, 0x0032 },
    { 0x01CE, 0x01D2, 0x01D6, 0x01DA, 0x01DE, 0x01E2, 0x01E6 },
    { 0x00C2, 0x00C6, 0x00CA, 0x00CE, 0x00D2, 0x00D6, 0x00DA },
    { 0x009E, 0x00A2, 0x00A6, 0x00AA, 0x00AE, 0x00B2, 0x00B6 },
    { 0x0052, 0x0056, 0x005A, 0x005E, 0x0062, 0x0066, 0x006A },
};

extern "C" PlayerToolActionParameters const gPlayerToolActionParameters[6][7] ALIGN(1) = {
    {
        { 0x018A, 0x006F, -2, -10, 0x00, 0x00 },
        { 0x018A, 0x0070, -3, -15, 0x00, 0x00 },
        { 0x018A, 0x0071, -5, -25, 0x00, 0x00 },
        { 0x0186, 0x0072, -7, -35, 0x00, 0x00 },
        { 0x0182, 0x0073, -10, -50, 0x00, 0x00 },
        { 0x0182, 0x0074, -20, -100, 0x00, 0x00 },
        { 0x0182, 0x0075, -35, 0, 0x00, 0x00 },
    },
    {
        { 0x0036, 0x0084, -2, -10, 0x00, 0x00 },
        { 0x0036, 0x0085, -4, -20, 0x00, 0x00 },
        { 0x0036, 0x0086, -5, -25, 0x00, 0x00 },
        { 0x003A, 0x0087, -8, -40, 0x00, 0x00 },
        { 0x003A, 0x0088, -10, -50, 0x00, 0x00 },
        { 0x003A, 0x0089, -20, -100, 0x00, 0x00 },
        { 0x003A, 0x008A, -10, 0, 0x00, 0x00 },
    },
    {
        { 0x01EE, 0x008B, -2, -10, 0x00, 0x00 },
        { 0x01F6, 0x008C, -4, -20, 0x00, 0x00 },
        { 0x01F6, 0x008D, -6, -30, 0x00, 0x00 },
        { 0x01F6, 0x008E, -8, -40, 0x00, 0x00 },
        { 0x01F6, 0x008F, -10, -50, 0x00, 0x00 },
        { 0x01F2, 0x0090, -20, -100, 0x00, 0x00 },
        { 0x01F2, 0x0091, -30, 0, 0x00, 0x00 },
    },
    {
        { 0x00DE, 0x0076, -2, -10, 0x00, 0x00 },
        { 0x00DE, 0x0077, -3, -15, 0x00, 0x00 },
        { 0x00DE, 0x0078, -4, -20, 0x00, 0x00 },
        { 0x00DE, 0x0079, -5, -25, 0x00, 0x00 },
        { 0x00DE, 0x007A, -7, -35, 0x00, 0x00 },
        { 0x00DE, 0x007B, -10, -100, 0x00, 0x00 },
        { 0x00DE, 0x007C, -40, 0, 0x00, 0x00 },
    },
    {
        { 0x00BA, 0x007D, -2, -10, 0x00, 0x00 },
        { 0x00BA, 0x007E, -4, -20, 0x00, 0x00 },
        { 0x00BA, 0x007F, -5, -25, 0x00, 0x00 },
        { 0x00BE, 0x0080, -8, -40, 0x00, 0x00 },
        { 0x00BE, 0x0081, -10, -50, 0x00, 0x00 },
        { 0x00BE, 0x0082, -15, -100, 0x00, 0x00 },
        { 0x00BE, 0x0083, -20, 0, 0x00, 0x00 },
    },
    {
        { 0x007A, 0x0095, -2, -2, 0x00, 0x00 },
        { 0x007A, 0x0096, -2, -2, 0x00, 0x00 },
        { 0x007A, 0x0097, -2, -2, 0x00, 0x00 },
        { 0x007A, 0x0098, -2, -2, 0x00, 0x00 },
        { 0x007A, 0x0099, -2, -2, 0x00, 0x00 },
        { 0x007A, 0x009A, -2, -2, 0x00, 0x00 },
        { 0x007A, 0x009B, -2, -2, 0x00, 0x00 },
    },
};

extern "C" AnimalInteractionPredicate const gAnimalToolHitPredicate =
    &AnimalActor::CanBeHit;

extern "C" u8 const gPlayerToolEffectReachByChargeLevel[] ALIGN(1) = {
    0x01, 0x02, 0x03, 0x04, 0x06, 0x0C, 0x12,
};

extern "C" u8 const gPlayerFootstepIntervalsByMovementMode[] ALIGN(1) = {
    0x00, 0x18, 0x12, 0x00, 0x00,
};

extern "C" AnimalInteractionPredicate const gCowMiraclePotionPredicate =
    &AnimalActor::CanReceiveCowMiraclePotion;

extern "C" AnimalInteractionPredicate const gSheepMiraclePotionPredicate =
    &AnimalActor::CanReceiveSheepMiraclePotion;

extern "C" AnimalInteractionPredicate const gAnimalBrushPredicate =
    &AnimalActor::CanBeBrushed;

extern "C" AnimalInteractionPredicate const gAnimalMilkPredicate =
    &AnimalActor::CanBeMilked;

extern "C" AnimalInteractionPredicate const gAnimalShearPredicate =
    &AnimalActor::CanBeSheared;

extern "C" AnimalInteractionPredicate const gAnimalMedicinePredicate =
    &AnimalActor::IsSick;

extern "C" u8 const gWateringCanCapacityByTier[] ALIGN(1) = {
    30, 45, 60, 90, 150, 255, 255,
};

extern "C" u32 const gSpringMineCollectionProducts[] ALIGN(1) = {
    PRODUCT_BLACK_GRASS,
    PRODUCT_JUNK_ORE,
    PRODUCT_COPPER,
    PRODUCT_SILVER,
    PRODUCT_GOLD,
    PRODUCT_MYSTRILE,
    PRODUCT_ORICHALC,
    PRODUCT_ADAMANTITE,
    PRODUCT_MYTHIC_STONE,
};

extern "C" u32 const gLakeMineCollectionProducts[] ALIGN(1) = {
    PRODUCT_BLACK_GRASS,
    PRODUCT_JUNK_ORE,
    PRODUCT_PINK_DIAMOND,
    PRODUCT_ALEXANDRITE,
    PRODUCT_MOON_STONE,
    PRODUCT_SAND_ROSE,
    PRODUCT_DIAMOND,
    PRODUCT_EMERALD,
    PRODUCT_RUBY,
    PRODUCT_TOPAZ,
    PRODUCT_PERIDOT,
    PRODUCT_FLUORITE,
    PRODUCT_AGATE,
    PRODUCT_AMETHYST,
};

extern "C" i32 const gPlayerSpritePaletteKinds[] ALIGN(1) = {
    0x00000000, 0x00000002, 0x00000005,
};

extern "C" i32 const gFarmingTutorialPlayerSpritePaletteKinds[] ALIGN(1) = {
    0x00000000, 0x00000002, 0x00000005,
};

// Rank of each tile in the tool action spiral, centered at [7][7].
// Native lookup searches 225 bytes and decodes coordinates with stride 15.
extern "C" u8 const gPlayerToolSpiralRanks[][15] ALIGN(1) = {
    { 0xE0, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF, 0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6 },
    { 0xDF, 0xA8, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F, 0x80, 0x81, 0x82, 0x83, 0x84, 0xB7 },
    { 0xDE, 0xA7, 0x78, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x85, 0xB8 },
    { 0xDD, 0xA6, 0x77, 0x50, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x5B, 0x86, 0xB9 },
    { 0xDC, 0xA5, 0x76, 0x4F, 0x30, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x39, 0x5C, 0x87, 0xBA },
    { 0xDB, 0xA4, 0x75, 0x4E, 0x2F, 0x18, 0x09, 0x0A, 0x0B, 0x0C, 0x1F, 0x3A, 0x5D, 0x88, 0xBB },
    { 0xDA, 0xA3, 0x74, 0x4D, 0x2E, 0x17, 0x08, 0x01, 0x02, 0x0D, 0x20, 0x3B, 0x5E, 0x89, 0xBC },
    { 0xD9, 0xA2, 0x73, 0x4C, 0x2D, 0x16, 0x07, 0x00, 0x03, 0x0E, 0x21, 0x3C, 0x5F, 0x8A, 0xBD },
    { 0xD8, 0xA1, 0x72, 0x4B, 0x2C, 0x15, 0x06, 0x05, 0x04, 0x0F, 0x22, 0x3D, 0x60, 0x8B, 0xBE },
    { 0xD7, 0xA0, 0x71, 0x4A, 0x2B, 0x14, 0x13, 0x12, 0x11, 0x10, 0x23, 0x3E, 0x61, 0x8C, 0xBF },
    { 0xD6, 0x9F, 0x70, 0x49, 0x2A, 0x29, 0x28, 0x27, 0x26, 0x25, 0x24, 0x3F, 0x62, 0x8D, 0xC0 },
    { 0xD5, 0x9E, 0x6F, 0x48, 0x47, 0x46, 0x45, 0x44, 0x43, 0x42, 0x41, 0x40, 0x63, 0x8E, 0xC1 },
    { 0xD4, 0x9D, 0x6E, 0x6D, 0x6C, 0x6B, 0x6A, 0x69, 0x68, 0x67, 0x66, 0x65, 0x64, 0x8F, 0xC2 },
    { 0xD3, 0x9C, 0x9B, 0x9A, 0x99, 0x98, 0x97, 0x96, 0x95, 0x94, 0x93, 0x92, 0x91, 0x90, 0xC3 },
    { 0xD2, 0xD1, 0xD0, 0xCF, 0xCE, 0xCD, 0xCC, 0xCB, 0xCA, 0xC9, 0xC8, 0xC7, 0xC6, 0xC5, 0xC4 },
};

// Native action-state values, independent of sprite-animation resource IDs.
static inline bool IsActionInRange(i32 state, i32 first, i32 last)
{
    if (state > last || state < first)
        return false;
    return true;
}

SeedCropId GetCropForSeed(int tool_id)
{
    switch (tool_id) {
    case ITEM_TOOL_SEEDS_TURNIP: return SEED_CROP_TURNIP;
    case ITEM_TOOL_SEEDS_POTATO: return SEED_CROP_POTATO;
    case ITEM_TOOL_SEEDS_CUCUMBER: return SEED_CROP_CUCUMBER;
    case ITEM_TOOL_SEEDS_STRAWBERRY: return SEED_CROP_STRAWBERRY;
    case ITEM_TOOL_SEEDS_CABBAGE: return SEED_CROP_CABBAGE;
    case ITEM_TOOL_SEEDS_TOMATO: return SEED_CROP_TOMATO;
    case ITEM_TOOL_SEEDS_CORN: return SEED_CROP_CORN;
    case ITEM_TOOL_SEEDS_ONION: return SEED_CROP_ONION;
    case ITEM_TOOL_SEEDS_PUMPKIN: return SEED_CROP_PUMPKIN;
    case ITEM_TOOL_SEEDS_PINEAPPLE: return SEED_CROP_PINEAPPLE;
    case ITEM_TOOL_SEEDS_EGGPLANT: return SEED_CROP_EGGPLANT;
    case ITEM_TOOL_SEEDS_CARROT: return SEED_CROP_CARROT;
    case ITEM_TOOL_SEEDS_SWEET_POTATO: return SEED_CROP_SWEET_POTATO;
    case ITEM_TOOL_SEEDS_SPINACH: return SEED_CROP_SPINACH;
    case ITEM_TOOL_SEEDS_GREEN_PEPPER: return SEED_CROP_GREEN_PEPPER;
    case ITEM_TOOL_SEEDS_GRASS: return SEED_CROP_GRASS;
    case ITEM_TOOL_SEEDS_MOON_DROP: return SEED_CROP_MOON_DROP;
    case ITEM_TOOL_SEEDS_PINK_CAT: return SEED_CROP_PINK_CAT;
    case ITEM_TOOL_SEEDS_MAGIC:
    {
        // Preserve the original random arithmetic and byte-sized choice.
        u8 choice = rand() % 1000 / 10;
        if (choice <= 4)
            return SEED_CROP_MAGIC_RED;
        return SEED_CROP_MAGIC_BLUE;
    }
    case ITEM_TOOL_SEEDS_TOY_FLOWER: return SEED_CROP_TOY_FLOWER;
    default: return SEED_CROP_WEEDS;
    }
}

u32 AccumulateMaxWateringCanTier(u32 max_tier, Tool const & tool)
{
    u32 tier;
    switch (tool.GetId()) {
    case ITEM_TOOL_WATERING_CAN_IRON: tier = 0; break;
    case ITEM_TOOL_WATERING_CAN_COPPER: tier = 1; break;
    case ITEM_TOOL_WATERING_CAN_SILVER: tier = 2; break;
    case ITEM_TOOL_WATERING_CAN_GOLD: tier = 3; break;
    case ITEM_TOOL_WATERING_CAN_MYSTRILE: tier = 4; break;
    case ITEM_TOOL_WATERING_CAN_CURSED:
    case ITEM_TOOL_WATERING_CAN_BLESSED: tier = 5; break;
    case ITEM_TOOL_WATERING_CAN_MYTHIC: tier = 6; break;
    default: return max_tier;
    }
    if (tier > max_tier)
        max_tier = tier;
    return max_tier;
}

extern "C" Vec2 GetTerrainEscapeOffset(MapTerrainView const & map, Box const & box)
{
    bool probe_result = IsMapTerrainBoxBlocked(map, box);
    if (probe_result) {
        enum { TILE_PIXELS = 8 };
        i32 const up = ~((box.y2 - 1) & (TILE_PIXELS - 1));
        i32 const down = TILE_PIXELS - (box.y1 & (TILE_PIXELS - 1));
        i32 const left = ~((box.x2 - 1) & (TILE_PIXELS - 1));
        i32 const right = TILE_PIXELS - (box.x1 & (TILE_PIXELS - 1));

        if (!IsMapTerrainBoxBlocked(map, box.Moved(0, up)))
            return Vec2(0, up);
        if (!IsMapTerrainBoxBlocked(map, box.Moved(0, down)))
            return Vec2(0, down);
        if (!IsMapTerrainBoxBlocked(map, box.Moved(left, 0)))
            return Vec2(left, 0);
        if (!IsMapTerrainBoxBlocked(map, box.Moved(right, 0)))
            return Vec2(right, 0);
        if (!IsMapTerrainBoxBlocked(map, box.Moved(left, up)))
            return Vec2(left, up);
        if (!IsMapTerrainBoxBlocked(map, box.Moved(right, up)))
            return Vec2(right, up);
        if (!IsMapTerrainBoxBlocked(map, box.Moved(left, down)))
            return Vec2(left, down);
        probe_result = !IsMapTerrainBoxBlocked(map, box.Moved(right, down));
        if (probe_result)
            return Vec2(right, down);
    }
    // The original-box check or the last escape probe yielded zero.
    return Vec2(probe_result, probe_result);
}

extern "C" void PlayerActorConstructionHook(PlayerActor * self);

enum { NO_SELECTED_ANIMAL = 100 };

PlayerActor::PlayerActor(GameObject * world, GameStateSaveImage * save)
    : PlayerActorBase(world, save), save_image(save), farmer(&save->farmer),
      action_state(0), action_timer(0), movement_mode(0), tool_action_kind(PLAYER_TOOL_ACTION_NONE),
      tool_charge_level(0), tool_charge_count(0), tool_charge_frames(0), tool_action_animation(0),
      caught_fish(gText_NotAvailable), action_had_effect(0), whistle_targets(0), holding_tool(false),
      tool_icon_override(0xFFFF), action_move_speed_q16(0), held_graphic(),
      unk_A4(1), empty_handed_idle_frames(0), presented_item_kind(HELD_ITEM_KIND_NONE),
      presented_item_id(-1), presented_item_wrapped(false), interacting_animal_index(0),
      selected_animal_entity_id(NO_SELECTED_ANIMAL), animal_push_timeout(0), animal_push_duration(0),
      action_active(0), unk_C1(0),
      update_suspended(false), condition_action(0), footstep_frames(0), item_landing_input_delay(0)
{
    PlayerActorConstructionHook(this);
    SetAnimIfChanged(static_cast<u16>(SelectActionAnimation()));
}

PlayerActor::~PlayerActor()
{
    SetFarmerLocation(*farmer, GetLocation());

    HeldItem const & held = farmer->held_item;
    if (!IsHeldItemEmpty(&held)) {
        switch (held.GetKind()) {
        case HeldItem::KIND_FOOD:
        case HeldItem::KIND_ACTOR_GRAPHIC:
            break;
        case HeldItem::KIND_ARTICLE:
            if (held.GetArticle().GetId() == ITEM_ARTICLE_BALL)
                save_image->ball_location = AEntity::GetLocation();
            break;
        case HeldItem::KIND_DOG:
            save_image->dog.SetLocation(GetLocation());
            break;
        case HeldItem::KIND_CHICKEN: {
            Chicken * chicken = save_image->farm.coop.GetChicken(GetHeldChickenSlot(&held));
            if (chicken != nullptr)
                chicken->SetLocation(GetLocation());
            break;
        }
        case HeldItem::KIND_BASKET:
            save_image->shipping_basket.SetLocation(AEntity::GetLocation());
            break;
        }
    }
}

EntityVisualController * PlayerActor::CreateVisualController()
{
    u32 priority = 2;
    if (location_map == MAP_MINERAL_CLINIC_1F) {
        u32 collapse_state = save_image->event_state.player_collapse_recovery_event_state;
        if (collapse_state == EVENT_LIFECYCLE_IN_PROGRESS
            || save_image->event_state.IsActiveRomanceEvent(VAR_KAREN_YELLOW_HEART_EVENT_STATE))
            priority = 1;
    }
    unk_21 = priority;
    return new PlayerSpriteController(this);
}

void PlayerActor::vfunc_10()
{
    AEntity::vfunc_10();
    RefreshHeldItemGraphic();
}

Box PlayerActor::GetBox() const
{
    if (IsRidingHorse())
    {
        Box bounds(-7, -9, 7, 5, x_q16 >> 16, y_q16 >> 16);
        return bounds;
    }
    else
    {
        Box bounds = AActorEntity::GetBox();
        return bounds;
    }
}

void PlayerActor::SuspendNormalUpdates()
{
    normal_update_suspended = true;
    StopActorSpriteEffect(*this);
}

void PlayerActor::ResumeNormalUpdates()
{
    normal_update_suspended = false;
    StopActorSpriteEffect(*this);
}

void PlayerActor::vfunc_A4()
{
    action_state = 0;
    movement_mode = 0;
    empty_handed_idle_frames = 0;
}

void PlayerActor::EnterHotSpringBathingState()
{
    action_state = 8;
    action_timer = 0xFF;
}

void PlayerActor::ExitHotSpringBathingState()
{
    action_state = 0;
}

bool PlayerActor::IsClockPausedByAction()
{
    if (!IsNormalUpdateSuspended())
        return IsActionInRange(action_state, 0x24, 0x2A);
    return false;
}

static inline void MoveTerrainProbeBoxX(Box & box, i32 step)
{
    box.x1 += step;
    box.x2 += step;
}

static inline void MoveTerrainProbeBoxY(Box & box, i32 step)
{
    box.y1 += step;
    box.y2 += step;
}

extern "C" void UpdatePlayerMovementAndCollision(PlayerActor * player);

struct PlayerStepCorners {
    enum { CAPACITY = 4 };

    u32 count;
    u8 storage[CAPACITY * sizeof(Vec2)] ALIGN(__alignof__(Vec2));

    Vec2 * Begin()
    {
        return reinterpret_cast<Vec2 *>(storage);
    }

    Vec2 * End()
    {
        // Preserve the Thumb address arithmetic through the count field.
        return reinterpret_cast<Vec2 *>(reinterpret_cast<uptr>(this) +
            offsetof(PlayerStepCorners, storage) + count * sizeof(Vec2));
    }

    void Append(Vec2 const & corner)
    {
        if (count < CAPACITY) {
            Vec2 * slot = End();
            std::construct(slot, corner);
            ++count;
        }
    }
};

struct PlayerUpdateFrame {
    PlayerStepCorners corners;
    u8 terrain_result[sizeof(MapTerrainView)] ALIGN(4);
    Box returned_box;
    Box bounds;
    u8 corner_inputs[8][sizeof(Vec2)] ALIGN(__alignof__(Vec2));
    GameSceneScriptRequest request;
    u8 goddess_tool[sizeof(Tool)];
    u8 kappa_tool[sizeof(Tool)];
};

static inline Vec2 * ConstructPlayerStepCorner(void * storage, i32 x, i32 y)
{
    return new (storage) Vec2(x, y);
}

void PlayerActor::Update(EntityUpdateContext const & context)
{
    PlayerUpdateFrame frame;
    UpdateAction(context.input, context.minute_advanced);
    UpdatePlayerMovementAndCollision(this);

    u32 animation = static_cast<u16>(SelectActionAnimation());
    if (anim_id != animation)
        SetAnim(animation);
    if (animation_countdown)
        animation_countdown--;
    else
        animation_countdown = animation_reload;
    if (unk_10.Get())
        unk_10.Get()->Update();

    if ((x_speed_q16 || y_speed_q16) && action_state != 0x35) {
        {
            // Keep the GetBox virtual entry after the result address in the call sequence.
            typedef void (*ReadBounds)(Box *, PlayerActor const *);
            enum {
                VTableOffset = sizeof(AEntity) - sizeof(ReadBounds const *),
                GetBoxSlot = 0x0C / sizeof(ReadBounds),
            };
            ReadBounds const * table = *reinterpret_cast<ReadBounds const * const *>(
                reinterpret_cast<u8 *>(this) + VTableOffset);
            Box * result = &frame.returned_box;
            asm ("" : "+l"(result) : "l"(table));
            table[GetBoxSlot](result, this);
        }

        frame.bounds = frame.returned_box;
        Box * bounds = &frame.bounds;
        frame.corners.count = 0;
        switch (facing) {
        case FACING_DOWN:
            frame.corners.Append(*ConstructPlayerStepCorner(
                frame.corner_inputs[0], bounds->x1, bounds->y2 - 1));
            frame.corners.Append(*ConstructPlayerStepCorner(
                frame.corner_inputs[1], bounds->x2 - 1, bounds->y2 - 1));
            break;
        case FACING_UP:
            frame.corners.Append(*ConstructPlayerStepCorner(
                frame.corner_inputs[2], bounds->x1, bounds->y1));
            frame.corners.Append(*ConstructPlayerStepCorner(
                frame.corner_inputs[3], bounds->x2 - 1, bounds->y1));
            break;
        case FACING_LEFT:
            frame.corners.Append(*ConstructPlayerStepCorner(
                frame.corner_inputs[4], bounds->x1, bounds->y1));
            frame.corners.Append(*ConstructPlayerStepCorner(
                frame.corner_inputs[5], bounds->x1, bounds->y2 - 1));
            break;
        case FACING_RIGHT:
            frame.corners.Append(*ConstructPlayerStepCorner(
                frame.corner_inputs[6], bounds->x2 - 1, bounds->y1));
            frame.corners.Append(*ConstructPlayerStepCorner(
                frame.corner_inputs[7], bounds->x2 - 1, bounds->y2 - 1));
            break;
        }

        GameObject * world;
        MapTerrainView * returned_terrain;
        {
            u32 map_id = location_map;
            // Keep the world address separate from the terrain result slot.
            THUMB_REGISTER_SCOPE(1, world = GetGameWorld(*this));
            returned_terrain = new (frame.terrain_result) MapTerrainView(world->GetMapTerrain(map_id));
        }

        MapTerrainView * terrain = returned_terrain;
        u32 corner_index = 0;
        FieldRenderTileAttributes const * attributes;
        u32 width;
        Vec2 * corner;
        if (corner_index < frame.corners.count) {
            attributes = terrain->attributes;
            width = terrain->width;
            corner = frame.corners.Begin();
        }
        while (corner_index < frame.corners.count) {
            i32 x = corner->x >> 3;
            i32 y = corner->y >> 3;
            FieldRenderTileAttributes const * tile;
            if (attributes && static_cast<u32>(x) <= width &&
                static_cast<u32>(y) <= terrain->height) {
                u8 const * indices = terrain->indices;
                u32 offset = y * width + x;
                if (indices)
                    offset = indices[offset];
                // Keep the selected tile in the original Thumb register.
                THUMB_REGISTER_SCOPE(5, tile = attributes + offset);
            } else {
                tile = nullptr;
            }
            if (tile && (tile->bits & FieldRenderTileAttributes::STEP_SCRIPT_MASK)) {
                {
                    world->QueueScript(frame.request.Assign(tile->fields.step_script_id, 0), 0);
                }
                break;
            }
            corner++;
            corner_index++;
        }
        Vec2 * end = frame.corners.End();
        Vec2 * begin = frame.corners.Begin();
        destroy_ptrs(begin, end);
    }

    if (context.minute_advanced) {
        ToolStack const * held_tool = &save_image->farmer.held_tool;
        if (!held_tool->IsEmpty()) {
            Tool tool = held_tool->GetTool();
            Tool * goddess = new (frame.goddess_tool) Tool(tool);
            if (goddess->GetId() == ITEM_TOOL_GEM_GODDESS)
                ChangeStaminaAndFatigue(1, 0);
        }
        if (!held_tool->IsEmpty()) {
            Tool tool = held_tool->GetTool();
            Tool * kappa = new (frame.kappa_tool) Tool(tool);
            if (kappa->GetId() == ITEM_TOOL_GEM_KAPPA && func_0800EE2C(save_image->farmer))
                ChangeStaminaAndFatigue(0, -1);
        }
    }
}

void PlayerActor::UpdateWhileSuspended(EntityUpdateContext const & context)
{
    unk_C1 = 0;
    if (!update_suspended) {
        if (action_active) {
            UpdateAction(nullptr, false);
            u16 animation = static_cast<u16>(SelectActionAnimation());
            if (anim_id != animation)
                SetAnim(animation);
        }
        AActorEntity::UpdateWhileSuspended(context);
    }
}

bool PlayerActor::ChangeStaminaAndFatigue(MaryStaminaDelta stamina_delta,
    MaryFatigueDelta fatigue_delta)
{
    if (save_image->scripted_npc_control != 0)
        return false;
    PlayerSpriteController * visual = static_cast<PlayerSpriteController *>(unk_10.Get());
    if (visual != nullptr)
        visual->palette_refresh_requested = 1;
    u32 stamina_before = GetFarmerStamina(*farmer);
    u32 maximum_stamina = GetFarmerMaxStamina(*farmer);
    AdjustFarmerStamina(*farmer, stamina_delta);
    u32 stamina = GetFarmerStamina(*farmer);
    u32 fatigue_before = GetFarmerFatigue(*farmer);
    AdjustFarmerFatigue(*farmer, fatigue_delta);
    u32 fatigue = GetFarmerFatigue(*farmer);
    if (stamina_delta > 0 || fatigue_delta < 0) {
        switch (condition_action) {
        case PLAYER_CONDITION_STAMINA_HALF:
            if (stamina > maximum_stamina / 2)
                condition_action = 0;
            break;
        case PLAYER_CONDITION_STAMINA_FIFTH:
            if (stamina > maximum_stamina / 5)
                condition_action = 0;
            break;
        case PLAYER_CONDITION_STAMINA_TWENTIETH:
            if (stamina > maximum_stamina / 20)
                condition_action = 0;
            break;
        case PLAYER_CONDITION_STAMINA_EMPTY:
            if (stamina != 0)
                condition_action = 0;
            break;
        case PLAYER_CONDITION_FATIGUE_HALF:
            if (fatigue <= 49)
                condition_action = 0;
            break;
        case PLAYER_CONDITION_FATIGUE_HIGH:
            if (fatigue <= 79)
                condition_action = 0;
            break;
        case PLAYER_CONDITION_FATIGUE_MAX:
            if (fatigue != 100)
                condition_action = 0;
            break;
        }
    }
    if (fatigue_before != 100 && fatigue == 100) {
        condition_action = PLAYER_CONDITION_FATIGUE_MAX;
        return true;
    }
    if (fatigue_before <= 79 && fatigue > 79)
        condition_action = PLAYER_CONDITION_FATIGUE_HIGH;
    else if (fatigue_before <= 49 && fatigue > 49)
        condition_action = PLAYER_CONDITION_FATIGUE_HALF;
    else if (stamina_before != 0 && stamina == 0)
        condition_action = PLAYER_CONDITION_STAMINA_EMPTY;
    else if (stamina_before > maximum_stamina / 20 && stamina <= maximum_stamina / 20)
        condition_action = PLAYER_CONDITION_STAMINA_TWENTIETH;
    else if (stamina_before > maximum_stamina / 5 && stamina <= maximum_stamina / 5)
        condition_action = PLAYER_CONDITION_STAMINA_FIFTH;
    else if (stamina_before > maximum_stamina / 2 && stamina <= maximum_stamina / 2)
        condition_action = PLAYER_CONDITION_STAMINA_HALF;
    return false;
}

u32 PlayerActor::FindUnblockedTerrainStepX(MapTerrainView const & map, Box const & bounds,
    i32 step, u32 max_steps)
{
    Box moved = bounds;
    u32 count;
    for (count = 1; count <= max_steps; ++count) {
        MoveTerrainProbeBoxX(moved, step);
        if (!IsMapTerrainBoxBlocked(map, moved))
            break;
    }
    return count;
}

u32 PlayerActor::FindUnblockedTerrainStepY(MapTerrainView const & map, Box const & bounds,
    i32 step, u32 max_steps)
{
    Box moved = bounds;
    u32 count;
    for (count = 1; count <= max_steps; ++count) {
        MoveTerrainProbeBoxY(moved, step);
        if (!IsMapTerrainBoxBlocked(map, moved))
            break;
    }
    return count;
}

extern "C" bool CanPlayerLeapFromFarmField(PlayerActor const *,
    MapTerrainView const & terrain, i32 direction, Box const & bounds)
{
    Box field(272, 176, Farm::FIELD_WIDTH * 16, Farm::FIELD_HEIGHT * 16, 1);
    if (((field.x1 - bounds.x2) & (bounds.x1 - field.x2)
        & (field.y1 - bounds.y2) & (bounds.y1 - field.y2)) < 0) {
        switch (direction) {
        case FACING_DOWN:
            if (!IsMapTerrainBoxBlocked(terrain, bounds.Moved(0, bounds.y2 - bounds.y1 + 16)))
                return true;
            break;
        case FACING_UP:
            if (!IsMapTerrainBoxBlocked(terrain, bounds.Moved(0, -(bounds.y2 - bounds.y1 + 16))))
                return true;
            break;
        case FACING_LEFT:
            if (!IsMapTerrainBoxBlocked(terrain, bounds.Moved(-(bounds.x2 - bounds.x1 + 16), 0)))
                return true;
            break;
        case FACING_RIGHT:
            if (!IsMapTerrainBoxBlocked(terrain, bounds.Moved(bounds.x2 - bounds.x1 + 16, 0)))
                return true;
            break;
        }
    }
    return false;
}

static inline u32 * ShorterTerrainStep(u32 * left, u32 * right)
{
    return *left > *right ? right : left;
}

static inline void SetTerrainSlideBox(i32 x1, i32 y1, i32 x2, i32 y2,
    i32 dx, i32 dy, Box * result)
{
    result->x1 = dx + x1;
    result->y1 = dy + y1;
    result->x2 = dx + x2;
    result->y2 = dy + y2;
}

extern "C" void ResolvePlayerTerrainMovement(PlayerActor * player, i32 direction, i32 distance)
{
    enum { MaxSlideProbe = 8, MaxSlideBeforeJump = 3 };

    i32 clipped;
    // Keep the probe boxes in the original Thumb stack order.
    Box leading_probe;
    Box upper_probe;
    Box left_probe;
    Box right_probe;
    Box lower_probe;
    Box * probe;

    u32 remaining = distance;
    i32 map_id = player->location_map;
    MapTerrainView terrain = GetGameWorld(*player)->GetMapTerrain(map_id);
    // Retain the terrain result address across the four clip paths.
    MapTerrainView const * map = &terrain;
    i32 x = player->GetQ16X() >> 16;
    i32 y = player->GetQ16Y() >> 16;
    Box bounds = player->GetBox();
    switch (direction) {
    case FACING_DOWN:
        clipped = remaining;
        ClipMapTerrainMovement(*map, bounds, &clipped, nullptr, nullptr, nullptr);
        if (clipped != 0) {
            i32 delta = clipped;
            y += delta;
            bounds.y1 += delta;
            bounds.y2 += delta;
            i32 advanced = clipped;
            if (advanced < 0)
                advanced = -advanced;
            remaining -= advanced;
        }
        break;
    case FACING_UP:
        clipped = -remaining;
        ClipMapTerrainMovement(*map, bounds, nullptr, &clipped, nullptr, nullptr);
        if (clipped != 0) {
            i32 delta = clipped;
            y += delta;
            bounds.y1 += delta;
            bounds.y2 += delta;
            i32 advanced = clipped;
            if (advanced < 0)
                advanced = -advanced;
            remaining -= advanced;
        }
        break;
    case FACING_LEFT:
        clipped = -remaining;
        ClipMapTerrainMovement(*map, bounds, nullptr, nullptr, &clipped, nullptr);
        if (clipped != 0) {
            i32 delta = clipped;
            x += delta;
            bounds.x1 += delta;
            bounds.x2 += delta;
            i32 advanced = clipped;
            if (advanced < 0)
                advanced = -advanced;
            remaining -= advanced;
        }
        break;
    case FACING_RIGHT:
        clipped = remaining;
        ClipMapTerrainMovement(*map, bounds, nullptr, nullptr, nullptr, &clipped);
        if (clipped != 0) {
            i32 delta = clipped;
            x += delta;
            bounds.x1 += delta;
            bounds.x2 += delta;
            i32 advanced = clipped;
            if (advanced < 0)
                advanced = -advanced;
            remaining -= advanced;
        }
        break;
    default:
        return;
    }
    // Probe perpendicular to the intended direction only if clipping left some movement.
    if (remaining != 0) {
        i32 slide_direction = direction;
        u32 slide_distance = 0;
        leading_probe = bounds;

        switch (slide_direction) {
        case FACING_DOWN:
            probe = &leading_probe;
            probe->y1 = probe->y1 + 1;
            probe->y2 = probe->y2 + 1;
            break;
        case FACING_UP:
            probe = &leading_probe;
            probe->y1 = probe->y1 - 1;
            probe->y2 = probe->y2 - 1;
            break;
        case FACING_LEFT:
            MoveTerrainProbeBoxX(leading_probe, -1);
            break;
        case FACING_RIGHT:
            probe = &leading_probe;
            probe->x1 = probe->x1 + 1;
            probe->x2 = probe->x2 + 1;
            break;
        }
        // Keep the low-byte collision result test used by the original Thumb code.
        switch (direction) {
        case FACING_DOWN:
        case FACING_UP: {
            u32 across_left = player->FindUnblockedTerrainStepX(*map, leading_probe, -1, MaxSlideProbe);
            slide_distance = across_left;
            if (across_left <= MaxSlideProbe) {
                i32 left_offset = -static_cast<i32>(across_left);
                // Keep the collision-box source and offsets in the original registers.
                THUMB_REGISTER_SCOPE(5, {
                    Box const * source = &bounds;
                    SetTerrainSlideBox(source->x1, source->y1, source->x2, source->y2,
                        left_offset, 0, &left_probe);
                });
                if ((IsMapTerrainBoxBlocked(*map, left_probe) ^ 1) << 24) {
                    slide_direction = FACING_LEFT;
                    break;
                }
            }
            u32 across_right = player->FindUnblockedTerrainStepX(*map, leading_probe, 1, MaxSlideProbe);
            slide_distance = across_right;
            if (across_right <= MaxSlideProbe) {
                // Keep the collision-box source and offsets in the original registers.
                THUMB_REGISTER_SCOPE(5, {
                    Box const * source = &bounds;
                    SetTerrainSlideBox(source->x1, source->y1, source->x2, source->y2,
                        slide_distance, 0, &right_probe);
                });
                if ((IsMapTerrainBoxBlocked(*map, right_probe) ^ 1) << 24)
                    slide_direction = FACING_RIGHT;
            }
            break;
        }
        case FACING_LEFT:
        case FACING_RIGHT: {
            u32 across_up = player->FindUnblockedTerrainStepY(*map, leading_probe, -1, MaxSlideProbe);
            slide_distance = across_up;
            if (across_up <= MaxSlideProbe) {
                i32 up_offset = -static_cast<i32>(across_up);
                // Keep the collision-box source and offsets in the original registers.
                THUMB_REGISTER_SCOPE(5, {
                    Box const * source = &bounds;
                    SetTerrainSlideBox(source->x1, source->y1, source->x2, source->y2,
                        0, up_offset, &upper_probe);
                });
                if ((IsMapTerrainBoxBlocked(*map, upper_probe) ^ 1) << 24) {
                    slide_direction = FACING_UP;
                    break;
                }
            }
            u32 across_down = player->FindUnblockedTerrainStepY(*map, leading_probe, 1, MaxSlideProbe);
            slide_distance = across_down;
            if (across_down <= MaxSlideProbe) {
                // Keep the collision-box source and offsets in the original registers.
                THUMB_REGISTER_SCOPE(5, {
                    Box const * source = &bounds;
                    SetTerrainSlideBox(source->x1, source->y1, source->x2, source->y2,
                        0, slide_distance, &lower_probe);
                });
                if ((IsMapTerrainBoxBlocked(*map, lower_probe) ^ 1) << 24)
                    slide_direction = FACING_DOWN;
            }
            break;
        }
        }
        if ((slide_direction == direction || slide_distance > MaxSlideBeforeJump) &&
            map_id == MAP_FARM && player->movement_mode == 2 &&
            (CanPlayerLeapFromFarmField(player, *map, direction, bounds) << 24)) {
            FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(
                AUDIO_SFX_ENTER_HOT_SPRING);
            i32 jump_distance = 0;
            i32 landing = 0;
            switch (direction) {
            case FACING_DOWN:
                jump_distance = bounds.y2 - bounds.y1 + 16;
                landing = y + jump_distance;
                break;
            case FACING_UP:
                jump_distance = -(bounds.y2 - bounds.y1 + 16);
                landing = y + jump_distance;
                break;
            case FACING_LEFT:
                jump_distance = -(bounds.x2 - bounds.x1 + 16);
                landing = x + jump_distance;
                break;
            case FACING_RIGHT:
                jump_distance = bounds.x2 - bounds.x1 + 16;
                landing = x + jump_distance;
                break;
            }
            u8 action = player->action_state;
            if (action == 0) {
                player->action_state = 0x2C;
                player->action_move_speed_q16 = jump_distance * 0x1000;
                player->field_jump_landing_pixel = landing;
            } else if (action == 7) {
                player->action_state = 0x2D;
                player->action_move_speed_q16 = (jump_distance * 0x10000) / 12;
                player->field_jump_landing_pixel = landing;
            }
        } else if (slide_direction != direction) {
            u32 * step_address = ShorterTerrainStep(&slide_distance, &remaining);
            u32 side_step = *step_address;
            switch (slide_direction) {
            case FACING_DOWN:
                y += side_step;
                break;
            case FACING_UP:
                y -= side_step;
                break;
            case FACING_LEFT:
                x -= side_step;
                break;
            case FACING_RIGHT:
                x += side_step;
                break;
            }
        }
    }
    player->x_q16 = static_cast<u32>(x) << 16;
    player->y_q16 = static_cast<u32>(y) << 16;
}

void PlayerActor::CycleRucksackWhileHolding(bool front)
{
    u32 cycles;
    if (!front)
        cycles = CycleFarmerItemBackward(*farmer);
    else
        cycles = CycleFarmerItemForward(*farmer);
    if (cycles != 0) {
        action_state = 0x13;
        HideHeldGraphic();
        FindActorSoundPlayer(GetGameWorld(*this)->GetSongPlayerPool())->Start(AUDIO_SFX_RUCKSACK_ITEM_TRANSFER);
    }
}

void PlayerActor::CycleRucksackWhileEmptyHanded(bool front)
{
    u32 cycles;
    if (!front)
        cycles = CycleFarmerItemBackward(*farmer);
    else
        cycles = CycleFarmerItemForward(*farmer);
    if (cycles != 0) {
        RefreshHeldItemGraphic();
        action_state = 0x14;
        FindActorSoundPlayer(GetGameWorld(*this)->GetSongPlayerPool())->Start(AUDIO_SFX_RUCKSACK_ITEM_TRANSFER);
    }
}

void PlayerActor::StoreHeldItemInRucksack()
{
    RucksackItem item = MakeRucksackItemFromHeldItem(&farmer->held_item);
    if (!item.IsEmpty()) {
        u32 slot = farmer->rucksack.GetFirstFreeItemSlot();
        if (slot != static_cast<u32>(-1)) {
            farmer->rucksack.GetItemAt(slot) = item;
            ::ClearHeldItem(&farmer->held_item);
            action_state = 0x12;
            HideHeldGraphic();
            FindActorSoundPlayer(GetGameWorld(*this)->GetSongPlayerPool())->Start(AUDIO_SFX_RUCKSACK_ITEM_TRANSFER);
        } else {
            action_state = 4;
        }
    } else {
        action_state = 0;
    }
}

bool PlayerActor::IsSelectedToolCursed() const
{
    ToolStack const & selected = farmer->held_tool;
    if (!selected.IsEmpty()) {
        Tool tool = farmer->GetUpgradedTool(selected.GetTool());
        switch (tool.GetId()) {
        case ITEM_TOOL_SICKLE_CURSED:
        case ITEM_TOOL_HOE_CURSED:
        case ITEM_TOOL_AXE_CURSED:
        case ITEM_TOOL_HAMMER_CURSED:
        case ITEM_TOOL_WATERING_CAN_CURSED:
        case ITEM_TOOL_FISHING_ROD_CURSED:
            return true;
        }
    }
    return false;
}

void PlayerActor::CycleSelectedTool(bool front)
{
    if (IsSelectedToolCursed()) {
        FindActorSoundPlayer(GetGameWorld(*this)->GetSongPlayerPool())->Start(AUDIO_SFX_INCORRECT_ANSWER);
        action_state = 0;
    } else {
        u32 cycles;
        if (!front)
            cycles = CycleFarmerToolBackward(*farmer);
        else
            cycles = CycleFarmerToolForward(*farmer);
        if (cycles != 0) {
            action_state = 0x15;
            action_timer = 20;
            ShowSelectedToolGraphic();
            FindActorSoundPlayer(GetGameWorld(*this)->GetSongPlayerPool())->Start(AUDIO_SFX_STAR_SPARKLE);
        }
    }
}

bool PlayerActor::IsOnOverworld() const
{
    i32 map = GetMap();
    if (map <= static_cast<i32>(MAP_MOTHERS_HILL_SUMMIT))
        return true;
    return false;
}

u32 PlayerActor::GetToolFatiguePenalty() const
{
    u32 penalty = 0;
    if (IsOnOverworld()) {
        u32 weather = save_image->clock.weather_today;
        if (weather == WEATHER_RAIN || weather == WEATHER_SNOW)
            penalty = 1;
    }
    GameTime time = save_image->clock.calendar.time;
    if (time.clock_hour > 21)
        ++penalty;
    if (time.clock_hour <= 5)
        penalty += 2;
    if (GetFarmerStamina(*farmer) == 0)
        penalty += 2;
    if (IsSelectedToolCursed())
        penalty += 10;
    return penalty;
}

extern "C" bool GivePlayerTool(PlayerActor *, Tool const &);
extern "C" void GivePlayerMoney(PlayerActor *, u32 amount);

extern "C" void GivePlayerMineItem(PlayerActor * player, u32 item_code)
{
    switch (item_code) {
    case MINE_ITEM_NONE:
    case MINE_ITEM_DOWN_LADDER:
    default:
        player->action_state = 0;
        break;
    case MINE_ITEM_POWER_BERRY:
        player->ObtainPowerBerry();
        break;
    case MINE_ITEM_SICKLE_CURSED:
        GivePlayerTool(player, Tool(ITEM_TOOL_SICKLE_CURSED));
        break;
    case MINE_ITEM_HOE_CURSED:
        GivePlayerTool(player, Tool(ITEM_TOOL_HOE_CURSED));
        break;
    case MINE_ITEM_AXE_CURSED:
        GivePlayerTool(player, Tool(ITEM_TOOL_AXE_CURSED));
        break;
    case MINE_ITEM_HAMMER_CURSED:
        GivePlayerTool(player, Tool(ITEM_TOOL_HAMMER_CURSED));
        break;
    case MINE_ITEM_WATERING_CAN_CURSED:
        GivePlayerTool(player, Tool(ITEM_TOOL_WATERING_CAN_CURSED));
        break;
    case MINE_ITEM_FISHING_ROD_CURSED:
        GivePlayerTool(player, Tool(ITEM_TOOL_FISHING_ROD_CURSED));
        break;
    case MINE_ITEM_TELEPORT_STONE:
        GivePlayerTool(player, Tool(ITEM_TOOL_TELEPORT_STONE));
        FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_ITEM_OBTAINED);
        break;
    case MINE_ITEM_MONEY:
        GivePlayerMoney(player, rand() % 16 + 5);
        break;
    case MINE_ITEM_BLACK_GRASS:
        player->SetHeldItem(RucksackItem(Food(ITEM_FOOD_BLACK_GRASS)), false);
        break;
    case MINE_ITEM_JUNK_ORE:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_JUNK_ORE)), false);
        break;
    case MINE_ITEM_COPPER:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_COPPER)), false);
        break;
    case MINE_ITEM_SILVER:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_SILVER)), false);
        break;
    case MINE_ITEM_GOLD:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_GOLD)), false);
        break;
    case MINE_ITEM_MYSTRILE:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_MYSTRILE)), false);
        break;
    case MINE_ITEM_ORICHALC:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_ORICHALC)), false);
        break;
    case MINE_ITEM_ADAMANTITE:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_ADAMANTITE)), false);
        break;
    case MINE_ITEM_MOON_STONE:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_MOON_STONE)), false);
        break;
    case MINE_ITEM_SAND_ROSE:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_SAND_ROSE)), false);
        break;
    case MINE_ITEM_PINK_DIAMOND:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_PINK_DIAMOND)), false);
        break;
    case MINE_ITEM_ALEXANDRITE:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_ALEXANDRITE)), false);
        break;
    case MINE_ITEM_MYTHIC_STONE:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_MYTHIC_STONE)), false);
        break;
    case MINE_ITEM_DIAMOND:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_DIAMOND)), false);
        break;
    case MINE_ITEM_EMERALD:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_EMERALD)), false);
        break;
    case MINE_ITEM_RUBY:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_RUBY)), false);
        break;
    case MINE_ITEM_TOPAZ:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_TOPAZ)), false);
        break;
    case MINE_ITEM_PERIDOT:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_PERIDOT)), false);
        break;
    case MINE_ITEM_FLUORITE:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_FLUORITE)), false);
        break;
    case MINE_ITEM_AGATE:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_AGATE)), false);
        break;
    case MINE_ITEM_AMETHYST:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_AMETHYST)), false);
        break;
    case MINE_ITEM_HARVEST_GODDESS_JEWEL:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_HARVEST_GODDESS_JEWEL)), false);
        break;
    case MINE_ITEM_KAPPA_JEWEL:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_KAPPA_JEWEL)), false);
        break;
    case MINE_ITEM_LITHOGRAPH:
        player->SetHeldItem(RucksackItem(Article(ITEM_ARTICLE_LITHOGRAPH)), false);
        break;
    }
}

void PlayerActor::PickUpDog()
{
    SetHeldDog(&farmer->held_item);
    RefreshHeldItemGraphic();
    action_state = 0x11;
    switch (facing) {
    case FACING_LEFT:
        held_graphic.SetPosition(-10 * 0x10000, 0, 12 * 0x10000);
        break;
    case FACING_RIGHT:
        held_graphic.SetPosition(10 * 0x10000, 0, 12 * 0x10000);
        break;
    case FACING_UP:
        held_graphic.SetPosition(0, -10 * 0x10000, 12 * 0x10000);
        break;
    case FACING_DOWN:
        held_graphic.SetPosition(0, 10 * 0x10000, 12 * 0x10000);
        break;
    }
    FindActorSoundPlayer(GetGameWorld(*this)->GetSongPlayerPool())->Start(AUDIO_SFX_PICK_UP_ITEM);
}

void PlayerActor::PickUpChicken(u8 slot)
{
    SetHeldChickenSlot(&farmer->held_item, slot);
    RefreshHeldItemGraphic();
    action_state = 0x11;
    switch (facing) {
    case FACING_LEFT:
        held_graphic.SetPosition(-10 * 0x10000, 0, 12 * 0x10000);
        break;
    case FACING_RIGHT:
        held_graphic.SetPosition(10 * 0x10000, 0, 12 * 0x10000);
        break;
    case FACING_UP:
        held_graphic.SetPosition(0, -10 * 0x10000, 12 * 0x10000);
        break;
    case FACING_DOWN:
        held_graphic.SetPosition(0, 10 * 0x10000, 12 * 0x10000);
        break;
    }
    FindActorSoundPlayer(GetGameWorld(*this)->GetSongPlayerPool())->Start(AUDIO_SFX_PICK_UP_ITEM);
}

void PlayerActor::PickUpBasket()
{
    SetHeldBasket(&farmer->held_item);
    RefreshHeldItemGraphic();
    action_state = 0x11;
    switch (facing) {
    case FACING_LEFT:
        held_graphic.SetPosition(-10 * 0x10000, 0, 12 * 0x10000);
        break;
    case FACING_RIGHT:
        held_graphic.SetPosition(10 * 0x10000, 0, 12 * 0x10000);
        break;
    case FACING_UP:
        held_graphic.SetPosition(0, -10 * 0x10000, 12 * 0x10000);
        break;
    case FACING_DOWN:
        held_graphic.SetPosition(0, 10 * 0x10000, 12 * 0x10000);
        break;
    }
    FindActorSoundPlayer(GetGameWorld(*this)->GetSongPlayerPool())->Start(AUDIO_SFX_PICK_UP_ITEM);
}

void PlayerActor::PickUpActorGraphic(u16 graphic_index)
{
    SetHeldActorGraphicIndex(&farmer->held_item, graphic_index);
    RefreshHeldItemGraphic();
    action_state = 0x11;
    switch (facing) {
    case FACING_LEFT:
        held_graphic.SetPosition(-10 * 0x10000, 0, 12 * 0x10000);
        break;
    case FACING_RIGHT:
        held_graphic.SetPosition(10 * 0x10000, 0, 12 * 0x10000);
        break;
    case FACING_UP:
        held_graphic.SetPosition(0, -10 * 0x10000, 12 * 0x10000);
        break;
    case FACING_DOWN:
        held_graphic.SetPosition(0, 10 * 0x10000, 12 * 0x10000);
        break;
    }
    FindActorSoundPlayer(GetGameWorld(*this)->GetSongPlayerPool())->Start(AUDIO_SFX_PICK_UP_ITEM);
}

void PlayerActor::PickUpRucksackItem(RucksackItem const & item, bool wrapped)
{
    Product product;
    switch (item.GetKind()) {
    case RucksackItem::KIND_FOOD:
        product = Product(item.GetFood());
        break;
    case RucksackItem::KIND_ARTICLE:
        product = Product(item.GetArticle());
        break;
    }
    ShippingBin & shipping = save_image->farm.shipping_bin;
    if (product.GetPrice() && !shipping.IsDisplayEnabled(product.GetId()))
        shipping.ForceEnableDisplay(product.GetId());
    SetHeldItemFromRucksack(&farmer->held_item, item);
    if (wrapped)
        TryWrapHeldItem(&farmer->held_item);
    RefreshHeldItemGraphic();
    action_state = 0x11;
    switch (facing) {
    case FACING_LEFT:
        held_graphic.SetPosition(-10 * 0x10000, 0, 12 * 0x10000);
        break;
    case FACING_RIGHT:
        held_graphic.SetPosition(10 * 0x10000, 0, 12 * 0x10000);
        break;
    case FACING_UP:
        held_graphic.SetPosition(0, -10 * 0x10000, 12 * 0x10000);
        break;
    case FACING_DOWN:
        held_graphic.SetPosition(0, 10 * 0x10000, 12 * 0x10000);
        break;
    }
    FindActorSoundPlayer(GetGameWorld(*this)->GetSongPlayerPool())->Start(AUDIO_SFX_PICK_UP_ITEM);
}

Product PlayerActor::GetHeldProduct() const
{
    HeldItem const & held = save_image->farmer.held_item;
    if (!IsHeldItemEmpty(&held) && !IsHeldItemWrapped(&held)) {
        switch (held.GetKind()) {
        case HeldItem::KIND_FOOD:
            return Product(GetHeldFood(&held));
        case HeldItem::KIND_ARTICLE:
            return Product(held.GetArticle());
        }
    }
    return Product();
}

static inline u32 SelectPlayerActionAnimation(PlayerActor & player)
{
    // Animation indices are group bases; actor facing is applied separately.
    const u32 idle = 402;
    const u32 carrying = 338;
    u32 result = idle;
    player.tool_icon_override = 0xFFFF;
    switch (player.action_state) {
    case 0:
        if (!IsHeldItemEmpty(&player.farmer->held_item)) {
            switch (player.movement_mode) {
            case 0:
                result = carrying;
                break;
            case 1:
                result = 342;
                break;
            case 2:
                result = 334;
                break;
            }
        } else {
            switch (player.movement_mode) {
            case 0:
                result = idle;
                break;
            case 1: {
                u8 pushing = player.animal_push_timeout;
                i32 movement_animation = 306;
                if (!pushing)
                    movement_animation += 148;
                result = movement_animation;
                break;
            }
            case 2: {
                u8 pushing = player.animal_push_timeout;
                i32 movement_animation = 306;
                if (!pushing)
                    movement_animation += 44;
                result = movement_animation;
                break;
            }
            }
        }
        break;
    case 2:
        if (!IsHeldItemEmpty(&player.farmer->held_item)) {
            goto holding;
        } else {
            i32 tool = player.tool_action_kind;
            if (tool <= PLAYER_TOOL_ACTION_FISHING_ROD) {
                if (tool < PLAYER_TOOL_ACTION_SICKLE)
                    goto standing;
                result = gPlayerToolChargeAnimations[tool][player.tool_charge_level];
                player.tool_icon_override =
                    player.farmer->GetUpgradedTool(player.farmer->held_tool.GetTool()).GetIconId();
            } else {
                result = idle;
            }
        }
        break;
    case 4: {
        bool empty = IsHeldItemEmpty(&player.farmer->held_item);
        result = idle;
        if (!empty) {
            // Keep the original branch into the shared holding animation.
            asm volatile("");
            goto holding;
        }
        break;
    }
    case 1:
    case 3:
    case 5: {
        bool empty = IsHeldItemEmpty(&player.farmer->held_item);
        result = idle;
        // Preserve the relative animation offset instead of folding it to a shared constant.
        asm("" : "+l"(result));
        if (!empty)
            result -= 64;
        break;
    }
    case 13:
        result = 310;
        break;
    case 11:
    case 12:
    case 14:
        result = 414;
        break;
    case 15:
        result = 78;
        break;
    case 16:
        result = 70;
        break;
    case 19:
        result = 318;
        break;
    case 20:
        result = 322;
        break;
    case 9: {
        result = player.tool_action_animation;
        player.tool_icon_override =
            player.farmer->GetUpgradedTool(player.farmer->held_tool.GetTool()).GetIconId();
        break;
    }
    case 27: {
        result = 490;
        player.tool_icon_override =
            player.farmer->GetUpgradedTool(player.farmer->held_tool.GetTool()).GetIconId();
        break;
    }
    case 28:
    case 29:
        if (player.tool_target.spiral.swing_step == player.tool_target.spiral.swing_limit) {
        standing:
            result = idle;
        } else {
            i32 remaining = player.tool_target.spiral.swing_limit - player.tool_target.spiral.swing_step;
            result = 386;
            if (remaining == 1)
                result += 4;
            player.tool_icon_override =
                player.farmer->GetUpgradedTool(player.farmer->held_tool.GetTool()).GetIconId();
        }
        break;
    case 25:
    case 26:
        goto standing;
    case 30: {
        result = 118;
        player.tool_icon_override =
            player.farmer->GetUpgradedTool(player.farmer->held_tool.GetTool()).GetIconId();
        break;
    }
    case 31: {
        result = 110;
        player.tool_icon_override =
            player.farmer->GetUpgradedTool(player.farmer->held_tool.GetTool()).GetIconId();
        break;
    }
    case 32: {
        result = 114;
        player.tool_icon_override =
            player.farmer->GetUpgradedTool(player.farmer->held_tool.GetTool()).GetIconId();
        break;
    }
    case 22:
        result = 506;
        break;
    case 23:
        result = 406;
        break;
    case 6:
        result = 274;
        break;
    case 24:
        result = 278;
        break;
    case 7: {
        AActorEntity * companion = static_cast<AActorEntity *>(player.game_object->GetEntity(ENTITY_FARM_HORSE));
        switch (player.movement_mode) {
        case 0:
            result = 234;
            companion->SetAnimIfChanged(1914);
            break;
        case 1:
            result = 238;
            companion->SetAnimIfChanged(1918);
            break;
        case 2:
            result = 230;
            companion->SetAnimIfChanged(1922);
            break;
        }
        break;
    }
    case 34:
        result = 346;
        static_cast<AActorEntity *>(player.game_object->GetEntity(ENTITY_FARM_HORSE))->SetAnimIfChanged(1914);
        break;
    case 35:
        result = 154;
        static_cast<AActorEntity *>(player.game_object->GetEntity(ENTITY_FARM_HORSE))->SetAnimIfChanged(1914);
        break;
    case PLAYER_CONDITION_STAMINA_HALF:
        result = 262;
        break;
    case PLAYER_CONDITION_STAMINA_FIFTH:
        result = 258;
        break;
    case PLAYER_CONDITION_STAMINA_TWENTIETH:
        result = 254;
        break;
    case PLAYER_CONDITION_STAMINA_EMPTY:
        result = 250;
        break;
    case PLAYER_CONDITION_FATIGUE_HALF:
        result = 290;
        break;
    case PLAYER_CONDITION_FATIGUE_HIGH:
        result = 286;
        break;
    case PLAYER_CONDITION_FATIGUE_MAX:
    case 43:
        result = 282;
        break;
    case 44: {
        bool empty = IsHeldItemEmpty(&player.farmer->held_item);
        result = 330;
        if (empty)
            result -= 64;
        break;
    }
    case 45:
        result = 226;
        static_cast<AActorEntity *>(player.game_object->GetEntity(ENTITY_FARM_HORSE))->SetAnimIfChanged(1938);
        break;
    case 46:
        result = 62;
        break;
    case 17:
    case 33:
    case 49:
    case 54:
    case 55:
        result = 326;
        break;
    case 48:
    case 50:
    case 56:
    case 57:
    holding:
        result = carrying;
        break;
    case 18:
    case 51:
        result = 314;
        break;
    case 10:
    case 21:
    case 47:
    case 52:
        result = 66;
        break;
    case 53: {
        bool empty = IsHeldItemEmpty(&player.farmer->held_item);
        result = 454;
        if (empty)
            break;
    }
        result = 342;
        break;
    case 8:
        result = player.action_timer ? 242 : 246;
        break;
    }
    return result;
}

static inline void ShowObtainedBerry(PlayerActor & player, u32 resource_index)
{
    PlayerHeldGraphic & graphic = player.held_graphic;
    graphic.state = 1;
    graphic.shadow_visible = false;
    graphic.SetPosition(-(8 << 16), 0, 17 << 16);

    PlayerSpriteController * controller = static_cast<PlayerSpriteController *>(player.unk_10.Get());
    if (controller != 0) {
        controller->held_actor_sprite.SetResource(
            controller->entity->GetGameObject()->GetObjectIconArchive(), resource_index);
    }

    player.action_state = 47;
    player.action_timer = 120;
    player.SetAnim(static_cast<u16>(SelectPlayerActionAnimation(player)));
    FindActorSoundPlayer(GetGameWorld(player)->GetSongPlayerPool())->Start(AUDIO_SFX_ITEM_OBTAINED);
    player.action_active = 1;
}

void PlayerActor::ObtainMysticBerry()
{
    MarkFarmerMysticBerryObtained(*farmer);
    ShowObtainedBerry(*this, ANIMATION_ID_0477);
}

void PlayerActor::ObtainPowerBerry()
{
    AddFarmerPowerBerry(*farmer);
    ShowObtainedBerry(*this, ANIMATION_ID_0351);
}

void PlayerActor::BeginHoldingActorGraphic(u16 animation_id)
{
    action_state = 17;
    PlayerHeldGraphic & graphic = held_graphic;
    graphic.state = 1;
    graphic.shadow_visible = false;
    switch (facing) {
    case FACING_LEFT:
        graphic.SetPosition(-10 * 0x10000, 0, 12 * 0x10000);
        break;
    case FACING_RIGHT:
        graphic.SetPosition(10 * 0x10000, 0, 12 * 0x10000);
        break;
    case FACING_UP:
        graphic.SetPosition(0, -10 * 0x10000, 12 * 0x10000);
        break;
    case FACING_DOWN:
        graphic.SetPosition(0, 10 * 0x10000, 12 * 0x10000);
        break;
    }
    PlayerSpriteController * controller = static_cast<PlayerSpriteController *>(unk_10.Get());
    if (controller != 0) {
        controller->held_actor_sprite.SetResource(
            controller->entity->GetGameObject()->GetActorAnimationArchive(), animation_id);
    }
    SetAnim(static_cast<u16>(SelectPlayerActionAnimation(*this)));
    action_active = 1;
}

extern "C" bool GivePlayerTool(PlayerActor * player, Tool const & tool)
{
    PlayerHeldGraphic & graphic = player->held_graphic;
    graphic.state = 1;
    graphic.shadow_visible = false;
    graphic.SetPosition(-(8 << 16), 0, 17 << 16);
    PlayerSpriteController * controller = static_cast<PlayerSpriteController *>(player->unk_10.Get());
    if (controller != 0) {
        u16 icon = tool.GetIconId();
        controller->held_actor_sprite.SetResource(
            controller->entity->GetGameObject()->GetObjectIconArchive(), icon);
    }
    Rucksack & rucksack = player->farmer->rucksack;
    rucksack.AddAmountOfTool(tool.GetId(), 1);
    player->action_state = 52;
    player->action_timer = 120;
    player->SetAnim(static_cast<u16>(SelectPlayerActionAnimation(*player)));
    FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_STAR_SPARKLE);
    player->action_active = 1;
    return true;
}

extern "C" void GivePlayerMoney(PlayerActor * player, u32 amount)
{
    AddMoneyToAccount(&player->save_image->money_account, amount);
    PlayerHeldGraphic & graphic = player->held_graphic;
    graphic.state = 1;
    graphic.shadow_visible = false;
    graphic.SetPosition(0, 0, 21 << 16);
    PlayerSpriteController * controller = static_cast<PlayerSpriteController *>(player->unk_10.Get());
    if (controller != 0) {
        controller->held_actor_sprite.SetResource(
            controller->entity->GetGameObject()->GetObjectIconArchive(), 106);
    }
    player->action_state = 49;
    player->SetAnim(static_cast<u16>(SelectPlayerActionAnimation(*player)));
    FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_PICK_UP_ITEM);
    player->action_active = 1;
}

typedef char ShippingBasketProductSizeCheck[(sizeof(Product) == 1) ? 1 : -1];

bool PlayerActor::TryShipHeldItem()
{
    HardwareMusicPlayerSlot * sound;
    u16 sequence;
    HeldItem const & held = save_image->farmer.held_item;
    if (!IsHeldItemEmpty(&held) && held.GetKind() == HeldItem::KIND_BASKET) {
        if (save_image->shipping_basket.GetSize() == 0)
            return false;
        u8 * first = save_image->shipping_basket.Begin();
        u8 * last = save_image->shipping_basket.End();
        // The basket stores the native one-byte packed representation of Product.
        for (; first != last; ++first)
            GetGameWorld(*this)->ShipProduct(*reinterpret_cast<Product const *>(first));
        save_image->shipping_basket.Clear();
        held_graphic.SetPosition(0, 0, 0);
        PlayerSpriteController * controller = static_cast<PlayerSpriteController *>(unk_10.Get());
        if (controller != 0) {
            u32 sprite_index = facing + 54;
            controller->held_actor_sprite.SetResource(
                controller->entity->GetGameObject()->GetObjectIconArchive(), sprite_index);
        }
        action_state = 46;
        action_active = 1;
        SetAnim(static_cast<u16>(SelectPlayerActionAnimation(*this)));
        sound = FindActorSoundPlayer(GetGameWorld(*this)->GetSongPlayerPool());
        sequence = AUDIO_SFX_SHIPMENT_DEPOSIT;
    } else {
        Product product = GetHeldProduct();
        if (product.GetPrice() == 0)
            return false;
        GetGameWorld(*this)->ShipProduct(product);
        action_active = 1;
        action_state = 14;
        SetAnim(static_cast<u16>(SelectPlayerActionAnimation(*this)));
        sound = FindActorSoundPlayer(GetGameWorld(*this)->GetSongPlayerPool());
        sequence = AUDIO_SFX_THROW_ITEM;
    }
    sound->Start(sequence);
    return true;
}

void PlayerActor::ThrowHeldItem()
{
    if (IsHeldItemEmpty(&save_image->farmer.held_item))
        return;
    action_active = 1;
    action_state = 11;
    PlayerHeldGraphic & graphic = held_graphic;
    graphic.SetPosition(0, 0, 21 << 16);
    const i32 speed = (5 << 16) / 3;
    switch (facing) {
    case FACING_LEFT:
        graphic.SetVelocity(-speed, 0, 0);
        break;
    case FACING_RIGHT:
        graphic.SetVelocity(speed, 0, 0);
        break;
    case FACING_UP:
        graphic.SetVelocity(0, -speed, 0);
        break;
    case FACING_DOWN:
        graphic.SetVelocity(0, speed, 0);
        break;
    }
    SetAnim(static_cast<u16>(SelectPlayerActionAnimation(*this)));
    FindActorSoundPlayer(GetGameWorld(*this)->GetSongPlayerPool())->Start(AUDIO_SFX_THROW_ITEM);
}

void PlayerActor::UseHeldItem()
{
    action_state = 14;
    action_active = 1;
    HeldItem const & held = save_image->farmer.held_item;
    if (!IsHeldItemEmpty(&held)) {
        switch (held.GetKind()) {
        case HeldItem::KIND_DOG:
        case HeldItem::KIND_CHICKEN:
            action_state = 13;
            switch (facing) {
            case FACING_LEFT:
                held_graphic.SetPosition(-10 * 0x10000, 0, 12 * 0x10000);
                break;
            case FACING_RIGHT:
                held_graphic.SetPosition(10 * 0x10000, 0, 12 * 0x10000);
                break;
            case FACING_UP:
                held_graphic.SetPosition(0, -10 * 0x10000, 12 * 0x10000);
                break;
            case FACING_DOWN:
                held_graphic.SetPosition(0, 10 * 0x10000, 12 * 0x10000);
                break;
            }
            break;
        default:
            break;
        }
    }
    // Keep the native register allocation across the inlined animation selector.
    asm volatile("" : : : "r5");
    SetAnim(static_cast<u16>(SelectPlayerActionAnimation(*this)));
    FindActorSoundPlayer(GetGameWorld(*this)->GetSongPlayerPool())->Start(AUDIO_SFX_THROW_ITEM);
}

void PlayerActor::ClearHeldItem()
{
    HeldItem & held = save_image->farmer.held_item;
    if (!IsHeldItemEmpty(&held)) {
        if (held.GetKind() == HeldItem::KIND_ARTICLE
            && held.GetArticle().GetId() == ITEM_ARTICLE_BALL)
            farmer->ClearDogBallOwnership();
        ::ClearHeldItem(&farmer->held_item);
        HideHeldGraphic();
    }
}

bool PlayerActor::SetHeldItem(RucksackItem const & item, bool wrapped)
{
    unk_A4 = 1;
    if (!IsHeldItemEmpty(&save_image->farmer.held_item))
        return false;
    action_active = 1;
    PickUpRucksackItem(item, wrapped);
    // Keep the native register allocation across the inlined animation selector.
    asm volatile("" : : : "r5");
    SetAnim(static_cast<u16>(SelectPlayerActionAnimation(*this)));
    return true;
}

bool PlayerActor::GiveBasket()
{
    unk_A4 = 1;
    if (!IsHeldItemEmpty(&save_image->farmer.held_item))
        return false;
    action_active = 1;
    PickUpBasket();
    // Keep the native register allocation across the inlined animation selector.
    asm volatile("" : : : "r5");
    SetAnim(static_cast<u16>(SelectPlayerActionAnimation(*this)));
    return true;
}

extern "C" void PlayerPrepareForScriptedAnimation(PlayerActor * player)
{
    player->unk_A4 = 0;
    player->held_graphic.state = 0;
    player->SetAnim(0x192);
}

void PlayerActor::RestoreAfterScriptedAnimation()
{
    unk_A4 = 1;
    RefreshHeldItemGraphic();
    if (!IsHeldItemEmpty(&farmer->held_item)) {
        FindActorSoundPlayer(GetGameWorld(*this)->GetSongPlayerPool())->Start(AUDIO_SFX_PICK_UP_ITEM);
        action_state = 17;
        switch (facing) {
        case FACING_LEFT:
            held_graphic.SetPosition(-10 * 0x10000, 0, 12 * 0x10000);
            break;
        case FACING_RIGHT:
            held_graphic.SetPosition(10 * 0x10000, 0, 12 * 0x10000);
            break;
        case FACING_UP:
            held_graphic.SetPosition(0, -10 * 0x10000, 12 * 0x10000);
            break;
        case FACING_DOWN:
            held_graphic.SetPosition(0, 10 * 0x10000, 12 * 0x10000);
            break;
        }
    } else {
        action_state = 0;
    }
    SetAnim(static_cast<u16>(SelectPlayerActionAnimation(*this)));
    action_active = 1;
}

extern "C" void PlayerShowHoldingTool(PlayerActor & player, MaryItemToolId tool_id)
{
    player.unk_A4 = 1;
    PlayerHeldGraphic & graphic = player.held_graphic;
    graphic.state = 1;
    graphic.shadow_visible = false;
    graphic.SetPosition(-(8 << 16), 0, 17 << 16);
    PlayerSpriteController * controller = static_cast<PlayerSpriteController *>(player.unk_10.Get());
    if (controller != 0) {
        u16 icon = Tool(tool_id).GetIconId();
        controller->held_actor_sprite.SetResource(
            controller->entity->GetGameObject()->GetObjectIconArchive(), icon);
    }
    player.action_state = 52;
    player.action_timer = 120;
    player.SetAnim(static_cast<u16>(SelectPlayerActionAnimation(player)));
    player.action_active = 1;
}

void PlayerActor::EatFood(Food const & food)
{
    unk_A4 = 1;
    PlayerHeldGraphic & graphic = held_graphic;
    graphic.state = 1;
    graphic.shadow_visible = false;
    graphic.SetPosition(0, 0, 21 << 16);
    PlayerSpriteController * controller = static_cast<PlayerSpriteController *>(unk_10.Get());
    if (controller != nullptr) {
        u16 icon_index = food.GetIconId();
        controller->held_actor_sprite.SetResource(
            controller->entity->GetGameObject()->GetObjectIconArchive(), icon_index);
    }
    ChangeStaminaAndFatigue(food.GetStaminaGain(), food.GetFatigueGain());
    if (!food.IsDrink())
        action_state = 54;
    else
        action_state = 55;
    action_active = 1;
    SetAnim(ANIMATION_PLAYER_PREPARE_TO_HOLD_ITEM);
}

void PlayerActor::SetHeldGraphic(u32 resource_index, i32 shadow)
{
    PlayerHeldGraphic * graphic = &held_graphic;
    graphic->state = 1;
    if (shadow == 1)
        goto set_shadow;
    if (shadow != 0)
        goto update_sprite;

set_shadow:
    graphic->shadow_visible = shadow;

update_sprite:
    PlayerSpriteController * controller = static_cast<PlayerSpriteController *>(unk_10.Get());
    if (controller != nullptr)
    {
        controller->held_actor_sprite.SetResource(
            controller->entity->GetGameObject()->GetObjectIconArchive(), resource_index);
    }
}

void PlayerActor::ShowSelectedToolGraphic()
{
    PlayerHeldGraphic & graphic = held_graphic;
    graphic.state = 1;
    graphic.shadow_visible = false;
    graphic.SetPosition(-(8 << 16), 0, 17 << 16);
    PlayerSpriteController * controller = static_cast<PlayerSpriteController *>(unk_10.Get());
    if (controller != 0)
    {
        Farmer const * source = farmer;
        u16 icon_index = source->GetUpgradedTool(source->held_tool.GetTool()).GetIconId();
        controller->held_actor_sprite.SetResource(
            controller->entity->GetGameObject()->GetObjectIconArchive(), icon_index);
    }
}

void PlayerActor::RefreshHeldItemGraphic()
{
    enum
    {
        ICON_ALEXANDRITE_INSIDE = 3,
        ICON_ALEXANDRITE_OUTSIDE = 4,
        ICON_BASKET = 53,
        ICON_WRAPPED_GIFT = 352,
    };
    HeldItem const & held = farmer->held_item;
    if (!IsHeldItemEmpty(&held))
    {
        PlayerHeldGraphic & graphic = held_graphic;
        graphic.state = 1;
        graphic.shadow_visible = false;
        graphic.SetPosition(0, 0, 21 << 16);
        if (unk_10.Get() != 0)
        {
            PlayerSpriteController * controller = static_cast<PlayerSpriteController *>(unk_10.Get());
            if (IsHeldItemWrapped(&held))
                controller->held_actor_sprite.SetResource(
                    controller->entity->GetGameObject()->GetObjectIconArchive(), ICON_WRAPPED_GIFT);
            else
            {
                switch (held.GetKind())
                {
                case HeldItem::KIND_FOOD:
                {
                    u16 icon_index = GetHeldFood(&held).GetIconId();
                    controller->held_actor_sprite.SetResource(
                        controller->entity->GetGameObject()->GetObjectIconArchive(), icon_index);
                    break;
                }
                case HeldItem::KIND_ARTICLE:
                    if (held.GetArticle().GetId() == ITEM_ARTICLE_ALEXANDRITE)
                    {
                        if (IsOnOverworld())
                            controller->held_actor_sprite.SetResource(
                                controller->entity->GetGameObject()->GetObjectIconArchive(),
                                ICON_ALEXANDRITE_OUTSIDE);
                        else
                            controller->held_actor_sprite.SetResource(
                                controller->entity->GetGameObject()->GetObjectIconArchive(),
                                ICON_ALEXANDRITE_INSIDE);
                    }
                    else
                    {
                        u16 icon_index = held.GetArticle().GetIconId();
                        controller->held_actor_sprite.SetResource(
                            controller->entity->GetGameObject()->GetObjectIconArchive(), icon_index);
                    }
                    break;
                case HeldItem::KIND_DOG:
                    if (save_image->dog.GetGrowthStage() == Dog::STAGE_0)
                        controller->held_actor_sprite.SetResource(
                            controller->entity->GetGameObject()->GetActorAnimationArchive(), ANIMATION_ID_0986);
                    else
                        controller->held_actor_sprite.SetResource(
                            controller->entity->GetGameObject()->GetActorAnimationArchive(), ANIMATION_ID_0884);
                    break;
                case HeldItem::KIND_CHICKEN:
                {
                    int slot = GetHeldChickenSlot(&held);
                    if (save_image->farm.coop.GetChicken(slot)->GetGrowthStage() == Chicken::STAGE_0)
                        controller->held_actor_sprite.SetResource(
                            controller->entity->GetGameObject()->GetActorAnimationArchive(), ANIMATION_ID_1853);
                    else
                        controller->held_actor_sprite.SetResource(
                            controller->entity->GetGameObject()->GetActorAnimationArchive(),
                            ANIMATION_CHICKEN_HELD);
                    break;
                }
                case HeldItem::KIND_BASKET:
                    controller->held_actor_sprite.SetResource(
                        controller->entity->GetGameObject()->GetObjectIconArchive(), ICON_BASKET);
                    break;
                case HeldItem::KIND_ACTOR_GRAPHIC:
                {
                    int icon_index = GetHeldActorGraphicIndex(&held);
                    controller->held_actor_sprite.SetResource(
                        controller->entity->GetGameObject()->GetObjectIconArchive(), icon_index);
                    break;
                }
                }
            }
        }
    }
    else
        held_graphic.state = 0;
}

void PlayerActor::HideHeldGraphic()
{
    held_graphic.state = 0;
}

enum HeldItemPlacement
{
    HELD_ITEM_PLACEMENT_THROW,
    HELD_ITEM_PLACEMENT_SET_DOWN,
    HELD_ITEM_PLACEMENT_KEEP_HELD,
    HELD_ITEM_PLACEMENT_THROW_DOG_BALL,
};

struct HeldItemPlacementFrame
{
    Location destination;
    u8 article_storage[sizeof(Article)] ALIGN(4);
    Box dog_bounds;
    Box chicken_bounds;
    Box basket_bounds;
};

extern "C" HeldItemPlacement CheckHeldItemPlacement(PlayerActor * player)
{
    u8 terrain_result[sizeof(MapTerrainView)] ALIGN(4);
    HeldItemPlacementFrame frame;
    HeldItem const * held_item = &player->farmer->held_item;
    if (IsHeldItemEmpty(held_item))
        return HELD_ITEM_PLACEMENT_KEEP_HELD;
    i32 x, y;
    GameObject * world;
    u32 map_id;
    if (IsHeldItemWrapped(held_item))
        goto throw_item;

    // Keep the water-probe coordinates in the original Thumb registers.
    register i32 water_x asm("r9");
    register i32 water_y asm("r10");
    water_x = player->GetQ16X() >> 16;
    water_y = player->GetQ16Y() >> 16;
    x = water_x;
    y = water_y;

    switch (player->facing) {
    case FACING_UP:
        water_y = y - 20;
        y -= 16;
        break;
    case FACING_DOWN:
        water_y = y + 20;
        y += 16;
        break;
    case FACING_LEFT:
        water_x = x - 20;
        x -= 16;
        break;
    case FACING_RIGHT:
        water_x = x + 20;
        x += 16;
        break;
    }

    world = GetGameWorld(*player);
    map_id = player->location_map;
    MapTerrainView * terrain;
    // Preserve the original address of the returned terrain view.
    THUMB_REGISTER_SCOPE(1, terrain = new (terrain_result) MapTerrainView(world->GetMapTerrain(map_id)));

    Box * bounds;
    switch (held_item->GetKind()) {
    case HeldItem::KIND_FOOD:
        goto throw_item;
    default:
        break;
    case HeldItem::KIND_ARTICLE: {
        {
            Article value = held_item->GetArticle();
            Article * article;
            // Materialize the returned article in the original one-byte slot.
            THUMB_REGISTER_SCOPE(1, article = new (frame.article_storage) Article(value));
            bool can_discard = article->CanBeDiscarded();
            // Preserve the article slot address allocation in agbcp.
            article = nullptr;
            if (!can_discard)
                break;
        }
        Article * article = reinterpret_cast<Article *>(frame.article_storage);
        switch (article->GetId()) {
        case ITEM_ARTICLE_STONES:
            // Prevent reallocating the coordinates before the water check.
            asm ("" : : "h"(water_x), "h"(water_y));
            if (!IsMapTerrainFootprintOnWater(*terrain, water_x, water_y))
                break;
            goto throw_item;
        case ITEM_ARTICLE_BALL:
            return HELD_ITEM_PLACEMENT_THROW_DOG_BALL;
        case ITEM_ARTICLE_BRANCHES:
        case ITEM_ARTICLE_LUMBER:
        case ITEM_ARTICLE_GOLDEN_LUMBER:
            break;
        default:
            goto throw_item;
        }

        i32 result = world->CheckFarmPlotArticlePlacement(
            *new (&frame.destination) Location(map_id, x, y), *article);
        switch (result) {
        case FARM_PLOT_ARTICLE_BLOCKED:
            break;
        case FARM_PLOT_ARTICLE_CAN_PLACE:
            return HELD_ITEM_PLACEMENT_SET_DOWN;
        case FARM_PLOT_ARTICLE_OUTSIDE_PLOT:
            if (article->GetId() != ITEM_ARTICLE_STONES)
                goto throw_item;
            break;
        }
        break;
    }
    throw_item:
        // Keep a common return for the wrapped, food, and discarded-item paths.
        return HELD_ITEM_PLACEMENT_THROW;
    case HeldItem::KIND_DOG:
        bounds = &frame.dog_bounds;
        goto check_bounds;
    case HeldItem::KIND_CHICKEN:
        bounds = &frame.chicken_bounds;
        goto check_bounds;
    case HeldItem::KIND_BASKET:
        bounds = &frame.basket_bounds;
    check_bounds:
        // The three held-entity kinds share the collision test.
        bounds->x1 = x - 7;
        bounds->y1 = y - 4;
        bounds->x2 = x + 7;
        bounds->y2 = y + 5;
        return IsMapTerrainBoxBlocked(*terrain, *bounds)
            ? HELD_ITEM_PLACEMENT_KEEP_HELD : HELD_ITEM_PLACEMENT_SET_DOWN;
    case HeldItem::KIND_ACTOR_GRAPHIC:
        break;
    }

    return HELD_ITEM_PLACEMENT_KEEP_HELD;
}

u32 PlayerActor::GetMaxWateringCanCapacity() const
{
    u32 max_tier = 0;
    ToolStack const & held = save_image->farmer.held_tool;
    if (!held.IsEmpty()) {
        Tool tool = save_image->farmer.GetUpgradedTool(held.GetTool());
        max_tier = AccumulateMaxWateringCanTier(0, tool);
    }

    Rucksack const & rucksack = save_image->farmer.rucksack;
    for (u32 index = 0; index < rucksack.GetSize(); ++index) {
        ToolStack const & stack = rucksack.GetToolAt(index);
        if (!stack.IsEmpty()) {
            Tool tool = save_image->farmer.GetUpgradedTool(stack.GetTool());
            max_tier = AccumulateMaxWateringCanTier(max_tier, tool);
        }
    }

    ToolChest const & chest = save_image->farm.farm_house.tool_chest;
    for (u32 index = 0; index < ToolChest::CAPACITY; ++index) {
        ToolStack const & stack = *chest.GetToolStackAt(index);
        if (!stack.IsEmpty()) {
            Tool tool = save_image->farmer.GetUpgradedTool(stack.GetTool());
            max_tier = AccumulateMaxWateringCanTier(max_tier, tool);
        }
    }

    u8 capacities[7];
    memcpy(capacities, gWateringCanCapacityByTier, sizeof(capacities));
    return capacities[max_tier];
}

extern "C" Box GetActorInteractionBounds(AActorEntity const & actor, i32 facing)
{
    switch (facing) {
    case FACING_UP:
        return Box(-4, -20, 4, 2, actor.x_q16 >> 16, actor.y_q16 >> 16);
    case FACING_DOWN:
        return Box(-4, -6, 4, 18, actor.x_q16 >> 16, actor.y_q16 >> 16);
    case FACING_LEFT:
        return Box(-20, -14, 4, 2, actor.x_q16 >> 16, actor.y_q16 >> 16);
    case FACING_RIGHT:
        return Box(-4, -14, 20, 2, actor.x_q16 >> 16, actor.y_q16 >> 16);
    default:
        return Box(0, 0);
    }
}

static inline bool BoxesOverlap(Box const & a, Box const & b)
{
    return ((a.x1 - b.x2) & (b.x1 - a.x2) & (a.y1 - b.y2) & (b.y1 - a.y2)) < 0;
}

static inline bool IsAnimalInteractionCandidate(AnimalActor const * animal, u32 map,
    Box const & bounds, AnimalInteractionPredicate predicate)
{
    return animal != nullptr && animal->location_map == map
        && BoxesOverlap(bounds, animal->GetBox())
        && (predicate == nullptr || (animal->*predicate)());
}

static inline i32 SquaredPixelDistance(AEntity const & entity, i32 x, i32 y)
{
    i32 dx = (entity.GetQ16X() >> 16) - x;
    i32 dy = (entity.GetQ16Y() >> 16) - y;
    return dx * dx + dy * dy;
}

void PlayerActor::SelectNearestAnimal(AnimalInteractionPredicate predicate)
{
    GameObjectBase * world = game_object;
    u32 map = location_map;
    i32 x = x_q16 >> 16;
    i32 y = y_q16 >> 16;
    Box bounds_value = UnkMapBox(GetActorInteractionBounds(*this, facing));
    Box & bounds = bounds_value;
    u32 nearest = NO_SELECTED_ANIMAL;
    i32 nearest_distance = 0;
    for (u32 id = ENTITY_FARM_DOG; id <= ENTITY_BARN_ANIMAL_SLOT_16; ++id) {
        u32 candidate_id = id;
        AnimalActor * animal = static_cast<AnimalActor *>(world->GetEntity(id));
        if (IsAnimalInteractionCandidate(animal, map, bounds, predicate)) {
            i32 distance = SquaredPixelDistance(*animal, x, y);
            if (nearest == NO_SELECTED_ANIMAL || nearest_distance > distance) {
                nearest = candidate_id;
                nearest_distance = distance;
            }
        }
    }
    selected_animal_entity_id = nearest;
}

void UpdatePlayerPedometer(PlayerActor const & player)
{
    u32 previous = player.farmer->GetStepCount();
    player.farmer->RecordPedometerStep();
    if (previous != player.farmer->GetStepCount()) {
        switch (player.farmer->GetStepCount()) {
        case 10000: {
            GameSceneScriptRequest request;
            GetGameWorld(player)->QueueScript(
                request.Assign(EventScript_0822_AchievementEvent_Pedometer_10000Steps, 0), 1);
            break;
        }
        case 100000: {
            GameSceneScriptRequest request;
            GetGameWorld(player)->QueueScript(
                request.Assign(EventScript_0823_AchievementEvent_Pedometer_100000Steps, 0), 1);
            break;
        }
        case 1000000: {
            GameSceneScriptRequest request;
            GetGameWorld(player)->QueueScript(
                request.Assign(EventScript_0824_AchievementEvent_Pedometer_1000000Steps, 0), 1);
            break;
        }
        case 10000000: {
            GameSceneScriptRequest request;
            GetGameWorld(player)->QueueScript(
                request.Assign(EventScript_0825_AchievementEvent_Pedometer_10000000Steps, 0), 1);
            break;
        }
        case 100000000: {
            GameSceneScriptRequest request;
            GetGameWorld(player)->QueueScript(
                request.Assign(EventScript_0826_AchievementEvent_Pedometer_100000000Steps, 0), 1);
            break;
        }
        case 1000000000: {
            GameSceneScriptRequest request;
            GetGameWorld(player)->QueueScript(
                request.Assign(EventScript_0827_AchievementEvent_Pedometer_1000000000Steps, 0), 1);
            break;
        }
        }
    }
}

static inline FieldRenderTileAttributes const * GetTerrainTile(
    MapTerrainView const & terrain, u32 x, u32 y)
{
    FieldRenderTileAttributes const * attributes = terrain.attributes;
    u32 width = terrain.width;
    if (attributes != nullptr && x <= width && y <= terrain.height) {
        u8 const * indices = terrain.indices;
        u32 index = y * width + x;
        if (indices != nullptr)
            return attributes + indices[index];
        return attributes + index;
    }
    return nullptr;
}

bool IsActorTerrainBlocked(AActorEntity const & actor)
{
    GameObject * world = GetGameWorld(actor);
    u32 map = actor.location_map;
    MapTerrainView const & terrain = world->GetMapTerrain(map);
    Box box_value = UnkMapBox(actor.GetBox());
    Box & box = box_value;
    if (IsMapTerrainBoxBlocked(terrain, box))
        return true;
    // Mine collision also rejects tiles with a step script.
    if (map >= MAP_SPRING_MINE_FLOOR_0 && map <= MAP_LAKE_MINE_FLOOR_255) {
        FieldRenderTileAttributes const * tile = GetTerrainTile(terrain, box.x1 / 8, box.y1 / 8);
        if (tile != nullptr && (tile->bits & FieldRenderTileAttributes::STEP_SCRIPT_MASK) != 0)
            return true;
        tile = GetTerrainTile(terrain, box.x1 / 8, (box.y2 - 1) / 8);
        if (tile != nullptr && (tile->bits & FieldRenderTileAttributes::STEP_SCRIPT_MASK) != 0)
            return true;
        tile = GetTerrainTile(terrain, (box.x2 - 1) / 8, box.y1 / 8);
        if (tile != nullptr && (tile->bits & FieldRenderTileAttributes::STEP_SCRIPT_MASK) != 0)
            return true;
        tile = GetTerrainTile(terrain, (box.x2 - 1) / 8, (box.y2 - 1) / 8);
        if (tile != nullptr && (tile->bits & FieldRenderTileAttributes::STEP_SCRIPT_MASK) != 0)
            return true;
    }
    return false;
}

void CheckPlayerCollectionEvents(PlayerActor const & player)
{
    if (player.save_image->mine_floor.CountHarvestGoddessJewels() == 9
        && player.save_image->event_state.harvest_goddess_jewel_exchange_state == EVENT_LIFECYCLE_NOT_STARTED
        && player.farmer->held_item.GetKind() == HeldItem::KIND_ARTICLE
        && player.farmer->held_item.GetArticle().GetId() == ITEM_ARTICLE_HARVEST_GODDESS_JEWEL) {
        GameSceneScriptRequest request;
        GetGameWorld(player)->QueueScript(
            request.Assign(EventScript_0816_AchievementEvent_Collection_HarvestGoddessJewelsExchange, 0), 0);
    }
    if (player.save_image->mine_floor.CountKappaJewels() == 9
        && player.save_image->event_state.kappa_jewel_exchange_state == EVENT_LIFECYCLE_NOT_STARTED
        && player.farmer->held_item.GetKind() == HeldItem::KIND_ARTICLE
        && player.farmer->held_item.GetArticle().GetId() == ITEM_ARTICLE_KAPPA_JEWEL) {
        GameSceneScriptRequest request;
        GetGameWorld(player)->QueueScript(
            request.Assign(EventScript_0818_AchievementEvent_Collection_KappaJewelsExchange, 0), 0);
    }
    if (player.save_image->event_state.achievement_collected_every_spring_mine_item_state
        == ACHIEVEMENT_EVENT_NOT_REACHED) {
        bool all_shipped = true;
        for (u32 i = 0; i < ARRAY_COUNT(gSpringMineCollectionProducts); ++i) {
            if (!player.save_image->farm.shipping_bin.IsDisplayEnabled(gSpringMineCollectionProducts[i])) {
                all_shipped = false;
                break;
            }
        }
        if (all_shipped
            && player.save_image->mine_floor.HasFoundSpringMinePowerBerry()
            && player.save_image->mine_floor.HasFoundLithograph()
            && player.save_image->mine_floor.CountHarvestGoddessJewels()
            && player.save_image->mine_floor.HasFoundTeleportStone()) {
            GameSceneScriptRequest request;
            GetGameWorld(player)->QueueScript(
                request.Assign(EventScript_0845_AchievementEvent_SpringMine_CollectedEveryItem, 0), 0);
        }
    }
    if (player.save_image->event_state.achievement_collected_every_lake_mine_item_state
        == ACHIEVEMENT_EVENT_NOT_REACHED) {
        bool all_shipped = true;
        for (u32 i = 0; i < ARRAY_COUNT(gLakeMineCollectionProducts); ++i) {
            if (!player.save_image->farm.shipping_bin.IsDisplayEnabled(gLakeMineCollectionProducts[i])) {
                all_shipped = false;
                break;
            }
        }
        if (all_shipped
            && player.save_image->cursed_tools.HaveFoundAllTools()
            && player.save_image->mine_floor.HasFoundLakeMinePowerBerry()
            && player.save_image->mine_floor.CountKappaJewels()) {
            GameSceneScriptRequest request;
            GetGameWorld(player)->QueueScript(
                request.Assign(EventScript_0846_AchievementEvent_LakeMine_CollectedEveryItem, 0), 0);
        }
    }
}

PlayerSpriteController::PlayerSpriteController(PlayerActor * player)
    : EntitySpriteController(player, 6, gPlayerSpritePaletteKinds, 3,
          ENTITY_AUX_RENDER_DEFAULT, 0, 1, true),
      held_actor_sprite(player->game_object->GetObjectIconArchive(), 0, player->GetGameObject(), 2, 1, false),
      footprints(), palette_refresh_requested(0)
{
    for (u32 i = 0; i < PlayerSpriteSlots::CAPACITY; ++i)
        footprints.Push(PlayerSpriteSlot(player->game_object->GetActorAnimationArchive(), GetGameWorld(*player)));
    next_footprint = 0;
}

inline bool PlayerActor::IsHoldingActorGraphic() const
{
    u8 const & state = held_graphic.state;
    bool holding = false;
    if (state == 1)
        holding = true;
    return holding;
}

void PlayerSpriteController::Update()
{
    EntitySpriteController::Update();
    PlayerActor * player = static_cast<PlayerActor *>(entity);
    u8 frame_changed = sprite.tiles_pending_upload;
    if (player->tool_icon_override != 0xFFFF && frame_changed == 0)
        player->tool_icon_override = 0xFFFF;
    if (player->IsHoldingActorGraphic())
        held_actor_sprite.UpdateAnimation();
    for (u32 i = 0; i < PlayerSpriteSlots::CAPACITY; ++i)
        footprints[i].Update();
}

extern "C" void UpdatePlayerFootstepEffect(PlayerSpriteController & controller)
{
    AActorEntity const & actor = *static_cast<AActorEntity *>(controller.entity);
    u32 index = controller.next_footprint;
    PlayerSpriteSlots & footprints = controller.footprints;
    u8 * storage = reinterpret_cast<u8 *>(&footprints);
    u32 offset = index * sizeof(PlayerSpriteSlot) + sizeof(footprints.count);
    i32 x = actor.GetQ16X() >> 16;
    i32 y = actor.GetQ16Y() >> 16;

    // Keep the facing and alternating frame in the native register order.
    register i32 facing asm("r6") = actor.GetFacing();
    register i32 variant asm("r5") = index & 1;
    asm("" : "+l"(variant), "+l"(facing));

    PlayerSpriteSlot & slot = *reinterpret_cast<PlayerSpriteSlot *>(storage + offset);
    slot.active = true;
    Vec2 position(x, y);
    slot.position = position;

    i32 animation;
    // The empty constraints keep the down and left additions in their cases.
    switch (facing) {
    case FACING_DOWN:
    default:
        animation = variant + 0x650;
        asm volatile("" : : "l"(animation));
        break;
    case FACING_UP:
        animation = variant + 0x652;
        break;
    case FACING_LEFT:
        animation = variant + 0x654;
        asm volatile("" : : "l"(animation));
        break;
    case FACING_RIGHT:
        animation = variant + 0x656;
        break;
    }
    slot.sprite.SetAnimation(animation);
    u32 following = index + 1;
    u32 next = 0;
    if (following < PlayerSpriteSlots::CAPACITY)
        next = following;
    controller.next_footprint = next;
}

extern "C" const u16 gPortraitArchivePaletteTrailer[];

static inline void DrawFootprint(PlayerSpriteSlot & slot, GameSceneSpriteDrawContext const & context,
    i32 camera_x, i32 camera_y)
{
    if (slot.active)
        slot.sprite.Draw(context, slot.position.x - camera_x, slot.position.y - camera_y, 0xAA, 0x8000);
}

static inline void DrawWorldHeldSprite(GameSceneIndexedSprite & sprite,
    GameSceneSpriteDrawContext const & context, i32 x, i32 y, u32 priority, u32 sort_key)
{
    register u32 uniform_priority asm("r0") = priority;
    asm ("" : : "l"(uniform_priority));
    u32 priorities = uniform_priority | (uniform_priority << 2) |
        (uniform_priority << 4) | (uniform_priority << 6);
    sprite.Draw(context, x, y, priorities, sort_key);
}

void PlayerSpriteController::Draw(EntityDrawContext const & context)
{
    PlayerActor * player = static_cast<PlayerActor *>(entity);
    i32 map = player->location_map;
    GameObjectBase * world = player->game_object;
    u32 frame_changed = sprite.tiles_pending_upload;
    i32 player_x = player->x_q16;
    i32 pixel_x = player_x >> 16;
    i32 player_y = player->GetQ16Y();
    i32 pixel_y = player_y >> 16;
    GameSceneSpriteDrawContext sprites(context.queue, context.buffer);
    u32 layer = GetActorSpritePriorityMode(map, pixel_x, pixel_y);
    priority_mode = layer;
    if (player->IsHoldingActorGraphic() && player->unk_A4) {
        PlayerHeldGraphic const & graphic = player->held_graphic;
        i32 x = ((player_x + graphic.x_offset) >> 16) - context.camera_x;
        i32 ground_y = player_y + graphic.y_offset;
        i32 y = (ground_y >> 16) - context.camera_y;
        u32 sort_key = 0x8000 - (ground_y >> 16);
        bool shadow_visible = false;
        if (graphic.shadow_visible == 1)
            shadow_visible = true;
        if (shadow_visible)
            world->GetEntityAuxiliarySprites()->Draw(context.buffer, x, y, 0);
        i32 sprite_y = ((ground_y - graphic.height) >> 16) - context.camera_y;
        u32 priority = 2;
        if ((graphic.height >> 16) > 15) {
            if (map > MAP_MOTHERS_HILL_SUMMIT || layer == 1)
                priority = 1;
        }
        DrawWorldHeldSprite(held_actor_sprite, sprites, x, sprite_y, priority, sort_key);
    }
    for (u32 i = 0; i < PlayerSpriteSlots::CAPACITY; ++i)
        DrawFootprint(footprints[i], sprites, context.camera_x, context.camera_y);
    EntitySpriteController::Draw(context);
    if (frame_changed || palette_refresh_requested) {
        if (GetFarmerFatigue(*player->farmer) > 79) {
            u32 palette = world->ClaimSpritePaletteResource(0);
            world->SetSpritePaletteColors(gPortraitArchivePaletteTrailer, palette, 1);
        } else if (palette_refresh_requested) {
            IndexedResourceGroupResult const & group = ResolveIndexedResourceGroup(
                world->GetActorAnimationArchive(), player->GetAnimationIndex());
            u32 palette = world->ClaimSpritePaletteResource(0);
            world->SetSpritePaletteColors(group.palettes.data->colors, palette, 1);
        }
        if (player->tool_icon_override != 0xFFFF) {
            IndexedResourceGroupResult const & group = ResolveIndexedResourceGroup(world->GetObjectIconArchive(), player->tool_icon_override);
            u32 palette = world->ClaimSpritePaletteResource(2);
            world->SetSpritePaletteColors(group.palettes.data->colors, palette, 1);
        }
        palette_refresh_requested = 0;
    }
}

extern "C" PlayerActor * CreateWorldPlayerEntity(GameObject * world, GameStateSaveImage * save)
{
    return new PlayerActor(world, save);
}

PlayerActorBase::PlayerActorBase(GameObject * world, GameStateSaveImage * save)
    : AActorEntity(world, save->farmer.GetLocation(), 2, 0x192)
{
}

FarmingTutorialPlayerBase::FarmingTutorialPlayerBase(FarmingTutorialWorldBase * world)
    : AActorEntity(world, ActorLocation(Location(MAP_NONE, 0, 0), FACING_DOWN), 2, 0)
{
}

FarmingTutorialPlayer::FarmingTutorialPlayer(FarmingTutorialWorldBase * world)
    : FarmingTutorialPlayerBase(world), action(0), show_tool_countdown(0),
      graphic(), action_active(false), held_graphic_id(0),
      skip_action_update(false), holding_item(false)
{
    AEntity::vfunc_10();
}

EntityVisualController * FarmingTutorialPlayer::CreateVisualController()
{
    return new FarmingTutorialPlayerSpriteController(this);
}

void FarmingTutorialPlayer::UpdateWhileSuspended(
    EntityUpdateContext const & context)
{
    if (!skip_action_update)
    {
        if (action_active)
        {
            UpdateAction();

            u16 animation = (u16)GetActionAnimation();

            if (anim_id != animation)
                SetAnim(animation);
        }
    }
    else
    {
        skip_action_update = false;
    }

    AActorEntity::UpdateWhileSuspended(context);
}

void FarmingTutorialPlayer::UpdateAction()
{
    switch (action) {
    case 0:
        action_active = false;
        break;
    case 1: {
        graphic.UpdateMotion();
        if (IsAnimationCountdownZero()) {
            action = 0;
            i32 x = GetQ16X() >> 16;
            i32 y = GetQ16Y() >> 16;
            switch (static_cast<i32>(GetFacing())) {
            case FACING_DOWN:
                y += 20;
                break;
            case FACING_UP:
                y -= 20;
                break;
            case FACING_LEFT:
                x -= 20;
                break;
            case FACING_RIGHT:
                x += 20;
                break;
            }
            Location location(GetMap(), x, y);
            // Tutorial entities use the tutorial world's extended operations.
            FarmingTutorialWorldBase * world = static_cast<FarmingTutorialWorldBase *>(game_object);
            world->ShowItemLanding(location, held_graphic_id);
            graphic.visible = 0;
            holding_item = false;
        }
        break;
    }
    case 2:
        if (IsAnimationCountdownZero()) {
            action = 0;
            graphic.visible = 0;
            holding_item = false;
        }
        break;
    case 3:
        if (IsAnimationCountdownZero()) {
            graphic.SetPosition(0, 0, 21 << 16);
            action = 0;
            holding_item = true;
        }
        break;
    case 4:
        if (--show_tool_countdown == 0) {
            action = 0;
            graphic.visible = 0;
        }
        break;
    }
}

u32 FarmingTutorialPlayer::GetActionAnimation() const
{
    u32 animation = ANIMATION_PLAYER_IDLE_EMPTY_HANDED;

    switch (action)
    {
    case 0:
        animation = !holding_item ? ANIMATION_PLAYER_IDLE_EMPTY_HANDED
                                  : ANIMATION_PLAYER_IDLE_HOLDING_ITEM;
        break;
    case 1:
    case 2:
        animation = ANIMATION_PLAYER_PUT_AWAY_PRESENTED_ITEM;
        break;
    case 3:
        animation = ANIMATION_PLAYER_PREPARE_TO_HOLD_ITEM;
        break;
    case 4:
        animation = ANIMATION_PLAYER_RAISE_ARMS;
        break;
    }

    return animation;
}

void FarmingTutorialPlayer::ShowHoldingTool(MaryItemToolId tool_id)
{
    FarmingTutorialHeldGraphic & held = graphic;
    held.visible = 1;
    held.shadow_visible = 0;
    held.SetPosition(-(8 << 16), 0, 17 << 16);
    FarmingTutorialPlayerSpriteController * controller =
        static_cast<FarmingTutorialPlayerSpriteController *>(unk_10.Get());
    if (controller != 0) {
        Tool tool(tool_id);
        u16 index = tool.GetIconId();
        controller->resource_sprite.SetResource(
            controller->entity->GetGameObject()->GetObjectIconArchive(), index);
        controller->resource_index = index;
    }
    action = 4;
    show_tool_countdown = 20;
    skip_action_update = true;
    SetAnim((u16)GetActionAnimation());
    action_active = true;
}

void FarmingTutorialPlayer::BeginHoldingGraphic(u16 resource_index, bool alternate_archive)
{
    held_graphic_id = resource_index;
    {
        FarmingTutorialHeldGraphic & held = graphic;
        held.visible = 1;
        held.shadow_visible = 0;
        held.SetPosition(0, 0, 21 << 16);
    }
    FarmingTutorialPlayerSpriteController * controller =
        static_cast<FarmingTutorialPlayerSpriteController *>(unk_10.Get());
    if (controller != 0) {
        if (!alternate_archive)
            controller->resource_sprite.SetResource(
                controller->entity->GetGameObject()->GetObjectIconArchive(), resource_index);
        else
            controller->resource_sprite.SetResource(
                controller->entity->GetGameObject()->GetActorAnimationArchive(), resource_index);
    }
    action = 3;
    switch (static_cast<i32>(GetFacing())) {
    case FACING_LEFT:
        graphic.SetPosition(-(10 << 16), 0, 12 << 16);
        break;
    case FACING_RIGHT:
        graphic.SetPosition(10 << 16, 0, 12 << 16);
        break;
    case FACING_UP:
        graphic.SetPosition(0, -(10 << 16), 12 << 16);
        break;
    case FACING_DOWN:
        graphic.SetPosition(0, 10 << 16, 12 << 16);
        break;
    }
    skip_action_update = true;
    SetAnim((u16)GetActionAnimation());
    action_active = true;
}

void FarmingTutorialPlayer::ThrowHeldItem()
{
    switch (static_cast<i32>(GetFacing())) {
    case FACING_LEFT:
        graphic.SetVelocity(-0x1AAAA, 0, 0);
        break;
    case FACING_RIGHT:
        graphic.SetVelocity(0x1AAAA, 0, 0);
        break;
    case FACING_UP:
        graphic.SetVelocity(0, -0x1AAAA, 0);
        break;
    case FACING_DOWN:
        graphic.SetVelocity(0, 0x1AAAA, 0);
        break;
    }
    action = 1;
    skip_action_update = true;
    SetAnim((u16)GetActionAnimation());
    action_active = true;
}

void FarmingTutorialPlayer::UseHeldItem()
{
    action = 2;
    skip_action_update = true;
    SetAnim((u16)GetActionAnimation());
    action_active = true;
}

FarmingTutorialPlayerSpriteController::FarmingTutorialPlayerSpriteController(AActorEntity * entity)
    : EntitySpriteController(entity, 6, gFarmingTutorialPlayerSpritePaletteKinds,
          3, ENTITY_AUX_RENDER_DEFAULT, 0, 0, true),
      resource_sprite(entity->game_object->GetObjectIconArchive(), 0, entity->GetGameObject(),
          2, 1, false),
      resource_index(0xFFFF)
{
}

void FarmingTutorialPlayerSpriteController::Update()
{
    EntitySpriteController::Update();
    FarmingTutorialPlayer * player = static_cast<FarmingTutorialPlayer *>(entity);
    if (player->graphic.IsVisible()) {
        if (resource_sprite.first_frame_pending == 0) {
            IndexedResourceUpdateResult result = UpdateIndexedResourceHandle(&resource_sprite.handle);
            if (result.flags.group_changed)
                resource_sprite.tiles_pending_upload = 1;
        } else {
            resource_sprite.first_frame_pending = 0;
        }
    }
}

static inline void DrawTutorialHeldSprite(GameSceneIndexedSprite & sprite,
    GameSceneSpriteDrawContext const & context, i32 x, i32 y, u32 priority, u32 sort_key)
{
    u32 priorities = priority | (priority << 2) | (priority << 4) | (priority << 6);
    sprite.Draw(context, x, y, priorities, sort_key);
}

void FarmingTutorialPlayerSpriteController::Draw(EntityDrawContext const & context)
{
    FarmingTutorialPlayer * player = static_cast<FarmingTutorialPlayer *>(entity);
    i32 map = player->GetMap();
    register GameObjectBase * address asm("r1") = player->GetGameObject();
    asm ("" : : "l"(address));
    GameObjectBase * world = address;
    u8 frame_changed = sprite.tiles_pending_upload;
    register i32 loaded_x asm("r2") = player->GetQ16X();
    asm ("" : : "l"(loaded_x));
    i32 x_q16 = loaded_x;
    i32 actor_x = x_q16 >> 16;
    i32 y_q16 = player->GetQ16Y();
    i32 actor_y = y_q16 >> 16;
    GameSceneSpriteDrawContext sprites(context.queue, context.buffer);
    u32 ground_priority = GetActorSpritePriorityMode(map, actor_x, actor_y);
    priority_mode = ground_priority;

    FarmingTutorialHeldGraphic const & graphic = player->graphic;
    if (graphic.IsVisible()) {
        i32 x = ((x_q16 + graphic.x_offset) >> 16) - context.camera_x;
        i32 held_y_q16 = y_q16 + graphic.y_offset;
        i32 y = (held_y_q16 >> 16) - context.camera_y;
        u32 sort_key = 0x8000 - (held_y_q16 >> 16);
        bool shadow_visible = false;
        if (graphic.shadow_visible == 1)
            shadow_visible = true;
        if (shadow_visible)
            world->GetEntityAuxiliarySprites()->Draw(context.buffer, x, y, 0);
        i32 graphic_y = ((held_y_q16 - graphic.height) >> 16) - context.camera_y;
        register u32 priority asm("r0");
        if (map <= MAP_MOTHERS_HILL_SUMMIT) {
            priority = 1;
            if (ground_priority != 1)
                priority = 2;
        } else
            priority = 1;
        asm ("" : : "l"(priority));
        DrawTutorialHeldSprite(resource_sprite, sprites, x, graphic_y, priority, sort_key);
    }

    EntitySpriteController::Draw(context);
    if (frame_changed && !graphic.IsVisible() && resource_index != 0xFFFF) {
        IndexedResourceArchive * archive = world->GetObjectIconArchive();
        IndexedResourceGroupResult const & group = ResolveIndexedResourceGroup(archive, resource_index);
        u32 palette = world->ClaimSpritePaletteResource(2);
        world->SetSpritePaletteColors(group.palettes.data->colors, palette, 1);
    }
}

extern "C" FarmingTutorialPlayer * CreateFarmingTutorialPlayer(FarmingTutorialWorldBase * world)
{
    return new FarmingTutorialPlayer(world);
}

void FarmingTutorialPlayerSpriteController::SetItemResourceAndIndex(u32 index)
{
    resource_sprite.SetResource(entity->GetGameObject()->GetObjectIconArchive(), index);
    resource_index = index;
}

void FarmingTutorialPlayerSpriteController::SetActorResource(u32 index)
{
    resource_sprite.SetResource(entity->GetGameObject()->GetActorAnimationArchive(), index);
}

void FarmingTutorialPlayerSpriteController::SetItemResource(u32 index)
{
    resource_sprite.SetResource(entity->GetGameObject()->GetObjectIconArchive(), index);
}

bool FarmingTutorialPlayer::IsActionActive() const
{
    return action_active;
}

extern "C" void PlayerActorConstructionHook(PlayerActor * self)
{
}

static inline u8 IsAnimalEntitySlot(u32 entity_id)
{
    return entity_id - ENTITY_FARM_DOG <= ENTITY_BARN_ANIMAL_SLOT_16 - ENTITY_FARM_DOG;
}

static inline void SelectAndPauseToolTarget(PlayerActor & player, AnimalInteractionPredicate predicate)
{
    player.SelectNearestAnimal(predicate);
    u32 entity_id = player.selected_animal_entity_id;
    AnimalActor * target = IsAnimalEntitySlot(entity_id)
        ? static_cast<AnimalActor *>(player.GetGameObject()->GetEntity(entity_id))
        : nullptr;
    if (target != nullptr)
        target->PauseMovement(60);
}

extern "C" void ExecuteSelectedPlayerTool(PlayerActor * player)
{
    player->action_state = 9;
    MaryStaminaDelta stamina_delta = 0;

    switch (player->tool_action_kind) {
    case PLAYER_TOOL_ACTION_FISHING_ROD: {
        player->SetHeldGraphic(162, 1);
        PlayerHeldGraphic & graphic = player->held_graphic;
        graphic.SetPosition(0, 0, 16 << 16);
        const i32 cast_speed = 0x1B6DB;
        const i32 rise_speed = 0x28000;
        switch (static_cast<i32>(player->GetFacing())) {
        case FACING_LEFT:
            graphic.SetVelocity(-cast_speed, 0, rise_speed);
            break;
        case FACING_RIGHT:
            graphic.SetVelocity(cast_speed, 0, rise_speed);
            break;
        case FACING_UP:
            graphic.SetVelocity(0, -cast_speed, rise_speed);
            break;
        case FACING_DOWN:
            graphic.SetVelocity(0, cast_speed, rise_speed);
            break;
        }
    }
    // Casting also uses the charge table to select the animation and sound.
    case PLAYER_TOOL_ACTION_SICKLE:
    case PLAYER_TOOL_ACTION_AXE:
    case PLAYER_TOOL_ACTION_HOE:
    case PLAYER_TOOL_ACTION_HAMMER:
        player->tool_action_animation =
            gPlayerToolActionParameters[player->tool_action_kind][player->tool_charge_level].animation;
        FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(
            gPlayerToolActionParameters[player->tool_action_kind][player->tool_charge_level].sound);
        if (!player->IsSelectedToolCursed())
            stamina_delta =
                gPlayerToolActionParameters[player->tool_action_kind][player->tool_charge_level].stamina_delta;
        else
            stamina_delta =
                gPlayerToolActionParameters[player->tool_action_kind]
                    [player->tool_charge_level].cursed_stamina_delta;
        break;

    case PLAYER_TOOL_ACTION_WATERING_CAN:
        player->tool_action_animation =
            gPlayerToolActionParameters[player->tool_action_kind][player->tool_charge_level].animation;
        FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(
            gPlayerToolActionParameters[player->tool_action_kind][player->tool_charge_level].sound);
        if (!player->IsSelectedToolCursed())
            stamina_delta =
                gPlayerToolActionParameters[player->tool_action_kind][player->tool_charge_level].stamina_delta;
        else
            stamina_delta =
                gPlayerToolActionParameters[player->tool_action_kind]
                    [player->tool_charge_level].cursed_stamina_delta;
        break;

    case PLAYER_TOOL_ACTION_COW_POTION:
        player->tool_action_animation = ANIMATION_PLAYER_USE_COW_MIRACLE_POTION;
        FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_HEAL_OR_PURIFY);
        SelectAndPauseToolTarget(*player, gCowMiraclePotionPredicate);
        stamina_delta = -4;
        break;
    case PLAYER_TOOL_ACTION_SHEEP_POTION:
        player->tool_action_animation = ANIMATION_PLAYER_USE_SHEEP_MIRACLE_POTION;
        FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_HEAL_OR_PURIFY);
        SelectAndPauseToolTarget(*player, gSheepMiraclePotionPredicate);
        stamina_delta = -4;
        break;
    case PLAYER_TOOL_ACTION_SEEDS:
        player->tool_action_animation = ANIMATION_PLAYER_SOW_SEEDS;
        FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_SOW_SEEDS);
        stamina_delta = -2;
        break;
    case PLAYER_TOOL_ACTION_BRUSH:
        player->tool_action_animation = ANIMATION_PLAYER_BRUSH_LIVESTOCK;
        FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_BRUSH_LIVESTOCK);
        SelectAndPauseToolTarget(*player, gAnimalBrushPredicate);
        stamina_delta = -2;
        break;
    case PLAYER_TOOL_ACTION_MILKER:
        player->tool_action_animation = ANIMATION_PLAYER_USE_MILKER;
        FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_MILK_COW);
        SelectAndPauseToolTarget(*player, gAnimalMilkPredicate);
        stamina_delta = -4;
        break;
    case PLAYER_TOOL_ACTION_CLIPPERS:
        player->tool_action_animation = ANIMATION_PLAYER_USE_CLIPPERS;
        FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_SHEAR_SHEEP);
        SelectAndPauseToolTarget(*player, gAnimalShearPredicate);
        stamina_delta = -8;
        break;
    case PLAYER_TOOL_ACTION_BELL:
        player->tool_action_animation = ANIMATION_ID_0422;
        FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SEQUENCE_158);
        stamina_delta = -4;
        break;
    case PLAYER_TOOL_ACTION_MEDICINE:
        player->tool_action_animation = ANIMATION_PLAYER_USE_ANIMAL_MEDICINE;
        FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_HEAL_OR_PURIFY);
        SelectAndPauseToolTarget(*player, gAnimalMedicinePredicate);
        stamina_delta = -4;
        break;
    }

    player->ChangeStaminaAndFatigue(stamina_delta, player->GetToolFatiguePenalty());
}

void PlayerActor::BeginToolUse()
{
    action_state = 0x0A;
    action_timer = 20;
    ShowSelectedToolGraphic();
    FindActorSoundPlayer(GetGameWorld(*this)->GetSongPlayerPool())->Start(AUDIO_SFX_STAR_SPARKLE);
    Farmer & owner = *farmer;
    Tool tool = owner.GetUpgradedTool(owner.held_tool.GetTool());
    if (tool.GetId() == ITEM_TOOL_TELEPORT_STONE)
        ChangeStaminaAndFatigue(-2, GetToolFatiguePenalty());
    else
        ChangeStaminaAndFatigue(0, GetToolFatiguePenalty());
}

void PlayerActor::AdvanceToolCharge()
{
    if (tool_charge_count != 0 && tool_charge_level < tool_charge_count - 1) {
        ++tool_charge_frames;
        if (tool_charge_frames == 20) {
            tool_charge_frames = 0;
            ++tool_charge_level;
            if (tool_charge_level == 5)
                FindActorSoundPlayer(GetGameWorld(*this)->GetSongPlayerPool())->Start(AUDIO_SFX_ATTENTION_CHIME);
        }
    }
}

void PlayerActor::InitializeToolCharge()
{
    tool_charge_level = 0;
    tool_charge_frames = 0;
    if (farmer->held_tool.IsEmpty()) {
        tool_action_kind = PLAYER_TOOL_ACTION_NONE;
        return;
    }
    switch (farmer->GetUpgradedTool(farmer->held_tool.GetTool()).GetId()) {
    case ITEM_TOOL_SICKLE_IRON:
    case ITEM_TOOL_SICKLE_COPPER:
    case ITEM_TOOL_SICKLE_SILVER:
    case ITEM_TOOL_SICKLE_GOLD:
    case ITEM_TOOL_SICKLE_MYSTRILE:
    case ITEM_TOOL_SICKLE_CURSED:
    case ITEM_TOOL_SICKLE_BLESSED:
    case ITEM_TOOL_SICKLE_MYTHIC:
        tool_action_kind = PLAYER_TOOL_ACTION_SICKLE;
        break;
    case ITEM_TOOL_HOE_IRON:
    case ITEM_TOOL_HOE_COPPER:
    case ITEM_TOOL_HOE_SILVER:
    case ITEM_TOOL_HOE_GOLD:
    case ITEM_TOOL_HOE_MYSTRILE:
    case ITEM_TOOL_HOE_CURSED:
    case ITEM_TOOL_HOE_BLESSED:
    case ITEM_TOOL_HOE_MYTHIC:
        tool_action_kind = PLAYER_TOOL_ACTION_HOE;
        break;
    case ITEM_TOOL_AXE_IRON:
    case ITEM_TOOL_AXE_COPPER:
    case ITEM_TOOL_AXE_SILVER:
    case ITEM_TOOL_AXE_GOLD:
    case ITEM_TOOL_AXE_MYSTRILE:
    case ITEM_TOOL_AXE_CURSED:
    case ITEM_TOOL_AXE_BLESSED:
    case ITEM_TOOL_AXE_MYTHIC:
        tool_action_kind = PLAYER_TOOL_ACTION_AXE;
        break;
    case ITEM_TOOL_HAMMER_IRON:
    case ITEM_TOOL_HAMMER_COPPER:
    case ITEM_TOOL_HAMMER_SILVER:
    case ITEM_TOOL_HAMMER_GOLD:
    case ITEM_TOOL_HAMMER_MYSTRILE:
    case ITEM_TOOL_HAMMER_CURSED:
    case ITEM_TOOL_HAMMER_BLESSED:
    case ITEM_TOOL_HAMMER_MYTHIC:
        tool_action_kind = PLAYER_TOOL_ACTION_HAMMER;
        break;
    case ITEM_TOOL_WATERING_CAN_IRON:
    case ITEM_TOOL_WATERING_CAN_COPPER:
    case ITEM_TOOL_WATERING_CAN_SILVER:
    case ITEM_TOOL_WATERING_CAN_GOLD:
    case ITEM_TOOL_WATERING_CAN_MYSTRILE:
    case ITEM_TOOL_WATERING_CAN_CURSED:
    case ITEM_TOOL_WATERING_CAN_BLESSED:
    case ITEM_TOOL_WATERING_CAN_MYTHIC:
    {
        i32 x = GetQ16X() >> 16;
        i32 y = GetQ16Y() >> 16;
        fu8 direction = facing;
        switch (direction) {
        case FACING_UP:
            y -= 16;
            break;
        case FACING_DOWN:
            y += 16;
            break;
        case FACING_LEFT:
            x -= 16;
            break;
        case FACING_RIGHT:
            x += 16;
            break;
        }
        u32 map = location_map;
        GameObject * world = GetGameWorld(*this);
        MapTerrainView const & terrain = world->GetMapTerrain(map);
        FieldRenderTileAttributes const * tile = GetTerrainTile(terrain, x >> 3, y >> 3);
        if (tile != nullptr && tile->fields.water) {
            action_state = 0x1B;
            tool_action_kind = PLAYER_TOOL_ACTION_NONE;
            ChangeStaminaAndFatigue(-2, GetToolFatiguePenalty());
            FindActorSoundPlayer(world->GetSongPlayerPool())->Start(AUDIO_SFX_WATER_SPLASH);
            return;
        }
        if (func_0800E94C(*farmer) != 0) {
            tool_action_kind = PLAYER_TOOL_ACTION_WATERING_CAN;
        } else {
            tool_action_kind = PLAYER_TOOL_ACTION_NONE;
            return;
        }
        break;
    }
    case ITEM_TOOL_FISHING_ROD_IRON:
    case ITEM_TOOL_FISHING_ROD_COPPER:
    case ITEM_TOOL_FISHING_ROD_SILVER:
    case ITEM_TOOL_FISHING_ROD_GOLD:
    case ITEM_TOOL_FISHING_ROD_MYSTRILE:
    case ITEM_TOOL_FISHING_ROD_CURSED:
    case ITEM_TOOL_FISHING_ROD_BLESSED:
    case ITEM_TOOL_FISHING_ROD_MYTHIC:
        tool_action_kind = PLAYER_TOOL_ACTION_FISHING_ROD;
        break;
    case ITEM_TOOL_MIRACLE_POTION_COW:
        tool_action_kind = PLAYER_TOOL_ACTION_COW_POTION;
        break;
    case ITEM_TOOL_MIRACLE_POTION_SHEEP:
        tool_action_kind = PLAYER_TOOL_ACTION_SHEEP_POTION;
        break;
    case ITEM_TOOL_SEEDS_TURNIP:
    case ITEM_TOOL_SEEDS_POTATO:
    case ITEM_TOOL_SEEDS_CUCUMBER:
    case ITEM_TOOL_SEEDS_STRAWBERRY:
    case ITEM_TOOL_SEEDS_CABBAGE:
    case ITEM_TOOL_SEEDS_TOMATO:
    case ITEM_TOOL_SEEDS_CORN:
    case ITEM_TOOL_SEEDS_ONION:
    case ITEM_TOOL_SEEDS_PUMPKIN:
    case ITEM_TOOL_SEEDS_PINEAPPLE:
    case ITEM_TOOL_SEEDS_EGGPLANT:
    case ITEM_TOOL_SEEDS_CARROT:
    case ITEM_TOOL_SEEDS_SWEET_POTATO:
    case ITEM_TOOL_SEEDS_SPINACH:
    case ITEM_TOOL_SEEDS_GREEN_PEPPER:
    case ITEM_TOOL_SEEDS_GRASS:
    case ITEM_TOOL_SEEDS_MOON_DROP:
    case ITEM_TOOL_SEEDS_PINK_CAT:
    case ITEM_TOOL_SEEDS_MAGIC:
    case ITEM_TOOL_SEEDS_TOY_FLOWER:
        tool_action_kind = PLAYER_TOOL_ACTION_SEEDS;
        break;
    case ITEM_TOOL_BRUSH:
        tool_action_kind = PLAYER_TOOL_ACTION_BRUSH;
        break;
    case ITEM_TOOL_MILKER:
        tool_action_kind = PLAYER_TOOL_ACTION_MILKER;
        break;
    case ITEM_TOOL_CLIPPER_OR_CLIPPERS:
        tool_action_kind = PLAYER_TOOL_ACTION_CLIPPERS;
        break;
    case ITEM_TOOL_BELL:
        tool_action_kind = PLAYER_TOOL_ACTION_BELL;
        break;
    case ITEM_TOOL_ANIMAL_MEDICINE:
        tool_action_kind = PLAYER_TOOL_ACTION_MEDICINE;
        break;
    case ITEM_TOOL_BLUE_FEATHER:
    case ITEM_TOOL_PEDOMETER:
    case ITEM_TOOL_TELEPORT_STONE:
    case ITEM_TOOL_GEM_GODDESS:
    case ITEM_TOOL_GEM_KAPPA:
    case ITEM_TOOL_GEM_TRUTH:
        tool_action_kind = PLAYER_TOOL_ACTION_SPECIAL;
        break;
    default:
        tool_action_kind = PLAYER_TOOL_ACTION_NONE;
        break;
    }
    switch (farmer->GetUpgradedTool(farmer->held_tool.GetTool()).GetId()) {
    case ITEM_TOOL_SICKLE_IRON:
    case ITEM_TOOL_HOE_IRON:
    case ITEM_TOOL_AXE_IRON:
    case ITEM_TOOL_HAMMER_IRON:
    case ITEM_TOOL_WATERING_CAN_IRON:
    case ITEM_TOOL_FISHING_ROD_IRON:
        tool_charge_count = 1;
        break;
    case ITEM_TOOL_SICKLE_COPPER:
    case ITEM_TOOL_HOE_COPPER:
    case ITEM_TOOL_AXE_COPPER:
    case ITEM_TOOL_HAMMER_COPPER:
    case ITEM_TOOL_WATERING_CAN_COPPER:
    case ITEM_TOOL_FISHING_ROD_COPPER:
        tool_charge_count = 2;
        break;
    case ITEM_TOOL_SICKLE_SILVER:
    case ITEM_TOOL_HOE_SILVER:
    case ITEM_TOOL_AXE_SILVER:
    case ITEM_TOOL_HAMMER_SILVER:
    case ITEM_TOOL_WATERING_CAN_SILVER:
    case ITEM_TOOL_FISHING_ROD_SILVER:
        tool_charge_count = 3;
        break;
    case ITEM_TOOL_SICKLE_GOLD:
    case ITEM_TOOL_HOE_GOLD:
    case ITEM_TOOL_AXE_GOLD:
    case ITEM_TOOL_HAMMER_GOLD:
    case ITEM_TOOL_WATERING_CAN_GOLD:
    case ITEM_TOOL_FISHING_ROD_GOLD:
        tool_charge_count = 4;
        break;
    case ITEM_TOOL_SICKLE_MYSTRILE:
    case ITEM_TOOL_HOE_MYSTRILE:
    case ITEM_TOOL_AXE_MYSTRILE:
    case ITEM_TOOL_HAMMER_MYSTRILE:
    case ITEM_TOOL_WATERING_CAN_MYSTRILE:
    case ITEM_TOOL_FISHING_ROD_MYSTRILE:
        tool_charge_count = 5;
        break;
    case ITEM_TOOL_SICKLE_CURSED:
    case ITEM_TOOL_SICKLE_BLESSED:
    case ITEM_TOOL_HOE_CURSED:
    case ITEM_TOOL_HOE_BLESSED:
    case ITEM_TOOL_AXE_CURSED:
    case ITEM_TOOL_AXE_BLESSED:
    case ITEM_TOOL_HAMMER_CURSED:
    case ITEM_TOOL_HAMMER_BLESSED:
    case ITEM_TOOL_WATERING_CAN_CURSED:
    case ITEM_TOOL_WATERING_CAN_BLESSED:
    case ITEM_TOOL_FISHING_ROD_CURSED:
    case ITEM_TOOL_FISHING_ROD_BLESSED:
        tool_charge_count = 6;
        break;
    case ITEM_TOOL_SICKLE_MYTHIC:
    case ITEM_TOOL_HOE_MYTHIC:
    case ITEM_TOOL_AXE_MYTHIC:
    case ITEM_TOOL_HAMMER_MYTHIC:
    case ITEM_TOOL_WATERING_CAN_MYTHIC:
    case ITEM_TOOL_FISHING_ROD_MYTHIC:
        tool_charge_count = 7;
        break;
    default:
        tool_charge_count = 0;
        break;
    }
}

// Keep the unsigned slot-range check inlined into the collision loop.
static inline u8 IsPushableAnimalSlot(u32 slot)
{
    return slot - ENTITY_FARM_DOG <= ENTITY_BARN_ANIMAL_SLOT_16 - ENTITY_FARM_DOG;
}

extern "C" void UpdatePlayerMovementAndCollision(PlayerActor * player)
{
    enum { MaxPushFrames = 90, PushTimeout = 8 };
    u8 terrain_storage[sizeof(MapTerrainView)] ALIGN(4);
    GameObject * world;
    u32 map_id, can_push, facing, push_duration, slot_count;
    u32 const * collision_slots;
    u32 index, slot;
    // Keep the entity result and bounds in the collision loop's original stack slots.
    AEntity * nearby[1];
    Box current_bounds, moved_bounds, entity_bounds, terrain_bounds;
    i32 y_speed;

    if (player->animal_push_timeout) {
        if (--player->animal_push_timeout == 0) {
            for (u32 animal_slot = ENTITY_FARM_DOG; animal_slot <= ENTITY_BARN_ANIMAL_SLOT_16; animal_slot++) {
                AnimalActor * animal = static_cast<AnimalActor *>(GetGameWorld(*player)->GetEntity(animal_slot));
                if (animal)
                    animal->vfunc_40();
            }
        } else if (player->animal_push_duration < MaxPushFrames) {
            player->animal_push_duration++;
        }
    } else if (player->animal_push_duration) {
        player->animal_push_duration--;
    }

    world = GetGameWorld(*player);
    map_id = player->location_map;
    if ((player->x_speed_q16 || (y_speed = player->y_speed_q16)) &&
        player->action_state != 0x2C && player->action_state != 0x35) {
        current_bounds = player->GetBox();
        Box * bounds = &current_bounds;
        can_push = static_cast<u8>(player->IsRidingHorse() ^ 1);
        facing = player->facing;
        push_duration = player->animal_push_duration;
        moved_bounds = bounds->Moved(static_cast<i32>(player->x_speed_q16) >> 16,
            static_cast<i32>(player->y_speed_q16) >> 16);
        Box * next_bounds = &moved_bounds;

        if (player->movement_mode != 2) {
            slot_count = ARRAY_COUNT(gPlayerCollisionEntitySlots);
            collision_slots = gPlayerCollisionEntitySlots;
        } else {
            slot_count = ARRAY_COUNT(gRunningPlayerCollisionEntitySlots);
            collision_slots = gRunningPlayerCollisionEntitySlots;
        }
        for (index = 0; index < slot_count; index++) {
            slot = collision_slots[index];
            nearby[0] = world->GetEntity(slot);
            if (nearby[0] && nearby[0]->location_map == map_id) {
                entity_bounds = nearby[0]->GetBox();
                Box * obstacle = &entity_bounds;
                u32 already_overlaps = BoxesOverlap(*obstacle, *bounds);
                if (!already_overlaps && BoxesOverlap(*obstacle, *next_bounds)) {
                    player->x_speed_q16 = 0;
                    player->y_speed_q16 = 0;
                    if (can_push && IsPushableAnimalSlot(slot)) {
                        static_cast<AnimalActor *>(nearby[0])->RespondToPush(facing, push_duration);
                        player->animal_push_timeout = PushTimeout;
                    }
                }
            }
        }
    }

    i32 x_speed = player->x_speed_q16;
    y_speed = player->y_speed_q16;
    if (x_speed == 0 && y_speed == 0)
        return;

    i32 old_x = player->x_q16;
    i32 old_y = player->y_q16;
    i32 x = x_speed + old_x;
    i32 y = y_speed + old_y;
    if (x < 0) {
        x = 0;
    } else {
        i32 limit = world->GetMapPixelWidth(map_id) << 16;
        if (x > limit)
            x = limit;
    }
    if (y < 0) {
        y = 0;
    } else {
        i32 limit = world->GetMapPixelHeight(map_id) << 16;
        if (y > limit)
            y = limit;
    }

    if (static_cast<u8>(player->action_state - 0x2C) <= 1) {
        player->x_q16 = x;
        player->y_q16 = y;
    } else {
        MapTerrainView * terrain = new (terrain_storage) MapTerrainView(world->GetMapTerrain(map_id));
        terrain_bounds = player->GetBox();
        if (IsMapTerrainBoxBlocked(*terrain, terrain_bounds)) {
            player->x_q16 = x;
            player->y_q16 = y;
        } else {
            // Preserve the evaluation order of the translated terrain bounds.
            Box next;
            i32 dx, dy;
            dx = (x >> 16) - (old_x >> 16);
            dy = (y >> 16) - (old_y >> 16);
            {
                i32 x1 = terrain_bounds.x1;
                i32 y1 = terrain_bounds.y1;
                i32 x2 = terrain_bounds.x2;
                i32 y2 = terrain_bounds.y2;
                Box * destination = &next;
                destination->x1 = dx + x1;
                destination->y1 = dy + y1;
                destination->x2 = dx + x2;
                destination->y2 = dy + y2;
            }
            {
                bool can_move = !IsMapTerrainBoxBlocked(*terrain, next);
                if (can_move) {
                    player->x_q16 = x;
                    player->y_q16 = y;
                } else if (dx > 0) {
                    ResolvePlayerTerrainMovement(player, FACING_RIGHT, dx);
                } else if (dx < 0) {
                    ResolvePlayerTerrainMovement(player, FACING_LEFT, -dx);
                } else if (dy > 0) {
                    ResolvePlayerTerrainMovement(player, FACING_DOWN, dy);
                } else if (dy < 0) {
                    ResolvePlayerTerrainMovement(player, FACING_UP, -dy);
                }
            }
        }
    }

    if (static_cast<u8>(player->IsRidingHorse())) {
        AEntity * horse = world->GetEntity(ENTITY_FARM_HORSE);
        horse->x_q16 = player->x_q16;
        horse->y_q16 = player->y_q16;
    }
}

u32 PlayerActor::SelectActionAnimation()
{
    return SelectPlayerActionAnimation(*this);
}

struct MountedInputFrame {
    Location target;
    u8 terrain_result[sizeof(MapTerrainView)] ALIGN(4);
    GameSceneScriptRequest request;
    HardwareKeySnapshot held;
};

static inline FieldRenderTileAttributes const * FindMountedInteractionTile(
    MapTerrainView const & terrain, u32 x, u32 y)
{
    FieldRenderTileAttributes const * attributes = terrain.attributes;
    u32 width = terrain.width;
    if (attributes && x <= width && y <= terrain.height) {
        u8 const * indices = terrain.indices;
        u32 index = width * y + x;
        FieldRenderTileAttributes const * tile;
        if (indices)
            tile = attributes + indices[index];
        else
            tile = attributes + index;
        return tile;
    }
    return nullptr;
}

extern "C" void UpdateMountedPlayerInput(PlayerActor * player, HardwareInputState * input)
{
    // Keep both returned objects ahead of the script request and key snapshot.
    MountedInputFrame frame;

    frame.held.value = 0;
    u16 pressed = 0;
    if (input) {
        frame.held.value = input->held;
        pressed = input->pressed;
    }

    player->movement_mode = 0;
    if (!player->condition_action && (pressed & A_BUTTON)) {
        new (&frame.target) Location(player->AEntity::GetLocation());
        switch (player->facing) {
        case FACING_UP:
            frame.target.y = (static_cast<u32>(frame.target.y) * 0x10000 - 0x100000) >> 16;
            break;
        case FACING_DOWN:
            frame.target.y = (static_cast<u32>(frame.target.y) * 0x10000 + 0x100000) >> 16;
            break;
        case FACING_LEFT:
            frame.target.x = static_cast<i16>(frame.target.x - 16);
            break;
        case FACING_RIGHT:
            frame.target.x = static_cast<i16>(frame.target.x + 16);
            break;
        }

        u32 map_id = player->location_map;
        GameObject * world = GetGameWorld(*player);
        MapTerrainView * terrain = new (frame.terrain_result) MapTerrainView(world->GetMapTerrain(map_id));
        u32 x = frame.target.x >> 3;
        u32 y = static_cast<i16>(frame.target.y) >> 3;
        FieldRenderTileAttributes const * tile;
        // Keep the resolved attributes in the register used by the script check.
        THUMB_REGISTER_SCOPE(2, tile = FindMountedInteractionTile(*terrain, x, y));
        if (tile && tile->fields.interaction_script_id) {
            GetGameWorld(*player)->QueueScript(
                frame.request.Assign(tile->fields.interaction_script_id, 0), 0);
            return;
        }
    }

    u8 dx;
    // The single scope retains the horizontal step in the original register.
    THUMB_REGISTER_SCOPE(1, dx = 0);
    u8 dy = 0;
    u8 direction = player->facing;
    if (player->condition_action || (pressed & (A_BUTTON | B_BUTTON))) {
        player->action_state = 0x23;
    } else if (({
        HardwareKeySnapshot captured;
        captured.value = frame.held.value;
        ({
            u32 vertical = captured.buttons.up | captured.buttons.down;
            u32 left_or_vertical = captured.buttons.left | vertical;
            u32 dpad = captured.buttons.right | left_or_vertical;
            captured.buttons.r | dpad;
        });
    })) {
        HardwareKeySnapshot * held = &frame.held;
        // Keep the selected facing in the same register across the movement switch.
        if (held->buttons.left)
            THUMB_REGISTER_SCOPE(1, direction = FACING_LEFT);
        else if (held->buttons.right)
            THUMB_REGISTER_SCOPE(1, direction = FACING_RIGHT);
        else if (held->buttons.up)
            THUMB_REGISTER_SCOPE(1, direction = FACING_UP);
        else if (held->buttons.down)
            THUMB_REGISTER_SCOPE(1, direction = FACING_DOWN);

        switch (direction) {
        case FACING_LEFT:
            // Keep the horizontal step in the same register in both directions.
            THUMB_REGISTER_SCOPE(1, dx = static_cast<u8>(-2));
            break;
        case FACING_RIGHT:
            // Keep the horizontal step in the same register in both directions.
            THUMB_REGISTER_SCOPE(1, dx = 2);
            break;
        case FACING_UP:
            dy = static_cast<u8>(-2);
            break;
        case FACING_DOWN:
            dy = 2;
            break;
        }

        // Keep the pressed shoulder and speed values in the original Thumb registers.
        THUMB_REGISTER_SCOPE(3, {
            u8 const control_bits = *reinterpret_cast<u8 const *>(&player->save_image->display_options);
            if (!(static_cast<u32>(control_bits) << 31)) {
                if ((held->bytes[1] & (R_BUTTON >> 8)) == 0) {
                    player->movement_mode = 1;
                } else {
                    player->movement_mode = 2;
                    // Preserve the horizontal step across the scale operation.
                    THUMB_REGISTER_SCOPE(1, dx *= 2);
                    dy *= 2;
                }
            } else {
                if ((held->bytes[1] & (R_BUTTON >> 8)) == 0) {
                    player->movement_mode = 2;
                    // Preserve the horizontal step across the scale operation.
                    THUMB_REGISTER_SCOPE(1, dx *= 2);
                    dy *= 2;
                } else {
                    player->movement_mode = 1;
                }
            }
        });
    }

    // Preserve the original register when writing the horizontal speed.
    THUMB_REGISTER_SCOPE(1, player->x_speed_q16 = static_cast<i8>(dx) * 0x10000);
    player->y_speed_q16 = static_cast<i8>(dy) * 0x10000;
    if (player->facing != direction)
        player->SetAnimFacing(direction);

    AActorEntity * horse = static_cast<AActorEntity *>(GetGameWorld(*player)->GetEntity(ENTITY_FARM_HORSE));
    if (horse->facing != direction)
        horse->SetAnimFacing(direction);
}

void PlayerActor::UpdateEmoteInput(HardwareInputState * input)
{
    u32 pressed = 0;
    if (input != nullptr)
        pressed = input->pressed;
    if (condition_action || (pressed & (A_BUTTON | B_BUTTON | DPAD_RIGHT | DPAD_LEFT
        | DPAD_UP | DPAD_DOWN | R_BUTTON | L_BUTTON))) {
        StopActorSpriteEffect(*this);
        action_state = 0x18;
        if (pressed & DPAD_LEFT) {
            if (facing != FACING_LEFT)
                SetAnimFacing(FACING_LEFT);
        } else if (pressed & DPAD_RIGHT) {
            if (facing != FACING_RIGHT)
                SetAnimFacing(FACING_RIGHT);
        } else if (pressed & DPAD_UP) {
            if (facing != FACING_UP)
                SetAnimFacing(FACING_UP);
        } else if (pressed & DPAD_DOWN) {
            if (facing != FACING_DOWN)
                SetAnimFacing(FACING_DOWN);
        }
    }
}

void PlayerActor::UpdateToolSelectionInput(HardwareInputState * input)
{
    GameSceneScriptRequest keyboard_request;
    GameSceneScriptRequest & request = keyboard_request;
    HardwareKeySnapshot held = { 0 };
    HardwareKeySnapshot pressed;
    pressed.value = 0;
    HardwareKeySnapshot repeated = { 0 };
    if (input) {
        held.value = input->held;
        pressed.value = input->pressed;
        repeated.value = input->repeated;
    }

    if (condition_action) {
        action_state = 0;
    } else if (held.buttons.b | held.buttons.l) {
        if (repeated.buttons.up | repeated.buttons.left) {
            CycleSelectedTool(true);
        } else {
            bool reverse_direction = repeated.buttons.down | repeated.buttons.right;
            bool reverse_request = pressed.buttons.b | reverse_direction;
            if (pressed.buttons.l | reverse_request) {
                CycleSelectedTool(false);
                return;
            }
            u8 const * const pressed_bytes = pressed.bytes;
            if (pressed_bytes[0] & A_BUTTON) {
                GetGameWorld(*this)->QueueScript(
                    request.Assign(EventScript_0974_SystemMenu_OpenNameEntryKeyboard, 0), 0);
                action_state = 0;
            } else if (pressed_bytes[1] & (R_BUTTON >> 8)) {
                action_state = 0;
            }
        }
    } else {
        action_state = 0;
    }
}

extern "C" void UpdatePlayerRucksackInput(PlayerActor * player, HardwareInputState * input)
{
    GameSceneScriptRequest chord_request;
    GameSceneScriptRequest keyboard_request;
    HardwareKeySnapshot held;
    HardwareKeySnapshot pressed;
    HardwareKeySnapshot repeated;
    // Allocate the two request slots before the captured key words.
    asm ("" : "=m"(chord_request), "=m"(keyboard_request), "=m"(held), "=m"(pressed));

    held.value = 0;
    pressed.value = 0;
    repeated.value = 0;
    if (input != nullptr) {
        held.value = input->held;
        pressed.value = input->pressed;
        repeated.value = input->repeated;
    }
    if (player->condition_action) {
        player->action_state = 0;
    } else if (held.buttons.a | held.buttons.l) {
        if (repeated.buttons.up | repeated.buttons.left) {
            if (!IsHeldItemEmpty(&player->farmer->held_item))
                player->CycleRucksackWhileHolding(true);
            else
                player->CycleRucksackWhileEmptyHanded(true);
        } else {
            bool reverse_direction = (repeated.buttons.down | repeated.buttons.right);
            bool reverse_request = (pressed.buttons.a | reverse_direction);
            if (pressed.buttons.l | reverse_request) {
                if (!IsHeldItemEmpty(&player->farmer->held_item))
                    player->CycleRucksackWhileHolding(false);
                else
                    player->CycleRucksackWhileEmptyHanded(false);
                return;
            }
            u8 const * const pressed_bytes = pressed.bytes;
            if (pressed_bytes[0] & B_BUTTON) {
                u8 const * const held_bytes = held.bytes;
                if ((*reinterpret_cast<u16 const *>(held.bytes) & (A_BUTTON | L_BUTTON))
                    == (A_BUTTON | L_BUTTON)) {
                    GetGameWorld(*player)->QueueScript(
                        chord_request.Assign(EventScript_0974_SystemMenu_OpenNameEntryKeyboard, 0), 0);
                    player->action_state = 0;
                } else if (held_bytes[0] & A_BUTTON) {
                    GetGameWorld(*player)->QueueScript(
                        keyboard_request.Assign(EventScript_0974_SystemMenu_OpenNameEntryKeyboard, 0), 0);
                    player->action_state = 0;
                } else if (held_bytes[1] & (L_BUTTON >> 8)) {
                    if (!IsHeldItemEmpty(&player->farmer->held_item)) {
                        if (!IsHeldItemWrapped(&player->farmer->held_item)
                            && player->farmer->held_item.GetKind() == HeldItem::KIND_FOOD) {
                            Food food = GetHeldFood(&player->farmer->held_item);
                            player->ChangeStaminaAndFatigue(food.GetStaminaGain(), food.GetFatigueGain());
                            if (!food.IsDrink()) {
                                player->action_state = 15;
                                FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())
                                    ->Start(AUDIO_SFX_EAT);
                            } else {
                                player->action_state = 16;
                                FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())
                                    ->Start(AUDIO_SFX_DRINK);
                            }
                            player->HideHeldGraphic();
                            ::ClearHeldItem(&player->farmer->held_item);
                        } else {
                            player->action_state = 0;
                        }
                    } else {
                        player->CycleSelectedTool(false);
                    }
                }
            } else if (pressed_bytes[1] & (R_BUTTON >> 8)) {
                player->action_state = 0;
            }
        }
    } else {
        player->action_state = 0;
    }
}

extern "C" void UpdatePlayerItemShortcutInput(PlayerActor * player, HardwareInputState * input)
{
    HardwareKeySnapshot held = { 0 };
    HardwareKeySnapshot pressed = { 0 };
    if (input != nullptr) {
        held.value = input->held;
        pressed.value = input->pressed;
    }

    // Keep the captured keys available as both bitfields and bytes.
    asm ("" : "+m"(held), "+m"(pressed));
    if (player->condition_action) {
        player->action_state = 0;
        return;
    }
    if (held.bytes[1] & (L_BUTTON >> 8)) {
        if (pressed.buttons.up | pressed.buttons.left) {
            if (IsHeldItemEmpty(&player->farmer->held_item)) {
                player->action_state = 0x16;
                player->whistle_targets = 1;
                FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SEQUENCE_103);
            } else {
                player->action_state = 0;
            }
            return;
        }
        if (pressed.buttons.down | pressed.buttons.right) {
            if (IsHeldItemEmpty(&player->farmer->held_item)) {
                player->action_state = 0x16;
                player->whistle_targets = 2;
                FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SEQUENCE_103);
            } else {
                player->action_state = 0;
            }
            return;
        }
        if (pressed.bytes[0] & A_BUTTON) {
            if (IsHeldItemEmpty(&player->farmer->held_item))
                player->CycleRucksackWhileEmptyHanded(true);
            else
                player->CycleRucksackWhileHolding(true);
        } else if (pressed.bytes[0] & B_BUTTON) {
            if (IsHeldItemEmpty(&player->farmer->held_item)) {
                player->CycleSelectedTool(false);
            } else if (!IsHeldItemWrapped(&player->farmer->held_item)
                && player->farmer->held_item.GetKind() == HeldItem::KIND_FOOD) {
                Food food = GetHeldFood(&player->farmer->held_item);
                player->ChangeStaminaAndFatigue(food.GetStaminaGain(), food.GetFatigueGain());
                if (!food.IsDrink()) {
                    player->action_state = 0x0F;
                    FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_EAT);
                } else {
                    player->action_state = 0x10;
                    FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_DRINK);
                }
                player->HideHeldGraphic();
                ClearHeldItem(&player->farmer->held_item);
            } else {
                player->action_state = 0;
            }
        } else if (pressed.bytes[1] & (R_BUTTON >> 8)) {
            player->action_state = 0;
        }
    } else if (IsHeldItemEmpty(&player->farmer->held_item)) {
        player->action_state = 0x16;
        player->whistle_targets = 3;
        FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SEQUENCE_103);
    } else {
        player->action_state = 0;
    }
}

extern "C" void UpdatePlayerToolChargeInput(PlayerActor * player, HardwareInputState * input)
{
    HardwareKeySnapshot held = { 0 };
    HardwareKeySnapshot pressed = { 0 };
    if (input != nullptr) {
        held.value = input->held;
        pressed.value = input->pressed;
    }
    // Keep one snapshot for both bitfield and byte views.
    asm ("" : "+m"(pressed));
    if (player->condition_action) {
        player->action_state = 0;
        return;
    }
    // The held B key and the pressed L key occupy the same bit within
    // their respective bytes in a GBA key snapshot.
    register u32 tool_key_bit asm("r5") = B_BUTTON;
    asm ("" : "+l"(tool_key_bit));
    if (static_cast<u8>(held.value & tool_key_bit)) {
        if (IsHeldItemEmpty(&player->farmer->held_item))
            player->AdvanceToolCharge();

        // Check the four packed directional bits without consuming the
        // snapshot used by the following prioritized key tests.
        u32 state = pressed.value;
        u32 vertical = ((state << 25) >> 31) | ((state << 24) >> 31);
        u32 mixed = ((state << 26) >> 31) | vertical;
        u32 direction_bits = ((state << 27) >> 31) | mixed;
        if (direction_bits) {
            if (pressed.bytes[0] & DPAD_LEFT) {
                if (player->facing != FACING_LEFT)
                    player->SetAnimFacing(FACING_LEFT);
            } else if (pressed.bytes[0] & DPAD_RIGHT) {
                if (player->facing != FACING_RIGHT)
                    player->SetAnimFacing(FACING_RIGHT);
            } else if (pressed.bytes[0] & DPAD_UP) {
                if (player->facing != FACING_UP)
                    player->SetAnimFacing(FACING_UP);
            } else if (pressed.bytes[0] & DPAD_DOWN) {
                if (player->facing != FACING_DOWN)
                    player->SetAnimFacing(FACING_DOWN);
            }
            return;
        }
        register u8 const * key_bytes asm("r1") = pressed.bytes;
        register u32 shoulder_keys asm("r3") = key_bytes[1];
        register u32 primary_bit asm("r0") = A_BUTTON;
        asm ("" : "+l"(primary_bit));
        register u32 cancel_pressed asm("r4") = primary_bit & shoulder_keys;
        if (cancel_pressed) {
            // The direction path already returned, so this is the cleared state.
            player->action_state = direction_bits;
        } else if (({
            register u32 key asm("r1") = key_bytes[0];
            asm ("" : "+l"(primary_bit));
            primary_bit & key;
        })) {
            // This branch follows the R-key check; cancel_pressed is zero.
            GameSceneScriptRequest keyboard;
            GetGameWorld(*player)->QueueScript(
                keyboard.Assign(EventScript_0974_SystemMenu_OpenNameEntryKeyboard, cancel_pressed), 0);
            player->action_state = cancel_pressed;
        } else {
            register u32 switch_selected asm("r0") = tool_key_bit & shoulder_keys;
            asm ("" : : "l"(switch_selected));
            if (switch_selected) {
                if (IsHeldItemEmpty(&player->farmer->held_item)) {
                    player->CycleSelectedTool(false);
                } else if (!IsHeldItemWrapped(&player->farmer->held_item)
                    && player->farmer->held_item.GetKind() == HeldItem::KIND_FOOD) {
                    Food food = GetHeldFood(&player->farmer->held_item);
                    player->ChangeStaminaAndFatigue(food.GetStaminaGain(), food.GetFatigueGain());
                    if (!food.IsDrink()) {
                        player->action_state = 0x0F;
                        FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_EAT);
                    } else {
                        player->action_state = 0x10;
                        FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_DRINK);
                    }
                    player->HideHeldGraphic();
                    ClearHeldItem(&player->farmer->held_item);
                } else {
                    player->action_state = 0;
                }
            }
        }
    } else {
        if (!IsHeldItemEmpty(&player->farmer->held_item)) {
            player->StoreHeldItemInRucksack();
        } else if (player->tool_action_kind == PLAYER_TOOL_ACTION_NONE) {
            player->action_state = 0;
        } else if (player->tool_action_kind == PLAYER_TOOL_ACTION_SPECIAL) {
            player->BeginToolUse();
        } else {
            ExecuteSelectedPlayerTool(player);
        }
        return;
    }
}

// The native constructor receives a packed Food in one argument word.
extern "C" void ConstructPickupRucksackItem(RucksackItem * item, u32 packed_food)
    asm("__12RucksackItemG4Food");

struct PrimaryActionFieldPickup {
    RucksackItem item;
    Location location;
};

// The interaction target uses a word-aligned copy of the packed position.
typedef Location PrimaryActionLocation ALIGN(4);

struct PrimaryActionInputFrame {
    Location position;
    // The action uses this slot for only one returned view or pickup at a time.
    u8 pickup_storage[sizeof(MapTerrainView)] ALIGN(4);
    u8 terrain_storage[sizeof(MapTerrainView)] ALIGN(4);
    GameSceneScriptRequest keyboard;
    HardwareKeySnapshot pressed;
    Box front;
    Box front_query;
    Box mount_bounds;
    Box mount_query;
    Vec2 escape;
    Vec2 escape_step;
    Box adjusted_mount_bounds;
    u8 horse_product_storage[sizeof(Product)];
    u8 basket_product_storage[sizeof(Product)];
    u8 ball_article_storage[sizeof(Article)];
    GameSceneScriptRequest interaction;
};

static inline void RemovePickedUpAnimal(GameObject & world, u32 slot)
{
    AnimalActor * animal = static_cast<AnimalActor *>(world.GetEntity(slot));
    if (animal)
        animal->PauseMovement(60);
    world.RemoveEntity(slot);
}

extern "C" void UpdatePlayerPrimaryActionInput(PlayerActor * player, HardwareInputState * input)
{
    enum {
        FirstEggSlot = 76,
        LastEggSlot = FirstEggSlot + Coop::MAX_CAPACITY - 1,
        NoOverlappingEntity = 100,
        MountingFrames = 24,
        InteractionDistance = 16,
    };
    PrimaryActionInputFrame frame;

    u32 held = 0;
    frame.pressed.value = held;
    if (input != nullptr) {
        held = input->held;
        frame.pressed.value = input->pressed;
    }
    if (player->condition_action) {
        player->action_state = 0;
        return;
    }
    if (held & A_BUTTON) {
        u8 const * pressed = frame.pressed.bytes;
        if (pressed[0] & B_BUTTON) {
            GetGameWorld(*player)->QueueScript(
                frame.keyboard.Assign(EventScript_0974_SystemMenu_OpenNameEntryKeyboard, 0), 0);
            player->action_state = 0;
            return;
        }
        if (pressed[1] & (L_BUTTON >> 8)) {
            if (!IsHeldItemEmpty(&player->farmer->held_item))
                player->CycleRucksackWhileHolding(true);
            else
                player->CycleRucksackWhileEmptyHanded(false);
            return;
        }
        if (pressed[1] & (R_BUTTON >> 8))
            player->action_state = 0;
        return;
    }

    player->action_state = 0;
    GameObject * world = GetGameWorld(*player);
    new (&frame.position) Location(player->AEntity::GetLocation());
    // Borrow the same return slot through the later tile query.
    Location const * location;
    THUMB_REGISTER_SCOPE(1, location = &frame.position);
    u32 facing = player->facing;
    new (&frame.front) Box(GetActorInteractionBounds(*player, facing));
    frame.front_query = frame.front;
    // Prepare the bounds argument before resolving the virtual call.
    Box const * front_query;
    THUMB_REGISTER_SCOPE(1, front_query = &frame.front_query);
    u32 slot = world->FindNearestOverlappingEntitySlot(frame.position, *front_query);
    i32 script_id = EventScript_None;
    i32 handled = 0;
    switch (slot) {
    case ENTITY_FARM_HORSE:
        if (player->save_image->farm.GetHorse()->GetGrowthStage() == Horse::STAGE_1) {
            if (IsHeldItemEmpty(&player->farmer->held_item)) {
                u32 map_id = player->location_map;
                MapTerrainView * terrain =
                    new (frame.pickup_storage) MapTerrainView(world->GetMapTerrain(map_id));
                i32 x = player->x_q16 >> 16;
                i32 y = player->y_q16 >> 16;
                Box * bounds = &frame.mount_bounds;
                bounds->x1 = x - 7;
                bounds->y1 = y - 9;
                bounds->x2 = x + 7;
                bounds->y2 = y + 5;
                frame.mount_query = frame.mount_bounds;
                if (static_cast<u8>(IsMapTerrainBoxBlocked(*terrain, frame.mount_query) ^ 1) == 0) {
                    new (&frame.escape) Vec2(GetTerrainEscapeOffset(*terrain, frame.mount_query));
                    frame.escape_step = frame.escape;
                    Vec2 const * step = &frame.escape_step;
                    x += step->x;
                    y += step->y;
                    Box * bounds = &frame.adjusted_mount_bounds;
                    bounds->x1 = x - 7;
                    bounds->y1 = y - 9;
                    bounds->x2 = x + 7;
                    bounds->y2 = y + 5;
                    if (static_cast<u8>(IsMapTerrainBoxBlocked(*terrain, frame.adjusted_mount_bounds) ^ 1) == 0)
                        break;
                }

                i32 horse_x = static_cast<u32>(x) << 16;
                i32 horse_y = static_cast<u32>(y) << 16;
                HorseActor * horse = static_cast<HorseActor *>(world->GetEntity(ENTITY_FARM_HORSE));
                horse->BeginRiding();
                horse->x_q16 = horse_x;
                horse->y_q16 = horse_y;
                horse->x_speed_q16 = 0;
                horse->y_speed_q16 = 0;
                switch (player->facing) {
                case FACING_UP:
                    if (horse->facing != FACING_RIGHT)
                        horse->SetAnimFacing(FACING_RIGHT);
                    break;
                case FACING_DOWN:
                    if (horse->facing != FACING_LEFT)
                        horse->SetAnimFacing(FACING_LEFT);
                    break;
                case FACING_LEFT:
                    if (horse->facing != FACING_UP)
                        horse->SetAnimFacing(FACING_UP);
                    break;
                case FACING_RIGHT:
                    if (horse->facing != FACING_DOWN)
                        horse->SetAnimFacing(FACING_DOWN);
                    break;
                }
                i32 player_x = player->x_q16;
                player->mounting_velocity_x_q16 = (horse_x - player_x) / MountingFrames;
                i32 player_y = player->y_q16;
                player->mounting_velocity_y_q16 = (horse_y - player_y) / MountingFrames;
                player->x_speed_q16 = player->mounting_velocity_x_q16;
                player->y_speed_q16 = player->mounting_velocity_y_q16;
                handled = 1;
                player->action_state = 0x22;
            } else {
                Product value = player->GetHeldProduct();
                Product * product = new (frame.horse_product_storage) Product(value);
                if (!product->GetPrice())
                    break;
                GameObject * current_world = GetGameWorld(*player);
                current_world->ShipProduct(*product);
                player->action_state = 14;
                handled = 1;
                HorseActor * horse = static_cast<HorseActor *>(current_world->GetEntity(ENTITY_FARM_HORSE));
                if (horse != nullptr) {
                    horse->PauseMovement(60);
                    StartActorSpriteEffect(*horse, 5, false);
                }
                FindActorSoundPlayer(current_world->GetSongPlayerPool())->Start(AUDIO_SFX_SHIPMENT_DEPOSIT);
            }
        } else {
            script_id = EventScript_0009_FarmEvent_Foal_Talk;
        }
        break;

    case ENTITY_FARM_DOG:
        if (!IsHeldItemEmpty(&player->farmer->held_item))
            break;
        RemovePickedUpAnimal(*GetGameWorld(*player), slot);
        player->PickUpDog();
        return;

    case ENTITY_BASKET:
        if (IsHeldItemEmpty(&player->farmer->held_item)) {
            GetGameWorld(*player)->RemoveEntity(slot);
            player->PickUpBasket();
            return;
        } else {
            Product value = player->GetHeldProduct();
            Product * product = new (frame.basket_product_storage) Product(value);
            if (!product->GetPrice())
                break;
            ShippingBasketEntity * basket = static_cast<ShippingBasketEntity *>(
                GetGameWorld(*player)->GetEntity(ENTITY_BASKET));
            u32 size = basket->contents->GetSize();
            u32 full = 0;
            if (size == ARRAY_COUNT(basket->contents->product_ids))
                full = 1;
            if (!full) {
                basket->AppendItem(*product);
                player->action_state = 14;
                handled = 1;
                FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_SHIPMENT_DEPOSIT);
            } else {
                script_id = EventScript_0973_SystemEvent_BasketFull;
            }
        }
        break;

    case ENTITY_ANIMAL_CHICKEN_SLOT_1:
    case ENTITY_ANIMAL_CHICKEN_SLOT_2:
    case ENTITY_ANIMAL_CHICKEN_SLOT_3:
    case ENTITY_ANIMAL_CHICKEN_SLOT_4:
    case ENTITY_ANIMAL_CHICKEN_SLOT_5:
    case ENTITY_ANIMAL_CHICKEN_SLOT_6:
    case ENTITY_ANIMAL_CHICKEN_SLOT_7:
    case ENTITY_ANIMAL_CHICKEN_SLOT_8:
        if (!IsHeldItemEmpty(&player->farmer->held_item))
            break;
        RemovePickedUpAnimal(*GetGameWorld(*player), slot);
        player->PickUpChicken(static_cast<u8>(slot - ENTITY_ANIMAL_CHICKEN_SLOT_1));
        return;

    case ENTITY_BARN_ANIMAL_SLOT_1:
    case ENTITY_BARN_ANIMAL_SLOT_2:
    case ENTITY_BARN_ANIMAL_SLOT_3:
    case ENTITY_BARN_ANIMAL_SLOT_4:
    case ENTITY_BARN_ANIMAL_SLOT_5:
    case ENTITY_BARN_ANIMAL_SLOT_6:
    case ENTITY_BARN_ANIMAL_SLOT_7:
    case ENTITY_BARN_ANIMAL_SLOT_8:
    case ENTITY_BARN_ANIMAL_SLOT_9:
    case ENTITY_BARN_ANIMAL_SLOT_10:
    case ENTITY_BARN_ANIMAL_SLOT_11:
    case ENTITY_BARN_ANIMAL_SLOT_12:
    case ENTITY_BARN_ANIMAL_SLOT_13:
    case ENTITY_BARN_ANIMAL_SLOT_14:
    case ENTITY_BARN_ANIMAL_SLOT_15:
    case ENTITY_BARN_ANIMAL_SLOT_16:
    {
        u32 barn_slot = slot - ENTITY_BARN_ANIMAL_SLOT_1;
        player->interacting_animal_index = barn_slot;
        Cow * cow = player->save_image->farm.barn.GetCow(barn_slot);
        script_id = EventScript_0013_FarmEvent_Sheep_InteractionStatus;
        if (cow != nullptr)
            script_id = EventScript_0008_FarmEvent_Cow_InteractionStatus;
        break;
    }

    case FirstEggSlot:
    case FirstEggSlot + 1:
    case FirstEggSlot + 2:
    case FirstEggSlot + 3:
    case FirstEggSlot + 4:
    case FirstEggSlot + 5:
    case FirstEggSlot + 6:
    case LastEggSlot:
    {
        if (!IsHeldItemEmpty(&player->farmer->held_item))
            break;
        u32 egg_slot = slot - FirstEggSlot;
        Coop::Egg const * egg = player->save_image->farm.coop.GetEgg(egg_slot);
        if (egg == nullptr)
            break;
        u32 quality = egg->quality;
        MaryItemFoodId food_id = ITEM_FOOD_REGULAR_QUALITY_EGG;
        switch (quality) {
        case 0:
            food_id = ITEM_FOOD_REGULAR_QUALITY_EGG;
            break;
        case 1:
            food_id = ITEM_FOOD_GOOD_QUALITY_EGG;
            break;
        case 2:
            food_id = ITEM_FOOD_HIGH_QUALITY_EGG;
            break;
        case 3:
            food_id = ITEM_FOOD_GOLDEN_EGG;
            break;
        case 4:
            food_id = ITEM_FOOD_P_EGG;
            break;
        case 5:
            food_id = ITEM_FOOD_X_EGG;
            break;
        }
        GetGameWorld(*player)->RemoveEntity(slot);
        player->save_image->farm.coop.method_0800C9B8(egg_slot);
        RucksackItem * item = reinterpret_cast<RucksackItem *>(frame.pickup_storage);
        Food * food = reinterpret_cast<Food *>(frame.pickup_storage + sizeof(*item));
        new (food) Food(food_id);
        u32 id = food->id;
        u8 const * stamina_bonus = &frame.pickup_storage[sizeof(*item) + offsetof(Food, stamina_bonus)];
        u32 stamina = *stamina_bonus << 8;
        stamina |= id;
        u8 const * fatigue_bonus = &frame.pickup_storage[sizeof(*item) + offsetof(Food, fatigue_bonus)];
        u32 packed_food = *fatigue_bonus << 16;
        packed_food |= stamina;
        ConstructPickupRucksackItem(item, packed_food);
        player->PickUpRucksackItem(*item, false);
        return;
    }

    case ENTITY_BALL:
    {
        if (!IsHeldItemEmpty(&player->farmer->held_item))
            break;
        DogBallEntity * ball = static_cast<DogBallEntity *>(GetGameWorld(*player)->GetEntity(ENTITY_BALL));
        if (ball->IsInFlight())
            break;
        GetGameWorld(*player)->RemoveEntity(slot);
        RucksackItem * item = reinterpret_cast<RucksackItem *>(frame.pickup_storage);
        Article * article = reinterpret_cast<Article *>(frame.ball_article_storage);
        new (article) Article(ITEM_ARTICLE_BALL);
        new (item) RucksackItem(*article);
        player->PickUpRucksackItem(*item, false);
        return;
    }

    case NoOverlappingEntity:
        break;
    default:
    {
        GameObject * current_world = GetGameWorld(*player);
        AActorEntity * target = static_cast<AActorEntity *>(current_world->vfunc_12C(slot));
        if (target != nullptr)
            script_id = static_cast<u16>(target->vfunc_34());
        break;
    }
    }

    if (handled)
        return;
    if (!script_id) {
        PrimaryActionLocation * target = reinterpret_cast<PrimaryActionLocation *>(frame.pickup_storage);
        new (target) PrimaryActionLocation(*location);
        // The decision tree keeps separate Thumb registers for the two axes.
        register u32 direction asm("r0") = player->facing;
        register u32 horizontal asm("r1") = direction;
        asm("" : "+l"(horizontal) : "l"(direction));
        if (direction == FACING_UP)
            goto tile_up;
        if (static_cast<i32>(direction) > FACING_UP)
            goto tile_horizontal;
        if (direction == FACING_DOWN)
            goto tile_down;
        goto tile_ready;
tile_horizontal:
        if (horizontal == FACING_LEFT)
            goto tile_left;
        if (horizontal == FACING_RIGHT)
            goto tile_right;
        goto tile_ready;
tile_up:
        target->y -= InteractionDistance;
        goto tile_ready;
tile_down:
        target->y += InteractionDistance;
        goto tile_ready;
tile_left:
        target->x -= InteractionDistance;
        goto tile_ready;
tile_right:
        target->x += InteractionDistance;
tile_ready:
        u32 map_id = player->location_map;
        GameObject * current_world = GetGameWorld(*player);
        MapTerrainView * terrain =
            new (frame.terrain_storage) MapTerrainView(current_world->GetMapTerrain(map_id));
        // Location packs a 10-bit map followed by signed 16-bit X and Y coordinates.
        enum { MapBits = 10, CoordinateBits = 16, TileShift = 3 };
        u32 packed_x = *reinterpret_cast<u32 const *>(frame.pickup_storage);
        i32 x = static_cast<i32>(packed_x << (32 - MapBits - CoordinateBits)) >> (16 + TileShift);
        // Keep the byte and halfword portions of Y in separate low registers.
        register PrimaryActionInputFrame const * source asm("r1") = &frame;
        asm("" : "+l"(source));
        register u32 low_y asm("r2") = source->pickup_storage[3] >> 2;
        register u32 high_y asm("r0") = *reinterpret_cast<u16 const *>(source->pickup_storage + 4)
            & ((1u << MapBits) - 1);
        asm("" : "+l"(low_y), "+l"(high_y));
        u32 packed_y = (high_y << 6) | low_y;
        i32 y = static_cast<i32>(packed_y << (32 - CoordinateBits)) >> (16 + TileShift);
        FieldRenderTileAttributes const * tile = FindMountedInteractionTile(*terrain, x, y);
        if (tile != nullptr)
            script_id = tile->fields.interaction_script_id;
    }
    if (script_id) {
        GetGameWorld(*player)->QueueScript(frame.interaction.Assign(script_id, 0), 0);
        player->action_state = 0;
        return;
    }

    if (!IsHeldItemEmpty(&player->farmer->held_item)) {
        switch (CheckHeldItemPlacement(player)) {
        case HELD_ITEM_PLACEMENT_THROW:
            player->action_state = 11;
            player->held_graphic.SetPosition(0, 0, 21 * 0x10000);
            switch (player->facing) {
            case FACING_LEFT:
                player->held_graphic.SetVelocity(-0x1AAAA, 0, 0);
                break;
            case FACING_RIGHT:
                player->held_graphic.SetVelocity(0x1AAAA, 0, 0);
                break;
            case FACING_UP:
                player->held_graphic.SetVelocity(0, -0x1AAAA, 0);
                break;
            case FACING_DOWN:
                player->held_graphic.SetVelocity(0, 0x1AAAA, 0);
                break;
            }
            FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_THROW_ITEM);
            break;
        case HELD_ITEM_PLACEMENT_SET_DOWN:
            player->action_state = 13;
            switch (player->facing) {
            case FACING_LEFT:
                player->held_graphic.SetPosition(-10 * 0x10000, 0, 12 * 0x10000);
                break;
            case FACING_RIGHT:
                player->held_graphic.SetPosition(10 * 0x10000, 0, 12 * 0x10000);
                break;
            case FACING_UP:
                player->held_graphic.SetPosition(0, -10 * 0x10000, 12 * 0x10000);
                break;
            case FACING_DOWN:
                player->held_graphic.SetPosition(0, 10 * 0x10000, 12 * 0x10000);
                break;
            }
            FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_THROW_ITEM);
            break;
        case HELD_ITEM_PLACEMENT_KEEP_HELD:
            break;
        case HELD_ITEM_PLACEMENT_THROW_DOG_BALL:
        {
            player->action_state = 12;
            player->HideHeldGraphic();
            ::ClearHeldItem(&player->farmer->held_item);
            Location * saved = &player->save_image->ball_location;
            Location * position = new (frame.pickup_storage) Location(player->AEntity::GetLocation());
            *saved = *position;
            GetGameWorld(*player)->vfunc_38(ENTITY_BALL);
            DogBallEntity * ball = static_cast<DogBallEntity *>(GetGameWorld(*player)->GetEntity(ENTITY_BALL));
            if (ball == nullptr)
                return;
            ball->Throw(player->facing);
            FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SFX_THROW_ITEM);
            break;
        }
        }
    } else {
        i32 x = player->x_q16 >> 16;
        i32 y = player->y_q16 >> 16;
        switch (player->facing) {
        case FACING_UP:
            y -= InteractionDistance;
            break;
        case FACING_DOWN:
            y += InteractionDistance;
            break;
        case FACING_LEFT:
            x -= InteractionDistance;
            break;
        case FACING_RIGHT:
            x += InteractionDistance;
            break;
        }
        PrimaryActionFieldPickup * pickup = new (frame.pickup_storage) PrimaryActionFieldPickup;
        GameObject * current_world = GetGameWorld(*player);
        current_world->vfunc_E0(*({
            // Read the map before taking the destination address and reuse it for the packed writes.
            u32 map_id;
            THUMB_REGISTER_SCOPE(1, map_id = player->location_map);
            Location * position;
            THUMB_REGISTER_SCOPE(1, position = &pickup->location);
            new (position) Location(map_id, x, y);
        }), pickup->item);
        if (!pickup->item.IsEmpty())
            player->PickUpRucksackItem(pickup->item, false);
    }
}

static inline u8 PendingPlayerCondition(PlayerActor const & player)
{
    return player.condition_action;
}

extern "C" void UpdateIdlePlayerInput(PlayerActor * player, HardwareInputState * input)
{
    u8 footstep_intervals[3];
    HardwareKeySnapshot pressed;
    HardwareKeySnapshot held;
    HeldItem * held_item;
    u16 * idle_frames;

    u8 & active = player->action_active;
    u32 reset = 0;
    active = reset;
    player->holding_tool = false;
    u32 pending_action = PendingPlayerCondition(*player);
    if (pending_action) {
        player->action_state = PendingPlayerCondition(*player);
        player->empty_handed_idle_frames = reset;
        player->condition_action = reset;
        player->PrepareForScriptedAnimation();
        return;
    }
    if (IsActorTerrainBlocked(*player)) {
        player->action_state = 0x35;
        player->empty_handed_idle_frames = 0;
        return;
    }

    // Keep the held-item address in the original Thumb register.
    THUMB_REGISTER_SCOPE(1, held_item = &player->farmer->held_item);
    if (!static_cast<u8>(IsHeldItemEmpty(held_item)) &&
        held_item->GetKind() == HeldItem::KIND_ACTOR_GRAPHIC) {
        i32 graphic_index = GetHeldActorGraphicIndex(held_item);
        switch (graphic_index) {
        case 0x15F: {
            HardwareMusicPlayerSlot ** song_slot;
            HardwareMusicPlayerSlot ** song_end;
            {
                GameSceneSongPlayerPool const & pool = GetGameWorld(*player)->GetSongPlayerPool();
                song_slot = pool.begin;
                song_end = pool.end;
            }

            u8 * action_state = &player->action_state;
            idle_frames = &player->empty_handed_idle_frames;
            PlayerHeldGraphic * graphic = &player->held_graphic;
            u8 * action_timer = &player->action_timer;
            HardwareMusicPlayerSlot * sound;
            // Keep the first available slot and fallback on the same call path.
            while (song_slot != song_end) {
                if (!(*song_slot)->IsUnpaused()) {
                    sound = *song_slot;
                    goto play_item_sound;
                }
                song_slot++;
            }
            sound = song_end[-1];

        play_item_sound:
            sound->Start(AUDIO_SFX_ITEM_OBTAINED);
            ClearHeldItem(&player->farmer->held_item);
            graphic->SetPosition(-8 * 0x10000, 0, 17 * 0x10000);
            *action_state = 0x2F;
            *idle_frames = 0;
            *action_timer = 120;
            return;
        }
        case 0x00B:
        case 0x062:
        case 0x06B:
        case 0x0F7:
        case 0x155:
        case 0x180:
        case 0x18C:
        case 0x191:
        case 0x1A6: {
            u8 * state_field = &player->action_state;
            u32 reset_idle = 0;
            *state_field = 0x38;
            player->empty_handed_idle_frames = reset_idle;
            player->action_timer = 30;
            ClearHeldItem(&player->farmer->held_item);
            return;
        }
        case 0x0D6:
        case 0x122:
        case 0x167:
        case 0x1CD: {
            u8 * state_field = &player->action_state;
            u32 reset_idle = 0;
            *state_field = 0x39;
            player->empty_handed_idle_frames = reset_idle;
            player->action_timer = 30;
            ClearHeldItem(&player->farmer->held_item);
            return;
        }
        }
    }

    if (player->movement_mode == 0 && static_cast<u8>(IsHeldItemEmpty(held_item))) {
        {
            u16 elapsed = player->empty_handed_idle_frames;
            u32 idle_limit = 600;
            idle_frames = &player->empty_handed_idle_frames;
            if (elapsed > idle_limit) {
                player->action_state = 0x17;
                *idle_frames = 0;
                return;
            }
            ++*idle_frames;
        }
    } else {
        player->empty_handed_idle_frames = 0;
        idle_frames = &player->empty_handed_idle_frames;
    }

    u8 movement_or_interval = player->movement_mode;
    switch (movement_or_interval) {
    case 0:
        player->footstep_frames = 0;
        break;
    case 1:
    case 2:
        player->footstep_frames++;
        break;
    }

    held.value = 0;
    pressed.value = 0;
    if (input) {
        held.value = input->held;
        pressed.value = input->pressed;
    }
    // Keep the captured key words in their original Thumb stack order.
    asm ("" : : "m"(pressed), "m"(held));

    player->movement_mode = 0;
    if (pressed.bytes[0] & A_BUTTON) {
        player->action_state = 1;
        *idle_frames = 0;
    } else if (pressed.bytes[0] & B_BUTTON) {
        player->action_state = 2;
        *idle_frames = 0;
        if (static_cast<u8>(IsHeldItemEmpty(&player->farmer->held_item)))
            player->InitializeToolCharge();
    } else if (pressed.bytes[1] & (L_BUTTON >> 8)) {
        player->action_state = 3;
        *idle_frames = 0;
    } else if (({
        u32 vertical = held.buttons.up | held.buttons.down;
        u32 left_or_vertical = held.buttons.left | vertical;
        u32 dpad = held.buttons.right | left_or_vertical;
        held.buttons.r | dpad;
    })) {
        u8 direction = player->facing;
        u8 previous_direction = direction;
        if (held.bytes[0] & DPAD_LEFT)
            direction = FACING_LEFT;
        else if (held.bytes[0] & DPAD_RIGHT)
            direction = FACING_RIGHT;
        else if (held.bytes[0] & DPAD_UP)
            direction = FACING_UP;
        else if (held.bytes[0] & DPAD_DOWN)
            direction = FACING_DOWN;

        if (direction != previous_direction) {
            player->animal_push_timeout = 0;
            for (u32 entity_id = ENTITY_FARM_DOG; entity_id <= ENTITY_BARN_ANIMAL_SLOT_16; entity_id++) {
                AnimalActor * animal = static_cast<AnimalActor *>(GetGameWorld(*player)->GetEntity(entity_id));
                if (animal)
                    animal->vfunc_40();
            }
        }
        if (player->facing != direction)
            player->SetAnimFacing(direction);

        u8 horizontal_step;
        u8 vertical_step;
        // Keep the horizontal step in the original Thumb register in each case.
        switch (player->facing) {
        default:
        case FACING_LEFT:
            THUMB_REGISTER_SCOPE(2, horizontal_step = static_cast<u8>(-1));
            vertical_step = 0;
            break;
        case FACING_RIGHT:
            THUMB_REGISTER_SCOPE(2, horizontal_step = 1);
            vertical_step = 0;
            break;
        case FACING_UP:
            THUMB_REGISTER_SCOPE(2, horizontal_step = 0);
            vertical_step = static_cast<u8>(-1);
            break;
        case FACING_DOWN:
            THUMB_REGISTER_SCOPE(2, horizontal_step = 0);
            vertical_step = 1;
            break;
        }

        u8 walk_mode;
        u8 shoulder_byte;
        u8 const control_bits = *reinterpret_cast<u8 const *>(&player->save_image->display_options);
        if (!(static_cast<u32>(control_bits) << 31)) {
            shoulder_byte = held.bytes[1];
            // The zero term keeps the shoulder mask in the original Thumb register.
            walk_mode = (R_BUTTON >> 8) + (static_cast<u32>(shoulder_byte) >> 16);
            if (!(walk_mode & shoulder_byte))
                goto walk;
            goto run;
        } else {
            // This condition folds to zero after register weighting.
            if (static_cast<u32>(static_cast<u16>(reinterpret_cast<uptr>(player))) >> 16)
                player->movement_mode = horizontal_step;
            shoulder_byte = held.bytes[1];
            // Keep the shoulder mask in the same register in this branch.
            walk_mode = (R_BUTTON >> 8) + (static_cast<u32>(shoulder_byte) >> 16);
            if (walk_mode & shoulder_byte)
                goto walk;
        }

    run:
        {
            player->movement_mode = 2;
            // Keep the doubled horizontal step in the original Thumb register.
            THUMB_REGISTER_SCOPE(2, horizontal_step *= 2);
            vertical_step *= 2;
        }
        goto set_speed;

    walk:
        // Keep the walk mode in the mask register through the common writeback.
        player->movement_mode = walk_mode + (static_cast<u32>(shoulder_byte) >> 16);

    set_speed:
        player->x_speed_q16 = static_cast<i8>(horizontal_step) * 0x10000;
        player->y_speed_q16 = static_cast<i8>(vertical_step) * 0x10000;
    }

    memcpy(footstep_intervals, gPlayerFootstepIntervalsByMovementMode, 3);
    // Reuse the movement byte local for its footstep interval, as in the Thumb code.
    movement_or_interval = footstep_intervals[player->movement_mode];
    if (movement_or_interval && player->footstep_frames >= movement_or_interval) {
        player->footstep_frames = 0;
        GameObject * world = GetGameWorld(*player);
        // Resolve the virtual slot address before requesting the location.
        typedef bool (*FootprintQuery)(GameObject *, Location const &);
        enum { CanLeaveFootprintsSlot = 0x120 / sizeof(FootprintQuery) };
        FootprintQuery const * entry =
            *reinterpret_cast<FootprintQuery const * const *>(world) + CanLeaveFootprintsSlot;
        Location position = player->AEntity::GetLocation();
        if ((*entry)(world, position)) {
            if (player->unk_10.Get())
                UpdatePlayerFootstepEffect(*static_cast<PlayerSpriteController *>(player->unk_10.Get()));

            if (GetCalendarEffectiveSeason(player->save_image->clock.calendar) != SEASON_WINTER)
                FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SEQUENCE_208);
            else
                FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SEQUENCE_209);
        } else {
            FindActorSoundPlayer(GetGameWorld(*player)->GetSongPlayerPool())->Start(AUDIO_SEQUENCE_208);
        }
    }

    i32 advance_pedometer = 0;
    if (player->animation_countdown == 0)
        advance_pedometer = 1;
    if (advance_pedometer) {
        if (player->movement_mode == 1) {
            UpdatePlayerPedometer(*player);
            return;
        } else if (player->movement_mode == 2) {
            UpdatePlayerPedometer(*player);
            UpdatePlayerPedometer(*player);
        }
    }
}

namespace {
static inline void OrientToolOffset(PlayerOffset & offset, u8 facing)
{
    i32 x;
    switch (facing) {
    case FACING_DOWN:
        x = offset.x;
        offset.x = offset.y;
        offset.y = x;
        break;
    case FACING_UP:
        x = offset.x;
        offset.x = -offset.y;
        offset.y = -x;
        break;
    case FACING_LEFT:
        offset.x = -offset.x;
        break;
    }
}

extern "C" void * CopyPurifiedToolStack(void *, void const *, u32) asm("memcpy");
// The linked STL specialization has no runtime iterator-category argument.
extern "C" u8 const * FindRankInToolSpiral(u8 const *, u8 const *, u8 const &) asm(
    "find__H2ZPUcZUc_X01T0RCX11G26random_access_iterator_tag_X01");
static inline bool IsFarmAnimalEntitySlot(u32 id)
{
    return id - ENTITY_FARM_DOG <= ENTITY_BARN_ANIMAL_SLOT_16 - ENTITY_FARM_DOG;
}

static inline AnimalActor * GetToolTargetAnimal(PlayerActor & player)
{
    u32 id = player.selected_animal_entity_id;
    if (IsFarmAnimalEntitySlot(id))
        return static_cast<AnimalActor *>(GetGameWorld(player)->GetEntity(id));
    return 0;
}

static inline Tool GetCurrentPlayerTool(PlayerActor const & player)
{
    return player.farmer->GetUpgradedTool(player.farmer->held_tool.GetTool());
}

static inline void AwardPlayerToolExperience(PlayerActor & player, i32 category)
{
    if (!player.save_image->scripted_npc_control) {
        Farmer::ToolLevel & level = ::GetMutableFarmerToolLevel(*player.farmer, category);
        ::AddToolUpgradeExperience(level, player.action_had_effect ? 100 : 50);
    }
}

static inline HardwareMusicPlayerSlot * FindPlayerActionSoundSlot(void * game)
{
    return FindActorSoundPlayer(static_cast<GameObject *>(game)->GetSongPlayerPool());
}

static inline AEntity * RefreshPlayerAnimalActor(GameObject * world, u32 id)
{
    world->vfunc_38(id);
    return world->GetEntity(id);
}

static inline void PositionCaughtFish(PlayerActor * self, i32 zero)
{
    switch (self->facing) {
    case FACING_LEFT:
        self->held_graphic.SetPosition(-0xa0000, zero, 0xc0000);
        break;
    case FACING_RIGHT:
        self->held_graphic.SetPosition(0xa0000, zero, 0xc0000);
        break;
    case FACING_UP:
        self->held_graphic.SetPosition(zero, -0xa0000, 0xc0000);
        break;
    case FACING_DOWN:
        self->held_graphic.SetPosition(zero, 0xa0000, 0xc0000);
        break;
    }
}

static inline AEntity * GetPlayerActionEntity(void * game, u32 id)
{
    return static_cast<GameObject *>(game)->GetEntity(id);
}

static inline void PlayPlayerActionSound(PlayerActor const & player, u16 sequence)
{
    FindActorSoundPlayer(GetGameWorld(player)->GetSongPlayerPool())->Start(sequence);
}

static inline void ResetHeldGraphicHeight(PlayerActor * self)
{
    self->held_graphic.SetPosition(0, 0, 0x150000);
}

static inline void FinishPlayerJumpMotion(PlayerActor * self)
{
    switch (self->facing) {
    case 2 ... 3: {
        i32 p = self->x_q16;
        self->x_speed_q16 = ((i32)self->field_jump_landing_pixel * 65536) - p;
    } break;
    case 0 ... 1: {
        i32 p = self->y_q16;
        self->y_speed_q16 = ((i32)self->field_jump_landing_pixel * 65536) - p;
    } break;
    }
}

static inline void AdvancePlayerJumpMotion(PlayerActor * self)
{
    switch (self->facing) {
    case 2 ... 3:
        self->x_speed_q16 = self->action_move_speed_q16;
        break;
    case 0 ... 1:
        self->y_speed_q16 = self->action_move_speed_q16;
        break;
    }
}

static inline void GetItemDropCoordinates(PlayerActor const * self, i32 distance, i32 & x, i32 & y)
{
    x = (self->x_q16 >> 16);
    y = (self->y_q16 >> 16);
    u8 dir = self->facing;
    switch (dir) {
    case FACING_DOWN:
        y += distance;
        break;
    case FACING_UP:
        y -= distance;
        break;
    case FACING_LEFT:
        x -= distance;
        break;
    case FACING_RIGHT:
        x += distance;
        break;
    }
}

static inline bool IsMiningMap(PlayerActor const * self)
{
    bool r = false;
    i32 map = self->location_map;
    if (map >= MAP_SPRING_MINE_FLOOR_0) {
        if (map <= MAP_LAKE_MINE_FLOOR_255)
            r = true;
    }
    return r;
}

static inline void GetToolTargetCoordinates(
    PlayerActor const * self, i32 distance, i32 & x, i32 & y)
{
    x = (self->x_q16 >> 16);
    y = (self->y_q16 >> 16);
    u8 dir = self->facing;
    switch (dir) {
    case FACING_UP:
        y -= distance;
        break;
    case FACING_DOWN:
        y += distance;
        break;
    case FACING_LEFT:
        x -= distance;
        break;
    case FACING_RIGHT:
        x += distance;
        break;
    }
}

static inline u32 TileBlocksMovement(FieldRenderTileAttributes t)
{
    return t.fields.blocks_movement;
}

static inline u32 TileIsWater(FieldRenderTileAttributes t) { return t.fields.water; }

static inline bool HasPlayerCaughtFish(FishingCatchResult const & result)
{
    if (result.power_berry || !result.item.IsEmpty())
        return true;
    return false;
}

static inline u32 MilkFoodId(u32 grade)
{
    u32 id = 0x1c;
    switch (grade) {
    case 0:
        id = 0x1c;
        break;
    case 1:
        id = 0x1d;
        break;
    case 2:
        id = 0x1e;
        break;
    case 3:
        id = 0x1f;
        break;
    case 4:
        id = 0x20;
        break;
    case 5:
        id = 0x21;
        break;
    }
    return id;
}

static inline u32 WoolArticleId(u32 grade)
{
    u32 id = 5;
    switch (grade) {
    case 0:
        id = 5;
        break;
    case 1:
        id = 6;
        break;
    case 2:
        id = 7;
        break;
    case 3:
        id = 8;
        break;
    case 4:
        id = 9;
        break;
    case 5:
        id = 10;
        break;
    }
    return id;
}
}

void PlayerActor::UpdateAction(HardwareInputState * input, bool minute_advanced)
{

    u32 stopped = 0;
    this->x_speed_q16 = stopped;
    this->y_speed_q16 = stopped;
    // Keep the zero byte offset live across cast and jump cases for agbcp.
    u32 position_byte_offset = 0;
    if (this->item_landing_input_delay) {
        --this->item_landing_input_delay;
        input = 0;
    }
    this->unk_C1 = stopped;

    switch (this->action_state) {
    case 0:
        ::UpdateIdlePlayerInput(this, input);
        this->unk_C1 = this->action_state == 0;
        break;
    case 1:
        ::UpdatePlayerPrimaryActionInput(this, input);
        break;
    case 2:
        ::UpdatePlayerToolChargeInput(this, input);
        break;
    case 3:
        ::UpdatePlayerItemShortcutInput(this, input);
        this->unk_C1 = this->action_state == 3;
        break;
    case 4:
        ::UpdatePlayerRucksackInput(this, input);
        break;
    case 5:
        this->UpdateToolSelectionInput(input);
        break;
    case 6:
        this->UpdateEmoteInput(input);
        this->unk_C1 = this->action_state == 6;
        break;
    case 7:
        ::UpdateMountedPlayerInput(this, input);
        break;
    case 8: {
        if (this->condition_action) {
            if (this->condition_action == PLAYER_CONDITION_FATIGUE_MAX) {
                {
                    GameSceneScriptRequest request;
                    GetGameWorld(*this)->QueueScript(
                        request.Assign(EventScript_0694_NPCEvent_Doctor_PlayerCollapseRecovery, 0),
                        2);
                }
                this->condition_action = 0;
                this->PrepareForScriptedAnimation();
                break;
            }
            this->condition_action = 0;
        }
        if (input && ({
                u32 k = input->repeated;
                k & 1;
            })) {
            {
                GameSceneScriptRequest request;
                GetGameWorld(*this)->QueueScript(
                    request.Assign(
                        EventScript_0086_LocationTransition_ExitHotSpringBathingRoute, 0),
                    0);
            }
            break;
        }
        if (this->action_timer)
            --this->action_timer;
        if (minute_advanced)
            this->ChangeStaminaAndFatigue(
                static_cast<MaryStaminaDelta>(1), static_cast<MaryFatigueDelta>(-1));
        break;
    }
    case 14: {
        if (!this->IsAnimationCountdownZero())
            break;
        this->action_state = 0;
        Farmer * farmer = this->farmer;
        HeldItem * held = &farmer->held_item;
        if (!::IsHeldItemEmpty(held)) {
            if (held->GetKind() == 1) {
                Article article = held->GetArticle();
                if (article.GetId() == 0x35)
                    this->farmer->ClearDogBallOwnership();
            }
            ::ClearHeldItem(&this->farmer->held_item);
        }
        this->HideHeldGraphic();
        break;
    }
    case 12:
        if (this->IsAnimationCountdownZero()) {
            this->action_state = 0;
            this->presented_item_kind = HELD_ITEM_KIND_ARTICLE;
            this->presented_item_wrapped = 0;
            this->presented_item_id = 0x35;
        }
        break;
    case 13: {
        if (!this->IsAnimationCountdownZero())
            return;
        this->action_state = 0;
        HeldItem * held_item = &this->farmer->held_item;
        i32 front_x, front_y;
        GetToolTargetCoordinates(this, 16, front_x, front_y);
        switch (held_item->GetKind()) {
        case 0:
        case 5:
            break;
        case 1: {
            Article article = held_item->GetArticle();
            ::ClearHeldItem(&this->farmer->held_item);
            GameObject * world = GetGameWorld(*this);
            // Resolve the virtual slot before constructing the plot location.
            typedef void PlaceArticle(GameObject *, Location const &, Article const &);
            enum { PLACE_ARTICLE_SLOT = 0xE4 / sizeof(PlaceArticle *) };
            PlaceArticle * const * const place_article
                = *reinterpret_cast<PlaceArticle * const * const *>(world) + PLACE_ARTICLE_SLOT;
            Location target(this->location_map, front_x, front_y);
            (*place_article)(world, target, article);
            break;
        }
        case 2: {
            ::ClearHeldItem(&this->farmer->held_item);
            Dog * animal = &this->save_image->dog;
            Location target(this->location_map, front_x, front_y);
            ActorLocation location(target, 0);
            animal->SetLocation(location);
            const bool first_interaction = !animal->HasBeenTalkedTo();
            if (first_interaction) {
                animal->SetTalkedTo();
                animal->AddAffection(1);
            }
            GameObject * world = GetGameWorld(*this);
            AEntity * actor
                = RefreshPlayerAnimalActor(static_cast<GameObject *>(world), ENTITY_FARM_DOG);
            if (actor) {
                if (this->IsNormalUpdateSuspended())
                    static_cast<AEntity *>(actor)->SuspendNormalUpdates();
                else {
                    static_cast<AnimalActor *>(actor)->PauseMovement(60);
                    if (first_interaction)
                        ::StartActorSpriteEffect(*static_cast<AActorEntity *>(actor), 1, 0);
                    FindPlayerActionSoundSlot(world)->Start(0xd2);
                }
            }
            break;
        }
        case 3: {
            Chicken * animal;
            u32 chicken_slot = ::GetHeldChickenSlot(held_item);
            animal = this->save_image->farm.coop.GetChicken(chicken_slot);
            ::ClearHeldItem(&this->farmer->held_item);
            ActorLocation location(Location(this->location_map, front_x, front_y), 0);
            animal->SetLocation(location);
            const bool first_interaction = !animal->HasBeenTalkedTo();
            if (first_interaction) {
                animal->SetTalkedTo();
                animal->AddAffection(1);
            }
            GameObject * world = GetGameWorld(*this);
            AEntity * actor = RefreshPlayerAnimalActor(
                static_cast<GameObject *>(world), chicken_slot + ENTITY_ANIMAL_CHICKEN_SLOT_1);
            if (actor) {
                if (this->IsNormalUpdateSuspended())
                    static_cast<AEntity *>(actor)->SuspendNormalUpdates();
                else {
                    static_cast<AnimalActor *>(actor)->PauseMovement(60);
                    if (animal->IsSick())
                        ::StartActorSpriteEffect(*static_cast<AActorEntity *>(actor), 7, 0);
                    else if (animal->IsUnhappy())
                        ::StartActorSpriteEffect(*static_cast<AActorEntity *>(actor), 6, 0);
                    else {
                        if (first_interaction)
                            ::StartActorSpriteEffect(*static_cast<AActorEntity *>(actor), 1, 0);
                        HardwareMusicPlayerSlot * sound = FindPlayerActionSoundSlot(world);
                        i32 sequence = animal->GetGrowthStage() == 1 ? 0xcc : 0xa5;
                        sound->Start(sequence);
                    }
                }
            }
            break;
        }
        case 4: {
            ::ClearHeldItem(&this->farmer->held_item);
            ShippingBasketContents * target_index = &this->save_image->shipping_basket;
            Location target(this->location_map, front_x, front_y);
            target_index->SetLocation(target);
            GameObject * world = GetGameWorld(*this);
            ((void (*)(void *, u32))(*(void ***)world)[0x38 / 4])(world, 0x4a);
            break;
        }
        }

        this->HideHeldGraphic();
        return;
    }
    case 11: {
        PlayerHeldGraphic * graphic = &this->held_graphic;
        graphic->x_offset += graphic->x_velocity;
        graphic->y_offset += graphic->y_velocity;
        graphic->vertical_velocity -= 0x4aaa;
        i32 height = graphic->height + graphic->vertical_velocity;
        if (height > 0)
            graphic->height = height;
        else {
            graphic->height = 0;
            graphic->vertical_velocity = 0;
        }
        if (!this->IsAnimationCountdownZero())
            return;
        this->action_state = 0;
        RucksackItem item = ::MakeRucksackItemFromHeldItem(&this->farmer->held_item);
        this->presented_item_kind
            = static_cast<MaryHeldItemKind>(static_cast<u32>(this->farmer->held_item.GetKind()));
        this->presented_item_wrapped = ::IsHeldItemWrapped(&this->farmer->held_item);
        switch (this->presented_item_kind) {
        case 0: {
            HeldItem * held_food = &this->farmer->held_item;
            Food food = ::GetHeldFood(held_food);
            this->presented_item_id = food.GetId();
            break;
        }
        case 1: {
            Article article = this->farmer->held_item.GetArticle();
            this->presented_item_id = article.GetId();
            break;
        }
        }
        ::ClearHeldItem(&this->farmer->held_item);
        if (this->presented_item_kind == 1 && this->presented_item_id == 0x35)
            this->farmer->ClearDogBallOwnership();
        this->HideHeldGraphic();
        i32 front_x, front_y;
        GetItemDropCoordinates(this, 20, front_x, front_y);
        Location target(this->location_map, front_x, front_y);
        GameObject * world = GetGameWorld(*this);
        this->item_landing_input_delay
            = static_cast<GameObject *>(world)->ShowItemLanding(target, item);
        return;
    }
    case 10: {
        this->action_timer--;
        if (this->action_timer != 0)
            return;
        this->action_state = 0;
        this->holding_tool = 1;
        this->HideHeldGraphic();
        Farmer * owner = this->farmer;
        Tool tool = owner->GetUpgradedTool(owner->held_tool.GetTool());
        switch (tool.GetId()) {
        case 0x4c:
            ::UpdatePlayerPedometer(*this);
            return;
        case 0x4d: {
            if (::GetFarmerFatigue(*this->farmer) == 100)
                return;
            {
                GameSceneScriptRequest request;
                GetGameWorld(*this)->QueueScript(
                    request.Assign(EventScript_0991_SystemEvent_ToolUseUnavailableMessage, 0), 0);
            }
            return;
        }
        case 0x4b: {
            Location target = this->AEntity::GetLocation();
            void * world;
            const Box & bounds = ::GetActorInteractionBounds(*this, this->facing);
            i32 target_index
                = GetGameWorld(*this)->FindNearestOverlappingEntitySlot(target, bounds);
            if ((u32)(target_index - 1) <= 0x29) {

                world = GetGameWorld(*this);
                AActorEntity * actor = static_cast<AActorEntity *>(
                    static_cast<GameObject *>(world)->vfunc_12C(target_index));
                if (!actor)
                    return;
                i32 script = actor->vfunc_34();
                if (script) {
                    {
                        GameSceneScriptRequest request;
                        GetGameWorld(*this)->QueueScript(request.Assign(script, 0), 0);
                    }
                }
                return;
            }
            switch (this->facing) {
            case 1:
                target.y -= 16;
                break;
            case 0:
                target.y += 16;
                break;
            case 2:
                target.x -= 16;
                break;
            case 3:
                target.x += 16;
                break;
            }
            if (::GetFishingArea(target) == 2) {
                {
                    GameSceneScriptRequest request;
                    GetGameWorld(*this)->QueueScript(
                        request.Assign(
                            EventScript_0847_LoveEvent_HarvestGoddess_ProposalResponse, 0),
                        0);
                }
            }
            return;
        }
        }
        return;
    }
    case 9: {
        bool in_mine;
        if (!this->IsAnimationCountdownZero())
            goto advance_cast_graphic;
        reinterpret_cast<u8 &>(this->action_had_effect) = 0;
        in_mine = IsMiningMap(this);
        switch (this->tool_action_kind) {
        case 0 ... 1:
        case 3 ... 4: {
            this->SelectNearestAnimal(::gAnimalToolHitPredicate);
            AnimalActor * animal = GetToolTargetAnimal(*this);
            if (animal && animal->CanBeHit())
                animal->ReactToToolHit();
        }
        }
        {
            Tool tool = GetCurrentPlayerTool(*this);
            i32 entity_id = tool.GetId();
            switch (entity_id) {
            case ITEM_TOOL_AXE_CURSED:
                if (this->save_image->cursed_tools.AdvanceToolUses(ITEM_TOOL_AXE_CURSED)) {
                    Farmer * tool_owner = this->farmer;
                    Tool blessed_tool(ITEM_TOOL_AXE_BLESSED);
                    ToolStack blessed_stack(blessed_tool, 1);
                    CopyPurifiedToolStack(
                        &tool_owner->held_tool, &blessed_stack, sizeof(blessed_stack));
                    {
                        GameSceneScriptRequest request;
                        GetGameWorld(*this)->QueueScript(
                            request.Assign(
                                EventScript_0990_SystemEvent_CursedToolPurificationMessage, 0),
                            0);
                    }
                }
                break;
            case ITEM_TOOL_FISHING_ROD_CURSED:
                if (this->save_image->cursed_tools.AdvanceToolUses(ITEM_TOOL_FISHING_ROD_CURSED)) {
                    Farmer * tool_owner = this->farmer;
                    Tool blessed_tool(ITEM_TOOL_FISHING_ROD_BLESSED);
                    ToolStack blessed_stack(blessed_tool, 1);
                    CopyPurifiedToolStack(
                        &tool_owner->held_tool, &blessed_stack, sizeof(blessed_stack));
                    {
                        GameSceneScriptRequest request;
                        GetGameWorld(*this)->QueueScript(
                            request.Assign(
                                EventScript_0990_SystemEvent_CursedToolPurificationMessage, 0),
                            0);
                    }
                }
                break;
            }
        }
        switch (this->tool_action_kind) {
        case PLAYER_TOOL_ACTION_SICKLE: {
            this->tool_target.spiral.ranks = ::gPlayerToolSpiralRanks[0];
            reinterpret_cast<u8 &>(this->tool_target.spiral.swing_step) = 1;
            switch (this->tool_charge_level) {
            case 0:
                reinterpret_cast<u8 &>(this->tool_target.spiral.rank) = 3;
                reinterpret_cast<u8 &>(this->tool_target.spiral.last_rank) = 3;
                reinterpret_cast<u8 &>(this->tool_target.spiral.swing_limit) = 1;
                break;
            case 1:
                reinterpret_cast<u8 &>(this->tool_target.spiral.rank) = 2;
                reinterpret_cast<u8 &>(this->tool_target.spiral.last_rank) = 4;
                reinterpret_cast<u8 &>(this->tool_target.spiral.swing_limit) = 1;
                break;
            case 2:
                reinterpret_cast<u8 &>(this->tool_target.spiral.rank) = 0;
                reinterpret_cast<u8 &>(this->tool_target.spiral.last_rank) = 5;
                reinterpret_cast<u8 &>(this->tool_target.spiral.swing_limit) = 1;
                break;
            case 3:
                reinterpret_cast<u8 &>(this->tool_target.spiral.rank) = 0;
                reinterpret_cast<u8 &>(this->tool_target.spiral.last_rank) = 8;
                reinterpret_cast<u8 &>(this->tool_target.spiral.swing_limit) = 1;
                break;
            case 4:
                reinterpret_cast<u8 &>(this->tool_target.spiral.rank) = 0;
                reinterpret_cast<u8 &>(this->tool_target.spiral.last_rank) = 0x18;
                reinterpret_cast<u8 &>(this->tool_target.spiral.swing_limit) = 2;
                break;
            case 5:
                reinterpret_cast<u8 &>(this->tool_target.spiral.rank) = 0;
                reinterpret_cast<u8 &>(this->tool_target.spiral.last_rank) = 0x50;
                reinterpret_cast<u8 &>(this->tool_target.spiral.swing_limit) = 3;
                break;
            case 6:
                reinterpret_cast<u8 &>(this->tool_target.spiral.rank) = 0;
                reinterpret_cast<u8 &>(this->tool_target.spiral.last_rank) = 0xe0;
                reinterpret_cast<u8 &>(this->tool_target.spiral.swing_limit) = 4;
                break;
            }
            this->action_state = 0x1c;
            return;
        }
        case PLAYER_TOOL_ACTION_AXE: {
            if (this->tool_charge_level > 4)
                reinterpret_cast<u8 &>(this->action_had_effect)
                    = GetGameWorld(*this)->vfunc_F0(this->location_map, this->tool_charge_level);
            else {
                i32 front_x, front_y;
                GetToolTargetCoordinates(this, 16, front_x, front_y);
                reinterpret_cast<u8 &>(this->action_had_effect)
                    = GetGameWorld(*this)->UseAxeAtLocation(
                        Location(this->location_map, front_x, front_y), this->tool_charge_level);
            }
            AwardPlayerToolExperience(*this, 2);
            this->action_state = 0;
            return;
        }
        case PLAYER_TOOL_ACTION_WATERING_CAN: {
            this->tool_target.rectangle.column = 0;
            this->tool_target.rectangle.row = 0;
            switch (this->tool_charge_level) {
            case 0: {
                u32 z;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.first_column) = (z = 0, 1);
                reinterpret_cast<u8 &>(this->tool_target.rectangle.first_row) = z;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.columns) = 1;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.rows) = 1;
            } break;

            case 1:
                reinterpret_cast<u8 &>(this->tool_target.rectangle.first_column) = 1;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.first_row) = 0xff;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.columns) = 1;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.rows) = 3;
                break;
            case 2:
                reinterpret_cast<u8 &>(this->tool_target.rectangle.first_column) = 1;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.first_row) = 0xff;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.columns) = 2;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.rows) = 3;
                break;
            case 3:
                reinterpret_cast<u8 &>(this->tool_target.rectangle.first_column) = 1;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.first_row) = 0xff;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.columns) = 3;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.rows) = 3;
                break;
            case 4:
                reinterpret_cast<u8 &>(this->tool_target.rectangle.first_column) = 1;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.first_row) = 0xfe;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.columns) = 3;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.rows) = 5;
                break;
            case 5:
                reinterpret_cast<u8 &>(this->tool_target.rectangle.first_column) = 1;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.first_row) = 0xfa;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.columns) = 6;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.rows) = 13;
                break;
            case 6:
                reinterpret_cast<u8 &>(this->tool_target.rectangle.first_column) = 1;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.first_row) = 0xf6;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.columns) = 12;
                reinterpret_cast<u8 &>(this->tool_target.rectangle.rows) = 21;
                break;
            }
            this->action_state = 0x1a;
            return;
        }
        // Keep separate constant paths so agbcp preserves the action frame layout.
        case PLAYER_TOOL_ACTION_HOE: {
            const bool break_rock = false;
            if (in_mine) {
                i32 front_x, front_y;
                GetToolTargetCoordinates(this, 16, front_x, front_y);
                u32 mined_item;
                if (break_rock)
                    reinterpret_cast<u8 &>(this->action_had_effect)
                        = GetGameWorld(*this)->BreakMineRock(
                            Location(this->location_map, front_x, front_y), mined_item);
                else
                    reinterpret_cast<u8 &>(this->action_had_effect)
                        = GetGameWorld(*this)->DigMineSoil(
                            Location(this->location_map, front_x, front_y), mined_item);
                AwardPlayerToolExperience(*this, break_rock ? 3 : 0);
                ::GivePlayerMineItem(this, mined_item);
                return;
            }
            if (!break_rock) {
                reinterpret_cast<u8 &>(this->tool_target.hoe.column) = 0;
                reinterpret_cast<u16 &>(this->hoe_coins) = 0;
                reinterpret_cast<u8 &>(this->hoe_power_berry) = 0;
                GetGameWorld(*this)->vfunc_F4();
                {
                    u8 reach = ::gPlayerToolEffectReachByChargeLevel[this->tool_charge_level];
                    reinterpret_cast<u8 &>(this->tool_target.hoe.end_column) = reach;
                }
                if (this->tool_charge_level <= 4) {
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[0]) = 0;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[1]) = 0;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[2]) = 1;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[3]) = 0;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[4]) = 0;
                } else if (this->tool_charge_level <= 5) {
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[0]) = 0;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[1]) = 1;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[2]) = 1;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[3]) = 1;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[4]) = 0;
                } else if (this->tool_charge_level <= 6) {
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[0]) = 1;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[1]) = 1;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[2]) = 1;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[3]) = 1;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[4]) = 1;
                }
                this->action_state = 0x19;
                return;
            }
            if (this->tool_charge_level == 6)
                reinterpret_cast<u8 &>(this->action_had_effect)
                    = GetGameWorld(*this)->vfunc_EC(this->location_map, this->tool_charge_level);
            else if (this->tool_charge_level == 5) {
                for (i32 row = 0; row <= 8; row++)
                    for (i32 column = 0; column <= 8; column++) {
                        PlayerOffset target_offset;
                        target_offset.x = column + 1;
                        target_offset.y = row - 4;
                        OrientToolOffset(target_offset, this->facing);
                        reinterpret_cast<bool &>(this->action_had_effect)
                            = (reinterpret_cast<u8 &>(this->action_had_effect) != 0)
                            | (GetGameWorld(*this)->UseHammerAtLocation(
                                   Location(this->location_map,
                                       (this->x_q16 >> 16) + target_offset.x * 16,
                                       (this->y_q16 >> 16) + target_offset.y * 16),
                                   this->tool_charge_level)
                                != 0);
                    }
            } else {
                i32 front_x, front_y;
                GetToolTargetCoordinates(this, 16, front_x, front_y);
                reinterpret_cast<u8 &>(this->action_had_effect)
                    = GetGameWorld(*this)->UseHammerAtLocation(
                        Location(this->location_map, front_x, front_y), this->tool_charge_level);
            }
            AwardPlayerToolExperience(*this, 3);
            this->action_state = 0;
            return;
        }
        case PLAYER_TOOL_ACTION_HAMMER: {
            const bool break_rock = true;
            if (in_mine) {
                i32 front_x, front_y;
                GetToolTargetCoordinates(this, 16, front_x, front_y);
                u32 mined_item;
                if (break_rock)
                    reinterpret_cast<u8 &>(this->action_had_effect)
                        = GetGameWorld(*this)->BreakMineRock(
                            Location(this->location_map, front_x, front_y), mined_item);
                else
                    reinterpret_cast<u8 &>(this->action_had_effect)
                        = GetGameWorld(*this)->DigMineSoil(
                            Location(this->location_map, front_x, front_y), mined_item);
                AwardPlayerToolExperience(*this, break_rock ? 3 : 0);
                ::GivePlayerMineItem(this, mined_item);
                return;
            }
            if (!break_rock) {
                reinterpret_cast<u8 &>(this->tool_target.hoe.column) = 0;
                reinterpret_cast<u16 &>(this->hoe_coins) = 0;
                reinterpret_cast<u8 &>(this->hoe_power_berry) = 0;
                GetGameWorld(*this)->vfunc_F4();
                {
                    u8 reach = ::gPlayerToolEffectReachByChargeLevel[this->tool_charge_level];
                    reinterpret_cast<u8 &>(this->tool_target.hoe.end_column) = reach;
                }
                if (this->tool_charge_level <= 4) {
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[0]) = 0;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[1]) = 0;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[2]) = 1;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[3]) = 0;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[4]) = 0;
                } else if (this->tool_charge_level <= 5) {
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[0]) = 0;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[1]) = 1;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[2]) = 1;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[3]) = 1;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[4]) = 0;
                } else if (this->tool_charge_level <= 6) {
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[0]) = 1;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[1]) = 1;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[2]) = 1;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[3]) = 1;
                    reinterpret_cast<u8 &>(this->tool_target.hoe.active_rows[4]) = 1;
                }
                this->action_state = 0x19;
                return;
            }
            if (this->tool_charge_level == 6)
                reinterpret_cast<u8 &>(this->action_had_effect)
                    = GetGameWorld(*this)->vfunc_EC(this->location_map, this->tool_charge_level);
            else if (this->tool_charge_level == 5) {
                for (i32 row = 0; row <= 8; row++)
                    for (i32 column = 0; column <= 8; column++) {
                        PlayerOffset target_offset;
                        target_offset.x = column + 1;
                        target_offset.y = row - 4;
                        OrientToolOffset(target_offset, this->facing);
                        reinterpret_cast<bool &>(this->action_had_effect)
                            = (reinterpret_cast<u8 &>(this->action_had_effect) != 0)
                            | (GetGameWorld(*this)->UseHammerAtLocation(
                                   Location(this->location_map,
                                       (this->x_q16 >> 16) + target_offset.x * 16,
                                       (this->y_q16 >> 16) + target_offset.y * 16),
                                   this->tool_charge_level)
                                != 0);
                    }
            } else {
                i32 front_x, front_y;
                GetToolTargetCoordinates(this, 16, front_x, front_y);
                reinterpret_cast<u8 &>(this->action_had_effect)
                    = GetGameWorld(*this)->UseHammerAtLocation(
                        Location(this->location_map, front_x, front_y), this->tool_charge_level);
            }
            AwardPlayerToolExperience(*this, 3);
            this->action_state = 0;
            return;
        }
        case PLAYER_TOOL_ACTION_FISHING_ROD: {
            PlayerHeldGraphic & held_visual = this->held_graphic;
            held_visual.x_offset += held_visual.x_velocity;
            held_visual.y_offset += held_visual.y_velocity;
            held_visual.vertical_velocity -= 0x3829;
            i32 height = held_visual.height + held_visual.vertical_velocity;
            if (height > 0)
                held_visual.height = height;
            else {
                held_visual.height = 0;
                held_visual.vertical_velocity = 0;
            }
            u16 map_id = this->location_map;
            i32 front_x, front_y;
            front_x = this->x_q16 >> 16;
            front_y = this->y_q16 >> 16;
            {
                u8 direction = this->facing;
                switch (direction) {
                case FACING_DOWN:
                    do {
                        front_y += 48;
                    } while (0);
                    break;
                case FACING_UP:
                    front_y -= 48;
                    break;
                case FACING_LEFT:
                    front_x -= 48;
                    break;
                case FACING_RIGHT:
                    front_x += 48;
                    break;
                }
            }
            void * world = GetGameWorld(*this);
            MapTerrainView const & terrain
                = static_cast<GameObject *>(world)->GetMapTerrain(map_id);
            FieldRenderTileAttributes const * tile
                = ::GetTerrainTile(terrain, front_x >> 3, front_y >> 3);
            if (tile && TileIsWater(*tile)) {
                FindPlayerActionSoundSlot(world)->Start(0x6d);
                u32 idle = 0;
                this->fishing_elapsed_frames = 0;
                Location target(map_id, front_x, front_y);
                GameStateClock const * clock = static_cast<GameObject *>(world)->GetClock();
                this->fishing_attempt = ::GetFishingAttemptParameters(target, clock->calendar.time);
                FishingCatchResult no_catch(::gText_NotAvailable);
                this->caught_fish = no_catch;
                if (!this->fishing_attempt.area
                    && !(this->save_image->event_state.kappa_daily_appearance_event_state)) {
                    i32 kappa_roll = (::rand() >> 4) & 255;
                    if (kappa_roll + (i32)((u32)(u16)position_byte_offset >> 16) <= 1) {
                        {
                            GameSceneScriptRequest request;
                            static_cast<GameObject *>(world)->QueueScript(
                                request.Assign(
                                    EventScript_0817_NPCEvent_Kappa_DailyOfferingAppearance, 0),
                                0);
                        }
                        this->action_state = idle;
                        this->HideHeldGraphic();
                        return;
                    }
                }
                this->action_state = 0x1e;
                this->SetHeldGraphic(0xa0, 0);
                return;
            }
            FishingCatchResult no_catch(::gText_NotAvailable);
            this->caught_fish = no_catch;
            this->action_state = 0x20;
            this->SetHeldGraphic(0xa2, 1);
            return;
        }
        case PLAYER_TOOL_ACTION_SEEDS: {
            Tool tool = GetCurrentPlayerTool(*this);
            if (tool.GetId() == 0x44) {
                for (i32 row = 0; row <= 2; row++)
                    for (i32 column = 0; column <= 2; column++) {
                        Tool seed_tool = GetCurrentPlayerTool(*this);
                        i32 crop = ::GetCropForSeed(seed_tool.GetId());
                        GetGameWorld(*this)->vfunc_DC(
                            Location(this->location_map, (this->x_q16 >> 16) + column * 16 - 16,
                                (this->y_q16 >> 16) + row * 16 - 16),
                            crop);
                    }
            } else {
                Tool seed_tool = GetCurrentPlayerTool(*this);
                i32 crop = ::GetCropForSeed(seed_tool.GetId());
                for (i32 row = 0; row <= 2; row++)
                    for (i32 column = 0; column <= 2; column++) {
                        GetGameWorld(*this)->vfunc_DC(
                            Location(this->location_map, (this->x_q16 >> 16) + column * 16 - 16,
                                (this->y_q16 >> 16) + row * 16 - 16),
                            crop);
                    }
            }
            this->farmer->held_tool.SubtractAmount(1);
            this->action_state = 0;
            return;
        }
        case PLAYER_TOOL_ACTION_COW_POTION: {
            i32 script = 3;
            AnimalActor * animal = GetToolTargetAnimal(*this);
            if (animal && animal->CanReceiveCowMiraclePotion()) {
                Barn & barn = this->save_image->farm.barn;
                i32 pregnancy_stall = barn.GetFreePregnancyStall();
                if (pregnancy_stall >= 0) {
                    u32 animal_slot = (u32)this->selected_animal_entity_id - 0x36;
                    if (animal_slot <= 15) {
                        animal->StartCowPregnancy();
                        this->save_image->farm.barn.MoveToPregnancyStall(
                            pregnancy_stall, animal_slot);
                        this->interacting_animal_index = animal_slot;
                        script = 1;
                    }
                }
            }
            {
                GameSceneScriptRequest request;
                GetGameWorld(*this)->QueueScript(request.Assign(script, 0), 0);
            }
            this->farmer->held_tool.SubtractAmount(1);
            this->action_state = 0;
            return;
        }
        case PLAYER_TOOL_ACTION_SHEEP_POTION: {
            i32 script = 3;
            AnimalActor * animal = GetToolTargetAnimal(*this);
            if (animal && animal->CanReceiveSheepMiraclePotion()) {
                Barn & barn = this->save_image->farm.barn;
                i32 pregnancy_stall = barn.GetFreePregnancyStall();
                if (pregnancy_stall >= 0) {
                    u32 animal_slot = (u32)this->selected_animal_entity_id - 0x36;
                    if (animal_slot <= 15) {
                        animal->StartSheepPregnancy();
                        this->save_image->farm.barn.MoveToPregnancyStall(
                            pregnancy_stall, animal_slot);
                        this->interacting_animal_index = animal_slot;
                        script = 1;
                    }
                }
            }
            {
                GameSceneScriptRequest request;
                GetGameWorld(*this)->QueueScript(request.Assign(script, 0), 0);
            }
            this->farmer->held_tool.SubtractAmount(1);
            this->action_state = 0;
            return;
        }
        case PLAYER_TOOL_ACTION_MEDICINE: {
            i32 script = 3;
            AnimalActor * animal = GetToolTargetAnimal(*this);
            if (animal && animal->IsSick()) {
                animal->CureSickness();
                script = 2;
            }
            {
                GameSceneScriptRequest request;
                GetGameWorld(*this)->QueueScript(request.Assign(script, 0), 0);
            }
            this->farmer->held_tool.SubtractAmount(1);
            this->action_state = 0;
            return;
        }
        case PLAYER_TOOL_ACTION_BRUSH: {
            AnimalActor * animal = GetToolTargetAnimal(*this);
            if (animal && animal->CanBeBrushed())
                animal->Brush();
            this->action_state = 0;
            return;
        }
        case PLAYER_TOOL_ACTION_MILKER: {
            AnimalActor * animal = GetToolTargetAnimal(*this);
            if (animal && animal->CanBeMilked()) {
                u32 milk = MilkFoodId(animal->Milk());
                this->SetHeldItem(RucksackItem(Food(milk)), 0);
            }
            if (::IsHeldItemEmpty(&this->save_image->farmer.held_item))
                this->action_state = 0;
            return;
        }
        case PLAYER_TOOL_ACTION_CLIPPERS: {
            AnimalActor * animal = GetToolTargetAnimal(*this);
            if (animal && animal->CanBeSheared()) {
                u32 wool = WoolArticleId(animal->Shear());
                this->SetHeldItem(RucksackItem(Article(wool)), 0);
            }
            if (::IsHeldItemEmpty(&this->save_image->farmer.held_item))
                this->action_state = 0;
            return;
        }
        case PLAYER_TOOL_ACTION_BELL: {
            const Location & target = this->AEntity::GetLocation();
            for (u32 entity_id = 0x2b; entity_id <= 0x45; entity_id++) {
                void * world = GetGameWorld(*this);
                AnimalActor * animal = static_cast<AnimalActor *>(
                    static_cast<GameObject *>(world)->GetEntity(entity_id));
                if (animal)
                    animal->RespondToBell(target);
            }
            this->action_state = 0;
            return;
        }
        default:
            this->action_state = 0;
            return;
        }
    advance_cast_graphic:
        if (this->tool_action_kind == 5) {
            PlayerHeldGraphic & held_visual = this->held_graphic;
            held_visual.x_offset += held_visual.x_velocity;
            held_visual.y_offset += held_visual.y_velocity;
            held_visual.vertical_velocity -= 0x3829;
            i32 height = held_visual.height + held_visual.vertical_velocity;
            if (height > 0)
                held_visual.height = height;
            else {
                held_visual.height = 0;
                held_visual.vertical_velocity = 0;
            }
        }
        return;
    }
    case 30: {
        if (this->condition_action) {
            this->action_state = 32;
            this->SetHeldGraphic(0xa2, 1);
            break;
        }
        if (input && ({
                u32 k = input->pressed;
                k & 2;
            })) {
            this->action_state = 32;
            this->SetHeldGraphic(0xa2, 1);
            break;
        }
        if (!this->fishing_attempt.bite_delay_frames)
            break;
        if (++this->fishing_elapsed_frames != this->fishing_attempt.bite_delay_frames)
            break;
        this->fishing_elapsed_frames = 0;
        i32 chance = this->tool_charge_level == 6 ? 60 : 30;
        if (((::rand() >> 2) % 100) > chance)
            break;
        this->action_state = 31;
        this->SetHeldGraphic(0xa1, 0);
        ::StartActorSpriteEffect(*this, 2, 0);
        reinterpret_cast<u8 &>(this->action_had_effect) = 1;
        break;
    }
    case 31: {
        if (++this->fishing_elapsed_frames == this->fishing_attempt.reaction_window_frames) {
            this->fishing_elapsed_frames = 0;
            this->action_state = 30;
            this->SetHeldGraphic(0xa0, 0);
        }
        if (input && ({
                u32 k = input->pressed;
                k & 2;
            })) {
            FishingCatchResult event = ::SelectFishingCatch(
                this->fishing_attempt.area, this->tool_charge_level, this->save_image);
            this->caught_fish = event;
            this->action_state = 32;
            this->SetHeldGraphic(0xa2, 1);
        }
        break;
    }
    case 32: {
        if (!this->IsAnimationCountdownZero())
            return;
        this->HideHeldGraphic();
        AwardPlayerToolExperience(*this, 5);
        if (HasPlayerCaughtFish(this->caught_fish)) {
            if (this->caught_fish.power_berry) {
                this->ObtainPowerBerry();
                return;
            }
            if (this->caught_fish.king_fish) {
                switch (this->caught_fish.king_fish_record) {
                default:
                case 0x35:
                    ::SetHeldActorGraphicIndex(&this->farmer->held_item, 0x103);
                    break;
                case 0x36:
                    ::SetHeldActorGraphicIndex(&this->farmer->held_item, 7);
                    break;
                case 0x37:
                    ::SetHeldActorGraphicIndex(&this->farmer->held_item, 0x141);
                    break;
                case 0x38:
                    ::SetHeldActorGraphicIndex(&this->farmer->held_item, 0x10a);
                    break;
                case 0x39:
                    ::SetHeldActorGraphicIndex(&this->farmer->held_item, 0x69);
                    break;
                case 0x3a:
                    ::SetHeldActorGraphicIndex(&this->farmer->held_item, 0xff);
                    break;
                }
                this->RefreshHeldItemGraphic();
                {
                    i32 horizontal_offset = 0;
                    this->action_state = 0x21;
                    PositionCaughtFish(this, horizontal_offset);
                }
                FindPlayerActionSoundSlot(GetGameWorld(*this))->Start(0x6a);
                return;
            }
            if (!this->caught_fish.item.IsEmpty()) {
                ::SetHeldItemFromRucksack(&this->farmer->held_item, this->caught_fish.item);

                this->RefreshHeldItemGraphic();
                this->action_state = 0x21;
                PositionCaughtFish(this, 0);
                FindPlayerActionSoundSlot(GetGameWorld(*this))->Start(0x6a);
                return;
            }
            this->action_state = 0;
            return;
        }
        this->action_state = 0;
        return;
    }
    case 33: {
        if (!this->IsAnimationCountdownZero())
            break;
        {
            GameSceneScriptRequest request;
            GetGameWorld(*this)->QueueScript(
                request.Assign(EventScript_0976_AchievementEvent_Fishing_MilestoneReward, 0), 0);
        }
        this->action_state = 0;
        ResetHeldGraphicHeight(this);
        break;
    }
    case 25: {
        void * world = GetGameWorld(*this);
        for (u32 lane = 0; lane <= 4; lane++) {
            if (this->tool_target.hoe.active_rows[lane]) {
                PlayerOffset tile_offset;
                tile_offset.x = reinterpret_cast<u8 &>(this->tool_target.hoe.column) + 1;
                tile_offset.y = (i32)lane - 2;
                OrientToolOffset(tile_offset, this->facing);
                u32 map_id = this->location_map;
                Location target(map_id, (this->x_q16 >> 16) + tile_offset.x * 16,
                    (this->y_q16 >> 16) + tile_offset.y * 16);
                MapTerrainView const & terrain
                    = static_cast<GameObject *>(world)->GetMapTerrain(map_id);

                FieldRenderTileAttributes const * tile
                    = ::GetTerrainTile(terrain, target.x / 8, target.y / 8);
                if (!tile)
                    goto next_row;
                {
                    FieldRenderTileAttributes tile_attributes = *tile;
                    if (TileBlocksMovement(tile_attributes))
                        goto clear_row;
                    if (TileIsWater(tile_attributes)) {
                    clear_row:
                        this->tool_target.hoe.active_rows[lane] = 0;
                        goto next_row;
                    }
                }
                u32 dig_result = static_cast<GameObject *>(world)->DigFarmSoil(target);
                if (dig_result == 4 && this->save_image->farm.GetUnkFlag12())
                    dig_result = 1;
                switch (dig_result) {
                case 0:
                case 1:
                case 3:
                    break;
                case 2: {
                    i32 random_value = ::rand();
                    reinterpret_cast<u16 &>(this->hoe_coins) += random_value % 16 + 5;
                    break;
                }
                case 4:
                    this->save_image->farm.method_08009F80();
                    reinterpret_cast<u8 &>(this->hoe_power_berry) = 1;
                    break;
                }
                this->action_had_effect |= (dig_result != 0);
            }
        next_row:;
        }
        ++reinterpret_cast<u8 &>(this->tool_target.hoe.column);
        if (reinterpret_cast<u8 &>(this->tool_target.hoe.column)
            != reinterpret_cast<u8 &>(this->tool_target.hoe.end_column))
            return;
        AwardPlayerToolExperience(*this, 0);
        if (reinterpret_cast<u8 &>(this->hoe_power_berry))
            this->ObtainPowerBerry();
        else if (reinterpret_cast<u16 &>(this->hoe_coins))
            ::GivePlayerMoney(this, reinterpret_cast<u16 &>(this->hoe_coins));
        else
            this->action_state = 0;
        static_cast<GameObject *>(world)->SpawnPendingFarmMoles();
        return;
    }
    case 28: {
        if (reinterpret_cast<u8 &>(this->tool_target.spiral.swing_step)
                != reinterpret_cast<u8 &>(this->tool_target.spiral.swing_limit)
            && this->IsAnimationCountdownZero())
            ++reinterpret_cast<u8 &>(this->tool_target.spiral.swing_step);
        u8 const * ranks = this->tool_target.spiral.ranks;
        u8 const * ranks_end = ranks + 15 * 15;
        u8 const * rank_position
            = FindRankInToolSpiral(ranks, ranks_end, this->tool_target.spiral.rank);
        if (rank_position != ranks_end) {
            u32 index = rank_position - ranks;
            PlayerOffset tile_offset;
            tile_offset.x = index % 15 - 7;
            tile_offset.y = index / 15 - 7;
            OrientToolOffset(tile_offset, this->facing);
            Location target(this->location_map, (this->x_q16 >> 16) + tile_offset.x * 16,
                (this->y_q16 >> 16) + tile_offset.y * 16);
            reinterpret_cast<bool &>(this->action_had_effect)
                = (reinterpret_cast<u8 &>(this->action_had_effect) != 0)
                | (GetGameWorld(*this)->UseSickleAtLocation(target) != 0);
        }
        if (reinterpret_cast<u8 &>(this->tool_target.spiral.last_rank)
            <= reinterpret_cast<u8 &>(this->tool_target.spiral.rank)) {
            AwardPlayerToolExperience(*this, 1);
            if (this->IsAnimationCountdownZero())
                this->action_state = 0;
            else
                this->action_state = 0x1d;
        } else
            ++reinterpret_cast<u8 &>(this->tool_target.spiral.rank);
        return;
    }
    case 29:
        if (this->IsAnimationCountdownZero())
            this->action_state = 0;
        break;
    case 27:
        if (this->IsAnimationCountdownZero()) {
            this->action_state = 0;
            {
                u32 capacity = this->GetMaxWateringCanCapacity();
                ::func_0800ED3C(*this->farmer, capacity);
            }
        }
        break;
    case 26: {
        if (::func_0800E94C(*this->farmer) == 0) {
            AwardPlayerToolExperience(*this, 4);
            this->action_state = 0;
            return;
        }
        PlayerOffset water_offset;
        water_offset.x = (i8) reinterpret_cast<u8 &>(this->tool_target.rectangle.first_column)
            + this->tool_target.rectangle.column;
        water_offset.y = (i8) reinterpret_cast<u8 &>(this->tool_target.rectangle.first_row)
            + this->tool_target.rectangle.row;
        OrientToolOffset(water_offset, this->facing);
        reinterpret_cast<bool &>(this->action_had_effect)
            = (reinterpret_cast<u8 &>(this->action_had_effect) != 0)
            | (static_cast<u8>(GetGameWorld(*this)->vfunc_D8(
                   Location(this->location_map, (this->x_q16 >> 16) + water_offset.x * 16,
                       (this->y_q16 >> 16) + water_offset.y * 16)))
                != 0);

        ::func_0800ED54(*this->farmer, 1);
        if (++this->tool_target.rectangle.row
            != reinterpret_cast<u8 &>(this->tool_target.rectangle.rows))
            return;
        if (++this->tool_target.rectangle.column
            == reinterpret_cast<u8 &>(this->tool_target.rectangle.columns)) {
            AwardPlayerToolExperience(*this, 4);
            this->action_state = 0;
        } else
            this->tool_target.rectangle.row = 0;
        return;
    }
    case 21:
        if (--this->action_timer == 0) {
            this->action_state = 5;
            this->HideHeldGraphic();
        }
        break;
    case 22: {
        if (!this->IsAnimationCountdownZero())
            break;
        void * game = GetGameWorld(*this);
        Location position = this->GetLocation();
        void * actor;
        if (this->whistle_targets & 1) {
            actor = GetPlayerActionEntity(game, ENTITY_FARM_DOG);
            if (actor)
                static_cast<DogActor *>(actor)->RespondToCall(position);
        }
        if (this->whistle_targets & 2) {
            actor = GetPlayerActionEntity(game, ENTITY_FARM_HORSE);
            if (actor)
                static_cast<HorseActor *>(actor)->RespondToCall(position);
        }
        for (i32 i = 1; i <= 0x23; ++i) {
            actor = GetPlayerActionEntity(game, i);
            if (actor)
                ::PauseNpcNearLocation(*static_cast<ANpcEntity *>(actor), position);
        }
        this->action_state = 0;
        break;
    }
    case 18:
        if (this->IsAnimationCountdownZero())
            this->action_state = 4;
        break;
    case 19:
        if (this->IsAnimationCountdownZero()) {
            this->RefreshHeldItemGraphic();
            this->action_state = 20;
            PlayPlayerActionSound(*this, 0x6b);
        }
        break;
    case 20:
        if (this->IsAnimationCountdownZero())
            this->action_state = 4;
        break;
    case 23:
        if (this->IsAnimationCountdownZero()) {
            this->action_state = 6;
            ::StartActorSpriteEffect(*this, 8, 1);
        }
        break;
    case 34: {
        if (this->IsAnimationCountdownZero()) {
            void * actor = GetPlayerActionEntity(GetGameWorld(*this), ENTITY_FARM_HORSE);
            this->x_q16 = static_cast<HorseActor *>(actor)->x_q16;
            this->y_q16 = static_cast<HorseActor *>(actor)->y_q16;
            this->x_speed_q16 = 0;
            this->y_speed_q16 = 0;
            {
                u32 dir34 = static_cast<HorseActor *>(actor)->facing;
                if (this->facing != dir34)
                    this->SetAnimFacing(dir34);
            }
            this->action_state = 7;
        } else {
            this->x_speed_q16 = this->mounting_velocity_x_q16;
            this->y_speed_q16 = this->mounting_velocity_y_q16;
        }
        break;
    }
    case 35:
        if (this->IsAnimationCountdownZero()) {
            void * actor = GetPlayerActionEntity(GetGameWorld(*this), ENTITY_FARM_HORSE);
            static_cast<HorseActor *>(actor)->EndRiding();
            this->action_state = 0;
        }
        break;
    case 17:
        if (this->IsAnimationCountdownZero()) {
            i32 center;
            this->action_state = (center = 0);
            this->held_graphic.SetPosition(center, center, 0x150000);
            ::CheckPlayerCollectionEvents(*this);
        }
        break;
    case 15:
    case 16:
    case 24:
        if (this->IsAnimationCountdownZero())
            this->action_state = 0;
        break;
    case 36:
    case 37:
    case 38:
    case 39:
    case 40:
    case 41:
        if (this->IsAnimationCountdownZero())
            this->RestoreAfterScriptedAnimation();
        break;
    case 42:
        if (this->IsAnimationCountdownZero()) {
            i32 event_context = 0;
            this->action_state = 43;
            {
                GameSceneScriptRequest request;
                GetGameWorld(*this)->QueueScript(
                    request.Assign(
                        EventScript_0694_NPCEvent_Doctor_PlayerCollapseRecovery, event_context),
                    2);
            }
        }
        break;
    case 45: {
        if (this->IsAnimationCountdownZero()) {
            u32 walk_mode = 0;
            this->action_state = 7;
            this->movement_mode = walk_mode;
            FinishPlayerJumpMotion(this);
            ::UpdatePlayerPedometer(*this);
        }

        else
            AdvancePlayerJumpMotion(this);
        break;
    }
    case 44: {
        i32 next;
        if (this->IsAnimationCountdownZero()) {
            this->action_state = 0;
            this->movement_mode = 0;
            FinishPlayerJumpMotion(this);
            {
                PlayerHeldGraphic * m = &this->held_graphic;
                bool holding_graphic;
                do {
                    holding_graphic = false;
                } while (0);
                if (m->state == 1)
                    holding_graphic = true;
                if (holding_graphic) {
                    next = 0x150000;
                    m->height = next;
                }
            }
            ::UpdatePlayerPedometer(*this);
            break;
        }
        u32 time = (u16)this->animation_countdown;
        if (time <= 16)
            AdvancePlayerJumpMotion(this);
        {
            PlayerHeldGraphic * const graphic = &this->held_graphic;
            u8 * p = reinterpret_cast<u8 *>(graphic);
            PlayerHeldGraphic * m;
            next = 0;
            {
                u8 k = *p;
                m = reinterpret_cast<PlayerHeldGraphic *>(
                    position_byte_offset + reinterpret_cast<u32>(p));
                if (k == 1)
                    next = 1;
            }
            if (next) {
                // Preserve the separate height and cursor registers in this animation.
                next = m->height + ((u32)(u16)(u32) reinterpret_cast<u8 *>(this) >> 16);
                i32 old = next;
                switch (time) {
                case 16:
                case 4:
                    next = 0x1d0000;
                    break;
                case 12:
                    next = 0x210000;
                    break;
                }
                if (next != old)
                    m->height = next;
            }
        }
        break;
    }
    case 46:
        if (this->IsAnimationCountdownZero()) {
            this->RefreshHeldItemGraphic();
            this->action_state = 0;
        }
        break;
    case 47:
        if (--this->action_timer == 0) {
            this->action_state = 48;
            this->action_timer = 30;
            ResetHeldGraphicHeight(this);
        }
        break;
    case 48:
        if (--this->action_timer == 0) {
            this->action_state = 15;
            this->HideHeldGraphic();
            PlayPlayerActionSound(*this, 0x65);
        }
        break;
    case 49:
        if (this->IsAnimationCountdownZero()) {
            this->action_state = 50;
            this->action_timer = 30;
        }
        break;
    case 50:
        if (--this->action_timer == 0) {
            this->action_state = 51;
            PlayPlayerActionSound(*this, 0x6b);
            this->HideHeldGraphic();
            return;
        }
        break;
    case 51:
        if (this->IsAnimationCountdownZero())
            this->action_state = 0;
        break;
    case 54:
        if (this->IsAnimationCountdownZero()) {
            this->action_state = 56;
            this->action_timer = 30;
        }
        break;
    case 56:
        if (--this->action_timer == 0) {
            PlayPlayerActionSound(*this, 0x65);
            this->held_graphic.state = 0;
            this->action_state = 15;
        }
        break;
    case 55:
        if (this->IsAnimationCountdownZero()) {
            this->action_state = 57;
            this->action_timer = 30;
        }
        break;
    case 57:
        if (--this->action_timer == 0) {
            PlayPlayerActionSound(*this, 0x66);
            this->held_graphic.state = 0;
            this->action_state = 16;
        }
        break;
    case 52:
        if (--this->action_timer == 0) {
            ::CheckPlayerCollectionEvents(*this);
            this->RestoreAfterScriptedAnimation();
        }
        break;
    case 53: {
        if (::IsActorTerrainBlocked(*this)) {
            u8 dir53 = this->facing;
            switch (dir53) {
            case 0:
                this->y_speed_q16 = static_cast<u32>(-65536);
                break;
            case 1:
                this->y_speed_q16 = 65536;
                break;
            case 3:
                this->x_speed_q16 = static_cast<u32>(-65536);
                break;
            case 2:
                this->x_speed_q16 = 65536;
                break;
            }
            break;
        }
        this->action_state = 0;
        break;
    }
    case 43:
        stopped = 0;
        break;
    }
    return;
}

void PlayerSpriteController::RequestPaletteRefresh()
{
    palette_refresh_requested = 1;
}

void PlayerSpriteController::SetActorResource(u32 index)
{
    held_actor_sprite.SetResource(entity->GetGameObject()->GetActorAnimationArchive(), index);
}

void PlayerSpriteController::SetItemResource(u32 index)
{
    held_actor_sprite.SetResource(entity->GetGameObject()->GetObjectIconArchive(), index);
}

AnimalActor * PlayerActor::GetSelectedAnimal() const
{
    u32 entity_id = selected_animal_entity_id;
    if (IsAnimalEntitySlot(entity_id))
        return static_cast<AnimalActor *>(GetGameObject()->GetEntity(entity_id));
    return nullptr;
}

u32 PlayerActor::IsActionTargetEntityId(u32 entity_id) const
{
    return IsAnimalEntitySlot(entity_id);
}

void PlayerActor::OrientOffset(PlayerOffset & offset, i32 facing) const
{
    i32 x;
    switch (facing) {
    case FACING_DOWN: {
        x = offset.x;
        offset.x = offset.y;
        offset.y = x;
        break;
    }
    case FACING_UP: {
        x = offset.x;
        offset.x = -offset.y;
        offset.y = -x;
        break;
    }
    case FACING_LEFT:
        offset.x = -offset.x;
        break;
    }
}

PlayerHeldGraphic * PlayerActor::GetHeldGraphic()
{
    return &held_graphic;
}

u8 PlayerActor::GetUpdateSuspended() const
{
    return update_suspended;
}

void PlayerActor::SetUpdateSuspended(u8 suspended)
{
    update_suspended = suspended;
}

FishingCatchResult const * PlayerActor::GetCaughtFish()
{
    return &caught_fish;
}

u8 PlayerActor::vfunc_94() const
{
    return unk_C1;
}

i32 PlayerActor::IsPresentedItemGiftWrapped()
{
    return presented_item_wrapped;
}

i32 PlayerActor::GetPresentedItemId()
{
    return presented_item_id;
}

MaryHeldItemKind PlayerActor::GetPresentedItemKind()
{
    return presented_item_kind;
}

MaryAnimalSlotIndex PlayerActor::GetInteractingAnimalIndex()
{
    return static_cast<MaryAnimalSlotIndex>(interacting_animal_index);
}

bool PlayerActor::IsHoldingTool()
{
    return holding_tool;
}

bool PlayerActor::IsRidingHorse() const
{
    bool riding = false;
    if (action_state == 7 || action_state == 0x2D)
        riding = true;
    return riding;
}

u8 PlayerActor::vfunc_3C() const
{
    return action_active;
}

Box GetMountedPlayerBounds(i32 x, i32 y)
{
    return Box(-7, -9, 7, 5, x, y);
}
