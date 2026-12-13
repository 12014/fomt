
#include "harvest_sprite_actor.hh"
#include "actor_movement.hh"
#include "npc_collection.hh"
#include "farm.hh"
#include "animal_actor.hh"
#include "player_actor.hh"
#include "world_prop_entities.hh"
#include "entity_ui.hh"
#include "random.hh"
#include "game_object.hh"
#include "time_of_day_types.hh"
#include "unknown_inlines.hh"
#include "utility/vec2.hh"
#include "data/scripts/fomt_scripts.mary.h"

#include FOMT_TEXT_INCLUDE(harvest_sprite_actor.cc)
extern "C" ActorBehaviorTiming const gHarvestSpriteWanderTimings[5] = {
    { 20, 1, 3, 0 },
    { 50, 1, 3, 0 },
    { 20, 3, 3, 0 },
    { 10, 3, 3, 0 },
    {  0, 0, 0, 0 },
};

extern "C" u16 const gEntityUiAnimationLookupTable[] = {
    0x03E0, 0x03E4, 0x03E8, 0x03EC, 0x03F0,
    0x0488, 0x048C, 0x0490, 0x0494, 0x0498,
    0x04DC, 0x04E0, 0x04E4, 0x04E8, 0x04EC,
    0x0530, 0x0534, 0x0538, 0x053C, 0x0540,
    0x0584, 0x0588, 0x058C, 0x0590, 0x0594,
    0x05D8, 0x05DC, 0x05E0, 0x05E4, 0x05E8,
    0x0434, 0x0438, 0x043C, 0x0440, 0x0444,
};

// The worker compares a roll below 200 with the threshold for its task.
extern "C" u8 const gHarvestSpriteWorkExperienceChances[] = {
    0x0A, 0x05, 0x14, 0x00, 0x00, 0x00,
};

extern "C" u32 const gHarvestSpriteCharacterIds[] = {
    CHARACTER_STAID, CHARACTER_NAPPY, CHARACTER_BOLD, CHARACTER_CHEF,
    CHARACTER_AQUA, CHARACTER_HOGGY, CHARACTER_TIMID,
};

extern "C" u32 const gHarvestSpritePaletteKinds[] = {
    0x00000013, 0x00000014, 0x00000015, 0x00000016,
    0x00000017, 0x00000018, 0x00000019,
};

extern "C" u16 const gHarvestSpriteDialogueScripts[] = {
    EventScript_0999_NPCEvent_Staid_DialogueAndWorkChoices,
    EventScript_1001_NPCEvent_Nappy_DialogueAndWorkChoices,
    EventScript_1002_NPCEvent_Bold_DialogueAndWorkChoices,
    EventScript_1003_NPCEvent_Chef_DialogueAndWorkChoices,
    EventScript_1004_NPCEvent_Aqua_DialogueAndWorkChoices,
    EventScript_1005_NPCEvent_Hoggy_DialogueAndWorkChoices,
    EventScript_1000_NPCEvent_Timid_DialogueAndWorkChoices,
};

extern "C" u16 const gHarvestSpriteInitialAnimations[] = {
    0x03E4, 0x048C, 0x04E0, 0x0534, 0x0588, 0x05DC, 0x0438,
};

extern "C" u16 const gHarvestSpriteEffectAnimations[] = {
    0x042C, 0x04D4, 0x0528, 0x057C,
    0x05D0, 0x0624, 0x0480, 0x0000,
};



namespace
{

// The positional getters return a four-byte aggregate through a hidden pointer.
extern "C" void ReadPregnancyFeederPosition(Vec2 volatile *, Barn const *,
                                            u32) asm("method_0800D0C0__C4BarnUi");
extern "C" void ReadBarnFeederPosition(Vec2 volatile *, Barn const *, u32) asm("method_0800D074__C4BarnUi");
extern "C" void ReadCoopFeederPosition(Vec2 volatile *, Coop const *, u32) asm("method_0800C6F0__C4CoopUi");

static inline void SetAnimalTargetKind(u8 * flags, HarvestSpriteWorkTargetKind kind, i32 keep_mask)
{
    // Keep the other bits in the first byte of the target record.
    *flags = (*flags & keep_mask) | kind;
}

static inline void ReadFeederCoordinatePair(Vec2 volatile * destination, Vec2 const volatile * source)
{
    // Copy the pair as one aligned word.
    *reinterpret_cast<volatile u32 *>(destination) = *reinterpret_cast<volatile u32 const *>(source);
}

} // namespace

extern "C" HarvestSpriteWorkTarget SelectHarvestSpriteAnimalWorkTarget(
    Farm * farm, GameObject const * world, u32 map, i32 x, i32 y, HarvestSpriteWorkTarget const * reservations)
{
    HarvestSpriteWorkTarget result;
    u8 candidate_storage[sizeof(HarvestSpriteWorkTarget)] ALIGN(4);
    // The three hidden results are copied to separate coordinate pairs.
    volatile Vec2 pregnancy_result ALIGN(4);
    volatile Vec2 pregnancy_position ALIGN(4);
    volatile Vec2 barn_result ALIGN(4);
    volatile Vec2 barn_position ALIGN(4);
    volatile Vec2 coop_result ALIGN(4);
    volatile Vec2 coop_position ALIGN(4);
    Vec2 const * feeder_position;
    u8 * target_flags;
    i32 feeder_kind_mask;
    i32 empty_feeders;
    u32 feeder_distance;
    u32 feeder_index;
    u32 hungry_count;
    // Only one of these facilities is selected by the map.
    void const * facility;

    enum
    {
        BarnFeederCount = 16,
        CoopFeederCount = 8,
        ReservationCount = 7,
    };

    u32 nearest_distance = 0;
    if (map == MAP_BARN)
    {
        facility = &farm->barn;
        if (reinterpret_cast<Barn const *>(facility)->GetStoredBushelCount() != 0)
        {
            u32 occupied_barn_feeders = 0;
            u32 pregnancy_index = 0;
            u32 pregnancy_capacity = reinterpret_cast<Barn const *>(facility)->GetPregnancyStallCapacity();
            if (nearest_distance < pregnancy_capacity)
            {
                Vec2 const * pregnancy_coordinates = const_cast<Vec2 *>(&pregnancy_position);
                i32 pregnancy_kind_mask = ~0xF;
                do
                {
                    u32 has_linked_animal =
                        static_cast<u32>(
                            ~reinterpret_cast<Barn const *>(facility)->GetPregnancyStallLinkedStall(
                                pregnancy_index)) >>
                        31;
                    if (reinterpret_cast<Barn const *>(facility)->HasBushelForPregnancyStall(pregnancy_index))
                    {
                        if (has_linked_animal == 0)
                        {
                            ++occupied_barn_feeders;
                        }
                    }
                    else if (has_linked_animal != 0)
                    {
                        ReadPregnancyFeederPosition(&pregnancy_result, reinterpret_cast<Barn const *>(facility),
                                                    pregnancy_index);
                        ReadFeederCoordinatePair(&pregnancy_position, &pregnancy_result);
                        i32 pregnancy_dx = pregnancy_coordinates->x - x;
                        i32 pregnancy_dy = pregnancy_coordinates->y - y;
                        u32 pregnancy_distance = (pregnancy_dx * pregnancy_dx) + (pregnancy_dy * pregnancy_dy);
                        if (result.kind == HARVEST_SPRITE_TARGET_NONE || pregnancy_distance < nearest_distance)
                        {
                            HarvestSpriteWorkTarget & candidate =
                                *reinterpret_cast<HarvestSpriteWorkTarget *>(candidate_storage);
                            SetAnimalTargetKind(candidate_storage, HARVEST_SPRITE_TARGET_PREGNANCY_STALL_TROUGH,
                                                pregnancy_kind_mask);
                            candidate.x_or_index = static_cast<u8>(pregnancy_index);
                            if (!HasHarvestSpriteWorkTarget(reservations, candidate))
                            {
                                result = candidate;
                                nearest_distance = pregnancy_distance;
                            }
                        }
                    }
                    ++pregnancy_index;
                } while (pregnancy_index < pregnancy_capacity);
            }
            hungry_count = 0;
            u32 barn_capacity = farm->barn.GetCapacity();
            u32 animal_index = 0;
            if (hungry_count < barn_capacity)
            {
                do
                {
                    BarnAnimal const * livestock =
                        reinterpret_cast<Barn const *>(facility)->GetBarnAnimal(animal_index);
                    if (livestock != nullptr)
                    {
                        AEntity const * barn_entity =
                            world->GetEntity(animal_index + ENTITY_BARN_ANIMAL_SLOT_1);
                        if (barn_entity != nullptr && barn_entity->GetMap() == MAP_BARN &&
                            !livestock->HasBeenFed() && !livestock->IsPregnant())
                        {
                            ++hungry_count;
                        }
                    }
                    ++animal_index;
                } while (animal_index < barn_capacity);
            }
            if (hungry_count != 0)
            {
                u32 barn_slots = barn_capacity;
                empty_feeders = 0;
                u32 barn_slot = 0;
                if (empty_feeders < barn_capacity)
                {
                    do
                    {
                        if (reinterpret_cast<Barn const *>(facility)->HasBushelForStall(barn_slot))
                        {
                            ++occupied_barn_feeders;
                        }
                        else if (barn_slot < BarnFeederCount)
                        {
                            empty_feeders |= 1 << (0x1F & barn_slot);
                        }
                        ++barn_slot;
                    } while (barn_slot < barn_slots);
                }
                if (hungry_count > occupied_barn_feeders)
                {
                    u32 barn_reservation_index = 0;
                    u32 shift_mask = 31;
                    u32 single_bit = 1;
                    // Keep the barn reservation mask operands in their native order.
                    asm("" : "+l"(shift_mask), "+l"(single_bit));

                    do
                    {
                        if (reservations[barn_reservation_index].kind == HARVEST_SPRITE_TARGET_BARN_FEED_TROUGH)
                        {
                            ++occupied_barn_feeders;
                            u8 barn_reserved_slot = reservations[barn_reservation_index].x_or_index;
                            if (barn_reserved_slot < BarnFeederCount)
                            {
                                empty_feeders &= ~(single_bit << (barn_reserved_slot & shift_mask));
                            }
                        }

                        ++barn_reservation_index;
                    } while (barn_reservation_index < ReservationCount);
                    if (hungry_count > occupied_barn_feeders)
                    {
                        feeder_index = 0;
                        if (feeder_index < barn_slots)
                        {
                            feeder_position = const_cast<Vec2 *>(&barn_position);
                            do
                            {
                                target_flags = candidate_storage;
                                feeder_kind_mask = ~0xF;
                                u32 barn_feeder_empty = 0;
                                if (feeder_index < BarnFeederCount)
                                {
                                    i32 barn_feeder_bit = (1 << (0x1F & feeder_index)) & empty_feeders;
                                    barn_feeder_empty =
                                        static_cast<u32>((0 - barn_feeder_bit) | barn_feeder_bit) >> 31;
                                }
                                if (barn_feeder_empty != 0)
                                {
                                    ReadBarnFeederPosition(
                                        &barn_result, reinterpret_cast<Barn const *>(facility), feeder_index);
                                    ReadFeederCoordinatePair(&barn_position, &barn_result);
                                    i32 barn_feeder_dx = feeder_position->x - x;
                                    i32 barn_feeder_dy = feeder_position->y - y;
                                    feeder_distance =
                                        (barn_feeder_dx * barn_feeder_dx) + (barn_feeder_dy * barn_feeder_dy);
                                    if (result.kind == HARVEST_SPRITE_TARGET_NONE ||
                                        feeder_distance < nearest_distance)
                                    {
                                        HarvestSpriteWorkTarget & candidate =
                                            *reinterpret_cast<HarvestSpriteWorkTarget *>(candidate_storage);
                                        SetAnimalTargetKind(target_flags,
                                                            HARVEST_SPRITE_TARGET_BARN_FEED_TROUGH,
                                                            feeder_kind_mask);
                                        candidate.x_or_index = static_cast<u8>(feeder_index);
                                        result = candidate;
                                        nearest_distance = feeder_distance;
                                    }
                                }
                                ++feeder_index;
                            } while (feeder_index < barn_slots);
                        }
                    }
                }
            }
        }
    }
    if (map == MAP_CHICKEN_COOP)
    {
        facility = &farm->coop;
        if (reinterpret_cast<Coop const *>(facility)->GetStoredBushelCount() != 0)
        {
            u32 coop_capacity = reinterpret_cast<Coop const *>(facility)->GetCapacity();
            hungry_count = 0;
            u32 chicken_index = 0;
            if (hungry_count < coop_capacity)
            {
                do
                {
                    Chicken const * chicken =
                        reinterpret_cast<Coop const *>(facility)->GetChicken(chicken_index);
                    if (chicken != nullptr)
                    {
                        AEntity const * coop_entity =
                            world->GetEntity(chicken_index + ENTITY_ANIMAL_CHICKEN_SLOT_1);
                        if (coop_entity != nullptr && coop_entity->GetMap() == MAP_CHICKEN_COOP &&
                            !chicken->HasBeenFed())
                        {
                            ++hungry_count;
                        }
                    }
                    ++chicken_index;
                } while (chicken_index < coop_capacity);
            }
            if (hungry_count != 0)
            {
                u32 coop_slots = coop_capacity;
                u32 occupied_coop_feeders = 0;
                empty_feeders = 0;
                u32 coop_slot = 0;
                if (empty_feeders < coop_capacity)
                {
                    do
                    {
                        if (reinterpret_cast<Coop const *>(facility)->HasBushelForEnt(coop_slot))
                        {
                            ++occupied_coop_feeders;
                        }
                        else if (coop_slot < CoopFeederCount)
                        {
                            empty_feeders |= 1 << (0x1F & coop_slot);
                        }
                        ++coop_slot;
                    } while (coop_slot < coop_slots);
                }
                if (hungry_count > occupied_coop_feeders)
                {
                    u32 coop_reservation_index = 0;
                    u32 shift_mask;
                    u32 single_bit;
                    // A single-pass scope keeps the shift operands in the native registers.
                    do
                    {
                        shift_mask = 31;
                        single_bit = 1;
                    } while (0);

                    do
                    {
                        if (reservations[coop_reservation_index].kind ==
                            HARVEST_SPRITE_TARGET_CHICKEN_FEED_TROUGH)
                        {
                            ++occupied_coop_feeders;
                            u8 coop_reserved_slot = reservations[coop_reservation_index].x_or_index;
                            if (coop_reserved_slot < CoopFeederCount)
                            {
                                empty_feeders &= ~(single_bit << (coop_reserved_slot & shift_mask));
                            }
                        }

                        ++coop_reservation_index;
                    } while (coop_reservation_index < ReservationCount);
                    if (hungry_count > occupied_coop_feeders)
                    {
                        feeder_index = 0;
                        if (feeder_index < coop_slots)
                        {
                            feeder_position = const_cast<Vec2 *>(&coop_position);
                            do
                            {
                                target_flags = candidate_storage;
                                feeder_kind_mask = ~0xF;
                                u32 coop_feeder_empty = 0;
                                if (feeder_index < CoopFeederCount)
                                {
                                    i32 coop_feeder_bit = (1 << (0x1F & feeder_index)) & empty_feeders;
                                    coop_feeder_empty =
                                        static_cast<u32>((0 - coop_feeder_bit) | coop_feeder_bit) >> 31;
                                }
                                if (coop_feeder_empty != 0)
                                {
                                    ReadCoopFeederPosition(
                                        &coop_result, reinterpret_cast<Coop const *>(facility), feeder_index);
                                    ReadFeederCoordinatePair(&coop_position, &coop_result);
                                    i32 coop_feeder_dx = feeder_position->x - x;
                                    i32 coop_feeder_dy = feeder_position->y - y;
                                    feeder_distance =
                                        (coop_feeder_dx * coop_feeder_dx) + (coop_feeder_dy * coop_feeder_dy);
                                    if (result.kind == HARVEST_SPRITE_TARGET_NONE ||
                                        feeder_distance < nearest_distance)
                                    {
                                        HarvestSpriteWorkTarget & candidate =
                                            *reinterpret_cast<HarvestSpriteWorkTarget *>(candidate_storage);
                                        SetAnimalTargetKind(target_flags,
                                                            HARVEST_SPRITE_TARGET_CHICKEN_FEED_TROUGH,
                                                            feeder_kind_mask);
                                        candidate.x_or_index = static_cast<u8>(feeder_index);
                                        result = candidate;
                                        nearest_distance = feeder_distance;
                                    }
                                }
                                ++feeder_index;
                            } while (feeder_index < coop_slots);
                        }
                    }
                }
            }
        }
    }
    u32 animal_id = ENTITY_BARN_ANIMAL_SLOT_1;
    i32 entity_kind_mask = ~0xF;
    do
    {
        AnimalActor const * work_animal = static_cast<AnimalActor *>(world->GetEntity(animal_id));
        if (work_animal != nullptr && work_animal->GetMap() == map &&
            (work_animal->CanBeBrushed() || work_animal->CanBeMilked() || work_animal->CanBeSheared()))
        {
            i32 animal_dx = (work_animal->GetQ16X() >> 16) - x;
            i32 animal_dy = (work_animal->GetQ16Y() >> 16) - y;
            u32 animal_distance = (animal_dx * animal_dx) + (animal_dy * animal_dy);
            // Keep the checked distance live across the reservation lookup.
            u32 selected_distance = animal_distance;
            if ((result.kind == HARVEST_SPRITE_TARGET_NONE) || (animal_distance < nearest_distance))
            {
                HarvestSpriteWorkTarget & candidate =
                    *reinterpret_cast<HarvestSpriteWorkTarget *>(candidate_storage);
                SetAnimalTargetKind(candidate_storage, HARVEST_SPRITE_TARGET_BARN_ANIMAL, entity_kind_mask);
                candidate.x_or_index = static_cast<u8>(animal_id - ENTITY_BARN_ANIMAL_SLOT_1);
                if (!HasHarvestSpriteWorkTarget(reservations, candidate))
                {
                    result = candidate;
                    nearest_distance = selected_distance;
                }
            }
        }
        ++animal_id;
    } while (animal_id <= ENTITY_BARN_ANIMAL_SLOT_16);
    // The original still queries each chicken entity without selecting it.
    u32 chicken_id = ENTITY_ANIMAL_CHICKEN_SLOT_1;
    do
    {
        world->GetEntity(chicken_id);
        ++chicken_id;
    } while (chicken_id <= ENTITY_ANIMAL_CHICKEN_SLOT_8);
    u32 egg_id = COOP_EGG_ENTITY_SLOT_1;
    entity_kind_mask = ~0xF;
    do
    {
        AEntity const * egg = world->GetEntity(egg_id);
        if (egg != nullptr && egg->GetMap() == map)
        {
            i32 egg_dx = (egg->GetQ16X() >> 16) - x;
            i32 egg_dy = (egg->GetQ16Y() >> 16) - y;
            u32 egg_distance = (egg_dx * egg_dx) + (egg_dy * egg_dy);
            // Keep the checked distance live across the reservation lookup.
            u32 selected_distance = egg_distance;
            if ((result.kind == HARVEST_SPRITE_TARGET_NONE) || (egg_distance < nearest_distance))
            {
                HarvestSpriteWorkTarget & candidate =
                    *reinterpret_cast<HarvestSpriteWorkTarget *>(candidate_storage);
                SetAnimalTargetKind(candidate_storage, HARVEST_SPRITE_TARGET_EGG, entity_kind_mask);
                candidate.x_or_index = static_cast<u8>(egg_id - COOP_EGG_ENTITY_SLOT_1);
                if (!HasHarvestSpriteWorkTarget(reservations, candidate))
                {
                    result = candidate;
                    nearest_distance = selected_distance;
                }
            }
        }
        ++egg_id;
    } while (egg_id <= COOP_EGG_ENTITY_SLOT_8);
    return result;
}

namespace {

// The temporary sale probe and reservation reuse the same native storage.
union HarvestProbeTemporary {
    struct {
        u8 item[sizeof(RucksackItem)];
        u8 food[sizeof(Food)];
    } produce;
    u32 candidate_storage[sizeof(HarvestSpriteWorkTarget) / sizeof(u32)];
};
// These routines use the native hidden-result and packed-by-value APCS interfaces.
extern "C" void TakePlotProduct(RucksackItem *, FieldPlot *) asm("PickUpContents__9FieldPlot");
extern "C" void ReadPlotFood(Food *, RucksackItem const *) asm("GetFood__C12RucksackItem");
extern "C" void MakePlotFoodProduct(Product *, u32) asm("__7ProductG4Food");
extern "C" u32 ReadPlotArticleArgument(RucksackItem const *) asm("GetArticle__C12RucksackItem");
extern "C" void MakePlotArticleProduct(Product *, u32) asm("__7ProductG7Article");

static inline u32 DistanceSquaredToPlot(u32 col, u32 row, i32 x, i32 y)
{
    i32 dx = (col * 2 + 35) * 8 - x;
    i32 dy = (row * 2 + 23) * 8 - y;
    return dx * dx + dy * dy;
}
struct HarvestPlotProbe {
    HarvestProbeTemporary temporary;
    u8 plot_storage[sizeof(FieldPlot)] ALIGN(4);
};
static inline bool CanSellPlotContents(HarvestPlotProbe * probe, FieldPlot const & cell)
{
    u8 food_product_storage, article_product_storage;
    RucksackItem * item;
    if (cell.GetContentsStage() != 5)
        return false;
    FieldPlot & plot = *reinterpret_cast<FieldPlot *>(probe->plot_storage);
    plot = cell;
    // Keep the pickup destination in the native aggregate-return slot.
    do {
        TakePlotProduct(reinterpret_cast<RucksackItem *>(probe->temporary.produce.item), &plot);
    } while (0);
    item = reinterpret_cast<RucksackItem *>(probe->temporary.produce.item);
    if (item->IsEmpty())
        return false;
    switch (item->GetKind()) {
    default:
        return false;
    case RucksackItem::KIND_FOOD: {
        // Preserve the three-byte Food result until the APCS argument is packed.
        do {
            ReadPlotFood(reinterpret_cast<Food *>(probe->temporary.produce.food), item);
        } while (0);
        u8 * food_product_byte;
        // Preserve the original Product address register across packing.
        do {
            food_product_byte = &food_product_storage;
        } while (0);
        u8 const * food_cursor = probe->temporary.produce.food;
        u32 food_id = *food_cursor++;
        u32 food_id_and_stamina = (*food_cursor << 8) | food_id;
        u8 const * fatigue_byte = probe->temporary.produce.food + 2;
        MakePlotFoodProduct(reinterpret_cast<Product *>(food_product_byte),
            (*fatigue_byte << 16) | food_id_and_stamina);
        return reinterpret_cast<Product *>(food_product_byte)->GetPrice() != 0;
    }
    case RucksackItem::KIND_ARTICLE: {
        // Keep the Product destination separate from the item argument in agbcp.
        u8 * article_product_byte = &article_product_storage + (((u32)(u16)(u32)(item)) >> 16);
        u32 article = ReadPlotArticleArgument(item);
        MakePlotArticleProduct(reinterpret_cast<Product *>(article_product_byte), article);
        return reinterpret_cast<Product *>(article_product_byte)->GetPrice() != 0;
    }
    }
}
}

extern "C" HarvestSpriteWorkTarget SelectHarvestSpriteWorkTarget(Farm * farm, GameObject * world,
    Location const & origin, HarvestSprite::Task task, HarvestSpriteWorkTarget const * reservations)
{
    HarvestSpriteWorkTarget result;
    i32 x = origin.x;
    i32 y = origin.y;
    switch (task) {
    case HarvestSprite::TASK_HARVEST: {
        i32 kind_mask = -16;
        HarvestPlotProbe probe;
        u32 best_distance = 0;
        u32 row = 0;
        Field<Farm::FIELD_WIDTH, Farm::FIELD_HEIGHT> * grid;
        // Keep the field base in the native search register.
        do {
            grid = &farm->field;
        } while (0);
        do {
            u32 col = 0;
            do {
                i32 dx = (col * 2 + 35) * 8 - x;
                i32 dy = (row * 2 + 23) * 8 - y;
                u32 distance = dx * dx + dy * dy;
                if (result.kind == HARVEST_SPRITE_TARGET_NONE || distance < best_distance) {
                    FieldPlot const & cell = grid->PlotAt(col, row);
                    if (CanSellPlotContents(&probe, cell)) {
                        HarvestSpriteWorkTarget & candidate
                            = *reinterpret_cast<HarvestSpriteWorkTarget *>(
                                probe.temporary.candidate_storage);
                        u8 & kind_byte = reinterpret_cast<u8 &>(candidate);
                        kind_byte = (kind_byte & kind_mask) | HARVEST_SPRITE_TARGET_HARVEST_PLOT;
                        candidate.x_or_index = col;
                        candidate.y = row;
                        if (!HasHarvestSpriteWorkTarget(reservations, candidate)) {
                            result = candidate;
                            best_distance = distance;
                        }
                    }
                }
                col++;
            } while (col < Farm::FIELD_WIDTH);
            row++;
        } while (row < Farm::FIELD_HEIGHT);
        break;
    }
    case HarvestSprite::TASK_WATER: {
        HarvestProbeTemporary temporary;
        u32 best_distance = 0;
        u32 row = 0;
        Field<Farm::FIELD_WIDTH, Farm::FIELD_HEIGHT> * grid = &farm->field;
        i32 kind_mask = -16;
        do {
            u32 col = 0;
            do {
                FieldPlot const & plot = grid->PlotAt(col, row);
                u32 growth_stage = plot.GetContentsStage();
                u32 can_water = 0;
                if (plot.GetSoilState() == 1 && growth_stage - 1 <= 3)
                    can_water = ((u32) - (i32)(plot.GetContentsType() ^ 20)) >> 31;
                if (can_water) {
                    u32 distance = DistanceSquaredToPlot(col, row, x, y);
                    if (result.kind == HARVEST_SPRITE_TARGET_NONE || distance < best_distance) {
                        HarvestSpriteWorkTarget & candidate
                            = *reinterpret_cast<HarvestSpriteWorkTarget *>(
                                temporary.candidate_storage);
                        u8 & kind_byte = reinterpret_cast<u8 &>(candidate);
                        kind_byte = (kind_byte & kind_mask) | HARVEST_SPRITE_TARGET_WATER_PLOT;
                        candidate.x_or_index = col;
                        candidate.y = row;
                        if (!HasHarvestSpriteWorkTarget(reservations, candidate)) {
                            result = candidate;
                            best_distance = distance;
                        }
                    }
                }
                col++;
            } while (col < Farm::FIELD_WIDTH);
            row++;
        } while (row < Farm::FIELD_HEIGHT);
        break;
    }
    case HarvestSprite::TASK_ANIMALS: {
        Vec2 barn_exit_result, barn_exit, coop_exit_result, coop_exit, barn_entry_result,
            barn_entry, coop_entry_result, coop_entry;
        Vec2 *barn_exit_view, *coop_exit_view, *barn_entry_view, *coop_entry_view;
        barn_exit_result = Farm::GetBarnExitPosition();
        barn_exit = barn_exit_result;
        barn_exit_view = &barn_exit;
        coop_exit_result = Farm::GetCoopExitPosition();
        coop_exit = coop_exit_result;
        // Preserve the returned position and its borrowed address across calls.
        do {
            coop_exit_view = &coop_exit;
        } while (0);
        barn_entry_result = Barn::method_0800CE58();
        barn_entry = barn_entry_result;
        barn_entry_view = &barn_entry;
        coop_entry_result = Coop::method_0800C554();
        coop_entry = coop_entry_result;
        coop_entry_view = &coop_entry;
        switch ((i32)origin.map) {
        case MAP_FARM:
            result = SelectHarvestSpriteAnimalWorkTarget(farm, world, MAP_FARM, x, y, reservations);
            if (result.kind != HARVEST_SPRITE_TARGET_NONE)
                break;
            {
                i32 dx, dy;
                u32 barn_distance, coop_distance;
                dx = barn_exit_view->x - x;
                dy = barn_exit_view->y - y;
                barn_distance = dx * dx + dy * dy;
                dx = coop_exit_view->x - x;
                dy = coop_exit_view->y - y;
                coop_distance = dx * dx + dy * dy;
                if (barn_distance <= coop_distance) {
                    result = SelectHarvestSpriteAnimalWorkTarget(farm, world, MAP_BARN,
                        barn_entry_view->x, barn_entry_view->y, reservations);
                    if (result.kind != HARVEST_SPRITE_TARGET_NONE)
                        break;
                    result = SelectHarvestSpriteAnimalWorkTarget(farm, world, MAP_CHICKEN_COOP,
                        coop_entry_view->x, coop_entry_view->y, reservations);
                }
                else {
                    result = SelectHarvestSpriteAnimalWorkTarget(farm, world, MAP_CHICKEN_COOP,
                        coop_entry_view->x, coop_entry_view->y, reservations);
                    if (result.kind != HARVEST_SPRITE_TARGET_NONE)
                        break;
                    result = SelectHarvestSpriteAnimalWorkTarget(farm, world, MAP_BARN,
                        barn_entry_view->x, barn_entry_view->y, reservations);
                }
            }
            break;
        case MAP_BARN:
            result = SelectHarvestSpriteAnimalWorkTarget(farm, world, MAP_BARN, x, y, reservations);
            if (result.kind != HARVEST_SPRITE_TARGET_NONE)
                break;
            result = SelectHarvestSpriteAnimalWorkTarget(
                farm, world, MAP_FARM, barn_exit_view->x, barn_exit_view->y, reservations);
            if (result.kind != HARVEST_SPRITE_TARGET_NONE)
                break;
            result = SelectHarvestSpriteAnimalWorkTarget(farm, world, MAP_CHICKEN_COOP,
                coop_entry_view->x, coop_entry_view->y, reservations);
            break;
        case MAP_CHICKEN_COOP:
            result = SelectHarvestSpriteAnimalWorkTarget(
                farm, world, MAP_CHICKEN_COOP, x, y, reservations);
            if (result.kind != HARVEST_SPRITE_TARGET_NONE)
                break;
            result = SelectHarvestSpriteAnimalWorkTarget(
                farm, world, MAP_FARM, coop_exit_view->x, coop_exit_view->y, reservations);
            if (result.kind != HARVEST_SPRITE_TARGET_NONE)
                break;
            result = SelectHarvestSpriteAnimalWorkTarget(
                farm, world, MAP_BARN, barn_entry_view->x, barn_entry_view->y, reservations);
            break;
        }
        break;
    }
    }
    return result;
}

extern "C" bool IsHarvestSpriteWorkTargetAvailable(HarvestSpriteWorkTarget const * target,
    Farm const * farm, GameObject const * world)
{
    switch (target->kind)
    {
    case HARVEST_SPRITE_TARGET_WATER_PLOT:
    {
        FieldPlot const & plot = farm->field.PlotAt(target->x_or_index, target->y);
        u32 growth_stage = plot.GetContentsStage();
        bool available = false;
        // This check returns a normalized Thumb boolean for the six-bit crop field.
        if (plot.GetSoilState() == 1 && growth_stage - 1 <= 3)
            available = static_cast<u32>(-static_cast<i32>(plot.GetContentsType() ^ SEED_CROP_GRASS)) >> 31;
        return available;
    }
    case HARVEST_SPRITE_TARGET_HARVEST_PLOT:
    {
        FieldPlot const & plot = farm->field.PlotAt(target->x_or_index, target->y);
        if (plot.GetContentsStage() == 5)
        {
            FieldPlot harvest = plot;
            RucksackItem item = harvest.PickUpContents();
            if (!item.IsEmpty())
            {
                switch (item.GetKind())
                {
                default:
                    return false;
                case RucksackItem::KIND_FOOD:
                {
                    u8 product_storage[sizeof(Product)];
                    Product * product = reinterpret_cast<Product *>(product_storage);
                    Food const food = item.GetFood();
                    // Reload the Food address after the call instead of reusing the frame-relative value.
                    asm volatile("" : : : "r7");

                    // The packed Food argument occupies the low three bytes of one register.
                    u32 id = food.id;
                    i8 const & stamina = food.stamina_bonus;
                    u32 id_and_stamina = (static_cast<u8>(stamina) << 8) | id;
                    i8 const & fatigue = food.fatigue_bonus;
                    MakePlotFoodProduct(product, (static_cast<u8>(fatigue) << 16) | id_and_stamina);
                    u32 price = product->GetPrice();
                    // Keep each arm's nonzero test in r1 so agbcp does not merge the two returns.
                    register u32 mask asm("r1") = -price | price;
                    asm("" : "+l"(mask));
                    return mask >> 31;
                }
                case RucksackItem::KIND_ARTICLE:
                {
                    u32 price = Product(item.GetArticle()).GetPrice();
                    // Keep each arm's nonzero test in r1 so agbcp does not merge the two returns.
                    register u32 mask asm("r1") = -price | price;
                    asm("" : "+l"(mask));
                    return mask >> 31;
                }
                }
            }
        }
    }
    case HARVEST_SPRITE_TARGET_NONE:
    default:
        return false;
    case HARVEST_SPRITE_TARGET_CHICKEN_FEED_TROUGH:
    {
        bool available = false;
        if (farm->coop.GetStoredBushelCount() != 0
            && !farm->coop.HasBushelForEnt(target->x_or_index))
            available = true;
        return available;
    }
    case HARVEST_SPRITE_TARGET_BARN_FEED_TROUGH:
    {
        bool available = false;
        if (farm->barn.GetStoredBushelCount() != 0
            && !farm->barn.HasBushelForStall(target->x_or_index))
            available = true;
        return available;
    }
    case HARVEST_SPRITE_TARGET_PREGNANCY_STALL_TROUGH:
    {
        bool available = false;
        if (farm->barn.GetStoredBushelCount() != 0
            && !farm->barn.HasBushelForPregnancyStall(target->x_or_index))
            available = true;
        return available;
    }
    case HARVEST_SPRITE_TARGET_BARN_ANIMAL:
    {
        register u32 entity_id asm("r1") = target->x_or_index + ENTITY_BARN_ANIMAL_SLOT_1;
        // Evaluate the slot before fetching the GetEntity virtual function.
        asm("" : "+l"(entity_id));
        AnimalActor * animal = static_cast<AnimalActor *>(world->GetEntity(entity_id));
        bool available = false;
        if (animal != nullptr && (animal->CanBeBrushed()
            || animal->CanBeMilked() || animal->CanBeSheared()))
            available = true;
        return available;
    }
    case HARVEST_SPRITE_TARGET_CHICKEN:
    {
        register u32 entity_id asm("r1") = target->x_or_index + ENTITY_ANIMAL_CHICKEN_SLOT_1;
        // Evaluate the slot before fetching the GetEntity virtual function.
        asm("" : "+l"(entity_id));
        // The original queries the chicken entity and still rejects this target.
        world->GetEntity(entity_id);
        return false;
    }
    case HARVEST_SPRITE_TARGET_EGG:
    {
        register u32 entity_id asm("r1") = target->x_or_index + COOP_EGG_ENTITY_SLOT_1;
        // Evaluate the slot before fetching the GetEntity virtual function.
        asm("" : "+l"(entity_id));
        return world->GetEntity(entity_id) != nullptr;
    }
    }
}

extern "C" u32 GetHarvestSpriteWorkTargetMap(HarvestSpriteWorkTarget const * target,
    Farm const *, GameObject const * world)
{
    u32 entity_id;
    switch (target->kind) {
    case HARVEST_SPRITE_TARGET_WATER_PLOT:
    case HARVEST_SPRITE_TARGET_HARVEST_PLOT:
        return MAP_FARM;
    case HARVEST_SPRITE_TARGET_CHICKEN_FEED_TROUGH:
        return MAP_CHICKEN_COOP;
    case HARVEST_SPRITE_TARGET_BARN_FEED_TROUGH:
    case HARVEST_SPRITE_TARGET_PREGNANCY_STALL_TROUGH:
        return MAP_BARN;
    case HARVEST_SPRITE_TARGET_BARN_ANIMAL:
        entity_id = target->x_or_index;
        entity_id += ENTITY_BARN_ANIMAL_SLOT_1;
        break;
    case HARVEST_SPRITE_TARGET_CHICKEN:
        entity_id = target->x_or_index;
        entity_id += ENTITY_ANIMAL_CHICKEN_SLOT_1;
        break;
    case HARVEST_SPRITE_TARGET_EGG:
        entity_id = target->x_or_index;
        entity_id += COOP_EGG_ENTITY_SLOT_1;
        break;
    default:
    case HARVEST_SPRITE_TARGET_NONE:
        return MAP_NONE;
    }
    AEntity * entity = world->GetEntity(entity_id);
    if (entity != nullptr)
        return entity->GetMap();
    return MAP_NONE;
}

extern "C" Vec2 GetHarvestSpriteTargetEntityPosition(GameObject const * world, u32 entity_id)
{
    AEntity * entity = world->GetEntity(entity_id);
    if (entity != nullptr)
        return Vec2(entity->GetQ16X() >> 16, entity->GetQ16Y() >> 16);
    return Vec2(0, 0);
}

extern "C" Vec2 GetHarvestSpriteWorkTargetPosition(
    HarvestSpriteWorkTarget const * target, Farm const * farm, GameObject const * world)
{
    switch (target->kind) {
    default:
    case HARVEST_SPRITE_TARGET_NONE:
        return Vec2(0, 0);
    case HARVEST_SPRITE_TARGET_WATER_PLOT:
    case HARVEST_SPRITE_TARGET_HARVEST_PLOT:
        return Vec2(target->x_or_index * 16 + 280, target->y * 16 + 184);
    case HARVEST_SPRITE_TARGET_CHICKEN_FEED_TROUGH:
        return farm->coop.method_0800C6F0(target->x_or_index);
    case HARVEST_SPRITE_TARGET_BARN_FEED_TROUGH:
        return farm->barn.method_0800D074(target->x_or_index);
    case HARVEST_SPRITE_TARGET_PREGNANCY_STALL_TROUGH:
        return farm->barn.method_0800D0C0(target->x_or_index);
    case HARVEST_SPRITE_TARGET_BARN_ANIMAL:
        return GetHarvestSpriteTargetEntityPosition(world,
            ENTITY_BARN_ANIMAL_SLOT_1 + target->x_or_index);
    case HARVEST_SPRITE_TARGET_CHICKEN:
        return GetHarvestSpriteTargetEntityPosition(world,
            ENTITY_ANIMAL_CHICKEN_SLOT_1 + target->x_or_index);
    case HARVEST_SPRITE_TARGET_EGG:
        return GetHarvestSpriteTargetEntityPosition(world, COOP_EGG_ENTITY_SLOT_1 + target->x_or_index);
    }
}

extern "C" bool RollHarvestSpriteWorkChance(u32 friendship)
{
    u32 roll = RandomBelow(512);
    bool success = false;
    if (roll < friendship + 256)
        success = true;
    return success;
}




extern "C" u32 GetHarvestSpriteWorkMovementSpeed(u32 task_experience)
{
    u32 scale = 0xC0;
    scale <<= 9;

    task_experience++;
    task_experience *= scale;
    task_experience >>= 8;

    u32 base = 0x80;
    base <<= 8;
    return task_experience + base;
}

HarvestSpriteActor::HarvestSpriteActor(GameObject * world, u32 index,
    NpcCollection * npcs, Farm * farm)
    : AActorEntity(world, npcs->GetNpcLocation(gHarvestSpriteCharacterIds[index]),
          2, gHarvestSpriteInitialAnimations[index]),
      entry_index(index),
      harvest_sprite(npcs->GetHarvestSpriteByIndex(index)),
      entries(npcs->work_targets.values),
      farm(farm)
{
    work_target_search_exhausted = 0;
    refresh_behavior_animation = 0;
    i32 behavior = 0;
    i32 speed = 0x8000;
    switch (harvest_sprite->work_state) {
    case 4:
        behavior = 4;
        break;
    case 2:
        behavior = harvest_sprite->work_state_data.wander_behavior;
        break;
    case 0: {
        ActorLocation location;
        InitializeHarvestSpriteHutLocation(&location, index);
        SetLocation(location);
        break;
    }
    case 3: {
        behavior = 1;
        HarvestSprite * sprite = harvest_sprite;
        speed = GetHarvestSpriteWorkMovementSpeed(sprite->GetTaskExp(sprite->GetCurrentTask()));
        break;
    }
    case 1:
    case 5:
        behavior = 1;
        break;
    }
    current_behavior = ~behavior;
    SetHarvestSpriteBehavior(this, behavior, GetFacing(), speed);
}

HarvestSpriteActor::~HarvestSpriteActor()
{
    harvest_sprite->SetLocation(GetLocation());
}

EntityVisualController * HarvestSpriteActor::CreateVisualController()
{
    EntitySpriteController * controller = new HarvestSpriteController(this);
    i32 effect = -1;
    switch (current_behavior) {
    case 2:
        effect = 8;
        break;
    case 3:
        effect = 5;
        break;
    }
    if (effect >= 0)
        StartEntitySpriteEffect(controller, effect, ENTITY_SPRITE_EFFECT_PERSISTENT);
    return controller;
}



void HarvestSpriteActor::ResumeNormalUpdates()
{
    normal_update_suspended = false;
    refresh_behavior_animation = 1;
    ResetHarvestSpriteWorkTargetSearch(this);
}

u32 HarvestSpriteActor::vfunc_34()
{
    return gHarvestSpriteDialogueScripts[entry_index];
}

void HarvestSpriteActor::vfunc_14()
{
    AEntity::vfunc_14();
    harvest_sprite->SetChangedLocation();
}




extern "C" bool HasNoAvailableHarvestSpriteWorkTarget(HarvestSpriteActor * state)
{
    u32 index = state->entry_index;
    HarvestSpriteWorkTarget const * entry = state->entries;
    entry += index;
    if (entry->kind != HARVEST_SPRITE_TARGET_NONE)
        return false;
    GameObject * world = GetGameWorld(*state);
    HarvestSpriteWorkTarget target = SelectHarvestSpriteWorkTarget(state->farm,
        world, state->AEntity::GetLocation(),
        state->harvest_sprite->GetCurrentTask(), state->entries);
    HarvestSpriteWorkTarget const * result = &target;
    u32 value = 0;
    if (result->kind == HARVEST_SPRITE_TARGET_NONE)
        value = 1;
    return value;
}

extern "C" void ResetHarvestSpriteWorkTargetSearch(HarvestSpriteActor * state)
{
    state->work_target_search_exhausted = 0;
}

extern "C" void SetEntityUiResource(HarvestSpriteActor * state,
    u32 table_index, u32 first_value, u32 second_value)
{
    if (static_cast<HarvestSpriteController *>(state->unk_10.Get()) != nullptr)
        InitializeEntityUiResourceFromTable(static_cast<HarvestSpriteController *>(state->unk_10.Get()),
            table_index, first_value, second_value);
}

extern "C" bool TryPerformHarvestSpriteWork(HarvestSpriteActor * state);
extern "C" bool IsHarvestSpriteWorkTargetAvailable(HarvestSpriteWorkTarget const * target,
    Farm const * farm, GameObject const * world);

static inline u32 SelectHarvestSpriteBehaviorDuration(ActorBehaviorTiming const & timing, u32 frames_per_unit)
{
    return timing.base_duration * frames_per_unit + RandomBelow(timing.random_duration * frames_per_unit);
}

void HarvestSpriteActor::Update(EntityUpdateContext const & context)
{
    HarvestSprite * sprite = harvest_sprite;
    GameObject * world = GetGameWorld(*this);
    switch (sprite->work_state) {
    default:
    case 0:
        if (!context.minute_advanced)
            break;
        if (sprite->GetCurrentTask() == HarvestSprite::TASK_NONE)
            break;
        if (sprite->GetWorkDaysLeft() == 0)
            break;
        {
            GameStateClock const * clock = world->GetClock();
            if (clock->calendar.time.clock_hour == 6
                && clock->calendar.time.clock_minute == entry_index + 1) {
                if (clock->weather_today != WEATHER_TYPHOON && clock->weather_today != WEATHER_SNOWSTORM) {
                    AEntity::SetLocation(MAP_FARM, 360, -8);
                    HarvestSpriteWorkStateData work;
                    sprite->method_0809E7D0(&work);
                    SetHarvestSpriteBehavior(this, 1, FACING_DOWN, 0x8000);
                } else {
                    sprite->TaskDayUpdate();
                }
            }
        }
        break;
    case 1:
        if (location_map != MAP_FARM) {
            AEntity::SetLocation(MAP_FARM, 360, -8);
            SetHarvestSpriteBehavior(this, 1, FACING_DOWN, 0x8000);
        }
        if ((y_q16 >> 16) > 119)
            AttemptHarvestSpriteWork(this);
        break;
    case 2: {
        HarvestSpriteWorkStateData & work = sprite->work_state_data;
        if (work.frames_remaining == 0) {
            if (TryStartHarvestSpriteReturnHome(this))
                break;
            if (work.wander_cycles_until_target == 0 || --work.wander_cycles_until_target == 0) {
                if (TryAssignHarvestSpriteWorkTarget(this))
                    break;
            }
            ActorBehaviorTiming const * timings = gHarvestSpriteWanderTimings;
            u32 index = SelectActorBehaviorTimingIndex(timings, 5);
            ActorBehaviorTiming const & timing = timings[index];
            work.wander_behavior = index;
            work.frames_remaining = SelectHarvestSpriteBehaviorDuration(timing, 60);
            i32 map = location_map;
            Vec2 target(0, 0);
            switch (map) {
            case MAP_FARM:
                target.x = RandomBelow(72) + 128;
                target.y = RandomBelow(72) + 296;
                break;
            case MAP_BARN:
                target.x = RandomBelow(104) + 72;
                target.y = RandomBelow(48) + 96;
                break;
            case MAP_CHICKEN_COOP:
                target.x = RandomBelow(64) + 144;
                target.y = RandomBelow(48) + 112;
                break;
            }
            u32 current_facing = facing;
            MapTerrainView terrain = world->GetMapTerrain(map);
            UnkMapBox box(GetBox());
            ActorMovementBounds limits(terrain, box, 32);
            i32 next_facing = SelectApproachFacing(x_q16 >> 16, y_q16 >> 16,
                target.x, target.y, limits, current_facing);
            SetHarvestSpriteBehavior(this, work.wander_behavior, next_facing, 0x8000);
        } else {
            --work.frames_remaining;
        }
        break;
    }
    case 3: {
        HarvestSpriteWorkStateData & work = sprite->work_state_data;
        u32 slot = entry_index;
        HarvestSpriteWorkTarget const * reservations = entries;
        HarvestSpriteWorkTarget const & target = reservations[slot];
        u32 target_map = GetHarvestSpriteWorkTargetMap(&target, farm, world);
        i32 map = location_map;
        i32 x = x_q16 >> 16;
        i32 y = y_q16 >> 16;
        Vec2 destination(x, y);
        if (target_map == map) {
            destination = GetHarvestSpriteWorkTargetPosition(&target, farm, world);
        } else {
            switch (map) {
            case MAP_FARM:
                switch (static_cast<i32>(target_map)) {
                case MAP_BARN:
                    destination = Farm::GetBarnExitPosition();
                    break;
                case MAP_CHICKEN_COOP:
                    destination = Farm::GetCoopExitPosition();
                    break;
                default:
                    target_map = MAP_NONE;
                    break;
                }
                break;
            case MAP_BARN:
                destination = Barn::method_0800CE58();
                break;
            case MAP_CHICKEN_COOP:
                destination = Coop::method_0800C554();
                break;
            default:
                target_map = MAP_NONE;
                break;
            }
        }
        if (target_map != MAP_NONE && abs_inl(destination.x - x) <= 7
            && abs_inl(destination.y - y) <= 7) {
            if (TryStartHarvestSpriteReturnHome(this))
                break;
            if (target_map == map) {
                if (TryPerformHarvestSpriteWork(this)) {
                    HarvestSpriteWorkStateData next;
                    next.frames_remaining = 60;
                    sprite->method_0809E7F0(next);
                    SetHarvestSpriteBehavior(this, 4, facing, 0);
                } else {
                    AttemptHarvestSpriteWork(this);
                }
            } else {
                i32 next_map = MAP_FARM;
                Vec2 entrance(0, 0);
                switch (map) {
                case MAP_FARM:
                    switch (static_cast<i32>(target_map)) {
                    case MAP_BARN:
                        next_map = MAP_BARN;
                        entrance = Barn::method_0800CE58();
                        break;
                    case MAP_CHICKEN_COOP:
                        next_map = MAP_CHICKEN_COOP;
                        entrance = Coop::method_0800C554();
                        break;
                    }
                    break;
                case MAP_BARN:
                    entrance = Farm::GetBarnExitPosition();
                    break;
                case MAP_CHICKEN_COOP:
                    entrance = Farm::GetCoopExitPosition();
                    break;
                }
                AEntity::SetLocation(next_map, entrance.x, entrance.y);
                SetHarvestSpriteBehavior(this, 0, facing, 0);
                work.frames_remaining = 0;
            }
        } else if (work.frames_remaining == 0) {
            if (TryStartHarvestSpriteReturnHome(this))
                break;
            u32 slot = entry_index;
            HarvestSpriteWorkTarget const * reservations = entries;
            if (!IsHarvestSpriteWorkTargetAvailable(&reservations[slot], farm, world)) {
                AttemptHarvestSpriteWork(this);
                break;
            }
            i32 speed = GetHarvestSpriteWorkMovementSpeed(sprite->GetTaskExp(sprite->GetCurrentTask()));
            i32 dx = destination.x - x;
            i32 dy = destination.y - y;
            i32 distance = (abs_inl(dx) + abs_inl(dy)) / 2;
            u32 frames = (distance << 16) / speed;
            work.frames_remaining = RandomBelow(min_inl<u32 const &>(180u, frames));
            u32 current_facing = facing;
            ActorMovementBounds limits = ActorMovementBounds::Empty();
            i32 next_facing = SelectApproachFacing(x, y, destination.x,
                destination.y, limits, current_facing);
            SetHarvestSpriteBehavior(this, 1, next_facing, speed);
        } else {
            --work.frames_remaining;
        }
        break;
    }
    case 4:
        if (sprite->work_state_data.frames_remaining == 0) {
            if (!TryStartHarvestSpriteReturnHome(this))
                AttemptHarvestSpriteWork(this);
        } else {
            --sprite->work_state_data.frames_remaining;
        }
        break;
    case 5: {
        i32 x = x_q16 >> 16;
        if (x == 360) {
            if (static_cast<i32>(y_speed_q16) >= 0) {
                SetHarvestSpriteBehavior(this, 1, FACING_UP, 0x8000);
            } else if ((y_q16 >> 16) <= -8) {
                sprite->TaskDayUpdate();
                HarvestSpriteWorkStateData work;
                sprite->method_0809E7C8(&work);
                ActorLocation location;
                InitializeHarvestSpriteHutLocation(&location, entry_index);
                SetLocation(location);
                SetHarvestSpriteBehavior(this, 0, facing, 0);
            }
        } else {
            i32 speed = x_speed_q16;
            bool on_left = x < 360;
            if ((on_left && speed <= 0) || (!on_left && speed >= 0))
                SetHarvestSpriteBehavior(this, 1, on_left ? FACING_RIGHT : FACING_LEFT, 0x8000);
        }
        break;
    }
    }
    if (refresh_behavior_animation != 0) {
        u32 animation = GetHarvestSpriteBehaviorAnimation(this, current_behavior);
        if (anim_id != animation)
            SetAnim(animation);
        refresh_behavior_animation = 0;
    }
    if (y_speed_q16 != 0)
        y_q16 += y_speed_q16;
    if (x_speed_q16 != 0)
        x_q16 += x_speed_q16;
    if (animation_countdown != 0)
        --animation_countdown;
    else
        animation_countdown = animation_reload;
    EntityVisualController * visual = unk_10.Get();
    if (visual != nullptr)
        visual->Update();
}



extern "C" void SetHarvestSpriteBehavior(HarvestSpriteActor * state, i32 behavior,
    i32 facing, i32 speed)
{
    u32 animation = GetHarvestSpriteBehaviorAnimation(state, behavior);
    if (state->anim_id != animation)
        state->SetAnim(animation);
    if (state->facing != facing)
        state->SetAnimFacing(facing);
    state->refresh_behavior_animation = 0;
    switch (behavior) {
    case 0:
    case 2:
    case 3:
    case 4:
        state->x_speed_q16 = 0;
        state->y_speed_q16 = 0;
        break;
    case 1:
        speed = abs_inl(speed);
        switch (facing) {
        case FACING_DOWN:
            state->y_speed_q16 = speed;
            state->x_speed_q16 = 0;
            break;
        case FACING_UP:
            state->y_speed_q16 = -speed;
            state->x_speed_q16 = 0;
            break;
        case FACING_LEFT:
            state->x_speed_q16 = -speed;
            state->y_speed_q16 = 0;
            break;
        case FACING_RIGHT:
            state->x_speed_q16 = speed;
            state->y_speed_q16 = 0;
            break;
        }
        break;
    }
    if (behavior != state->current_behavior) {
        i32 effect = -1;
        switch (behavior) {
        case 2:
            effect = 8;
            break;
        case 3:
            effect = 5;
            break;
        }
        if (effect >= 0)
            StartActorSpriteEffect(*state, effect, true);
        else
            StopActorSpriteEffect(*state);
    }
    state->current_behavior = behavior;
}




extern "C" u32 GetHarvestSpriteBehaviorAnimation(HarvestSpriteActor const * state, u32 behavior)
{
    u16 const * table = gEntityUiAnimationLookupTable;
    u8 entry_index = state->entry_index;
    u32 table_offset = entry_index;
    table_offset <<= 2;
    table_offset += entry_index;
    table_offset += behavior;
    table_offset <<= 1;

    return *(u16 const *)((u8 const *)table + table_offset);
}

extern "C" bool TryAssignHarvestSpriteWorkTarget(HarvestSpriteActor * state)
{
    bool assigned;
    if (state->work_target_search_exhausted) {
        assigned = false;
    } else {
        GameObject * world = GetGameWorld(*state);
        HarvestSpriteWorkTarget target = SelectHarvestSpriteWorkTarget(
            state->farm, world, state->AEntity::GetLocation(),
            state->harvest_sprite->GetCurrentTask(), state->entries);
        if (target.kind == HARVEST_SPRITE_TARGET_NONE) {
            state->work_target_search_exhausted = 1;
            assigned = false;
        } else {
            SetHarvestSpriteWorkTarget(state->entries, state->entry_index, target);
            HarvestSpriteWorkStateData work;
            work.frames_remaining = 0;
            state->harvest_sprite->SetWorkTargetState(work);
            assigned = true;
        }
    }
    return assigned;
}


extern "C" void AttemptHarvestSpriteWork(HarvestSpriteActor * state)
{
    if (RollHarvestSpriteWorkChance(state->harvest_sprite->GetFriendship())
        && TryAssignHarvestSpriteWorkTarget(state))
        return;
    HarvestSpriteWorkStateData data;
    data.frames_remaining = RandomBelow(180);
    data.wander_behavior = 0;
    u32 experience = state->harvest_sprite->GetTaskExp(
        state->harvest_sprite->GetCurrentTask());
    data.wander_cycles_until_target = (RandomBelow(256 - experience) >> 6) + 2;
    state->harvest_sprite->SetWorkMovementState(data);
    SetHarvestSpriteBehavior(state, 0, state->GetFacing(), 0);
}


// Keep the reservation base operand separate from the local copy in agbcp.
static inline HarvestSpriteWorkTarget const & ReadWorkEntry(HarvestSpriteWorkTarget const * entries, u32 index)
{
    return entries[index];
}

extern "C" bool TryPerformHarvestSpriteWork(HarvestSpriteActor * state)
{
    GameObject * world = GetGameWorld(*state);
    HarvestSpriteWorkTarget target = ReadWorkEntry(state->entries, state->entry_index);
    ClearHarvestSpriteWorkTarget(state->entries, state->entry_index);
    if (!IsHarvestSpriteWorkTargetAvailable(&target, state->farm, world))
        goto failure;

    if (HarvestSpriteController * visual = static_cast<HarvestSpriteController *>(state->unk_10.Get()))
    {
        Vec2 position = GetHarvestSpriteWorkTargetPosition(&target, state->farm, world);
        switch (target.kind)
        {
            case HARVEST_SPRITE_TARGET_CHICKEN_FEED_TROUGH:
                position.y -= 24;
                break;
            case HARVEST_SPRITE_TARGET_BARN_FEED_TROUGH: {
                i32 original_y = position.y;
                u32 slot_in_row = target.x_or_index;
                slot_in_row &= 7;
                i32 feed_y = original_y + 24;
                if (slot_in_row <= 3)
                    feed_y -= 56;
                position.y = feed_y;
                break;
            }
            case HARVEST_SPRITE_TARGET_PREGNANCY_STALL_TROUGH:
                position.y -= 40;
                break;
        }
        InitializeEntityUiResourceFromTable(visual, state->entry_index, position.x, position.y);
    }

    HarvestSprite::Task task;
    switch (target.kind)
    {
        case HARVEST_SPRITE_TARGET_NONE:
            goto failure;
        case HARVEST_SPRITE_TARGET_WATER_PLOT:
            world->vfunc_D8(Location(MAP_FARM, state->GetQ16X() >> 16, state->GetQ16Y() >> 16));
            task = HarvestSprite::TASK_WATER;
            break;
        case HARVEST_SPRITE_TARGET_HARVEST_PLOT: {
            RucksackItem item;
            world->vfunc_E0(Location(MAP_FARM, state->GetQ16X() >> 16, state->GetQ16Y() >> 16), item);
            if (item.IsEmpty())
                goto failure;
            switch (item.GetKind())
            {
                case RucksackItem::KIND_FOOD:
                    world->ShipProduct(Product(item.GetFood()));
                    break;
                case RucksackItem::KIND_ARTICLE:
                    world->ShipProduct(Product(item.GetArticle()));
                    break;
                default:
                    goto failure;
            }
            task = HarvestSprite::TASK_HARVEST;
            break;
        }
        case HARVEST_SPRITE_TARGET_CHICKEN_FEED_TROUGH:
            state->farm->coop.SubtractStoredBushels(1);
            state->farm->coop.SetEntBushel(target.x_or_index);
            world->RefreshChickenFeedTrough(static_cast<MaryChickenCoopFeedTroughIndex>(target.x_or_index));
            task = HarvestSprite::TASK_ANIMALS;
            break;
        case HARVEST_SPRITE_TARGET_BARN_FEED_TROUGH:
            state->farm->barn.SubtractStoredBushels(1);
            state->farm->barn.SetBushelForStall(target.x_or_index);
            world->RefreshBarnFeedTrough(static_cast<MaryBarnFeedTroughIndex>(target.x_or_index));
            task = HarvestSprite::TASK_ANIMALS;
            break;
        case HARVEST_SPRITE_TARGET_PREGNANCY_STALL_TROUGH:
            state->farm->barn.SubtractStoredBushels(1);
            state->farm->barn.SetBushelForPregnancyStall(target.x_or_index);
            world->RefreshBarnFeedTrough(
                static_cast<MaryBarnFeedTroughIndex>(target.x_or_index + Barn::MAX_CAPACITY));
            task = HarvestSprite::TASK_ANIMALS;
            break;
        case HARVEST_SPRITE_TARGET_BARN_ANIMAL: {
            u32 entity_id = target.x_or_index + ENTITY_BARN_ANIMAL_SLOT_1;
            AnimalActor * entity = static_cast<AnimalActor *>(world->GetEntity(entity_id));
            if (entity == nullptr)
                goto failure;
            if (entity->CanBeBrushed())
                entity->Brush();
            if (entity->CanBeMilked())
            {
                Livestock::ProductRank rank = entity->Milk();
                u32 food = ITEM_FOOD_MILK_S;
                switch (rank)
                {
                    case Livestock::PRODUCT_RANK_0:
                        food = ITEM_FOOD_MILK_S;
                        break;
                    case Livestock::PRODUCT_RANK_1:
                        food = ITEM_FOOD_MILK_M;
                        break;
                    case Livestock::PRODUCT_RANK_2:
                        food = ITEM_FOOD_MILK_L;
                        break;
                    case Livestock::PRODUCT_RANK_3:
                        food = ITEM_FOOD_MILK_G;
                        break;
                    case Livestock::PRODUCT_RANK_4:
                        food = ITEM_FOOD_MILK_P;
                        break;
                    case Livestock::PRODUCT_RANK_5:
                        food = ITEM_FOOD_MILK_X;
                        break;
                }
                world->ShipProduct(Product(Food(food)));
            }
            if (entity->CanBeSheared())
            {
                Livestock::ProductRank rank = entity->Shear();
                u32 article = ITEM_ARTICLE_WOOL_S;
                switch (rank)
                {
                    case Livestock::PRODUCT_RANK_0:
                        article = ITEM_ARTICLE_WOOL_S;
                        break;
                    case Livestock::PRODUCT_RANK_1:
                        article = ITEM_ARTICLE_WOOL_M;
                        break;
                    case Livestock::PRODUCT_RANK_2:
                        article = ITEM_ARTICLE_WOOL_L;
                        break;
                    case Livestock::PRODUCT_RANK_3:
                        article = ITEM_ARTICLE_WOOL_G;
                        break;
                    case Livestock::PRODUCT_RANK_4:
                        article = ITEM_ARTICLE_WOOL_P;
                        break;
                    case Livestock::PRODUCT_RANK_5:
                        article = ITEM_ARTICLE_WOOL_X;
                        break;
                }
                world->ShipProduct(Product(Article(article)));
            }
            entity->PauseMovement(60);
            task = HarvestSprite::TASK_ANIMALS;
            break;
        }
        case HARVEST_SPRITE_TARGET_CHICKEN: {
            u32 entity_id = target.x_or_index + ENTITY_ANIMAL_CHICKEN_SLOT_1;
            // Keep the chicken receiver in the same register through brushing and pausing.
            register AnimalActor * entity asm("r4") = static_cast<AnimalActor *>(world->GetEntity(entity_id));
            if (entity == nullptr)
                goto failure;
            if (entity->CanBeBrushed())
                entity->Brush();
            entity->PauseMovement(60);
            task = HarvestSprite::TASK_ANIMALS;
            break;
        }
        case HARVEST_SPRITE_TARGET_EGG: {
            u32 entity_id = target.x_or_index + COOP_EGG_ENTITY_SLOT_1;
            Coop::Egg const * egg = static_cast<Coop const &>(state->farm->coop).GetEgg(target.x_or_index);
            if (egg == nullptr)
                goto failure;
            u32 rank = egg->quality;
            u32 food = ITEM_FOOD_REGULAR_QUALITY_EGG;
            switch (rank)
            {
                case Livestock::PRODUCT_RANK_0:
                    food = ITEM_FOOD_REGULAR_QUALITY_EGG;
                    break;
                case Livestock::PRODUCT_RANK_1:
                    food = ITEM_FOOD_GOOD_QUALITY_EGG;
                    break;
                case Livestock::PRODUCT_RANK_2:
                    food = ITEM_FOOD_HIGH_QUALITY_EGG;
                    break;
                case Livestock::PRODUCT_RANK_3:
                    food = ITEM_FOOD_GOLDEN_EGG;
                    break;
                case Livestock::PRODUCT_RANK_4:
                    food = ITEM_FOOD_P_EGG;
                    break;
                case Livestock::PRODUCT_RANK_5:
                    food = ITEM_FOOD_X_EGG;
                    break;
            }
            GetGameWorld(*state)->RemoveEntity(entity_id);
            state->farm->coop.method_0800C9B8(target.x_or_index);
            world->ShipProduct(Product(Food(food)));
            task = HarvestSprite::TASK_ANIMALS;
            break;
        }
        default:
        failure:
            // The target checks share this Thumb return path.
            return false;
    }

    u8 experience_chances[HarvestSprite::NUM_TASKS];
    memcpy(experience_chances, gHarvestSpriteWorkExperienceChances, sizeof(experience_chances));
    if (task != HarvestSprite::TASK_NONE && RandomBelow(200) < experience_chances[task])
        state->harvest_sprite->AddTaskExp(task, 1);
    return true;
}

extern "C" bool TryStartHarvestSpriteReturnHome(HarvestSpriteActor * state)
{
    GameTime const & time = GetGameWorld(*state)->GetClock()->calendar.time;
    u32 hour = time.clock_hour;
    bool returning;
    if (hour <= 5 || (hour - 6) * 60 + time.clock_minute >= 15 * 60 + 1 + state->entry_index) {
        switch (static_cast<i32>(state->GetMap())) {
        case MAP_FARM:
            break;
        case MAP_BARN: {
            Vec2 door = Farm::GetBarnExitPosition();
            state->AEntity::SetLocation(MAP_FARM, door.x, door.y);
            break;
        }
        case MAP_CHICKEN_COOP: {
            Vec2 door = Farm::GetCoopExitPosition();
            state->AEntity::SetLocation(MAP_FARM, door.x, door.y);
            break;
        }
        }
        ClearHarvestSpriteWorkTarget(state->entries, state->entry_index);
        HarvestSpriteWorkStateData work;
        state->harvest_sprite->SetReturningHomeState(&work);
        i32 x = state->GetQ16X() >> 16;
        i32 facing;
        if (x == 360)
            facing = FACING_UP;
        else
            facing = x < 360 ? FACING_RIGHT : FACING_LEFT;
        SetHarvestSpriteBehavior(state, 1, facing, 0x8000);
        returning = true;
    } else {
        returning = false;
    }
    return returning;
}

static inline u32 GetHarvestSpriteEffectIndex(AActorEntity const * entity)
{
    return static_cast<HarvestSpriteActor const *>(entity)->entry_index;
}

HarvestSpriteController::HarvestSpriteController(AActorEntity * entity)
    : EntitySpriteController(entity, 3,
          gHarvestSpritePaletteKinds[GetHarvestSpriteEffectIndex(entity)],
          ENTITY_AUX_RENDER_SMALL_ANIMAL, 4, 0, false),
      resource_sprite(entity->GetGameObject()->GetActorAnimationArchive(),
          gHarvestSpriteEffectAnimations[GetHarvestSpriteEffectIndex(entity)],
          entity->GetGameObject(), 2,
          gHarvestSpritePaletteKinds[GetHarvestSpriteEffectIndex(entity)], false),
      duration(0)
{
}

void HarvestSpriteController::Update()
{
    EntitySpriteController::Update();
    if (duration != 0) {
        resource_sprite.UpdateAnimation();
        --duration;
    }
}

void HarvestSpriteController::Draw(EntityDrawContext const & context)
{
    EntitySpriteController::Draw(context);
    if (duration != 0) {
        GameSceneSpriteDrawContext sprites(context.queue, context.buffer);
        i32 world_x = resource_x;
        i32 world_y = resource_y;
        i32 x = world_x - context.camera_x;
        i32 y = world_y - context.camera_y;
        u32 sort_key = 0x8000 - world_y;
        resource_sprite.Draw(sprites, x, y, 0x55, sort_key);
    }
}



extern "C" void InitializeEntityUiResourceFromTable(HarvestSpriteController * state,
                               u32 table_index, u32 first_value,
                               u32 second_value)
{
    u16 const * table = gHarvestSpriteEffectAnimations;
    u16 resource_id = table[table_index];
    state->resource_sprite.SetAnimation(resource_id);
    state->resource_x = first_value;
    state->resource_y = second_value;
    state->duration = 0x3C;
}

extern "C" u32 GetEntityUiResourceTableIndex(HarvestSpriteActor const * state)
{
    return state->entry_index;
}

extern "C" HarvestSpriteController * GetEntityUiResourceSetup(HarvestSpriteActor const * state)
{
    return static_cast<HarvestSpriteController *>(state->unk_10.Get());
}

extern "C" void SetSelectedEntityUiResource(HarvestSpriteActor * state,
    u32 first_value, u32 second_value)
{
    SetEntityUiResource(state, state->entry_index, first_value, second_value);
}
