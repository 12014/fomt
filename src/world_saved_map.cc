#include <algorithm>
#include "hardware_blend.hh"
#include "resource_archive.hh"
#include "calendar.hh"
#include "map_terrain.hh"
#include "world_saved_map.hh"
#include "bachelorette_marriage_candidate_data.hh"
#include "map_patch_flags.hh"
#include "compression.hh"
#include "game_state.hh"
#include "data/scripts/fomt_scripts.mary.h"
#include "map_data.hh"
#include "map_selection.h"
#include "field_render_rect_descriptors.hh"
#include "field_render_resource_data.hh"
#include "hardware_dma.hh"
#include "hardware_context.hh"
#include "hardware_dma_queue.hh"
#include "time_of_day_types.hh"
#include "gbasvc.h"
#include "gbaio.h"
#include <string.h>

GameSceneSavedMap::GameSceneSavedMap(GameStateSaveImage * image)
    : GameSceneWorldMap(), save(image), stocking_tile_refresh_pending(false), saved_tree(),
      harvest_festival_soup_animation(), harvest_festival_fire_animation()
{
}

EC void UpdateSavedMapTileAnimationTimers(GameSceneSavedMap * map)
{
    map->GameSceneWorldMap::Update();
    GameStateSaveImage * save = map->save;
    if (map->map == MAP_ROSE_SQUARE
        && save->event_state.harvest_festival_active == FESTIVAL_PHASE_INITIAL) {
        map->harvest_festival_soup_animation.Tick(gRoseSquareHarvestFestivalSoupAnimation);
        map->harvest_festival_fire_animation.Tick(gRoseSquareHarvestFestivalFireAnimation);
    }
}

EC void DrawSavedWorldMap(GameSceneSavedMap * map, HardwareDmaQueue & queue,
    HardwareDisplayState & display, HardwareLinkedList & commands)
{
    map->GameSceneWorldMap::Draw(queue, display, commands);
    GameStateSaveImage * save = map->save;
    switch (map->map) {
    case MAP_FARMHOUSE:
        if (map->stocking_tile_refresh_pending) {
            map->stocking_tile_refresh_pending = false;
            if (map->save->farm.farm_house.HasStocking()) {
                if (map->save->farm.farm_house.GetStockingArticleId() == ITEM_ARTICLE_NONE)
                    QueueMapTilePatch(map, gFarmhouseStockingTilePatch, 1, queue);
                else
                    QueueMapTilePatch(map, gFarmhouseStockingTilePatch, 2, queue);
            } else {
                QueueMapTilePatch(map, gFarmhouseStockingTilePatch, 0, queue);
            }
        }
        break;
    case MAP_ROSE_SQUARE:
        if (save->event_state.harvest_festival_active == FESTIVAL_PHASE_INITIAL) {
            QueueMapAnimationFrame(map->harvest_festival_soup_animation, map,
                gRoseSquareHarvestFestivalSoupAnimation, queue);
            QueueMapAnimationFrame(map->harvest_festival_fire_animation, map,
                gRoseSquareHarvestFestivalFireAnimation, queue);
        }
        break;
    }
}

EC void RefreshSavedWorldMapAppearance(GameSceneSavedMap * map, i32 period,
    u32 first_weight, u32 second_weight)
{
    map->GameSceneWorldMap::RefreshAppearance(period, first_weight, second_weight);
    map->harvest_festival_soup_animation.ResetFrame();
    map->harvest_festival_fire_animation.ResetFrame();
}

EC void RebuildSavedMapFieldItemGraphics(GameSceneSavedMap * map);

static inline void RefreshFarmFieldTiles(GameSceneSavedMap * map)
{
    for (u32 y = 0; y < Farm::FIELD_HEIGHT; ++y) {
        for (u32 x = 0; x < Farm::FIELD_WIDTH; ++x) {
            RefreshFieldPlotTiles(map, x * 2 + 34, y * 2 + 22, &map->save->farm.field.PlotAt(x, y),
                map->save->farm.field.PlotRenderDataAt(x, y));
        }
    }
}

// Keep separately addressed patches as individual references into the descriptor table.
extern FieldRenderRectDescriptor const gFarmHouseRecordPlayerWithAlbumPatch
    asm(FIELD_RENDER_PATCH_ASM_ADDRESS(FIELD_RENDER_PATCH_FARMHOUSE_RECORD_PLAYER_WITH_ALBUM));
extern FieldRenderRectDescriptor const gFarmHouseRecordPlayerEmptyPatch
    asm(FIELD_RENDER_PATCH_ASM_ADDRESS(FIELD_RENDER_PATCH_FARMHOUSE_RECORD_PLAYER_EMPTY));
extern FieldRenderRectDescriptor const gFarmHouseRecordPlayerAbsentPatch
    asm(FIELD_RENDER_PATCH_ASM_ADDRESS(FIELD_RENDER_PATCH_FARMHOUSE_RECORD_PLAYER_ABSENT));
extern FieldRenderRectDescriptor const gFarmHouseKitchenPatch
    asm(FIELD_RENDER_PATCH_ASM_ADDRESS(FIELD_RENDER_PATCH_FARMHOUSE_KITCHEN));
extern FieldRenderRectDescriptor const gFarmHouseCookingRestorePatch
    asm(FIELD_RENDER_PATCH_ASM_ADDRESS(FIELD_RENDER_PATCH_FARMHOUSE_COOKING_RESTORE));
extern FieldRenderRectDescriptor const gFarmHouseRecipeRestorePatch
    asm(FIELD_RENDER_PATCH_ASM_ADDRESS(FIELD_RENDER_PATCH_FARMHOUSE_RECIPE_RESTORE));
extern FieldRenderRectDescriptor const gFarmHouseFireplacePatch
    asm(FIELD_RENDER_PATCH_ASM_ADDRESS(FIELD_RENDER_PATCH_FARMHOUSE_FIREPLACE));
extern FieldRenderRectDescriptor const gMothersHillFrozenLakePatch
    asm(FIELD_RENDER_PATCH_ASM_ADDRESS(FIELD_RENDER_PATCH_MOTHERS_HILL_FROZEN_LAKE));

void GameSceneSavedMap::LoadTilemaps()
{
    GameSceneWorldMap::LoadTilemaps();
    Season season = static_cast<Season>(GetCalendarEffectiveSeason(save->clock.calendar));
    switch (static_cast<MaryMapId>(map)) {
    case MAP_MOTHERS_HILL_SUMMIT_CLEAR:
        break;
    case MAP_MOTHERS_HILL_SUMMIT_RAIN:
    case MAP_MOTHERS_HILL_SUMMIT_SNOW:
        season = SEASON_SUMMER;
        break;
    case MAP_MOTHERS_HILL_SUMMIT_WINTER:
        season = SEASON_WINTER;
        break;
    }

    GameEventState const & events = save->event_state;
    switch (static_cast<MaryMapId>(map)) {
    case MAP_MINERAL_BEACH:
        if (static_cast<MaryFestivalActivityPhase>(events.beach_day_festival_active) == FESTIVAL_PHASE_INITIAL)
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_MINERAL_BEACH_FRISBEE_COUNTER], 23, 17);
        break;
    case MAP_ROSE_SQUARE:
        if (static_cast<MaryFestivalActivityPhase>(events.new_years_eve_noodle_festival_event_state) == FESTIVAL_PHASE_INITIAL)
            ApplyMapTilePatch(this, gRoseSquareNewYearsEveNoodlesVisual.tile_patch, 19, 17);
        if (static_cast<MaryFestivalActivityPhase>(events.harvest_festival_active) == FESTIVAL_PHASE_INITIAL)
            ApplyMapTilePatch(this, gRoseSquareHarvestFestivalVisual.tile_patch, 22, 16);
        if (static_cast<MaryFestivalActivityPhase>(events.cooking_festival_active) == FESTIVAL_PHASE_INITIAL)
            ApplyMapTilePatch(this, gRoseSquareCookingFestivalVisual.tile_patch, 19, 17);
        if (static_cast<MaryFestivalActivityPhase>(events.cooking_festival_completed) == FESTIVAL_PHASE_INITIAL)
            ApplyMapTilePatch(this, gRoseSquareCookingFestivalVisual.tile_patch, 19, 17);
        if (static_cast<MaryFestivalActivityPhase>(events.spring_festival_horse_race_festival_active) == FESTIVAL_PHASE_INITIAL) {
            ApplyMapTilePatch(this, gRoseSquareContestReceptionVisual.tile_patch, 8, 12);
            ApplyMapTilePatch(this, gRoseSquareHorseRaceVisual.tile_patch, 17, 15);
        }
        if (static_cast<MaryFestivalActivityPhase>(events.chicken_festival_active) == FESTIVAL_PHASE_INITIAL)
            ApplyMapTilePatch(this, gRoseSquareChickenFestivalVisual.tile_patch, 23, 23);
        if (static_cast<MaryFestivalActivityPhase>(events.cow_festival_session_state) == FESTIVAL_PHASE_INITIAL)
            ApplyMapTilePatch(this, gRoseSquareContestReceptionVisual.tile_patch, 8, 12);
        if (static_cast<MaryFestivalActivityPhase>(events.fall_festival_horse_race_festival_active) == FESTIVAL_PHASE_INITIAL) {
            ApplyMapTilePatch(this, gRoseSquareContestReceptionVisual.tile_patch, 8, 12);
            ApplyMapTilePatch(this, gRoseSquareHorseRaceVisual.tile_patch, 17, 15);
        }
        if (static_cast<MaryFestivalActivityPhase>(events.sheep_festival_active) == FESTIVAL_PHASE_INITIAL)
            ApplyMapTilePatch(this, gRoseSquareContestReceptionVisual.tile_patch, 8, 12);
        if (static_cast<MaryFestivalActivityPhase>(events.new_year_rice_cake_festival_event_state) == FESTIVAL_PHASE_INITIAL) {
            ApplyMapTilePatch(this, gRoseSquareRiceCakeFestivalVisual.tile_patch, 27, 26);
            ApplyMapTilePatch(this, gRoseSquareCookingFestivalVisual.tile_patch, 19, 17);
        }
        break;
    case MAP_SOUTH_SIDE_TOWN:
        break;
    }

    switch (map_data_id) {
    case MAP_DATA_MINERAL_BEACH:
        if (season == SEASON_SUMMER)
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_MINERAL_BEACH_PARASOLS], 10, 25);
        if (save->HasSeasideCottage())
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_BEACH_COTTAGE_EXTERIOR], 23, 52);
        break;
    case MAP_DATA_MINERAL_BEACH_WINTER:
        if (save->HasSeasideCottage())
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_BEACH_COTTAGE_EXTERIOR_WINTER], 23, 52);
        break;
    case MAP_DATA_AJA_WINERY_2F:
        RefreshWorldDoorPatch(this, 0);
        break;
    case MAP_DATA_INN_1F:
        RefreshWorldDoorPatch(this, 1);
        break;
    case MAP_DATA_INN_BACK_ROOM:
        RefreshWorldDoorPatch(this, 2);
        RefreshWorldDoorPatch(this, 3);
        break;
    case MAP_DATA_MINERAL_CLINIC_2F:
        RefreshWorldDoorPatch(this, 6);
        RefreshWorldDoorPatch(this, 7);
        break;
    case MAP_DATA_BLACKSMITH:
        RefreshWorldDoorPatch(this, 8);
        break;
    case MAP_DATA_INN_2F:
        if (static_cast<i32>(save->event_state.van_introduction_event_state) == 2
            && save->clock.calendar.GetWeekday().value == DAY_OF_WEEK_WEDNESDAY)
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_INN_2F_VAN_COUNTER], 40, 29);
        RefreshWorldDoorPatch(this, 4);
        RefreshWorldDoorPatch(this, 5);
        break;
    case MAP_DATA_MINE_STARTING_FLOOR:
    case MAP_DATA_MINE_FLOOR_MULTIPLE_OF_FIVE:
    case MAP_DATA_MINE_FLOOR_MULTIPLE_OF_THREE:
    case MAP_DATA_MINE_STANDARD_FLOOR:
    case MAP_DATA_LAKE_MINE_UNDERGROUND_LAKE: {
        // Each mine layout selects the same tile row through its own switch entry.
        u32 top;
        switch (map_data_id) {
        case MAP_DATA_MINE_STARTING_FLOOR:
            top = 7;
            break;
        case MAP_DATA_MINE_STANDARD_FLOOR:
            top = 7;
            break;
        case MAP_DATA_MINE_FLOOR_MULTIPLE_OF_THREE:
            top = 7;
            break;
        case MAP_DATA_MINE_FLOOR_MULTIPLE_OF_FIVE:
            top = 7;
            break;
        case MAP_DATA_LAKE_MINE_UNDERGROUND_LAKE:
        default:
            top = 7;
            break;
        }
        MineFloorState const & mine = save->mine_floor;
        for (u32 y = 0; y < mine.GetHeight(); ++y) {
            for (u32 x = 0; x < mine.GetWidth(); ++x) {
                u32 cell = mine.GetCellType(x, y);
                u16 const * tiles = mine.GetCellTilemap(x, y);
                RefreshMineCellTiles(this, x * 2 + 2, y * 2 + top, cell, tiles);
            }
        }
        break;
    }
    case MAP_DATA_CHURCH:
        RefreshWorldDoorPatch(this, 10);
        RefreshWorldDoorPatch(this, 11);
        break;
    case MAP_DATA_SUPERMARKET:
        RefreshWorldDoorPatch(this, 9);
        switch (save->farmer.rucksack.GetUpgradeLevel()) {
        case Rucksack::LEVEL_0:
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_SUPERMARKET_RUCKSACK_DISPLAY], 33, 20);
            break;
        case Rucksack::LEVEL_1:
            if (GetDaysSinceFirstRucksackUpgrade(save->farmer) == 7)
                ApplyMapTilePatch(this,
                    gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_SUPERMARKET_RUCKSACK_DISPLAY], 33, 20);
            break;
        }
        if (ShouldDisplaySupermarketBlueFeather(this))
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_SUPERMARKET_BLUE_FEATHER_DISPLAY], 33, 23);
        switch (season) {
        case SEASON_SPRING:
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_SUPERMARKET_SPRING_DISPLAY], 12, 20);
            break;
        case SEASON_SUMMER:
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_SUPERMARKET_SUMMER_DISPLAY], 12, 20);
            break;
        case SEASON_FALL:
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_SUPERMARKET_FALL_DISPLAY], 12, 20);
            break;
        }
        break;
    case MAP_DATA_SOUTH_SIDE_TOWN:
        if (save->HasTownCottage())
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_TOWN_COTTAGE_EXTERIOR], 60, 0);
        break;
    case MAP_DATA_SOUTH_SIDE_TOWN_WINTER:
        if (save->HasTownCottage())
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_TOWN_COTTAGE_EXTERIOR_WINTER], 60, 0);
        break;
    case MAP_DATA_FARM:
        RefreshFarmFieldTiles(this);
        switch (save->farm.farm_house.GetUpgradeLevel()) {
        case 0:
            ApplyMapTilePatch(this, gFarmHouseLevel0Patch, 26, 3);
            break;
        case 1:
            ApplyMapTilePatch(this, gFarmHouseLevel1Patch, 18, 3);
            break;
        case 2:
            ApplyMapTilePatch(this, gFarmHouseLevel2Patch, 10, 2);
            break;
        }
        switch (save->farm.barn.GetUpgradeLevel()) {
        case 0:
            ApplyMapTilePatch(this, gBarnLevel0Patch, 58, 2);
            break;
        case 1:
            ApplyMapTilePatch(this, gBarnLevel1Patch, 58, 2);
            break;
        }
        switch (save->farm.coop.GetUpgradeLevel()) {
        case 0:
            ApplyMapTilePatch(this, gCoopLevel0Patch, 14, 52);
            break;
        case 1:
            ApplyMapTilePatch(this, gCoopLevel1Patch, 14, 52);
            break;
        }
        break;
    case MAP_DATA_FARM_WINTER:
        RefreshFarmFieldTiles(this);
        switch (save->farm.farm_house.GetUpgradeLevel()) {
        case 0:
            ApplyMapTilePatch(this, gFarmHouseLevel0WinterPatch, 26, 3);
            break;
        case 1:
            ApplyMapTilePatch(this, gFarmHouseLevel1WinterPatch, 18, 3);
            break;
        case 2:
            ApplyMapTilePatch(this, gFarmHouseLevel2WinterPatch, 10, 2);
            break;
        }
        switch (save->farm.barn.GetUpgradeLevel()) {
        case 0:
            ApplyMapTilePatch(this, gBarnLevel0WinterPatch, 58, 2);
            break;
        case 1:
            ApplyMapTilePatch(this, gBarnLevel1WinterPatch, 58, 2);
            break;
        }
        switch (save->farm.coop.GetUpgradeLevel()) {
        case 0:
            ApplyMapTilePatch(this, gCoopLevel0WinterPatch, 14, 52);
            break;
        case 1:
            ApplyMapTilePatch(this, gCoopLevel1WinterPatch, 14, 52);
            break;
        }
        break;
    case MAP_DATA_FARMHOUSE: {
        ApplyMapTilePatch(this,
            gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_CLOCK_RESTORE], 25, 15);
        RecordPlayer const * record = static_cast<FarmHouse const &>(save->farm.farm_house).GetRecordPlayer();
        if (record) {
            if (record->HasAlbum())
                ApplyMapTilePatch(this, gFarmHouseRecordPlayerWithAlbumPatch, 1, 17);
            else
                ApplyMapTilePatch(this, gFarmHouseRecordPlayerEmptyPatch, 1, 17);
        } else {
            ApplyMapTilePatch(this, gFarmHouseRecordPlayerAbsentPatch, 1, 17);
        }
        if (save->farm.farm_house.HasVase())
            ApplyMapTilePatch(this, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_VASE], 19, 6);
        if (save->farm.farm_house.HasMirror())
            ApplyMapTilePatch(this, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_MIRROR], 8, 2);
        if (save->farm.farm_house.HasClock())
            ApplyMapTilePatch(this, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_CLOCK], 5, 3);
        break;
    }
    case MAP_DATA_FARMHOUSE_UPGRADE_1: {
        ApplyMapTilePatch(this,
            gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_CLOCK_RESTORE], 40, 15);
        if (save->farm.farm_house.HasKitchen())
            ApplyMapTilePatch(this, gFarmHouseKitchenPatch, 2, 1);
        if (static_cast<FarmHouse const &>(save->farm.farm_house).GetFridge())
            ApplyMapTilePatch(this, gFarmHouseCookingRestorePatch, 11, 3);
        if (static_cast<FarmHouse const &>(save->farm.farm_house).GetShelf())
            ApplyMapTilePatch(this, gFarmHouseRecipeRestorePatch, 15, 2);
        RecordPlayer const * record = static_cast<FarmHouse const &>(save->farm.farm_house).GetRecordPlayer();
        if (record) {
            if (record->HasAlbum())
                ApplyMapTilePatch(this, gFarmHouseRecordPlayerWithAlbumPatch, 16, 17);
            else
                ApplyMapTilePatch(this, gFarmHouseRecordPlayerEmptyPatch, 16, 17);
        } else {
            ApplyMapTilePatch(this, gFarmHouseRecordPlayerAbsentPatch, 16, 17);
        }
        if (save->farm.farm_house.HasCarpet())
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_CARPET], 23, 10);
        if (save->farm.farm_house.HasVase())
            ApplyMapTilePatch(this, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_VASE], 34, 6);
        if (save->farm.farm_house.HasMirror())
            ApplyMapTilePatch(this, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_MIRROR], 23, 2);
        if (save->farm.farm_house.HasClock())
            ApplyMapTilePatch(this, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_CLOCK], 20, 3);
        break;
    }
    case MAP_DATA_FARMHOUSE_UPGRADE_2: {
        ApplyMapTilePatch(this,
            gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_CLOCK_RESTORE], 54, 15);
        if (save->farm.farm_house.HasKitchen())
            ApplyMapTilePatch(this, gFarmHouseKitchenPatch, 10, 1);
        if (static_cast<FarmHouse const &>(save->farm.farm_house).GetFridge())
            ApplyMapTilePatch(this, gFarmHouseCookingRestorePatch, 19, 3);
        if (static_cast<FarmHouse const &>(save->farm.farm_house).GetShelf())
            ApplyMapTilePatch(this, gFarmHouseRecipeRestorePatch, 23, 2);
        RecordPlayer const * record = static_cast<FarmHouse const &>(save->farm.farm_house).GetRecordPlayer();
        if (record) {
            if (record->HasAlbum())
                ApplyMapTilePatch(this, gFarmHouseRecordPlayerWithAlbumPatch, 24, 17);
            else
                ApplyMapTilePatch(this, gFarmHouseRecordPlayerEmptyPatch, 24, 17);
        } else {
            ApplyMapTilePatch(this, gFarmHouseRecordPlayerAbsentPatch, 24, 17);
        }
        ApplyMapTilePatch(this, gFarmHouseFireplacePatch, 4, 1);
        if (save->farm.farm_house.HasLargeBed())
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_LARGE_BED], 52, 5);
        if (save->farm.farm_house.HasCarpet())
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_CARPET], 31, 10);
        if (save->farm.farm_house.HasVase())
            ApplyMapTilePatch(this, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_VASE], 42, 6);
        if (save->farm.farm_house.HasMirror())
            ApplyMapTilePatch(this, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_MIRROR], 31, 2);
        if (save->farm.farm_house.HasClock())
            ApplyMapTilePatch(this, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_CLOCK], 28, 3);
        if (save->farm.farm_house.HasBathroom())
            RefreshWorldDoorPatch(this, 12);
        break;
    }
    case MAP_DATA_CHICKEN_COOP: {
        Coop const & coop = save->farm.coop;
        for (u32 index = 0; index < coop.GetCapacity(); ++index)
            if (coop.HasBushelForEnt(index))
                RefreshCoopFeedTrough(this, index);
        if (save->farm.coop.IsIncubatorOccupied(0))
            RefreshWorldMapCoopIncubator(this, 0);
        break;
    }
    case MAP_DATA_CHICKEN_COOP_UPGRADE_1: {
        Coop const & coop = save->farm.coop;
        for (u32 index = 0; index < coop.GetCapacity(); ++index)
            if (coop.HasBushelForEnt(index))
                RefreshCoopFeedTrough(this, index);
        if (coop.method_0800C5C4())
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_COOP_MAYONNAISE_MAKER], 2, 5);
        if (save->farm.coop.IsIncubatorOccupied(0))
            RefreshWorldMapCoopIncubator(this, 0);
        if (save->farm.coop.IsIncubatorOccupied(1))
            RefreshWorldMapCoopIncubator(this, 1);
        break;
    }
    case MAP_DATA_BARN: {
        Barn const & barn = save->farm.barn;
        for (u32 index = 0; index < barn.GetCapacity(); ++index)
            if (barn.HasBushelForStall(index))
                RefreshBarnFeedTrough(this, index);
        for (u32 index = 0; index < barn.GetPregnancyStallCapacity(); ++index)
            if (barn.HasBushelForPregnancyStall(index))
                RefreshBarnFeedTrough(this, index + 16);
        break;
    }
    case MAP_DATA_BARN_UPGRADE_1: {
        Barn const & barn = save->farm.barn;
        for (u32 index = 0; index < barn.GetCapacity(); ++index)
            if (barn.HasBushelForStall(index))
                RefreshBarnFeedTrough(this, index);
        for (u32 index = 0; index < barn.GetPregnancyStallCapacity(); ++index)
            if (barn.HasBushelForPregnancyStall(index))
                RefreshBarnFeedTrough(this, index + 16);
        if (barn.method_0800CF00())
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_BARN_CHEESE_MAKER], 12, 5);
        if (barn.method_0800CF08())
            ApplyMapTilePatch(this, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_BARN_YARN_MAKER], 8, 5);
        break;
    }
    case MAP_DATA_MOTHERS_HILL_MIDDLE:
        if (save->HasMountainCottage())
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_MOUNTAIN_COTTAGE_EXTERIOR], 36, 2);
        break;
    case MAP_DATA_MOTHERS_HILL_MIDDLE_WINTER:
        ApplyMapTilePatch(this, gMothersHillFrozenLakePatch, 32, 32);
        if (save->HasMountainCottage())
            ApplyMapTilePatch(this,
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_MOUNTAIN_COTTAGE_EXTERIOR_WINTER], 36, 2);
        break;
    }
    RebuildSavedMapFieldItemGraphics(this);
}

asm_unified(
    ".text\n"
    ".include \"asm/macro.inc\"\n"
    ".include \"asm/gba.inc\"\n"
    ".align 2, 0\n"
    "thumb_func_start LoadSavedWorldMapTiles\n"
    "LoadSavedWorldMapTiles:\n"
    "push {r4, r5, r6, r7, lr}\n"
    "mov r7, sl\n"
    "mov r6, sb\n"
    "mov r5, r8\n"
    "push {r5, r6, r7}\n"
    "sub sp, #0x1c4\n"
    "str r0, [sp, #0x190]\n"
    "adds r7, r1, #0\n"
    "bl LoadTiles__17GameSceneWorldMapR16HardwareDmaQueue\n"
    "ldr r0, [sp, #0x190]\n"
    "adds r0, #0x94\n"
    "ldr r0, [r0]\n"
    "ldr r1, .Lgame_map_after_animation_reset_0e6c\n"
    "adds r1, r0, r1\n"
    "str r1, [sp, #0x194]\n"
    "adds r0, #0x10\n"
    "bl GetCalendarEffectiveSeason\n"
    "adds r6, r0, #0\n"
    "ldr r1, .Lgame_map_after_animation_reset_0e70\n"
    "mov r0, sp\n"
    "bl __22IndexedResourceArchivePCUc\n"
    "ldr r2, [sp, #0x190]\n"
    "ldr r0, [r2]\n"
    "cmp r0, #0x2e\n"
    "bgt .Lgame_map_after_animation_reset_0e74\n"
    "cmp r0, #0x2d\n"
    "bge .Lgame_map_after_animation_reset_0e7a\n"
    "b .Lgame_map_after_animation_reset_0e80\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_0e6c: .word 0x0000214C\n"
    ".Lgame_map_after_animation_reset_0e70: .word gCommonIndexedResourceArchive\n"
    ".Lgame_map_after_animation_reset_0e74:\n"
    "cmp r0, #0x2f\n"
    "beq .Lgame_map_after_animation_reset_0e7e\n"
    "b .Lgame_map_after_animation_reset_0e80\n"
    ".Lgame_map_after_animation_reset_0e7a:\n"
    "movs r6, #1\n"
    "b .Lgame_map_after_animation_reset_0e80\n"
    ".Lgame_map_after_animation_reset_0e7e:\n"
    "movs r6, #3\n"
    ".Lgame_map_after_animation_reset_0e80:\n"
    "ldr r3, [sp, #0x190]\n"
    "ldr r0, [r3, #4]\n"
    "adds r3, #0x9c\n"
    "str r3, [sp, #0x1b4]\n"
    "cmp r0, #0x33\n"
    "bls .Lgame_map_after_animation_reset_0e90\n"
    "bl .Lgame_map_after_animation_reset_2bc4\n"
    ".Lgame_map_after_animation_reset_0e90:\n"
    "lsls r0, r0, #2\n"
    "ldr r1, .Lgame_map_after_animation_reset_0e9c\n"
    "adds r0, r0, r1\n"
    "ldr r0, [r0]\n"
    "mov pc, r0\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_0e9c: .word .Lgame_map_after_animation_reset_0ea0\n"
    ".Lgame_map_after_animation_reset_0ea0:\n"
    ".word .Lgame_map_after_animation_reset_1a34\n"
    ".word .Lgame_map_after_animation_reset_1fdc\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_27c6\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_26a4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bb2\n"
    ".word .Lgame_map_after_animation_reset_2bb2\n"
    ".word .Lgame_map_after_animation_reset_2bb2\n"
    ".word .Lgame_map_after_animation_reset_2bb2\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_0f70\n"
    ".word .Lgame_map_after_animation_reset_0f70\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2bc4\n"
    ".word .Lgame_map_after_animation_reset_2290\n"
    ".Lgame_map_after_animation_reset_0f70:\n"
    "add r5, sp, #0x30\n"
    "movs r0, #0\n"
    "str r0, [sp, #0x30]\n"
    "strh r0, [r5, #4]\n"
    "add r4, sp, #0x38\n"
    "str r0, [sp, #0x38]\n"
    "strh r0, [r4, #4]\n"
    "add r1, sp, #0x40\n"
    "str r0, [sp, #0x40]\n"
    "strh r0, [r1, #4]\n"
    "add r1, sp, #0x48\n"
    "str r0, [sp, #0x48]\n"
    "strh r0, [r1, #4]\n"
    "ldr r0, [sp, #0x190]\n"
    "adds r0, #0x94\n"
    "ldr r0, [r0]\n"
    "movs r6, #0xfa\n"
    "lsls r6, r6, #1\n"
    "adds r6, r0, r6\n"
    "str r6, [sp, #0x198]\n"
    "adds r0, r6, #0\n"
    "bl HasKitchenWhisk__C9FarmHouse\n"
    "lsls r0, r0, #0x18\n"
    "ldr r1, [sp, #0x190]\n"
    "adds r1, #0x9c\n"
    "str r1, [sp, #0x1b4]\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_0fac\n"
    "b .Lgame_map_after_animation_reset_10f2\n"
    ".Lgame_map_after_animation_reset_0fac:\n"
    "ldr r4, [sp]\n"
    "add r0, sp, #0x70\n"
    "ldr r3, [r4, #0xc]\n"
    "mov r1, sp\n"
    "movs r2, #0xec\n"
    "lsls r2, r2, #1\n"
    "bl _call_via_r3\n"
    "ldr r0, [sp, #0x70]\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x50\n"
    "ldr r3, [r4, #0x10]\n"
    "mov r1, sp\n"
    "bl _call_via_r3\n"
    "add r4, sp, #0x50\n"
    "adds r0, r4, #0\n"
    "adds r1, r4, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "add r1, sp, #0x30\n"
    "adds r0, r4, #0\n"
    "ldm r0!, {r2, r3, r5}\n"
    "stm r1!, {r2, r3, r5}\n"
    "ldm r0!, {r2, r3, r6}\n"
    "stm r1!, {r2, r3, r6}\n"
    "ldm r0!, {r5, r6}\n"
    "stm r1!, {r5, r6}\n"
    "ldr r0, [sp, #0x38]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_0ff4\n"
    "mov r0, sp\n"
    "ldrh r3, [r0, #0x3c]\n"
    ".Lgame_map_after_animation_reset_0ff4:\n"
    "adds r0, r4, #0\n"
    "ldr r2, .Lgame_map_after_animation_reset_1020\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sb, r4\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_1024\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_1016\n"
    "adds r0, r1, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1016:\n"
    "ldr r0, [r7, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r7, #4]\n"
    "b .Lgame_map_after_animation_reset_10f2\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_1020: .word 0x060045A0\n"
    ".Lgame_map_after_animation_reset_1024:\n"
    "mov sl, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x7c]\n"
    "ldr r1, [r7]\n"
    "mov r5, sl\n"
    "subs r0, r5, r1\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x78]\n"
    "add r5, sp, #0x7c\n"
    "add r0, sp, #0x78\n"
    "adds r3, r1, #0\n"
    "cmp r4, #1\n"
    "bhs .Lgame_map_after_animation_reset_1040\n"
    "adds r0, r5, #0\n"
    ".Lgame_map_after_animation_reset_1040:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_1060\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_105c\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_105c:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_1064\n"
    ".Lgame_map_after_animation_reset_1060:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lgame_map_after_animation_reset_1064:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "adds r3, r5, #0\n"
    "ldr r6, [sp, #0x190]\n"
    "adds r6, #0x9c\n"
    "str r6, [sp, #0x1b4]\n"
    "cmp r2, sl\n"
    "beq .Lgame_map_after_animation_reset_108e\n"
    ".Lgame_map_after_animation_reset_1076:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1086\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1086:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, sl\n"
    "bne .Lgame_map_after_animation_reset_1076\n"
    ".Lgame_map_after_animation_reset_108e:\n"
    "adds r5, r3, #0\n"
    "ldr r0, [sp, #0x7c]\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_10aa\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_10a6\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_10a6:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_10cc\n"
    ".Lgame_map_after_animation_reset_10aa:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_10ca\n"
    ".Lgame_map_after_animation_reset_10b2:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_10c2\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_10c2:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_10b2\n"
    ".Lgame_map_after_animation_reset_10ca:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_10cc:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_10dc\n"
    ".Lgame_map_after_animation_reset_10d6:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_10d6\n"
    ".Lgame_map_after_animation_reset_10dc:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_10e6\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_10e6:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, r8\n"
    "ldr r6, [sp, #0x1bc]\n"
    "str r6, [r7]\n"
    "str r5, [r7, #4]\n"
    "str r0, [r7, #0xc]\n"
    ".Lgame_map_after_animation_reset_10f2:\n"
    "ldr r0, [sp, #0x198]\n"
    "bl HasKitchenKnife__C9FarmHouse\n"
    "lsls r0, r0, #0x18\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_1100\n"
    "b .Lgame_map_after_animation_reset_124c\n"
    ".Lgame_map_after_animation_reset_1100:\n"
    "ldr r5, [sp]\n"
    "add r4, sp, #0x80\n"
    "adds r0, r4, #0\n"
    "ldr r3, [r5, #0xc]\n"
    "mov r1, sp\n"
    "ldr r2, .Lgame_map_after_animation_reset_1174\n"
    "bl _call_via_r3\n"
    "ldr r0, [r4]\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x50\n"
    "ldr r3, [r5, #0x10]\n"
    "mov r1, sp\n"
    "bl _call_via_r3\n"
    "add r4, sp, #0x50\n"
    "adds r0, r4, #0\n"
    "adds r1, r4, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "add r1, sp, #0x30\n"
    "adds r0, r4, #0\n"
    "ldm r0!, {r2, r3, r5}\n"
    "stm r1!, {r2, r3, r5}\n"
    "ldm r0!, {r2, r3, r6}\n"
    "stm r1!, {r2, r3, r6}\n"
    "ldm r0!, {r5, r6}\n"
    "stm r1!, {r5, r6}\n"
    "ldr r0, [sp, #0x38]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_1148\n"
    "mov r0, sp\n"
    "ldrh r3, [r0, #0x3c]\n"
    ".Lgame_map_after_animation_reset_1148:\n"
    "adds r0, r4, #0\n"
    "ldr r2, .Lgame_map_after_animation_reset_1178\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sb, r4\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_117c\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_116a\n"
    "adds r0, r1, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_116a:\n"
    "ldr r0, [r7, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r7, #4]\n"
    "b .Lgame_map_after_animation_reset_124c\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_1174: .word 0x00000109\n"
    ".Lgame_map_after_animation_reset_1178: .word 0x06004620\n"
    ".Lgame_map_after_animation_reset_117c:\n"
    "str r1, [sp, #0x1c0]\n"
    "movs r0, #1\n"
    "add r1, sp, #0x8c\n"
    "str r0, [r1]\n"
    "ldr r3, [r7]\n"
    "ldr r5, [sp, #0x1c0]\n"
    "subs r0, r5, r3\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x88\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "mov sl, r1\n"
    "cmp r4, r2\n"
    "bhs .Lgame_map_after_animation_reset_119a\n"
    "mov r0, sl\n"
    ".Lgame_map_after_animation_reset_119a:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_11ba\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_11b6\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_11b6:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_11be\n"
    ".Lgame_map_after_animation_reset_11ba:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lgame_map_after_animation_reset_11be:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "adds r3, r5, #0\n"
    "ldr r6, [sp, #0x1c0]\n"
    "cmp r2, r6\n"
    "beq .Lgame_map_after_animation_reset_11e6\n"
    ".Lgame_map_after_animation_reset_11cc:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_11dc\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_11dc:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x1c0]\n"
    "cmp r2, r0\n"
    "bne .Lgame_map_after_animation_reset_11cc\n"
    ".Lgame_map_after_animation_reset_11e6:\n"
    "adds r5, r3, #0\n"
    "mov r2, sl\n"
    "ldr r1, [r2]\n"
    "cmp r1, #1\n"
    "bne .Lgame_map_after_animation_reset_1204\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_1200\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r3, r4, r6}\n"
    "stm r0!, {r3, r4, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1200:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_1226\n"
    ".Lgame_map_after_animation_reset_1204:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1224\n"
    ".Lgame_map_after_animation_reset_120c:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_121c\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_121c:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_120c\n"
    ".Lgame_map_after_animation_reset_1224:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_1226:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_1236\n"
    ".Lgame_map_after_animation_reset_1230:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_1230\n"
    ".Lgame_map_after_animation_reset_1236:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1240\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_1240:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1bc]\n"
    "str r1, [r7]\n"
    "str r5, [r7, #4]\n"
    "str r0, [r7, #0xc]\n"
    ".Lgame_map_after_animation_reset_124c:\n"
    "ldr r0, [sp, #0x198]\n"
    "bl HasKitchenPot__C9FarmHouse\n"
    "lsls r0, r0, #0x18\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_125a\n"
    "b .Lgame_map_after_animation_reset_13a4\n"
    ".Lgame_map_after_animation_reset_125a:\n"
    "ldr r5, [sp]\n"
    "add r4, sp, #0x90\n"
    "adds r0, r4, #0\n"
    "ldr r3, [r5, #0xc]\n"
    "mov r1, sp\n"
    "movs r2, #0xad\n"
    "lsls r2, r2, #1\n"
    "bl _call_via_r3\n"
    "ldr r0, [r4]\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x50\n"
    "ldr r3, [r5, #0x10]\n"
    "mov r1, sp\n"
    "bl _call_via_r3\n"
    "add r4, sp, #0x50\n"
    "adds r0, r4, #0\n"
    "adds r1, r4, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "add r1, sp, #0x30\n"
    "adds r0, r4, #0\n"
    "ldm r0!, {r2, r3, r5}\n"
    "stm r1!, {r2, r3, r5}\n"
    "ldm r0!, {r2, r3, r6}\n"
    "stm r1!, {r2, r3, r6}\n"
    "ldm r0!, {r5, r6}\n"
    "stm r1!, {r5, r6}\n"
    "ldr r0, [sp, #0x38]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_12a4\n"
    "mov r0, sp\n"
    "ldrh r3, [r0, #0x3c]\n"
    ".Lgame_map_after_animation_reset_12a4:\n"
    "adds r0, r4, #0\n"
    "ldr r2, .Lgame_map_after_animation_reset_12d0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sb, r4\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_12d4\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_12c6\n"
    "adds r0, r1, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_12c6:\n"
    "ldr r0, [r7, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r7, #4]\n"
    "b .Lgame_map_after_animation_reset_13a4\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_12d0: .word 0x060046A0\n"
    ".Lgame_map_after_animation_reset_12d4:\n"
    "str r1, [sp, #0x1c0]\n"
    "movs r0, #1\n"
    "add r1, sp, #0x9c\n"
    "str r0, [r1]\n"
    "ldr r3, [r7]\n"
    "ldr r5, [sp, #0x1c0]\n"
    "subs r0, r5, r3\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x98\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "mov sl, r1\n"
    "cmp r4, r2\n"
    "bhs .Lgame_map_after_animation_reset_12f2\n"
    "mov r0, sl\n"
    ".Lgame_map_after_animation_reset_12f2:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_1312\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_130e\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_130e:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_1316\n"
    ".Lgame_map_after_animation_reset_1312:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lgame_map_after_animation_reset_1316:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "adds r3, r5, #0\n"
    "ldr r6, [sp, #0x1c0]\n"
    "cmp r2, r6\n"
    "beq .Lgame_map_after_animation_reset_133e\n"
    ".Lgame_map_after_animation_reset_1324:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1334\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1334:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x1c0]\n"
    "cmp r2, r0\n"
    "bne .Lgame_map_after_animation_reset_1324\n"
    ".Lgame_map_after_animation_reset_133e:\n"
    "adds r5, r3, #0\n"
    "mov r2, sl\n"
    "ldr r1, [r2]\n"
    "cmp r1, #1\n"
    "bne .Lgame_map_after_animation_reset_135c\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_1358\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r3, r4, r6}\n"
    "stm r0!, {r3, r4, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1358:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_137e\n"
    ".Lgame_map_after_animation_reset_135c:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_137c\n"
    ".Lgame_map_after_animation_reset_1364:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_1374\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1374:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_1364\n"
    ".Lgame_map_after_animation_reset_137c:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_137e:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_138e\n"
    ".Lgame_map_after_animation_reset_1388:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_1388\n"
    ".Lgame_map_after_animation_reset_138e:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1398\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_1398:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1bc]\n"
    "str r1, [r7]\n"
    "str r5, [r7, #4]\n"
    "str r0, [r7, #0xc]\n"
    ".Lgame_map_after_animation_reset_13a4:\n"
    "ldr r0, [sp, #0x198]\n"
    "bl HasKitchenFryingPan__C9FarmHouse\n"
    "lsls r0, r0, #0x18\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_13b2\n"
    "b .Lgame_map_after_animation_reset_14f8\n"
    ".Lgame_map_after_animation_reset_13b2:\n"
    "ldr r5, [sp]\n"
    "add r4, sp, #0xa0\n"
    "adds r0, r4, #0\n"
    "ldr r3, [r5, #0xc]\n"
    "mov r1, sp\n"
    "movs r2, #0xcc\n"
    "bl _call_via_r3\n"
    "ldr r0, [r4]\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x50\n"
    "ldr r3, [r5, #0x10]\n"
    "mov r1, sp\n"
    "bl _call_via_r3\n"
    "add r4, sp, #0x50\n"
    "adds r0, r4, #0\n"
    "adds r1, r4, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "add r1, sp, #0x30\n"
    "adds r0, r4, #0\n"
    "ldm r0!, {r2, r3, r5}\n"
    "stm r1!, {r2, r3, r5}\n"
    "ldm r0!, {r2, r3, r6}\n"
    "stm r1!, {r2, r3, r6}\n"
    "ldm r0!, {r5, r6}\n"
    "stm r1!, {r5, r6}\n"
    "ldr r0, [sp, #0x38]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_13fa\n"
    "mov r0, sp\n"
    "ldrh r3, [r0, #0x3c]\n"
    ".Lgame_map_after_animation_reset_13fa:\n"
    "adds r0, r4, #0\n"
    "ldr r2, .Lgame_map_after_animation_reset_1424\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sb, r4\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_1428\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_141c\n"
    "adds r0, r1, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_141c:\n"
    "ldr r0, [r7, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r7, #4]\n"
    "b .Lgame_map_after_animation_reset_14f8\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_1424: .word 0x06004720\n"
    ".Lgame_map_after_animation_reset_1428:\n"
    "str r1, [sp, #0x1c0]\n"
    "movs r0, #1\n"
    "add r1, sp, #0xac\n"
    "str r0, [r1]\n"
    "ldr r3, [r7]\n"
    "ldr r5, [sp, #0x1c0]\n"
    "subs r0, r5, r3\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xa8\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "mov sl, r1\n"
    "cmp r4, r2\n"
    "bhs .Lgame_map_after_animation_reset_1446\n"
    "mov r0, sl\n"
    ".Lgame_map_after_animation_reset_1446:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_1466\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_1462\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_1462:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_146a\n"
    ".Lgame_map_after_animation_reset_1466:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lgame_map_after_animation_reset_146a:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "adds r3, r5, #0\n"
    "ldr r6, [sp, #0x1c0]\n"
    "cmp r2, r6\n"
    "beq .Lgame_map_after_animation_reset_1492\n"
    ".Lgame_map_after_animation_reset_1478:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1488\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1488:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x1c0]\n"
    "cmp r2, r0\n"
    "bne .Lgame_map_after_animation_reset_1478\n"
    ".Lgame_map_after_animation_reset_1492:\n"
    "adds r5, r3, #0\n"
    "mov r2, sl\n"
    "ldr r1, [r2]\n"
    "cmp r1, #1\n"
    "bne .Lgame_map_after_animation_reset_14b0\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_14ac\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r3, r4, r6}\n"
    "stm r0!, {r3, r4, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_14ac:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_14d2\n"
    ".Lgame_map_after_animation_reset_14b0:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_14d0\n"
    ".Lgame_map_after_animation_reset_14b8:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_14c8\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_14c8:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_14b8\n"
    ".Lgame_map_after_animation_reset_14d0:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_14d2:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_14e2\n"
    ".Lgame_map_after_animation_reset_14dc:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_14dc\n"
    ".Lgame_map_after_animation_reset_14e2:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_14ec\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_14ec:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1bc]\n"
    "str r1, [r7]\n"
    "str r5, [r7, #4]\n"
    "str r0, [r7, #0xc]\n"
    ".Lgame_map_after_animation_reset_14f8:\n"
    "ldr r0, [sp, #0x198]\n"
    "bl HasKitchenOven__C9FarmHouse\n"
    "lsls r0, r0, #0x18\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_1506\n"
    "b .Lgame_map_after_animation_reset_1650\n"
    ".Lgame_map_after_animation_reset_1506:\n"
    "ldr r5, [sp]\n"
    "add r4, sp, #0xb0\n"
    "adds r0, r4, #0\n"
    "ldr r3, [r5, #0xc]\n"
    "mov r1, sp\n"
    "ldr r2, .Lgame_map_after_animation_reset_1578\n"
    "bl _call_via_r3\n"
    "ldr r0, [r4]\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x50\n"
    "ldr r3, [r5, #0x10]\n"
    "mov r1, sp\n"
    "bl _call_via_r3\n"
    "add r4, sp, #0x50\n"
    "adds r0, r4, #0\n"
    "adds r1, r4, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "add r1, sp, #0x30\n"
    "adds r0, r4, #0\n"
    "ldm r0!, {r2, r3, r5}\n"
    "stm r1!, {r2, r3, r5}\n"
    "ldm r0!, {r2, r3, r6}\n"
    "stm r1!, {r2, r3, r6}\n"
    "ldm r0!, {r5, r6}\n"
    "stm r1!, {r5, r6}\n"
    "ldr r0, [sp, #0x38]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_154e\n"
    "mov r0, sp\n"
    "ldrh r3, [r0, #0x3c]\n"
    ".Lgame_map_after_animation_reset_154e:\n"
    "adds r0, r4, #0\n"
    "ldr r2, .Lgame_map_after_animation_reset_157c\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sb, r4\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_1580\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_1570\n"
    "adds r0, r1, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1570:\n"
    "ldr r0, [r7, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r7, #4]\n"
    "b .Lgame_map_after_animation_reset_1650\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_1578: .word 0x00000147\n"
    ".Lgame_map_after_animation_reset_157c: .word 0x060047A0\n"
    ".Lgame_map_after_animation_reset_1580:\n"
    "str r1, [sp, #0x1c0]\n"
    "movs r0, #1\n"
    "add r1, sp, #0xbc\n"
    "str r0, [r1]\n"
    "ldr r3, [r7]\n"
    "ldr r5, [sp, #0x1c0]\n"
    "subs r0, r5, r3\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xb8\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "mov sl, r1\n"
    "cmp r4, r2\n"
    "bhs .Lgame_map_after_animation_reset_159e\n"
    "mov r0, sl\n"
    ".Lgame_map_after_animation_reset_159e:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_15be\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_15ba\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_15ba:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_15c2\n"
    ".Lgame_map_after_animation_reset_15be:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lgame_map_after_animation_reset_15c2:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "adds r3, r5, #0\n"
    "ldr r6, [sp, #0x1c0]\n"
    "cmp r2, r6\n"
    "beq .Lgame_map_after_animation_reset_15ea\n"
    ".Lgame_map_after_animation_reset_15d0:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_15e0\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_15e0:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x1c0]\n"
    "cmp r2, r0\n"
    "bne .Lgame_map_after_animation_reset_15d0\n"
    ".Lgame_map_after_animation_reset_15ea:\n"
    "adds r5, r3, #0\n"
    "mov r2, sl\n"
    "ldr r1, [r2]\n"
    "cmp r1, #1\n"
    "bne .Lgame_map_after_animation_reset_1608\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_1604\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r3, r4, r6}\n"
    "stm r0!, {r3, r4, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1604:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_162a\n"
    ".Lgame_map_after_animation_reset_1608:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1628\n"
    ".Lgame_map_after_animation_reset_1610:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_1620\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1620:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_1610\n"
    ".Lgame_map_after_animation_reset_1628:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_162a:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_163a\n"
    ".Lgame_map_after_animation_reset_1634:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_1634\n"
    ".Lgame_map_after_animation_reset_163a:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1644\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_1644:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1bc]\n"
    "str r1, [r7]\n"
    "str r5, [r7, #4]\n"
    "str r0, [r7, #0xc]\n"
    ".Lgame_map_after_animation_reset_1650:\n"
    "ldr r0, [sp, #0x198]\n"
    "bl HasKitchenRollingPin__C9FarmHouse\n"
    "lsls r0, r0, #0x18\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_165e\n"
    "b .Lgame_map_after_animation_reset_17a8\n"
    ".Lgame_map_after_animation_reset_165e:\n"
    "ldr r5, [sp]\n"
    "add r4, sp, #0xc0\n"
    "adds r0, r4, #0\n"
    "ldr r3, [r5, #0xc]\n"
    "mov r1, sp\n"
    "ldr r2, .Lgame_map_after_animation_reset_16d0\n"
    "bl _call_via_r3\n"
    "ldr r0, [r4]\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x50\n"
    "ldr r3, [r5, #0x10]\n"
    "mov r1, sp\n"
    "bl _call_via_r3\n"
    "add r4, sp, #0x50\n"
    "adds r0, r4, #0\n"
    "adds r1, r4, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "add r1, sp, #0x30\n"
    "adds r0, r4, #0\n"
    "ldm r0!, {r2, r3, r5}\n"
    "stm r1!, {r2, r3, r5}\n"
    "ldm r0!, {r2, r3, r6}\n"
    "stm r1!, {r2, r3, r6}\n"
    "ldm r0!, {r5, r6}\n"
    "stm r1!, {r5, r6}\n"
    "ldr r0, [sp, #0x38]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_16a6\n"
    "mov r0, sp\n"
    "ldrh r3, [r0, #0x3c]\n"
    ".Lgame_map_after_animation_reset_16a6:\n"
    "adds r0, r4, #0\n"
    "ldr r2, .Lgame_map_after_animation_reset_16d4\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sb, r4\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_16d8\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_16c8\n"
    "adds r0, r1, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_16c8:\n"
    "ldr r0, [r7, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r7, #4]\n"
    "b .Lgame_map_after_animation_reset_17a8\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_16d0: .word 0x00000139\n"
    ".Lgame_map_after_animation_reset_16d4: .word 0x06004820\n"
    ".Lgame_map_after_animation_reset_16d8:\n"
    "str r1, [sp, #0x1c0]\n"
    "movs r0, #1\n"
    "add r1, sp, #0xcc\n"
    "str r0, [r1]\n"
    "ldr r3, [r7]\n"
    "ldr r5, [sp, #0x1c0]\n"
    "subs r0, r5, r3\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xc8\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "mov sl, r1\n"
    "cmp r4, r2\n"
    "bhs .Lgame_map_after_animation_reset_16f6\n"
    "mov r0, sl\n"
    ".Lgame_map_after_animation_reset_16f6:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_1716\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_1712\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_1712:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_171a\n"
    ".Lgame_map_after_animation_reset_1716:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lgame_map_after_animation_reset_171a:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "adds r3, r5, #0\n"
    "ldr r6, [sp, #0x1c0]\n"
    "cmp r2, r6\n"
    "beq .Lgame_map_after_animation_reset_1742\n"
    ".Lgame_map_after_animation_reset_1728:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1738\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1738:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x1c0]\n"
    "cmp r2, r0\n"
    "bne .Lgame_map_after_animation_reset_1728\n"
    ".Lgame_map_after_animation_reset_1742:\n"
    "adds r5, r3, #0\n"
    "mov r2, sl\n"
    "ldr r1, [r2]\n"
    "cmp r1, #1\n"
    "bne .Lgame_map_after_animation_reset_1760\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_175c\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r3, r4, r6}\n"
    "stm r0!, {r3, r4, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_175c:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_1782\n"
    ".Lgame_map_after_animation_reset_1760:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1780\n"
    ".Lgame_map_after_animation_reset_1768:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_1778\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1778:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_1768\n"
    ".Lgame_map_after_animation_reset_1780:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_1782:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_1792\n"
    ".Lgame_map_after_animation_reset_178c:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_178c\n"
    ".Lgame_map_after_animation_reset_1792:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_179c\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_179c:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1bc]\n"
    "str r1, [r7]\n"
    "str r5, [r7, #4]\n"
    "str r0, [r7, #0xc]\n"
    ".Lgame_map_after_animation_reset_17a8:\n"
    "ldr r0, [sp, #0x198]\n"
    "bl HasKitchenMixer__C9FarmHouse\n"
    "lsls r0, r0, #0x18\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_17b6\n"
    "b .Lgame_map_after_animation_reset_18fc\n"
    ".Lgame_map_after_animation_reset_17b6:\n"
    "ldr r5, [sp]\n"
    "add r4, sp, #0xd0\n"
    "adds r0, r4, #0\n"
    "ldr r3, [r5, #0xc]\n"
    "mov r1, sp\n"
    "movs r2, #0x40\n"
    "bl _call_via_r3\n"
    "ldr r0, [r4]\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x50\n"
    "ldr r3, [r5, #0x10]\n"
    "mov r1, sp\n"
    "bl _call_via_r3\n"
    "add r4, sp, #0x50\n"
    "adds r0, r4, #0\n"
    "adds r1, r4, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "add r1, sp, #0x30\n"
    "adds r0, r4, #0\n"
    "ldm r0!, {r2, r3, r5}\n"
    "stm r1!, {r2, r3, r5}\n"
    "ldm r0!, {r2, r3, r6}\n"
    "stm r1!, {r2, r3, r6}\n"
    "ldm r0!, {r5, r6}\n"
    "stm r1!, {r5, r6}\n"
    "ldr r0, [sp, #0x38]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_17fe\n"
    "mov r0, sp\n"
    "ldrh r3, [r0, #0x3c]\n"
    ".Lgame_map_after_animation_reset_17fe:\n"
    "adds r0, r4, #0\n"
    "ldr r2, .Lgame_map_after_animation_reset_1828\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sb, r4\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_182c\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_1820\n"
    "adds r0, r1, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1820:\n"
    "ldr r0, [r7, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r7, #4]\n"
    "b .Lgame_map_after_animation_reset_18fc\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_1828: .word 0x060048A0\n"
    ".Lgame_map_after_animation_reset_182c:\n"
    "str r1, [sp, #0x1c0]\n"
    "movs r0, #1\n"
    "add r1, sp, #0xdc\n"
    "str r0, [r1]\n"
    "ldr r3, [r7]\n"
    "ldr r5, [sp, #0x1c0]\n"
    "subs r0, r5, r3\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xd8\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "mov sl, r1\n"
    "cmp r4, r2\n"
    "bhs .Lgame_map_after_animation_reset_184a\n"
    "mov r0, sl\n"
    ".Lgame_map_after_animation_reset_184a:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_186a\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_1866\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_1866:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_186e\n"
    ".Lgame_map_after_animation_reset_186a:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lgame_map_after_animation_reset_186e:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "adds r3, r5, #0\n"
    "ldr r6, [sp, #0x1c0]\n"
    "cmp r2, r6\n"
    "beq .Lgame_map_after_animation_reset_1896\n"
    ".Lgame_map_after_animation_reset_187c:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_188c\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_188c:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x1c0]\n"
    "cmp r2, r0\n"
    "bne .Lgame_map_after_animation_reset_187c\n"
    ".Lgame_map_after_animation_reset_1896:\n"
    "adds r5, r3, #0\n"
    "mov r2, sl\n"
    "ldr r1, [r2]\n"
    "cmp r1, #1\n"
    "bne .Lgame_map_after_animation_reset_18b4\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_18b0\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r3, r4, r6}\n"
    "stm r0!, {r3, r4, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_18b0:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_18d6\n"
    ".Lgame_map_after_animation_reset_18b4:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_18d4\n"
    ".Lgame_map_after_animation_reset_18bc:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_18cc\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_18cc:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_18bc\n"
    ".Lgame_map_after_animation_reset_18d4:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_18d6:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_18e6\n"
    ".Lgame_map_after_animation_reset_18e0:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_18e0\n"
    ".Lgame_map_after_animation_reset_18e6:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_18f0\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_18f0:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1bc]\n"
    "str r1, [r7]\n"
    "str r5, [r7, #4]\n"
    "str r0, [r7, #0xc]\n"
    ".Lgame_map_after_animation_reset_18fc:\n"
    "ldr r0, [sp, #0x198]\n"
    "bl HasKitchenSeasoningSet__C9FarmHouse\n"
    "lsls r0, r0, #0x18\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_190c\n"
    "bl .Lgame_map_after_animation_reset_2bc4\n"
    ".Lgame_map_after_animation_reset_190c:\n"
    "ldr r5, [sp]\n"
    "add r4, sp, #0xe0\n"
    "adds r0, r4, #0\n"
    "ldr r3, [r5, #0xc]\n"
    "mov r1, sp\n"
    "movs r2, #0xc8\n"
    "lsls r2, r2, #1\n"
    "bl _call_via_r3\n"
    "ldr r0, [r4]\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x50\n"
    "ldr r3, [r5, #0x10]\n"
    "mov r1, sp\n"
    "bl _call_via_r3\n"
    "add r4, sp, #0x50\n"
    "adds r0, r4, #0\n"
    "adds r1, r4, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "add r1, sp, #0x30\n"
    "adds r0, r4, #0\n"
    "ldm r0!, {r2, r3, r5}\n"
    "stm r1!, {r2, r3, r5}\n"
    "ldm r0!, {r2, r3, r6}\n"
    "stm r1!, {r2, r3, r6}\n"
    "ldm r0!, {r5, r6}\n"
    "stm r1!, {r5, r6}\n"
    "ldr r0, [sp, #0x38]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_1956\n"
    "mov r0, sp\n"
    "ldrh r3, [r0, #0x3c]\n"
    ".Lgame_map_after_animation_reset_1956:\n"
    "adds r0, r4, #0\n"
    "ldr r2, .Lgame_map_after_animation_reset_19ac\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sb, r4\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_196c\n"
    "bl .Lgame_map_after_animation_reset_2ac2\n"
    ".Lgame_map_after_animation_reset_196c:\n"
    "str r1, [sp, #0x1c0]\n"
    "movs r0, #1\n"
    "add r1, sp, #0xec\n"
    "str r0, [r1]\n"
    "ldr r3, [r7]\n"
    "ldr r5, [sp, #0x1c0]\n"
    "subs r0, r5, r3\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xe8\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "mov sl, r1\n"
    "cmp r4, r2\n"
    "bhs .Lgame_map_after_animation_reset_198a\n"
    "mov r0, sl\n"
    ".Lgame_map_after_animation_reset_198a:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_19b0\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_19a6\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_19a6:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_19b4\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_19ac: .word 0x06004920\n"
    ".Lgame_map_after_animation_reset_19b0:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lgame_map_after_animation_reset_19b4:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "adds r3, r5, #0\n"
    "ldr r6, [sp, #0x1c0]\n"
    "cmp r2, r6\n"
    "beq .Lgame_map_after_animation_reset_19dc\n"
    ".Lgame_map_after_animation_reset_19c2:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_19d2\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_19d2:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x1c0]\n"
    "cmp r2, r0\n"
    "bne .Lgame_map_after_animation_reset_19c2\n"
    ".Lgame_map_after_animation_reset_19dc:\n"
    "adds r5, r3, #0\n"
    "mov r2, sl\n"
    "ldr r1, [r2]\n"
    "cmp r1, #1\n"
    "bne .Lgame_map_after_animation_reset_19fa\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_19f6\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r3, r4, r6}\n"
    "stm r0!, {r3, r4, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_19f6:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_1a1c\n"
    ".Lgame_map_after_animation_reset_19fa:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1a1a\n"
    ".Lgame_map_after_animation_reset_1a02:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_1a12\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1a12:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_1a02\n"
    ".Lgame_map_after_animation_reset_1a1a:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_1a1c:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "bne .Lgame_map_after_animation_reset_1a2a\n"
    "bl .Lgame_map_after_animation_reset_2b9a\n"
    ".Lgame_map_after_animation_reset_1a2a:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_1a2a\n"
    "bl .Lgame_map_after_animation_reset_2b9a\n"
    ".Lgame_map_after_animation_reset_1a34:\n"
    "ldr r1, .Lgame_map_after_animation_reset_1a74\n"
    "add r0, sp, #0x30\n"
    "ldr r2, .Lgame_map_after_animation_reset_1a78\n"
    "movs r3, #0xe6\n"
    "lsls r3, r3, #4\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "add r2, sp, #0x30\n"
    "mov sb, r2\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_1a7c\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_1a5e\n"
    "adds r0, r1, #0\n"
    "add r1, sp, #0x30\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1a5e:\n"
    "ldr r0, [r7, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r7, #4]\n"
    "ldr r0, [sp, #0x190]\n"
    "adds r0, #0x94\n"
    "str r0, [sp, #0x1b0]\n"
    "ldr r1, [sp, #0x190]\n"
    "adds r1, #0x9c\n"
    "str r1, [sp, #0x1b4]\n"
    "b .Lgame_map_after_animation_reset_1b5a\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_1a74: .word gFarmNonWinterFieldBaseTiles\n"
    ".Lgame_map_after_animation_reset_1a78: .word 0x06005FC0\n"
    ".Lgame_map_after_animation_reset_1a7c:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "add r1, sp, #0xf4\n"
    "str r0, [r1]\n"
    "ldr r3, [r7]\n"
    "mov r2, r8\n"
    "subs r0, r2, r3\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xf0\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
    "bhs .Lgame_map_after_animation_reset_1a98\n"
    "adds r0, r1, #0\n"
    ".Lgame_map_after_animation_reset_1a98:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_1ab8\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sl, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_1ab4\n"
    "mov r0, sl\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_1ab4:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_1abc\n"
    ".Lgame_map_after_animation_reset_1ab8:\n"
    "movs r0, #0\n"
    "mov sl, r0\n"
    ".Lgame_map_after_animation_reset_1abc:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "mov ip, r5\n"
    "ldr r3, [sp, #0x190]\n"
    "adds r3, #0x94\n"
    "str r3, [sp, #0x1b0]\n"
    "ldr r4, [sp, #0x190]\n"
    "adds r4, #0x9c\n"
    "str r4, [sp, #0x1b4]\n"
    "cmp r2, r8\n"
    "beq .Lgame_map_after_animation_reset_1af0\n"
    ".Lgame_map_after_animation_reset_1ad4:\n"
    "mov r5, ip\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_1ae6\n"
    "mov r0, ip\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1ae6:\n"
    "adds r2, #0x10\n"
    "movs r0, #0x10\n"
    "add ip, r0\n"
    "cmp r2, r8\n"
    "bne .Lgame_map_after_animation_reset_1ad4\n"
    ".Lgame_map_after_animation_reset_1af0:\n"
    "mov r5, ip\n"
    "ldr r1, [sp, #0xf4]\n"
    "cmp r1, #1\n"
    "bne .Lgame_map_after_animation_reset_1b0c\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_1b08\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1b08:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_1b34\n"
    ".Lgame_map_after_animation_reset_1b0c:\n"
    "mov r8, r1\n"
    "adds r2, r5, #0\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_1b32\n"
    ".Lgame_map_after_animation_reset_1b14:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_1b24\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1b24:\n"
    "movs r5, #1\n"
    "rsbs r5, r5, #0\n"
    "add r8, r5\n"
    "adds r2, #0x10\n"
    "mov r0, r8\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_1b14\n"
    ".Lgame_map_after_animation_reset_1b32:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_1b34:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_1b44\n"
    ".Lgame_map_after_animation_reset_1b3e:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_1b3e\n"
    ".Lgame_map_after_animation_reset_1b44:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1b4e\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_1b4e:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, sl\n"
    "ldr r1, [sp, #0x1bc]\n"
    "str r1, [r7]\n"
    "str r5, [r7, #4]\n"
    "str r0, [r7, #0xc]\n"
    ".Lgame_map_after_animation_reset_1b5a:\n"
    "cmp r6, #1\n"
    "bne .Lgame_map_after_animation_reset_1b60\n"
    "b .Lgame_map_after_animation_reset_1c5e\n"
    ".Lgame_map_after_animation_reset_1b60:\n"
    "cmp r6, #1\n"
    "bgt .Lgame_map_after_animation_reset_1b6a\n"
    "cmp r6, #0\n"
    "beq .Lgame_map_after_animation_reset_1b72\n"
    "b .Lgame_map_after_animation_reset_1e68\n"
    ".Lgame_map_after_animation_reset_1b6a:\n"
    "cmp r6, #2\n"
    "bne .Lgame_map_after_animation_reset_1b70\n"
    "b .Lgame_map_after_animation_reset_1d5e\n"
    ".Lgame_map_after_animation_reset_1b70:\n"
    "b .Lgame_map_after_animation_reset_1e68\n"
    ".Lgame_map_after_animation_reset_1b72:\n"
    "ldr r1, .Lgame_map_after_animation_reset_1b9c\n"
    "add r0, sp, #0x30\n"
    "ldr r2, .Lgame_map_after_animation_reset_1ba0\n"
    "movs r3, #0x8f\n"
    "lsls r3, r3, #5\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "add r2, sp, #0x30\n"
    "mov sb, r2\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_1ba4\n"
    "cmp r1, #0\n"
    "bne .Lgame_map_after_animation_reset_1b92\n"
    "b .Lgame_map_after_animation_reset_1d88\n"
    ".Lgame_map_after_animation_reset_1b92:\n"
    "adds r0, r1, #0\n"
    "add r1, sp, #0x30\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "b .Lgame_map_after_animation_reset_1d84\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_1b9c: .word gFarmSpringFieldDetailTiles\n"
    ".Lgame_map_after_animation_reset_1ba0: .word 0x06006E20\n"
    ".Lgame_map_after_animation_reset_1ba4:\n"
    "str r1, [sp, #0x1c0]\n"
    "movs r0, #1\n"
    "add r1, sp, #0xfc\n"
    "str r0, [r1]\n"
    "ldr r3, [r7]\n"
    "ldr r6, [sp, #0x1c0]\n"
    "subs r0, r6, r3\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xf8\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "mov sl, r1\n"
    "cmp r4, r2\n"
    "bhs .Lgame_map_after_animation_reset_1bc2\n"
    "mov r0, sl\n"
    ".Lgame_map_after_animation_reset_1bc2:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_1be2\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_1bde\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_1bde:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_1be6\n"
    ".Lgame_map_after_animation_reset_1be2:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lgame_map_after_animation_reset_1be6:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "adds r3, r5, #0\n"
    "b .Lgame_map_after_animation_reset_1c04\n"
    ".Lgame_map_after_animation_reset_1bf0:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1c00\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1c00:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    ".Lgame_map_after_animation_reset_1c04:\n"
    "ldr r0, [sp, #0x1c0]\n"
    "cmp r2, r0\n"
    "bne .Lgame_map_after_animation_reset_1bf0\n"
    "adds r5, r3, #0\n"
    "mov r2, sl\n"
    "ldr r1, [r2]\n"
    "cmp r1, #1\n"
    "bne .Lgame_map_after_animation_reset_1c28\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_1c24\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r3, r4, r6}\n"
    "stm r0!, {r3, r4, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1c24:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_1c4a\n"
    ".Lgame_map_after_animation_reset_1c28:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1c48\n"
    ".Lgame_map_after_animation_reset_1c30:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_1c40\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1c40:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_1c30\n"
    ".Lgame_map_after_animation_reset_1c48:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_1c4a:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "bne .Lgame_map_after_animation_reset_1c56\n"
    "b .Lgame_map_after_animation_reset_1e52\n"
    ".Lgame_map_after_animation_reset_1c56:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_1c56\n"
    "b .Lgame_map_after_animation_reset_1e52\n"
    ".Lgame_map_after_animation_reset_1c5e:\n"
    "ldr r1, .Lgame_map_after_animation_reset_1c88\n"
    "add r0, sp, #0x30\n"
    "ldr r2, .Lgame_map_after_animation_reset_1c8c\n"
    "movs r3, #0x8f\n"
    "lsls r3, r3, #5\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "add r2, sp, #0x30\n"
    "mov sb, r2\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_1c90\n"
    "cmp r1, #0\n"
    "bne .Lgame_map_after_animation_reset_1c7e\n"
    "b .Lgame_map_after_animation_reset_1d88\n"
    ".Lgame_map_after_animation_reset_1c7e:\n"
    "adds r0, r1, #0\n"
    "add r1, sp, #0x30\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "b .Lgame_map_after_animation_reset_1d84\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_1c88: .word gFarmSummerFieldDetailTiles\n"
    ".Lgame_map_after_animation_reset_1c8c: .word 0x06006E20\n"
    ".Lgame_map_after_animation_reset_1c90:\n"
    "mov r8, r1\n"
    "add r1, sp, #0x104\n"
    "str r6, [r1]\n"
    "ldr r2, [r7]\n"
    "mov r6, r8\n"
    "subs r0, r6, r2\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x100\n"
    "str r4, [r0]\n"
    "adds r5, r1, #0\n"
    "ldr r0, [r1]\n"
    "add r1, sp, #0x100\n"
    "adds r3, r2, #0\n"
    "cmp r4, r0\n"
    "bhs .Lgame_map_after_animation_reset_1cb0\n"
    "adds r1, r5, #0\n"
    ".Lgame_map_after_animation_reset_1cb0:\n"
    "ldr r0, [r1]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_1cd0\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "str r4, [sp, #0x1bc]\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_1ccc\n"
    "adds r0, r4, #0\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_1ccc:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_1cd6\n"
    ".Lgame_map_after_animation_reset_1cd0:\n"
    "movs r0, #0\n"
    "movs r1, #0\n"
    "str r1, [sp, #0x1bc]\n"
    ".Lgame_map_after_animation_reset_1cd6:\n"
    "adds r5, r0, #0\n"
    "mov sl, r5\n"
    "adds r2, r3, #0\n"
    "mov r3, sl\n"
    "cmp r2, r8\n"
    "beq .Lgame_map_after_animation_reset_1cfa\n"
    ".Lgame_map_after_animation_reset_1ce2:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1cf2\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1cf2:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, r8\n"
    "bne .Lgame_map_after_animation_reset_1ce2\n"
    ".Lgame_map_after_animation_reset_1cfa:\n"
    "adds r5, r3, #0\n"
    "add r0, sp, #0x104\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_1d18\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_1d14\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1d14:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_1d3a\n"
    ".Lgame_map_after_animation_reset_1d18:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1d38\n"
    ".Lgame_map_after_animation_reset_1d20:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_1d30\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1d30:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_1d20\n"
    ".Lgame_map_after_animation_reset_1d38:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_1d3a:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_1d4a\n"
    ".Lgame_map_after_animation_reset_1d44:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_1d44\n"
    ".Lgame_map_after_animation_reset_1d4a:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1d54\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_1d54:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, sl\n"
    "mov r6, sl\n"
    "str r6, [r7]\n"
    "b .Lgame_map_after_animation_reset_1e64\n"
    ".Lgame_map_after_animation_reset_1d5e:\n"
    "ldr r1, .Lgame_map_after_animation_reset_1d90\n"
    "add r0, sp, #0x30\n"
    "ldr r2, .Lgame_map_after_animation_reset_1d94\n"
    "movs r3, #0x8f\n"
    "lsls r3, r3, #5\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "add r0, sp, #0x30\n"
    "mov sb, r0\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_1d98\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_1d88\n"
    "adds r0, r1, #0\n"
    "add r1, sp, #0x30\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    ".Lgame_map_after_animation_reset_1d84:\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1d88:\n"
    "ldr r0, [r7, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r7, #4]\n"
    "b .Lgame_map_after_animation_reset_1e68\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_1d90: .word gFarmFallFieldDetailTiles\n"
    ".Lgame_map_after_animation_reset_1d94: .word 0x06006E20\n"
    ".Lgame_map_after_animation_reset_1d98:\n"
    "mov sl, r1\n"
    "movs r0, #1\n"
    "add r1, sp, #0x10c\n"
    "str r0, [r1]\n"
    "ldr r2, [r7]\n"
    "mov r5, sl\n"
    "subs r0, r5, r2\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x108\n"
    "str r4, [r0]\n"
    "adds r5, r1, #0\n"
    "ldr r0, [r1]\n"
    "add r1, sp, #0x108\n"
    "adds r3, r2, #0\n"
    "cmp r4, r0\n"
    "bhs .Lgame_map_after_animation_reset_1dba\n"
    "adds r1, r5, #0\n"
    ".Lgame_map_after_animation_reset_1dba:\n"
    "ldr r0, [r1]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_1dda\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_1dd6\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_1dd6:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_1dde\n"
    ".Lgame_map_after_animation_reset_1dda:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lgame_map_after_animation_reset_1dde:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "adds r3, r5, #0\n"
    "cmp r2, sl\n"
    "beq .Lgame_map_after_animation_reset_1e02\n"
    ".Lgame_map_after_animation_reset_1dea:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1dfa\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1dfa:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, sl\n"
    "bne .Lgame_map_after_animation_reset_1dea\n"
    ".Lgame_map_after_animation_reset_1e02:\n"
    "adds r5, r3, #0\n"
    "add r0, sp, #0x10c\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_1e20\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_1e1c\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r6}\n"
    "stm r0!, {r2, r3, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1e1c:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_1e42\n"
    ".Lgame_map_after_animation_reset_1e20:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1e40\n"
    ".Lgame_map_after_animation_reset_1e28:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_1e38\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_1e38:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_1e28\n"
    ".Lgame_map_after_animation_reset_1e40:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_1e42:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_1e52\n"
    ".Lgame_map_after_animation_reset_1e4c:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_1e4c\n"
    ".Lgame_map_after_animation_reset_1e52:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_1e5c\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_1e5c:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1bc]\n"
    "str r1, [r7]\n"
    ".Lgame_map_after_animation_reset_1e64:\n"
    "str r5, [r7, #4]\n"
    "str r0, [r7, #0xc]\n"
    ".Lgame_map_after_animation_reset_1e68:\n"
    "ldr r1, .Lgame_map_after_animation_reset_1fc4\n"
    "ldr r0, [sp, #0x190]\n"
    "movs r2, #0\n"
    "adds r3, r7, #0\n"
    "bl QueueMapTilePatch\n"
    "ldr r4, .Lgame_map_after_animation_reset_1fc8\n"
    "ldr r2, [sp, #0x1b0]\n"
    "ldr r0, [r2]\n"
    "movs r5, #0xfa\n"
    "lsls r5, r5, #1\n"
    "adds r0, r0, r5\n"
    "bl GetMailboxStyle__C9FarmHouse\n"
    "adds r2, r0, #0\n"
    "ldr r0, [sp, #0x190]\n"
    "adds r1, r4, #0\n"
    "adds r3, r7, #0\n"
    "bl QueueMapTilePatch\n"
    "movs r3, #6\n"
    "mov sb, r3\n"
    "add r6, sp, #0x30\n"
    "ldr r4, [sp, #0x1b0]\n"
    "mov sl, r4\n"
    ".Lgame_map_after_animation_reset_1e9a:\n"
    "movs r5, #0x22\n"
    "mov r8, r5\n"
    "mov r0, sb\n"
    "adds r0, #1\n"
    "str r0, [sp, #0x1a4]\n"
    ".Lgame_map_after_animation_reset_1ea4:\n"
    "adds r0, r6, #0\n"
    "ldr r1, .Lgame_map_after_animation_reset_1fcc\n"
    "movs r2, #3\n"
    "bl memcpy\n"
    "ldr r1, [sp, #0x190]\n"
    "ldr r0, [r1, #4]\n"
    "bl GetMapData\n"
    "ldrh r0, [r0, #0x20]\n"
    "mov r4, sb\n"
    "muls r4, r0, r4\n"
    "add r4, r8\n"
    "lsls r4, r4, #1\n"
    "ldr r2, [sp, #0x190]\n"
    "ldr r0, [r2, #0x14]\n"
    "adds r5, r0, r4\n"
    "mov r3, sl\n"
    "ldr r0, [r3]\n"
    "movs r1, #0xfa\n"
    "lsls r1, r1, #1\n"
    "adds r0, r0, r1\n"
    "bl GetMailboxStyle__C9FarmHouse\n"
    "adds r0, r6, r0\n"
    "ldrb r1, [r0]\n"
    "lsls r1, r1, #4\n"
    "ldrb r2, [r5, #1]\n"
    "movs r0, #0xf\n"
    "ands r0, r2\n"
    "orrs r0, r1\n"
    "strb r0, [r5, #1]\n"
    "ldr r2, [sp, #0x190]\n"
    "ldr r0, [r2, #0x18]\n"
    "adds r5, r0, r4\n"
    "mov r3, sl\n"
    "ldr r0, [r3]\n"
    "movs r4, #0xfa\n"
    "lsls r4, r4, #1\n"
    "adds r0, r0, r4\n"
    "bl GetMailboxStyle__C9FarmHouse\n"
    "adds r0, r6, r0\n"
    "ldrb r1, [r0]\n"
    "lsls r1, r1, #4\n"
    "ldrb r2, [r5, #1]\n"
    "movs r0, #0xf\n"
    "ands r0, r2\n"
    "orrs r0, r1\n"
    "strb r0, [r5, #1]\n"
    "movs r5, #1\n"
    "add r8, r5\n"
    "mov r0, r8\n"
    "cmp r0, #0x23\n"
    "bls .Lgame_map_after_animation_reset_1ea4\n"
    "ldr r1, [sp, #0x1a4]\n"
    "mov sb, r1\n"
    "cmp r1, #8\n"
    "bls .Lgame_map_after_animation_reset_1e9a\n"
    "ldr r4, .Lgame_map_after_animation_reset_1fd0\n"
    "ldr r2, [sp, #0x1b0]\n"
    "ldr r0, [r2]\n"
    "movs r5, #0xfa\n"
    "lsls r5, r5, #1\n"
    "adds r0, r0, r5\n"
    "bl GetDoghouseStyle__C9FarmHouse\n"
    "adds r2, r0, #0\n"
    "ldr r0, [sp, #0x190]\n"
    "adds r1, r4, #0\n"
    "adds r3, r7, #0\n"
    "bl QueueMapTilePatch\n"
    "movs r3, #7\n"
    "mov sb, r3\n"
    "add r6, sp, #0x30\n"
    "ldr r4, [sp, #0x1b0]\n"
    "mov sl, r4\n"
    ".Lgame_map_after_animation_reset_1f40:\n"
    "movs r5, #0x31\n"
    "mov r8, r5\n"
    "mov r0, sb\n"
    "adds r0, #1\n"
    "str r0, [sp, #0x1a8]\n"
    ".Lgame_map_after_animation_reset_1f4a:\n"
    "adds r0, r6, #0\n"
    "ldr r1, .Lgame_map_after_animation_reset_1fd4\n"
    "movs r2, #3\n"
    "bl memcpy\n"
    "ldr r1, [sp, #0x190]\n"
    "ldr r0, [r1, #4]\n"
    "bl GetMapData\n"
    "ldrh r0, [r0, #0x20]\n"
    "mov r4, sb\n"
    "muls r4, r0, r4\n"
    "add r4, r8\n"
    "lsls r4, r4, #1\n"
    "ldr r2, [sp, #0x190]\n"
    "ldr r0, [r2, #0x14]\n"
    "adds r5, r0, r4\n"
    "mov r3, sl\n"
    "ldr r0, [r3]\n"
    "movs r1, #0xfa\n"
    "lsls r1, r1, #1\n"
    "adds r0, r0, r1\n"
    "bl GetDoghouseStyle__C9FarmHouse\n"
    "adds r0, r6, r0\n"
    "ldrb r1, [r0]\n"
    "lsls r1, r1, #4\n"
    "ldrb r2, [r5, #1]\n"
    "movs r0, #0xf\n"
    "ands r0, r2\n"
    "orrs r0, r1\n"
    "strb r0, [r5, #1]\n"
    "ldr r2, [sp, #0x190]\n"
    "ldr r0, [r2, #0x18]\n"
    "adds r5, r0, r4\n"
    "mov r3, sl\n"
    "ldr r0, [r3]\n"
    "movs r4, #0xfa\n"
    "lsls r4, r4, #1\n"
    "adds r0, r0, r4\n"
    "bl GetDoghouseStyle__C9FarmHouse\n"
    "adds r0, r6, r0\n"
    "ldrb r1, [r0]\n"
    "lsls r1, r1, #4\n"
    "ldrb r2, [r5, #1]\n"
    "movs r0, #0xf\n"
    "ands r0, r2\n"
    "orrs r0, r1\n"
    "strb r0, [r5, #1]\n"
    "movs r5, #1\n"
    "add r8, r5\n"
    "mov r0, r8\n"
    "cmp r0, #0x33\n"
    "bls .Lgame_map_after_animation_reset_1f4a\n"
    "ldr r1, [sp, #0x1a8]\n"
    "mov sb, r1\n"
    "cmp r1, #0xa\n"
    "bls .Lgame_map_after_animation_reset_1f40\n"
    "ldr r4, .Lgame_map_after_animation_reset_1fd8\n"
    "b .Lgame_map_after_animation_reset_225a\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_1fc4: .word gFarmShipmentBoxDepositTilePatch\n"
    ".Lgame_map_after_animation_reset_1fc8: .word gFarmMailboxStyleTilePatch\n"
    ".Lgame_map_after_animation_reset_1fcc: .word gFarmMailboxStylePaletteBanks\n"
    ".Lgame_map_after_animation_reset_1fd0: .word gFarmDoghouseStyleTilePatch\n"
    ".Lgame_map_after_animation_reset_1fd4: .word gFarmDoghouseStylePaletteBanks\n"
    ".Lgame_map_after_animation_reset_1fd8: .word gFarmHouseWindowStyleTilePatch\n"
    ".Lgame_map_after_animation_reset_1fdc:\n"
    "ldr r1, .Lgame_map_after_animation_reset_201c\n"
    "add r0, sp, #0x30\n"
    "ldr r2, .Lgame_map_after_animation_reset_2020\n"
    "movs r3, #0xe6\n"
    "lsls r3, r3, #4\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "add r4, sp, #0x30\n"
    "mov r8, r4\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_2024\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_2006\n"
    "adds r0, r1, #0\n"
    "add r1, sp, #0x30\n"
    "ldm r1!, {r2, r5, r6}\n"
    "stm r0!, {r2, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2006:\n"
    "ldr r0, [r7, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r7, #4]\n"
    "ldr r3, [sp, #0x190]\n"
    "adds r3, #0x94\n"
    "str r3, [sp, #0x1b0]\n"
    "ldr r4, [sp, #0x190]\n"
    "adds r4, #0x9c\n"
    "str r4, [sp, #0x1b4]\n"
    "b .Lgame_map_after_animation_reset_2100\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_201c: .word gFarmWinterFieldBaseTiles\n"
    ".Lgame_map_after_animation_reset_2020: .word 0x06005FC0\n"
    ".Lgame_map_after_animation_reset_2024:\n"
    "mov sl, r1\n"
    "movs r0, #1\n"
    "add r1, sp, #0x114\n"
    "str r0, [r1]\n"
    "ldr r2, [r7]\n"
    "mov r5, sl\n"
    "subs r0, r5, r2\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x110\n"
    "str r4, [r0]\n"
    "adds r5, r1, #0\n"
    "ldr r0, [r1]\n"
    "add r1, sp, #0x110\n"
    "adds r3, r2, #0\n"
    "cmp r4, r0\n"
    "bhs .Lgame_map_after_animation_reset_2046\n"
    "adds r1, r5, #0\n"
    ".Lgame_map_after_animation_reset_2046:\n"
    "ldr r0, [r1]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2066\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_2062\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_2062:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_206a\n"
    ".Lgame_map_after_animation_reset_2066:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lgame_map_after_animation_reset_206a:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "adds r3, r5, #0\n"
    "ldr r6, [sp, #0x190]\n"
    "adds r6, #0x94\n"
    "str r6, [sp, #0x1b0]\n"
    "ldr r0, [sp, #0x190]\n"
    "adds r0, #0x9c\n"
    "str r0, [sp, #0x1b4]\n"
    "cmp r2, sl\n"
    "beq .Lgame_map_after_animation_reset_209a\n"
    ".Lgame_map_after_animation_reset_2082:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_2092\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2092:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, sl\n"
    "bne .Lgame_map_after_animation_reset_2082\n"
    ".Lgame_map_after_animation_reset_209a:\n"
    "adds r5, r3, #0\n"
    "add r0, sp, #0x114\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_20b8\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_20b4\n"
    "adds r0, r5, #0\n"
    "mov r1, r8\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_20b4:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_20da\n"
    ".Lgame_map_after_animation_reset_20b8:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_20d8\n"
    ".Lgame_map_after_animation_reset_20c0:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_20d0\n"
    "adds r0, r2, #0\n"
    "mov r1, r8\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_20d0:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_20c0\n"
    ".Lgame_map_after_animation_reset_20d8:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_20da:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_20ea\n"
    ".Lgame_map_after_animation_reset_20e4:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_20e4\n"
    ".Lgame_map_after_animation_reset_20ea:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_20f4\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_20f4:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, sb\n"
    "ldr r6, [sp, #0x1bc]\n"
    "str r6, [r7]\n"
    "str r5, [r7, #4]\n"
    "str r0, [r7, #0xc]\n"
    ".Lgame_map_after_animation_reset_2100:\n"
    "ldr r1, .Lgame_map_after_animation_reset_2278\n"
    "ldr r0, [sp, #0x190]\n"
    "movs r2, #0\n"
    "adds r3, r7, #0\n"
    "bl QueueMapTilePatch\n"
    "ldr r4, .Lgame_map_after_animation_reset_227c\n"
    "ldr r1, [sp, #0x1b0]\n"
    "ldr r0, [r1]\n"
    "movs r5, #0xfa\n"
    "lsls r5, r5, #1\n"
    "adds r0, r0, r5\n"
    "bl GetMailboxStyle__C9FarmHouse\n"
    "adds r2, r0, #0\n"
    "ldr r0, [sp, #0x190]\n"
    "adds r1, r4, #0\n"
    "adds r3, r7, #0\n"
    "bl QueueMapTilePatch\n"
    "movs r2, #6\n"
    "mov sb, r2\n"
    "add r6, sp, #0x30\n"
    "ldr r3, [sp, #0x1b0]\n"
    "mov sl, r3\n"
    ".Lgame_map_after_animation_reset_2132:\n"
    "movs r4, #0x22\n"
    "mov r8, r4\n"
    "mov r5, sb\n"
    "adds r5, #1\n"
    "str r5, [sp, #0x1ac]\n"
    ".Lgame_map_after_animation_reset_213c:\n"
    "adds r0, r6, #0\n"
    "ldr r1, .Lgame_map_after_animation_reset_2280\n"
    "movs r2, #3\n"
    "bl memcpy\n"
    "ldr r1, [sp, #0x190]\n"
    "ldr r0, [r1, #4]\n"
    "bl GetMapData\n"
    "ldrh r0, [r0, #0x20]\n"
    "mov r4, sb\n"
    "muls r4, r0, r4\n"
    "add r4, r8\n"
    "lsls r4, r4, #1\n"
    "ldr r2, [sp, #0x190]\n"
    "ldr r0, [r2, #0x14]\n"
    "adds r5, r0, r4\n"
    "mov r3, sl\n"
    "ldr r0, [r3]\n"
    "movs r1, #0xfa\n"
    "lsls r1, r1, #1\n"
    "adds r0, r0, r1\n"
    "bl GetMailboxStyle__C9FarmHouse\n"
    "adds r0, r6, r0\n"
    "ldrb r1, [r0]\n"
    "lsls r1, r1, #4\n"
    "ldrb r2, [r5, #1]\n"
    "movs r0, #0xf\n"
    "ands r0, r2\n"
    "orrs r0, r1\n"
    "strb r0, [r5, #1]\n"
    "ldr r2, [sp, #0x190]\n"
    "ldr r0, [r2, #0x18]\n"
    "adds r5, r0, r4\n"
    "mov r3, sl\n"
    "ldr r0, [r3]\n"
    "movs r4, #0xfa\n"
    "lsls r4, r4, #1\n"
    "adds r0, r0, r4\n"
    "bl GetMailboxStyle__C9FarmHouse\n"
    "adds r0, r6, r0\n"
    "ldrb r1, [r0]\n"
    "lsls r1, r1, #4\n"
    "ldrb r2, [r5, #1]\n"
    "movs r0, #0xf\n"
    "ands r0, r2\n"
    "orrs r0, r1\n"
    "strb r0, [r5, #1]\n"
    "movs r5, #1\n"
    "add r8, r5\n"
    "mov r0, r8\n"
    "cmp r0, #0x23\n"
    "bls .Lgame_map_after_animation_reset_213c\n"
    "ldr r1, [sp, #0x1ac]\n"
    "mov sb, r1\n"
    "cmp r1, #8\n"
    "bls .Lgame_map_after_animation_reset_2132\n"
    "ldr r4, .Lgame_map_after_animation_reset_2284\n"
    "ldr r2, [sp, #0x1b0]\n"
    "ldr r0, [r2]\n"
    "movs r5, #0xfa\n"
    "lsls r5, r5, #1\n"
    "adds r0, r0, r5\n"
    "bl GetDoghouseStyle__C9FarmHouse\n"
    "adds r2, r0, #0\n"
    "ldr r0, [sp, #0x190]\n"
    "adds r1, r4, #0\n"
    "adds r3, r7, #0\n"
    "bl QueueMapTilePatch\n"
    "movs r3, #7\n"
    "mov sb, r3\n"
    "add r6, sp, #0x30\n"
    "ldr r4, [sp, #0x1b0]\n"
    "mov sl, r4\n"
    ".Lgame_map_after_animation_reset_21d8:\n"
    "movs r5, #0x31\n"
    "mov r8, r5\n"
    "mov r0, sb\n"
    "adds r0, #1\n"
    "str r0, [sp, #0x1b8]\n"
    ".Lgame_map_after_animation_reset_21e2:\n"
    "adds r0, r6, #0\n"
    "ldr r1, .Lgame_map_after_animation_reset_2288\n"
    "movs r2, #3\n"
    "bl memcpy\n"
    "ldr r1, [sp, #0x190]\n"
    "ldr r0, [r1, #4]\n"
    "bl GetMapData\n"
    "ldrh r0, [r0, #0x20]\n"
    "mov r4, sb\n"
    "muls r4, r0, r4\n"
    "add r4, r8\n"
    "lsls r4, r4, #1\n"
    "ldr r2, [sp, #0x190]\n"
    "ldr r0, [r2, #0x14]\n"
    "adds r5, r0, r4\n"
    "mov r3, sl\n"
    "ldr r0, [r3]\n"
    "movs r1, #0xfa\n"
    "lsls r1, r1, #1\n"
    "adds r0, r0, r1\n"
    "bl GetDoghouseStyle__C9FarmHouse\n"
    "adds r0, r6, r0\n"
    "ldrb r1, [r0]\n"
    "lsls r1, r1, #4\n"
    "ldrb r2, [r5, #1]\n"
    "movs r0, #0xf\n"
    "ands r0, r2\n"
    "orrs r0, r1\n"
    "strb r0, [r5, #1]\n"
    "ldr r2, [sp, #0x190]\n"
    "ldr r0, [r2, #0x18]\n"
    "adds r5, r0, r4\n"
    "mov r3, sl\n"
    "ldr r0, [r3]\n"
    "movs r4, #0xfa\n"
    "lsls r4, r4, #1\n"
    "adds r0, r0, r4\n"
    "bl GetDoghouseStyle__C9FarmHouse\n"
    "adds r0, r6, r0\n"
    "ldrb r1, [r0]\n"
    "lsls r1, r1, #4\n"
    "ldrb r2, [r5, #1]\n"
    "movs r0, #0xf\n"
    "ands r0, r2\n"
    "orrs r0, r1\n"
    "strb r0, [r5, #1]\n"
    "movs r5, #1\n"
    "add r8, r5\n"
    "mov r0, r8\n"
    "cmp r0, #0x33\n"
    "bls .Lgame_map_after_animation_reset_21e2\n"
    "ldr r1, [sp, #0x1b8]\n"
    "mov sb, r1\n"
    "cmp r1, #0xa\n"
    "bls .Lgame_map_after_animation_reset_21d8\n"
    "ldr r4, .Lgame_map_after_animation_reset_228c\n"
    ".Lgame_map_after_animation_reset_225a:\n"
    "ldr r2, [sp, #0x1b0]\n"
    "ldr r0, [r2]\n"
    "movs r3, #0xfa\n"
    "lsls r3, r3, #1\n"
    "adds r0, r0, r3\n"
    "bl GetWindowStyle__C9FarmHouse\n"
    "adds r2, r0, #0\n"
    "ldr r0, [sp, #0x190]\n"
    "adds r1, r4, #0\n"
    "adds r3, r7, #0\n"
    "bl QueueMapTilePatch\n"
    "bl .Lgame_map_after_animation_reset_2bc4\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_2278: .word gFarmShipmentBoxDepositWinterTilePatch\n"
    ".Lgame_map_after_animation_reset_227c: .word gFarmWinterMailboxStyleTilePatch\n"
    ".Lgame_map_after_animation_reset_2280: .word gFarmWinterMailboxStylePaletteBanks\n"
    ".Lgame_map_after_animation_reset_2284: .word gFarmWinterDoghouseStyleTilePatch\n"
    ".Lgame_map_after_animation_reset_2288: .word gFarmDoghouseStylePaletteBanks\n"
    ".Lgame_map_after_animation_reset_228c: .word gFarmWinterHouseWindowStyleTilePatch\n"
    ".Lgame_map_after_animation_reset_2290:\n"
    "add r5, sp, #0x30\n"
    "movs r0, #0\n"
    "str r0, [sp, #0x30]\n"
    "strh r0, [r5, #4]\n"
    "add r4, sp, #0x38\n"
    "mov r8, r4\n"
    "str r0, [sp, #0x38]\n"
    "strh r0, [r4, #4]\n"
    "add r1, sp, #0x40\n"
    "str r0, [sp, #0x40]\n"
    "strh r0, [r1, #4]\n"
    "add r1, sp, #0x48\n"
    "str r0, [sp, #0x48]\n"
    "strh r0, [r1, #4]\n"
    "cmp r6, #1\n"
    "bne .Lgame_map_after_animation_reset_22b2\n"
    "b .Lgame_map_after_animation_reset_2402\n"
    ".Lgame_map_after_animation_reset_22b2:\n"
    "cmp r6, #1\n"
    "bgt .Lgame_map_after_animation_reset_22bc\n"
    "cmp r6, #0\n"
    "beq .Lgame_map_after_animation_reset_22cc\n"
    "b .Lgame_map_after_animation_reset_25c4\n"
    ".Lgame_map_after_animation_reset_22bc:\n"
    "cmp r6, #2\n"
    "bne .Lgame_map_after_animation_reset_22c2\n"
    "b .Lgame_map_after_animation_reset_2554\n"
    ".Lgame_map_after_animation_reset_22c2:\n"
    "ldr r6, [sp, #0x190]\n"
    "adds r6, #0x9c\n"
    "str r6, [sp, #0x1b4]\n"
    "bl .Lgame_map_after_animation_reset_2bc4\n"
    ".Lgame_map_after_animation_reset_22cc:\n"
    "ldr r4, [sp]\n"
    "add r0, sp, #0x118\n"
    "ldr r3, [r4, #0xc]\n"
    "mov r1, sp\n"
    "ldr r2, .Lgame_map_after_animation_reset_2368\n"
    "bl _call_via_r3\n"
    "add r0, sp, #0x118\n"
    "ldr r0, [r0]\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x50\n"
    "ldr r3, [r4, #0x10]\n"
    "mov r1, sp\n"
    "bl _call_via_r3\n"
    "add r4, sp, #0x50\n"
    "adds r0, r4, #0\n"
    "adds r1, r4, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "adds r1, r5, #0\n"
    "adds r0, r4, #0\n"
    "ldm r0!, {r2, r3, r5}\n"
    "stm r1!, {r2, r3, r5}\n"
    "ldm r0!, {r2, r3, r6}\n"
    "stm r1!, {r2, r3, r6}\n"
    "ldm r0!, {r5, r6}\n"
    "stm r1!, {r5, r6}\n"
    "ldr r1, [sp, #0x38]\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_2312\n"
    "mov r0, r8\n"
    "ldrh r3, [r0, #4]\n"
    ".Lgame_map_after_animation_reset_2312:\n"
    "adds r0, r4, #0\n"
    "ldr r2, .Lgame_map_after_animation_reset_236c\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sb, r4\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_2326\n"
    "b .Lgame_map_after_animation_reset_25ae\n"
    ".Lgame_map_after_animation_reset_2326:\n"
    "mov sl, r1\n"
    "movs r0, #1\n"
    "add r1, sp, #0x124\n"
    "str r0, [r1]\n"
    "ldr r2, [r7]\n"
    "mov r6, sl\n"
    "subs r0, r6, r2\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x120\n"
    "str r4, [r0]\n"
    "adds r5, r1, #0\n"
    "ldr r0, [r1]\n"
    "add r1, sp, #0x120\n"
    "adds r3, r2, #0\n"
    "cmp r4, r0\n"
    "bhs .Lgame_map_after_animation_reset_2348\n"
    "adds r1, r5, #0\n"
    ".Lgame_map_after_animation_reset_2348:\n"
    "ldr r0, [r1]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2370\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_2364\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_2364:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_2374\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_2368: .word 0x0000012F\n"
    ".Lgame_map_after_animation_reset_236c: .word 0x06003000\n"
    ".Lgame_map_after_animation_reset_2370:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lgame_map_after_animation_reset_2374:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "adds r3, r5, #0\n"
    "ldr r0, [sp, #0x190]\n"
    "adds r0, #0x9c\n"
    "str r0, [sp, #0x1b4]\n"
    "cmp r2, sl\n"
    "beq .Lgame_map_after_animation_reset_239e\n"
    ".Lgame_map_after_animation_reset_2386:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_2396\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2396:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, sl\n"
    "bne .Lgame_map_after_animation_reset_2386\n"
    ".Lgame_map_after_animation_reset_239e:\n"
    "adds r5, r3, #0\n"
    "add r0, sp, #0x124\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_23bc\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_23b8\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_23b8:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_23de\n"
    ".Lgame_map_after_animation_reset_23bc:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_23dc\n"
    ".Lgame_map_after_animation_reset_23c4:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_23d4\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_23d4:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_23c4\n"
    ".Lgame_map_after_animation_reset_23dc:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_23de:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_23ee\n"
    ".Lgame_map_after_animation_reset_23e8:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_23e8\n"
    ".Lgame_map_after_animation_reset_23ee:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_23f8\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_23f8:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, r8\n"
    "ldr r6, [sp, #0x1bc]\n"
    "str r6, [r7]\n"
    "b .Lgame_map_after_animation_reset_2bac\n"
    ".Lgame_map_after_animation_reset_2402:\n"
    "ldr r4, [sp]\n"
    "add r0, sp, #0x128\n"
    "ldr r3, [r4, #0xc]\n"
    "mov r1, sp\n"
    "ldr r2, .Lgame_map_after_animation_reset_2478\n"
    "bl _call_via_r3\n"
    "add r0, sp, #0x128\n"
    "ldr r0, [r0]\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x50\n"
    "ldr r3, [r4, #0x10]\n"
    "mov r1, sp\n"
    "bl _call_via_r3\n"
    "add r4, sp, #0x50\n"
    "adds r0, r4, #0\n"
    "adds r1, r4, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "adds r1, r5, #0\n"
    "adds r0, r4, #0\n"
    "ldm r0!, {r2, r3, r5}\n"
    "stm r1!, {r2, r3, r5}\n"
    "ldm r0!, {r2, r3, r5}\n"
    "stm r1!, {r2, r3, r5}\n"
    "ldm r0!, {r2, r3}\n"
    "stm r1!, {r2, r3}\n"
    "ldr r1, [sp, #0x38]\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_2448\n"
    "mov r5, r8\n"
    "ldrh r3, [r5, #4]\n"
    ".Lgame_map_after_animation_reset_2448:\n"
    "adds r0, r4, #0\n"
    "ldr r2, .Lgame_map_after_animation_reset_247c\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sb, r4\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_2480\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_246a\n"
    "adds r0, r1, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r6}\n"
    "stm r0!, {r2, r3, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_246a:\n"
    "ldr r0, [r7, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r7, #4]\n"
    "ldr r4, [sp, #0x190]\n"
    "adds r4, #0x9c\n"
    "str r4, [sp, #0x1b4]\n"
    "b .Lgame_map_after_animation_reset_2bc4\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_2478: .word 0x00000151\n"
    ".Lgame_map_after_animation_reset_247c: .word 0x06003000\n"
    ".Lgame_map_after_animation_reset_2480:\n"
    "mov r8, r1\n"
    "add r1, sp, #0x134\n"
    "str r6, [r1]\n"
    "ldr r2, [r7]\n"
    "mov r5, r8\n"
    "subs r0, r5, r2\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x130\n"
    "str r4, [r0]\n"
    "adds r5, r1, #0\n"
    "ldr r0, [r1]\n"
    "add r1, sp, #0x130\n"
    "adds r3, r2, #0\n"
    "cmp r4, r0\n"
    "bhs .Lgame_map_after_animation_reset_24a0\n"
    "adds r1, r5, #0\n"
    ".Lgame_map_after_animation_reset_24a0:\n"
    "ldr r0, [r1]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_24c0\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "str r4, [sp, #0x1bc]\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_24bc\n"
    "adds r0, r4, #0\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_24bc:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_24c6\n"
    ".Lgame_map_after_animation_reset_24c0:\n"
    "movs r0, #0\n"
    "movs r6, #0\n"
    "str r6, [sp, #0x1bc]\n"
    ".Lgame_map_after_animation_reset_24c6:\n"
    "adds r5, r0, #0\n"
    "mov sl, r5\n"
    "adds r2, r3, #0\n"
    "mov r3, sl\n"
    "ldr r0, [sp, #0x190]\n"
    "adds r0, #0x9c\n"
    "str r0, [sp, #0x1b4]\n"
    "cmp r2, r8\n"
    "beq .Lgame_map_after_animation_reset_24f0\n"
    ".Lgame_map_after_animation_reset_24d8:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_24e8\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_24e8:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, r8\n"
    "bne .Lgame_map_after_animation_reset_24d8\n"
    ".Lgame_map_after_animation_reset_24f0:\n"
    "adds r5, r3, #0\n"
    "add r0, sp, #0x134\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_250e\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_250a\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_250a:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_2530\n"
    ".Lgame_map_after_animation_reset_250e:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_252e\n"
    ".Lgame_map_after_animation_reset_2516:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_2526\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2526:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_2516\n"
    ".Lgame_map_after_animation_reset_252e:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_2530:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_2540\n"
    ".Lgame_map_after_animation_reset_253a:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_253a\n"
    ".Lgame_map_after_animation_reset_2540:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_254a\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_254a:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, sl\n"
    "mov r6, sl\n"
    "str r6, [r7]\n"
    "b .Lgame_map_after_animation_reset_2bac\n"
    ".Lgame_map_after_animation_reset_2554:\n"
    "ldr r4, [sp]\n"
    "add r0, sp, #0x138\n"
    "ldr r3, [r4, #0xc]\n"
    "mov r1, sp\n"
    "movs r2, #0x88\n"
    "lsls r2, r2, #1\n"
    "bl _call_via_r3\n"
    "add r0, sp, #0x138\n"
    "ldr r0, [r0]\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x50\n"
    "ldr r3, [r4, #0x10]\n"
    "mov r1, sp\n"
    "bl _call_via_r3\n"
    "add r4, sp, #0x50\n"
    "adds r0, r4, #0\n"
    "adds r1, r4, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "adds r1, r5, #0\n"
    "adds r0, r4, #0\n"
    "ldm r0!, {r2, r3, r5}\n"
    "stm r1!, {r2, r3, r5}\n"
    "ldm r0!, {r2, r3, r6}\n"
    "stm r1!, {r2, r3, r6}\n"
    "ldm r0!, {r5, r6}\n"
    "stm r1!, {r5, r6}\n"
    "ldr r1, [sp, #0x38]\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_259c\n"
    "mov r0, r8\n"
    "ldrh r3, [r0, #4]\n"
    ".Lgame_map_after_animation_reset_259c:\n"
    "adds r0, r4, #0\n"
    "ldr r2, .Lgame_map_after_animation_reset_25cc\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sb, r4\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_25d0\n"
    ".Lgame_map_after_animation_reset_25ae:\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_25be\n"
    "adds r0, r1, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_25be:\n"
    "ldr r0, [r7, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r7, #4]\n"
    ".Lgame_map_after_animation_reset_25c4:\n"
    "ldr r5, [sp, #0x190]\n"
    "adds r5, #0x9c\n"
    "str r5, [sp, #0x1b4]\n"
    "b .Lgame_map_after_animation_reset_2bc4\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_25cc: .word 0x06003000\n"
    ".Lgame_map_after_animation_reset_25d0:\n"
    "mov sl, r1\n"
    "movs r0, #1\n"
    "add r1, sp, #0x144\n"
    "str r0, [r1]\n"
    "ldr r2, [r7]\n"
    "mov r6, sl\n"
    "subs r0, r6, r2\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x140\n"
    "str r4, [r0]\n"
    "adds r5, r1, #0\n"
    "ldr r0, [r1]\n"
    "add r1, sp, #0x140\n"
    "adds r3, r2, #0\n"
    "cmp r4, r0\n"
    "bhs .Lgame_map_after_animation_reset_25f2\n"
    "adds r1, r5, #0\n"
    ".Lgame_map_after_animation_reset_25f2:\n"
    "ldr r0, [r1]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2612\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_260e\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_260e:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_2616\n"
    ".Lgame_map_after_animation_reset_2612:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lgame_map_after_animation_reset_2616:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "adds r3, r5, #0\n"
    "ldr r0, [sp, #0x190]\n"
    "adds r0, #0x9c\n"
    "str r0, [sp, #0x1b4]\n"
    "cmp r2, sl\n"
    "beq .Lgame_map_after_animation_reset_2640\n"
    ".Lgame_map_after_animation_reset_2628:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_2638\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2638:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, sl\n"
    "bne .Lgame_map_after_animation_reset_2628\n"
    ".Lgame_map_after_animation_reset_2640:\n"
    "adds r5, r3, #0\n"
    "add r0, sp, #0x144\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_265e\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_265a\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_265a:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_2680\n"
    ".Lgame_map_after_animation_reset_265e:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_267e\n"
    ".Lgame_map_after_animation_reset_2666:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_2676\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2676:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_2666\n"
    ".Lgame_map_after_animation_reset_267e:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_2680:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_2690\n"
    ".Lgame_map_after_animation_reset_268a:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_268a\n"
    ".Lgame_map_after_animation_reset_2690:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_269a\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_269a:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, r8\n"
    "ldr r6, [sp, #0x1bc]\n"
    "str r6, [r7]\n"
    "b .Lgame_map_after_animation_reset_2bac\n"
    ".Lgame_map_after_animation_reset_26a4:\n"
    "ldr r0, [sp, #0x190]\n"
    "adds r0, #0x9c\n"
    "str r0, [sp, #0x1b4]\n"
    "cmp r6, #1\n"
    "beq .Lgame_map_after_animation_reset_26b0\n"
    "b .Lgame_map_after_animation_reset_27c6\n"
    ".Lgame_map_after_animation_reset_26b0:\n"
    "add r0, sp, #0x30\n"
    "ldr r1, .Lgame_map_after_animation_reset_26e0\n"
    "ldr r2, .Lgame_map_after_animation_reset_26e4\n"
    "movs r3, #0x80\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "add r1, sp, #0x30\n"
    "mov sb, r1\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_26e8\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_26d8\n"
    "adds r0, r1, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_26d8:\n"
    "ldr r0, [r7, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r7, #4]\n"
    "b .Lgame_map_after_animation_reset_27c6\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_26e0: .word 0x06007D00\n"
    ".Lgame_map_after_animation_reset_26e4: .word 0x06007C80\n"
    ".Lgame_map_after_animation_reset_26e8:\n"
    "mov r8, r1\n"
    "add r1, sp, #0x14c\n"
    "str r6, [r1]\n"
    "ldr r2, [r7]\n"
    "mov r5, r8\n"
    "subs r0, r5, r2\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x148\n"
    "str r4, [r0]\n"
    "adds r5, r1, #0\n"
    "ldr r0, [r1]\n"
    "add r1, sp, #0x148\n"
    "adds r3, r2, #0\n"
    "cmp r4, r0\n"
    "bhs .Lgame_map_after_animation_reset_2708\n"
    "adds r1, r5, #0\n"
    ".Lgame_map_after_animation_reset_2708:\n"
    "ldr r0, [r1]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2728\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sl, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_2724\n"
    "mov r0, sl\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_2724:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_272c\n"
    ".Lgame_map_after_animation_reset_2728:\n"
    "movs r0, #0\n"
    "mov sl, r0\n"
    ".Lgame_map_after_animation_reset_272c:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "mov ip, r5\n"
    "ldr r0, [sp, #0x190]\n"
    "adds r0, #0x9c\n"
    "str r0, [sp, #0x1b4]\n"
    "cmp r2, r8\n"
    "beq .Lgame_map_after_animation_reset_275a\n"
    ".Lgame_map_after_animation_reset_273e:\n"
    "mov r1, ip\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_2750\n"
    "mov r0, ip\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2750:\n"
    "adds r2, #0x10\n"
    "movs r0, #0x10\n"
    "add ip, r0\n"
    "cmp r2, r8\n"
    "bne .Lgame_map_after_animation_reset_273e\n"
    ".Lgame_map_after_animation_reset_275a:\n"
    "mov r5, ip\n"
    "add r0, sp, #0x14c\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_2778\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_2774\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2774:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_27a0\n"
    ".Lgame_map_after_animation_reset_2778:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_279e\n"
    ".Lgame_map_after_animation_reset_2780:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_2790\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2790:\n"
    "movs r5, #1\n"
    "rsbs r5, r5, #0\n"
    "add r8, r5\n"
    "adds r2, #0x10\n"
    "mov r0, r8\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_2780\n"
    ".Lgame_map_after_animation_reset_279e:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_27a0:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_27b0\n"
    ".Lgame_map_after_animation_reset_27aa:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_27aa\n"
    ".Lgame_map_after_animation_reset_27b0:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_27ba\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_27ba:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, sl\n"
    "ldr r1, [sp, #0x1bc]\n"
    "str r1, [r7]\n"
    "str r5, [r7, #4]\n"
    "str r0, [r7, #0xc]\n"
    ".Lgame_map_after_animation_reset_27c6:\n"
    "add r5, sp, #0x30\n"
    "movs r0, #0\n"
    "str r0, [sp, #0x30]\n"
    "strh r0, [r5, #4]\n"
    "add r2, sp, #0x38\n"
    "mov r8, r2\n"
    "str r0, [sp, #0x38]\n"
    "strh r0, [r2, #4]\n"
    "add r1, sp, #0x40\n"
    "str r0, [sp, #0x40]\n"
    "strh r0, [r1, #4]\n"
    "add r1, sp, #0x48\n"
    "str r0, [sp, #0x48]\n"
    "strh r0, [r1, #4]\n"
    "cmp r6, #1\n"
    "bne .Lgame_map_after_animation_reset_27e8\n"
    "b .Lgame_map_after_animation_reset_292a\n"
    ".Lgame_map_after_animation_reset_27e8:\n"
    "cmp r6, #1\n"
    "bgt .Lgame_map_after_animation_reset_27f2\n"
    "cmp r6, #0\n"
    "beq .Lgame_map_after_animation_reset_27fa\n"
    "b .Lgame_map_after_animation_reset_2bc4\n"
    ".Lgame_map_after_animation_reset_27f2:\n"
    "cmp r6, #2\n"
    "bne .Lgame_map_after_animation_reset_27f8\n"
    "b .Lgame_map_after_animation_reset_2a68\n"
    ".Lgame_map_after_animation_reset_27f8:\n"
    "b .Lgame_map_after_animation_reset_2bc4\n"
    ".Lgame_map_after_animation_reset_27fa:\n"
    "ldr r4, [sp]\n"
    "add r0, sp, #0x150\n"
    "ldr r3, [r4, #0xc]\n"
    "mov r1, sp\n"
    "ldr r2, .Lgame_map_after_animation_reset_2864\n"
    "bl _call_via_r3\n"
    "add r0, sp, #0x150\n"
    "ldr r0, [r0]\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x50\n"
    "ldr r3, [r4, #0x10]\n"
    "mov r1, sp\n"
    "bl _call_via_r3\n"
    "add r4, sp, #0x50\n"
    "adds r0, r4, #0\n"
    "adds r1, r4, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "adds r1, r5, #0\n"
    "adds r0, r4, #0\n"
    "ldm r0!, {r3, r5, r6}\n"
    "stm r1!, {r3, r5, r6}\n"
    "ldm r0!, {r2, r3, r5}\n"
    "stm r1!, {r2, r3, r5}\n"
    "ldm r0!, {r2, r6}\n"
    "stm r1!, {r2, r6}\n"
    "ldr r1, [sp, #0x38]\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_2840\n"
    "mov r5, r8\n"
    "ldrh r3, [r5, #4]\n"
    ".Lgame_map_after_animation_reset_2840:\n"
    "adds r0, r4, #0\n"
    "ldr r2, .Lgame_map_after_animation_reset_2868\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sb, r4\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_286c\n"
    "cmp r1, #0\n"
    "bne .Lgame_map_after_animation_reset_2858\n"
    "b .Lgame_map_after_animation_reset_2ad2\n"
    ".Lgame_map_after_animation_reset_2858:\n"
    "adds r0, r1, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r6}\n"
    "stm r0!, {r2, r3, r6}\n"
    "b .Lgame_map_after_animation_reset_2ace\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_2864: .word 0x0000012F\n"
    ".Lgame_map_after_animation_reset_2868: .word 0x06007C00\n"
    ".Lgame_map_after_animation_reset_286c:\n"
    "mov sl, r1\n"
    "movs r0, #1\n"
    "add r1, sp, #0x15c\n"
    "str r0, [r1]\n"
    "ldr r2, [r7]\n"
    "mov r4, sl\n"
    "subs r0, r4, r2\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x158\n"
    "str r4, [r0]\n"
    "adds r5, r1, #0\n"
    "ldr r0, [r1]\n"
    "add r1, sp, #0x158\n"
    "adds r3, r2, #0\n"
    "cmp r4, r0\n"
    "bhs .Lgame_map_after_animation_reset_288e\n"
    "adds r1, r5, #0\n"
    ".Lgame_map_after_animation_reset_288e:\n"
    "ldr r0, [r1]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_28ae\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_28aa\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_28aa:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_28b2\n"
    ".Lgame_map_after_animation_reset_28ae:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lgame_map_after_animation_reset_28b2:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "adds r3, r5, #0\n"
    "cmp r2, sl\n"
    "beq .Lgame_map_after_animation_reset_28d6\n"
    ".Lgame_map_after_animation_reset_28be:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_28ce\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_28ce:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, sl\n"
    "bne .Lgame_map_after_animation_reset_28be\n"
    ".Lgame_map_after_animation_reset_28d6:\n"
    "adds r5, r3, #0\n"
    "add r0, sp, #0x15c\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_28f4\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_28f0\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r6}\n"
    "stm r0!, {r2, r3, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_28f0:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_2916\n"
    ".Lgame_map_after_animation_reset_28f4:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_2914\n"
    ".Lgame_map_after_animation_reset_28fc:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_290c\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_290c:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_28fc\n"
    ".Lgame_map_after_animation_reset_2914:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_2916:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "bne .Lgame_map_after_animation_reset_2922\n"
    "b .Lgame_map_after_animation_reset_2b9a\n"
    ".Lgame_map_after_animation_reset_2922:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_2922\n"
    "b .Lgame_map_after_animation_reset_2b9a\n"
    ".Lgame_map_after_animation_reset_292a:\n"
    "ldr r4, [sp]\n"
    "add r0, sp, #0x160\n"
    "ldr r3, [r4, #0xc]\n"
    "mov r1, sp\n"
    "ldr r2, .Lgame_map_after_animation_reset_2994\n"
    "bl _call_via_r3\n"
    "add r0, sp, #0x160\n"
    "ldr r0, [r0]\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x50\n"
    "ldr r3, [r4, #0x10]\n"
    "mov r1, sp\n"
    "bl _call_via_r3\n"
    "add r4, sp, #0x50\n"
    "adds r0, r4, #0\n"
    "adds r1, r4, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "adds r1, r5, #0\n"
    "adds r0, r4, #0\n"
    "ldm r0!, {r2, r3, r5}\n"
    "stm r1!, {r2, r3, r5}\n"
    "ldm r0!, {r2, r3, r5}\n"
    "stm r1!, {r2, r3, r5}\n"
    "ldm r0!, {r2, r3}\n"
    "stm r1!, {r2, r3}\n"
    "ldr r1, [sp, #0x38]\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_2970\n"
    "mov r5, r8\n"
    "ldrh r3, [r5, #4]\n"
    ".Lgame_map_after_animation_reset_2970:\n"
    "adds r0, r4, #0\n"
    "ldr r2, .Lgame_map_after_animation_reset_2998\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sb, r4\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_299c\n"
    "cmp r1, #0\n"
    "bne .Lgame_map_after_animation_reset_2988\n"
    "b .Lgame_map_after_animation_reset_2ad2\n"
    ".Lgame_map_after_animation_reset_2988:\n"
    "adds r0, r1, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r6}\n"
    "stm r0!, {r2, r3, r6}\n"
    "b .Lgame_map_after_animation_reset_2ace\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_2994: .word 0x00000151\n"
    ".Lgame_map_after_animation_reset_2998: .word 0x06007C00\n"
    ".Lgame_map_after_animation_reset_299c:\n"
    "mov r8, r1\n"
    "add r1, sp, #0x16c\n"
    "str r6, [r1]\n"
    "ldr r2, [r7]\n"
    "mov r4, r8\n"
    "subs r0, r4, r2\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x168\n"
    "str r4, [r0]\n"
    "adds r5, r1, #0\n"
    "ldr r0, [r1]\n"
    "add r1, sp, #0x168\n"
    "adds r3, r2, #0\n"
    "cmp r4, r0\n"
    "bhs .Lgame_map_after_animation_reset_29bc\n"
    "adds r1, r5, #0\n"
    ".Lgame_map_after_animation_reset_29bc:\n"
    "ldr r0, [r1]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_29dc\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "str r4, [sp, #0x1bc]\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_29d8\n"
    "adds r0, r4, #0\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_29d8:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_29e2\n"
    ".Lgame_map_after_animation_reset_29dc:\n"
    "movs r0, #0\n"
    "movs r5, #0\n"
    "str r5, [sp, #0x1bc]\n"
    ".Lgame_map_after_animation_reset_29e2:\n"
    "adds r5, r0, #0\n"
    "mov sl, r5\n"
    "adds r2, r3, #0\n"
    "mov r3, sl\n"
    "cmp r2, r8\n"
    "beq .Lgame_map_after_animation_reset_2a06\n"
    ".Lgame_map_after_animation_reset_29ee:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_29fe\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_29fe:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, r8\n"
    "bne .Lgame_map_after_animation_reset_29ee\n"
    ".Lgame_map_after_animation_reset_2a06:\n"
    "adds r5, r3, #0\n"
    "add r0, sp, #0x16c\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_2a24\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_2a20\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r6}\n"
    "stm r0!, {r2, r3, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2a20:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_2a46\n"
    ".Lgame_map_after_animation_reset_2a24:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_2a44\n"
    ".Lgame_map_after_animation_reset_2a2c:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_2a3c\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2a3c:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_2a2c\n"
    ".Lgame_map_after_animation_reset_2a44:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_2a46:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_2a56\n"
    ".Lgame_map_after_animation_reset_2a50:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_2a50\n"
    ".Lgame_map_after_animation_reset_2a56:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_2a60\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_2a60:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, sl\n"
    "mov r1, sl\n"
    "b .Lgame_map_after_animation_reset_2baa\n"
    ".Lgame_map_after_animation_reset_2a68:\n"
    "ldr r4, [sp]\n"
    "add r0, sp, #0x170\n"
    "ldr r3, [r4, #0xc]\n"
    "mov r1, sp\n"
    "movs r2, #0x88\n"
    "lsls r2, r2, #1\n"
    "bl _call_via_r3\n"
    "add r0, sp, #0x170\n"
    "ldr r0, [r0]\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x50\n"
    "ldr r3, [r4, #0x10]\n"
    "mov r1, sp\n"
    "bl _call_via_r3\n"
    "add r4, sp, #0x50\n"
    "adds r0, r4, #0\n"
    "adds r1, r4, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "adds r1, r5, #0\n"
    "adds r0, r4, #0\n"
    "ldm r0!, {r2, r3, r5}\n"
    "stm r1!, {r2, r3, r5}\n"
    "ldm r0!, {r2, r3, r6}\n"
    "stm r1!, {r2, r3, r6}\n"
    "ldm r0!, {r5, r6}\n"
    "stm r1!, {r5, r6}\n"
    "ldr r1, [sp, #0x38]\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_2ab0\n"
    "mov r0, r8\n"
    "ldrh r3, [r0, #4]\n"
    ".Lgame_map_after_animation_reset_2ab0:\n"
    "adds r0, r4, #0\n"
    "ldr r2, .Lgame_map_after_animation_reset_2adc\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sb, r4\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_2ae0\n"
    ".Lgame_map_after_animation_reset_2ac2:\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_2ad2\n"
    "adds r0, r1, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    ".Lgame_map_after_animation_reset_2ace:\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2ad2:\n"
    "ldr r0, [r7, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r7, #4]\n"
    "b .Lgame_map_after_animation_reset_2bc4\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_2adc: .word 0x06007C00\n"
    ".Lgame_map_after_animation_reset_2ae0:\n"
    "mov sl, r1\n"
    "movs r0, #1\n"
    "add r1, sp, #0x17c\n"
    "str r0, [r1]\n"
    "ldr r2, [r7]\n"
    "mov r5, sl\n"
    "subs r0, r5, r2\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x178\n"
    "str r4, [r0]\n"
    "adds r5, r1, #0\n"
    "ldr r0, [r1]\n"
    "add r1, sp, #0x178\n"
    "adds r3, r2, #0\n"
    "cmp r4, r0\n"
    "bhs .Lgame_map_after_animation_reset_2b02\n"
    "adds r1, r5, #0\n"
    ".Lgame_map_after_animation_reset_2b02:\n"
    "ldr r0, [r1]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2b22\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_2b1e\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_2b1e:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_2b26\n"
    ".Lgame_map_after_animation_reset_2b22:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lgame_map_after_animation_reset_2b26:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "adds r3, r5, #0\n"
    "cmp r2, sl\n"
    "beq .Lgame_map_after_animation_reset_2b4a\n"
    ".Lgame_map_after_animation_reset_2b32:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_2b42\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2b42:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, sl\n"
    "bne .Lgame_map_after_animation_reset_2b32\n"
    ".Lgame_map_after_animation_reset_2b4a:\n"
    "adds r5, r3, #0\n"
    "add r0, sp, #0x17c\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_2b68\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_2b64\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r6}\n"
    "stm r0!, {r2, r3, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2b64:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_2b8a\n"
    ".Lgame_map_after_animation_reset_2b68:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_2b88\n"
    ".Lgame_map_after_animation_reset_2b70:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_2b80\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2b80:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_2b70\n"
    ".Lgame_map_after_animation_reset_2b88:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_2b8a:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_2b9a\n"
    ".Lgame_map_after_animation_reset_2b94:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_2b94\n"
    ".Lgame_map_after_animation_reset_2b9a:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_2ba4\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_2ba4:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1bc]\n"
    ".Lgame_map_after_animation_reset_2baa:\n"
    "str r1, [r7]\n"
    ".Lgame_map_after_animation_reset_2bac:\n"
    "str r5, [r7, #4]\n"
    "str r0, [r7, #0xc]\n"
    "b .Lgame_map_after_animation_reset_2bc4\n"
    ".Lgame_map_after_animation_reset_2bb2:\n"
    "ldr r1, .Lgame_map_after_animation_reset_2bd8\n"
    "ldr r0, [sp, #0x190]\n"
    "movs r2, #0\n"
    "adds r3, r7, #0\n"
    "bl QueueMapTilePatch\n"
    "ldr r2, [sp, #0x190]\n"
    "adds r2, #0x9c\n"
    "str r2, [sp, #0x1b4]\n"
    ".Lgame_map_after_animation_reset_2bc4:\n"
    "ldr r3, [sp, #0x190]\n"
    "ldr r0, [r3]\n"
    "cmp r0, #8\n"
    "bne .Lgame_map_after_animation_reset_2bce\n"
    "b .Lgame_map_after_animation_reset_2d92\n"
    ".Lgame_map_after_animation_reset_2bce:\n"
    "cmp r0, #8\n"
    "bgt .Lgame_map_after_animation_reset_2bdc\n"
    "cmp r0, #6\n"
    "beq .Lgame_map_after_animation_reset_2bec\n"
    "b .Lgame_map_after_animation_reset_2d92\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_2bd8: .word gIndoorShipmentBoxDepositTilePatch\n"
    ".Lgame_map_after_animation_reset_2bdc:\n"
    "cmp r0, #0x1d\n"
    "beq .Lgame_map_after_animation_reset_2be2\n"
    "b .Lgame_map_after_animation_reset_2d92\n"
    ".Lgame_map_after_animation_reset_2be2:\n"
    "ldr r1, [sp, #0x190]\n"
    "adds r1, #0x98\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "b .Lgame_map_after_animation_reset_2d92\n"
    ".Lgame_map_after_animation_reset_2bec:\n"
    "ldr r0, [sp, #0x194]\n"
    "adds r0, #0x5d\n"
    "ldrb r0, [r0]\n"
    "lsls r0, r0, #0x1e\n"
    "lsrs r0, r0, #0x1e\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_2c10\n"
    "ldr r1, .Lgame_map_after_animation_reset_2e28\n"
    "ldr r0, [r1, #0x18]\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2c10\n"
    "ldr r1, [r1, #0x1c]\n"
    "lsls r1, r1, #5\n"
    "movs r4, #0xc0\n"
    "lsls r4, r4, #0x13\n"
    "adds r1, r1, r4\n"
    "bl Unpack\n"
    ".Lgame_map_after_animation_reset_2c10:\n"
    "ldr r0, [sp, #0x194]\n"
    "adds r0, #0x54\n"
    "ldrb r0, [r0]\n"
    "lsls r0, r0, #0x1e\n"
    "lsrs r0, r0, #0x1e\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_2c34\n"
    "ldr r1, .Lgame_map_after_animation_reset_2e2c\n"
    "ldr r0, [r1, #0x18]\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2c34\n"
    "ldr r1, [r1, #0x1c]\n"
    "lsls r1, r1, #5\n"
    "movs r5, #0xc0\n"
    "lsls r5, r5, #0x13\n"
    "adds r1, r1, r5\n"
    "bl Unpack\n"
    ".Lgame_map_after_animation_reset_2c34:\n"
    "ldr r1, [sp, #0x194]\n"
    "adds r1, #0x4e\n"
    "ldrh r0, [r1]\n"
    "lsls r0, r0, #0x17\n"
    "lsrs r0, r0, #0x1e\n"
    "adds r4, r1, #0\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_2c5a\n"
    "ldr r1, .Lgame_map_after_animation_reset_2e30\n"
    "ldr r0, [r1, #0x18]\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2c5a\n"
    "ldr r1, [r1, #0x1c]\n"
    "lsls r1, r1, #5\n"
    "movs r6, #0xc0\n"
    "lsls r6, r6, #0x13\n"
    "adds r1, r1, r6\n"
    "bl Unpack\n"
    ".Lgame_map_after_animation_reset_2c5a:\n"
    "ldr r0, [sp, #0x194]\n"
    "adds r0, #0x4f\n"
    "ldrb r0, [r0]\n"
    "lsls r0, r0, #0x1a\n"
    "lsrs r0, r0, #0x1e\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_2c7e\n"
    "ldr r1, .Lgame_map_after_animation_reset_2e30\n"
    "ldr r0, [r1, #0x18]\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2c7e\n"
    "ldr r1, [r1, #0x1c]\n"
    "lsls r1, r1, #5\n"
    "movs r2, #0xc0\n"
    "lsls r2, r2, #0x13\n"
    "adds r1, r1, r2\n"
    "bl Unpack\n"
    ".Lgame_map_after_animation_reset_2c7e:\n"
    "ldrb r0, [r4]\n"
    "lsls r0, r0, #0x1c\n"
    "lsrs r0, r0, #0x1e\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_2cb4\n"
    "ldr r1, .Lgame_map_after_animation_reset_2e34\n"
    "ldr r0, [r1, #0x18]\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2c9e\n"
    "ldr r1, [r1, #0x1c]\n"
    "lsls r1, r1, #5\n"
    "movs r3, #0xc0\n"
    "lsls r3, r3, #0x13\n"
    "adds r1, r1, r3\n"
    "bl Unpack\n"
    ".Lgame_map_after_animation_reset_2c9e:\n"
    "ldr r1, .Lgame_map_after_animation_reset_2e38\n"
    "ldr r0, [r1, #0x18]\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2cb4\n"
    "ldr r1, [r1, #0x1c]\n"
    "lsls r1, r1, #5\n"
    "movs r4, #0xc0\n"
    "lsls r4, r4, #0x13\n"
    "adds r1, r1, r4\n"
    "bl Unpack\n"
    ".Lgame_map_after_animation_reset_2cb4:\n"
    "ldr r0, [sp, #0x194]\n"
    "adds r0, #0x51\n"
    "ldrb r0, [r0]\n"
    "lsls r0, r0, #0x1b\n"
    "lsrs r0, r0, #0x1e\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_2cd8\n"
    "ldr r1, .Lgame_map_after_animation_reset_2e3c\n"
    "ldr r0, [r1, #0x18]\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2cd8\n"
    "ldr r1, [r1, #0x1c]\n"
    "lsls r1, r1, #5\n"
    "movs r5, #0xc0\n"
    "lsls r5, r5, #0x13\n"
    "adds r1, r1, r5\n"
    "bl Unpack\n"
    ".Lgame_map_after_animation_reset_2cd8:\n"
    "ldr r0, [sp, #0x194]\n"
    "adds r0, #0x52\n"
    "ldrb r0, [r0]\n"
    "lsls r0, r0, #0x1d\n"
    "lsrs r0, r0, #0x1e\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_2cfc\n"
    "ldr r1, .Lgame_map_after_animation_reset_2e34\n"
    "ldr r0, [r1, #0x18]\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2cfc\n"
    "ldr r1, [r1, #0x1c]\n"
    "lsls r1, r1, #5\n"
    "movs r6, #0xc0\n"
    "lsls r6, r6, #0x13\n"
    "adds r1, r1, r6\n"
    "bl Unpack\n"
    ".Lgame_map_after_animation_reset_2cfc:\n"
    "ldr r0, [sp, #0x194]\n"
    "adds r0, #0x55\n"
    "ldrb r0, [r0]\n"
    "lsls r0, r0, #0x1b\n"
    "lsrs r0, r0, #0x1e\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_2d36\n"
    "ldr r1, .Lgame_map_after_animation_reset_2e34\n"
    "ldr r0, [r1, #0x18]\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2d20\n"
    "ldr r1, [r1, #0x1c]\n"
    "lsls r1, r1, #5\n"
    "movs r2, #0xc0\n"
    "lsls r2, r2, #0x13\n"
    "adds r1, r1, r2\n"
    "bl Unpack\n"
    ".Lgame_map_after_animation_reset_2d20:\n"
    "ldr r1, .Lgame_map_after_animation_reset_2e38\n"
    "ldr r0, [r1, #0x18]\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2d36\n"
    "ldr r1, [r1, #0x1c]\n"
    "lsls r1, r1, #5\n"
    "movs r3, #0xc0\n"
    "lsls r3, r3, #0x13\n"
    "adds r1, r1, r3\n"
    "bl Unpack\n"
    ".Lgame_map_after_animation_reset_2d36:\n"
    "ldr r0, [sp, #0x194]\n"
    "adds r0, #0x56\n"
    "ldrb r0, [r0]\n"
    "lsls r0, r0, #0x1d\n"
    "lsrs r0, r0, #0x1e\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_2d5a\n"
    "ldr r1, .Lgame_map_after_animation_reset_2e34\n"
    "ldr r0, [r1, #0x18]\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2d5a\n"
    "ldr r1, [r1, #0x1c]\n"
    "lsls r1, r1, #5\n"
    "movs r4, #0xc0\n"
    "lsls r4, r4, #0x13\n"
    "adds r1, r1, r4\n"
    "bl Unpack\n"
    ".Lgame_map_after_animation_reset_2d5a:\n"
    "ldr r0, [sp, #0x194]\n"
    "adds r0, #0x4c\n"
    "ldrb r0, [r0]\n"
    "lsrs r0, r0, #6\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_2d92\n"
    "ldr r1, .Lgame_map_after_animation_reset_2e40\n"
    "ldr r0, [r1, #0x18]\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2d7c\n"
    "ldr r1, [r1, #0x1c]\n"
    "lsls r1, r1, #5\n"
    "movs r5, #0xc0\n"
    "lsls r5, r5, #0x13\n"
    "adds r1, r1, r5\n"
    "bl Unpack\n"
    ".Lgame_map_after_animation_reset_2d7c:\n"
    "ldr r1, .Lgame_map_after_animation_reset_2e30\n"
    "ldr r0, [r1, #0x18]\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2d92\n"
    "ldr r1, [r1, #0x1c]\n"
    "lsls r1, r1, #5\n"
    "movs r6, #0xc0\n"
    "lsls r6, r6, #0x13\n"
    "adds r1, r1, r6\n"
    "bl Unpack\n"
    ".Lgame_map_after_animation_reset_2d92:\n"
    "ldr r0, [sp, #0x1b4]\n"
    "bl GetFirstSavedMapTreeNode\n"
    "mov sl, r0\n"
    "ldr r0, [sp, #0x1b4]\n"
    "bl GetSavedMapTreeEnd\n"
    "str r0, [sp, #0x19c]\n"
    "mov r1, sl\n"
    "eors r1, r0\n"
    "rsbs r0, r1, #0\n"
    "orrs r0, r1\n"
    "cmp r0, #0\n"
    "blt .Lgame_map_after_animation_reset_2db0\n"
    "b .Lgame_map_after_animation_reset_2f2c\n"
    ".Lgame_map_after_animation_reset_2db0:\n"
    "mov r0, sp\n"
    "adds r0, #0x30\n"
    "str r0, [sp, #0x1a0]\n"
    ".Lgame_map_after_animation_reset_2db6:\n"
    "mov r1, sl\n"
    "ldr r0, [r1, #0x10]\n"
    "movs r1, #0\n"
    "bl GetSavedMapFieldItemArchiveSelection\n"
    "adds r2, r0, #0\n"
    "lsls r2, r2, #0x10\n"
    "lsrs r2, r2, #0x10\n"
    "ldr r4, [sp]\n"
    "add r0, sp, #0x180\n"
    "ldr r3, [r4, #0xc]\n"
    "mov r1, sp\n"
    "bl _call_via_r3\n"
    "add r0, sp, #0x180\n"
    "ldr r0, [r0]\n"
    "ldrh r2, [r0]\n"
    "ldr r0, [sp, #0x1a0]\n"
    "ldr r3, [r4, #0x10]\n"
    "mov r1, sp\n"
    "bl _call_via_r3\n"
    "ldr r0, [sp, #0x38]\n"
    "adds r1, r0, #0\n"
    "mov r3, sl\n"
    "ldrh r2, [r3, #0x14]\n"
    "add r0, sp, #0x38\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_2df4\n"
    "ldrh r3, [r0, #4]\n"
    ".Lgame_map_after_animation_reset_2df4:\n"
    "lsls r2, r2, #5\n"
    "movs r4, #0xc0\n"
    "lsls r4, r4, #0x13\n"
    "adds r2, r2, r4\n"
    "add r0, sp, #0x50\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "add r5, sp, #0x50\n"
    "mov sb, r5\n"
    "ldr r1, [r7, #4]\n"
    "ldr r0, [r7, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lgame_map_after_animation_reset_2e44\n"
    "cmp r1, #0\n"
    "beq .Lgame_map_after_animation_reset_2e1e\n"
    "adds r0, r1, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r6}\n"
    "stm r0!, {r2, r3, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2e1e:\n"
    "ldr r0, [r7, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r7, #4]\n"
    "b .Lgame_map_after_animation_reset_2f14\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_2e28: .word gRoseSquareNewYearsEveNoodlesVisual\n"
    ".Lgame_map_after_animation_reset_2e2c: .word gRoseSquareHarvestFestivalVisual\n"
    ".Lgame_map_after_animation_reset_2e30: .word gRoseSquareCookingFestivalVisual\n"
    ".Lgame_map_after_animation_reset_2e34: .word gRoseSquareContestReceptionVisual\n"
    ".Lgame_map_after_animation_reset_2e38: .word gRoseSquareHorseRaceVisual\n"
    ".Lgame_map_after_animation_reset_2e3c: .word gRoseSquareChickenFestivalVisual\n"
    ".Lgame_map_after_animation_reset_2e40: .word gRoseSquareRiceCakeFestivalVisual\n"
    ".Lgame_map_after_animation_reset_2e44:\n"
    "str r1, [sp, #0x1c0]\n"
    "movs r0, #1\n"
    "add r5, sp, #0x18c\n"
    "str r0, [r5]\n"
    "ldr r2, [r7]\n"
    "ldr r4, [sp, #0x1c0]\n"
    "subs r0, r4, r2\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x188\n"
    "str r4, [r0]\n"
    "ldr r1, [r5]\n"
    "adds r3, r2, #0\n"
    "cmp r4, r1\n"
    "bhs .Lgame_map_after_animation_reset_2e62\n"
    "adds r0, r5, #0\n"
    ".Lgame_map_after_animation_reset_2e62:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lgame_map_after_animation_reset_2e82\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lgame_map_after_animation_reset_2e7e\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    ".Lgame_map_after_animation_reset_2e7e:\n"
    "ldr r3, [r7]\n"
    "b .Lgame_map_after_animation_reset_2e86\n"
    ".Lgame_map_after_animation_reset_2e82:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lgame_map_after_animation_reset_2e86:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1bc]\n"
    "adds r2, r3, #0\n"
    "adds r3, r5, #0\n"
    "ldr r5, [sp, #0x1c0]\n"
    "cmp r2, r5\n"
    "beq .Lgame_map_after_animation_reset_2eae\n"
    ".Lgame_map_after_animation_reset_2e94:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_2ea4\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2ea4:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r6, [sp, #0x1c0]\n"
    "cmp r2, r6\n"
    "bne .Lgame_map_after_animation_reset_2e94\n"
    ".Lgame_map_after_animation_reset_2eae:\n"
    "adds r5, r3, #0\n"
    "add r0, sp, #0x18c\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lgame_map_after_animation_reset_2ecc\n"
    "cmp r5, #0\n"
    "beq .Lgame_map_after_animation_reset_2ec8\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2ec8:\n"
    "adds r5, #0x10\n"
    "b .Lgame_map_after_animation_reset_2eee\n"
    ".Lgame_map_after_animation_reset_2ecc:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_2eec\n"
    ".Lgame_map_after_animation_reset_2ed4:\n"
    "cmp r2, #0\n"
    "beq .Lgame_map_after_animation_reset_2ee4\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lgame_map_after_animation_reset_2ee4:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lgame_map_after_animation_reset_2ed4\n"
    ".Lgame_map_after_animation_reset_2eec:\n"
    "adds r5, r2, #0\n"
    ".Lgame_map_after_animation_reset_2eee:\n"
    "ldr r1, [r7, #4]\n"
    "ldr r3, [r7]\n"
    "adds r0, r3, #0\n"
    "cmp r3, r1\n"
    "beq .Lgame_map_after_animation_reset_2efe\n"
    ".Lgame_map_after_animation_reset_2ef8:\n"
    "adds r0, #0x10\n"
    "cmp r0, r1\n"
    "bne .Lgame_map_after_animation_reset_2ef8\n"
    ".Lgame_map_after_animation_reset_2efe:\n"
    "cmp r3, #0\n"
    "beq .Lgame_map_after_animation_reset_2f08\n"
    "adds r0, r3, #0\n"
    "bl free\n"
    ".Lgame_map_after_animation_reset_2f08:\n"
    "ldr r0, [sp, #0x1bc]\n"
    "add r0, r8\n"
    "ldr r6, [sp, #0x1bc]\n"
    "str r6, [r7]\n"
    "str r5, [r7, #4]\n"
    "str r0, [r7, #0xc]\n"
    ".Lgame_map_after_animation_reset_2f14:\n"
    "mov r0, sl\n"
    "bl NextRedBlackTreeNode\n"
    "mov sl, r0\n"
    "mov r1, sl\n"
    "ldr r0, [sp, #0x19c]\n"
    "eors r1, r0\n"
    "rsbs r0, r1, #0\n"
    "orrs r0, r1\n"
    "cmp r0, #0\n"
    "bge .Lgame_map_after_animation_reset_2f2c\n"
    "b .Lgame_map_after_animation_reset_2db6\n"
    ".Lgame_map_after_animation_reset_2f2c:\n"
    "ldr r0, .Lgame_map_after_animation_reset_2f40\n"
    "str r0, [sp]\n"
    "add sp, #0x1c4\n"
    "pop {r3, r4, r5}\n"
    "mov r8, r3\n"
    "mov sb, r4\n"
    "mov sl, r5\n"
    "pop {r4, r5, r6, r7}\n"
    "pop {r0}\n"
    "bx r0\n"
    ".align 2, 0\n"
    ".Lgame_map_after_animation_reset_2f40: .word __vt_23IndexedResourceProvider\n"
);

#include "resource_archive_lifetimes.hh"
#include "resource_sprite_cache.hh"
#include "saved_map_graphics.hh"

EC u8 const gCommonIndexedResourceArchive[];
enum SavedMapArchiveSelection {
    MAP_TILE_ARCHIVE_KITCHEN_WHISK = 0x1D8,
    MAP_TILE_ARCHIVE_KITCHEN_KNIFE = 0x109,
    MAP_TILE_ARCHIVE_KITCHEN_POT = 0x15A,
    MAP_TILE_ARCHIVE_KITCHEN_FRYING_PAN = 0x0CC,
    MAP_TILE_ARCHIVE_KITCHEN_OVEN = 0x147,
    MAP_TILE_ARCHIVE_KITCHEN_ROLLING_PIN = 0x139,
    MAP_TILE_ARCHIVE_KITCHEN_MIXER = 0x040,
    MAP_TILE_ARCHIVE_KITCHEN_SEASONING_SET = 0x190,
    MAP_TILE_ARCHIVE_SPRING = 0x12F,
    MAP_TILE_ARCHIVE_SUMMER = 0x151,
    MAP_TILE_ARCHIVE_FALL = 0x110,
};

EC u8 const gSummitBadWeatherDayPaletteLz[];
EC u8 const gSummitBadWeatherNightPaletteLz[];
EC u8 const gSummitNewYearSunrisePaletteLz[];
EC u8 const gSummitWinterBadWeatherDayPaletteLz[];
EC u8 const gSummitWinterBadWeatherNightPaletteLz[];
EC u16 const gFarmDayPalette[];
EC u16 const gFarmNightPalette[];
EC u16 const gFarmSpringPalette[];
EC u16 const gFarmSummerPalette[];
EC u16 const gFarmFallPalette[];
EC u16 const gFarmWinterPalette[];
EC u16 const gForestSpringDayPalette[];
EC u16 const gForestFallDayPalette[];
EC u16 const gForestSpringNightPalette[];
EC u16 const gForestFallNightPalette[];
EC void ApplySavedWorldMapPaletteTint(GameSceneSavedMap * map, i32 period, u32 buffer_index);

typedef void (*BlendBank)(u16 *, u16 const *, u16 const *, Rgb5BlendWeights);

static inline void BlendFarmPalette(IndexedResourcePaletteBank * base,
    Rgb5BlendWeights const & weights, u16 * colors, u32 first, u32 last)
{
    u32 color = RGB(5, 5, 5);
    std::fill(colors, colors + 16, color);
    u32 i = first;
    IndexedResourcePaletteBank * bank = base + i;
    // The two night passes keep the bank mixer in different Thumb registers.
    if (first == 9) {
        register BlendBank blend asm("r5") = BlendRgb5PaletteBank;
        for (; i < last; ++bank, ++i)
            blend(bank->colors, colors, bank->colors, weights);
    } else {
        register BlendBank blend asm("r6") = BlendRgb5PaletteBank;
        for (; i < last; ++bank, ++i)
            blend(bank->colors, colors, bank->colors, weights);
    }
}

static inline void CopyMapPalette(IndexedResourceGroupResult const & group,
    GameSceneSavedMap * map, u32 index, u32 bank)
{
    CopyHardwareDma3(group.palettes.GetData(), map->time_palette_buffers[index] + bank,
        group.palettes.GetByteCount());
}

static inline void CopyFestivalPalette(GameSceneSavedMap * map, u32 buffer,
    FestivalMapVisual const & visual)
{
    if (visual.palettes[0]) {
        u8 count = visual.palette_bank_count;
        CopyHardwareDma3(visual.palettes[0],
            map->time_palette_buffers[buffer] + static_cast<u32>(visual.first_palette_bank - 1),
            count * sizeof(IndexedResourcePaletteBank));
    }
}

static inline void CopyTimedFestivalPalette(GameSceneSavedMap * map, u32 buffer,
    i32 period, FestivalMapVisual const & visual)
{
    if (visual.palettes[period == TIME_OF_DAY_PERIOD_NIGHT]) {
        u32 bits = visual.palette_bank_count * sizeof(IndexedResourcePaletteBank) * 8;
        CopyHardwareDma3(visual.palettes[period == TIME_OF_DAY_PERIOD_NIGHT],
            map->time_palette_buffers[buffer] + static_cast<u32>(visual.first_palette_bank - 1),
            bits / 8);
    }
}

void GameSceneSavedMap::LoadTimeOfDayPalette(i32 period, u32 index)
{
    GameEventState const & events = save->event_state;
    MapData const * definition = GetMapData(map_data_id);
    i32 season = GetCalendarEffectiveSeason(save->clock.calendar);
    i32 weather = save->clock.weather_today;
    IndexedResourceArchive archive(gCommonIndexedResourceArchive);

    switch (static_cast<MaryMapId>(map)) {
    case MAP_MOTHERS_HILL_SUMMIT_CLEAR:
        break;
    case MAP_MOTHERS_HILL_SUMMIT_RAIN:
    case MAP_MOTHERS_HILL_SUMMIT_SNOW:
        season = SEASON_SUMMER;
        period = TIME_OF_DAY_PERIOD_AFTERNOON;
        weather = WEATHER_SUNNY;
        break;
    case MAP_MOTHERS_HILL_SUMMIT_WINTER:
        season = SEASON_WINTER;
        period = TIME_OF_DAY_PERIOD_AFTERNOON;
        weather = WEATHER_SNOWSTORM;
        break;
    }

    switch (map_data_id) {
    case MAP_DATA_MOTHERS_HILL_SUMMIT:
        switch (period) {
        case TIME_OF_DAY_PERIOD_MORNING:
        case TIME_OF_DAY_PERIOD_AFTERNOON:
        case TIME_OF_DAY_PERIOD_EVENING:
            if (weather == WEATHER_SUNNY)
                Unpack(definition->palettes[0], time_palette_buffers[index]);
            else
                Unpack(gSummitBadWeatherDayPaletteLz, time_palette_buffers[index]);
            break;
        case TIME_OF_DAY_PERIOD_NIGHT:
            if (weather == WEATHER_SUNNY)
                Unpack(definition->palettes[1], time_palette_buffers[index]);
            else
                Unpack(gSummitBadWeatherNightPaletteLz, time_palette_buffers[index]);
            break;
        }
        break;
    case MAP_DATA_MOTHERS_HILL_SUMMIT_WINTER:
        if (static_cast<MaryFestivalActivityPhase>(events.new_year_sunrise_event_state) == FESTIVAL_PHASE_INITIAL) {
            Unpack(gSummitNewYearSunrisePaletteLz, time_palette_buffers[index]);
            break;
        }
        switch (period) {
        case TIME_OF_DAY_PERIOD_MORNING:
        case TIME_OF_DAY_PERIOD_AFTERNOON:
        case TIME_OF_DAY_PERIOD_EVENING:
            if (weather == WEATHER_SUNNY)
                Unpack(definition->palettes[0], time_palette_buffers[index]);
            else
                Unpack(gSummitWinterBadWeatherDayPaletteLz, time_palette_buffers[index]);
            break;
        case TIME_OF_DAY_PERIOD_NIGHT:
            if (weather == WEATHER_SUNNY)
                Unpack(definition->palettes[1], time_palette_buffers[index]);
            else
                Unpack(gSummitWinterBadWeatherNightPaletteLz, time_palette_buffers[index]);
            break;
        }
        break;
    default:
        switch (period) {
        case TIME_OF_DAY_PERIOD_MORNING:
        case TIME_OF_DAY_PERIOD_AFTERNOON:
        case TIME_OF_DAY_PERIOD_EVENING:
            Unpack(definition->palettes[0], time_palette_buffers[index]);
            break;
        case TIME_OF_DAY_PERIOD_NIGHT:
            Unpack(definition->palettes[1], time_palette_buffers[index]);
            break;
        }
        break;
    }

    switch (map_data_id) {
    case MAP_DATA_FARM:
        if (period != TIME_OF_DAY_PERIOD_NIGHT)
            CopyHardwareDma3(gFarmDayPalette, time_palette_buffers[index] + 8, 96);
        else
            CopyHardwareDma3(gFarmNightPalette, time_palette_buffers[index] + 8, 96);
        switch (season) {
        case SEASON_SPRING:
            CopyHardwareDma3(gFarmSpringPalette, time_palette_buffers[index] + 11, 128);
            break;
        case SEASON_SUMMER:
            CopyHardwareDma3(gFarmSummerPalette, time_palette_buffers[index] + 11, 128);
            break;
        case SEASON_FALL:
            CopyHardwareDma3(gFarmFallPalette, time_palette_buffers[index] + 11, 128);
            break;
        }
        if (period == TIME_OF_DAY_PERIOD_NIGHT) {
            // Resolve the destination slot before loading the bank and the blend weights.
            IndexedResourcePaletteBank ** buffers = time_palette_buffers;
            IndexedResourcePaletteBank ** destination = buffers + index;
            u16 colors[16];
            Rgb5BlendWeights weights;
            Rgb5BlendWeights * mix = &weights;
            u32 first = 10;
            mix->first = first;
            u32 second = 20;
            mix->second = second;
            BlendFarmPalette(*destination, weights, colors, 9, 15);
        }
        break;
    case MAP_DATA_FARM_WINTER:
        CopyHardwareDma3(gFarmWinterPalette, time_palette_buffers[index] + 8, 96);
        if (period == TIME_OF_DAY_PERIOD_NIGHT) {
            // Resolve the destination slot before loading the bank and the blend weights.
            IndexedResourcePaletteBank ** buffers = time_palette_buffers;
            IndexedResourcePaletteBank ** destination = buffers + index;
            u16 colors[16];
            Rgb5BlendWeights weights;
            Rgb5BlendWeights * mix = &weights;
            u32 first = 10;
            mix->first = first;
            u32 second = 20;
            mix->second = second;
            BlendFarmPalette(*destination, weights, colors, 8, 15);
        }
        break;
    case MAP_DATA_FOREST:
        if (period != TIME_OF_DAY_PERIOD_NIGHT) {
            switch (season) {
            case SEASON_SPRING:
                CopyHardwareDma3(gForestSpringDayPalette, time_palette_buffers[index] + 6, 32);
                break;
            case SEASON_FALL:
                CopyHardwareDma3(gForestFallDayPalette, time_palette_buffers[index] + 6, 32);
                break;
            }
        } else {
            switch (season) {
            case SEASON_SPRING:
                CopyHardwareDma3(gForestSpringNightPalette, time_palette_buffers[index] + 6, 32);
                break;
            case SEASON_FALL:
                CopyHardwareDma3(gForestFallNightPalette, time_palette_buffers[index] + 6, 32);
                break;
            }
        }
        break;
    case MAP_DATA_ELLEN_HOUSE: {
        IndexedResourceGroupResult group;
        switch (season) {
        case SEASON_SPRING:
            group = ResolveIndexedResourceGroup(&archive, MAP_TILE_ARCHIVE_SPRING);
            CopyMapPalette(group, this, index, 11);
            break;
        case SEASON_SUMMER:
            group = ResolveIndexedResourceGroup(&archive, MAP_TILE_ARCHIVE_SUMMER);
            CopyMapPalette(group, this, index, 11);
            break;
        case SEASON_FALL:
            group = ResolveIndexedResourceGroup(&archive, MAP_TILE_ARCHIVE_FALL);
            CopyMapPalette(group, this, index, 11);
            break;
        }
        break;
    }
    // Each town season has a day entry followed by its night variant.
    case MAP_DATA_NORTH_SIDE_TOWN:
    case MAP_DATA_SOUTH_SIDE_TOWN: {
        IndexedResourceGroupResult group;
        switch (season) {
        case SEASON_SPRING: {
            u16 selection = MAP_TILE_ARCHIVE_SPRING + 1;
            if (period != TIME_OF_DAY_PERIOD_NIGHT)
                --selection;
            group = ResolveIndexedResourceGroup(&archive, selection);
            CopyMapPalette(group, this, index, 11);
            break;
        }
        case SEASON_SUMMER: {
            u16 selection = MAP_TILE_ARCHIVE_SUMMER + 1;
            if (period != TIME_OF_DAY_PERIOD_NIGHT)
                --selection;
            group = ResolveIndexedResourceGroup(&archive, selection);
            CopyMapPalette(group, this, index, 11);
            break;
        }
        case SEASON_FALL: {
            u16 selection = MAP_TILE_ARCHIVE_FALL + 1;
            if (period != TIME_OF_DAY_PERIOD_NIGHT)
                --selection;
            group = ResolveIndexedResourceGroup(&archive, selection);
            CopyMapPalette(group, this, index, 11);
            break;
        }
        }
        break;
    }
    case MAP_DATA_FARMHOUSE_UPGRADE_1:
    case MAP_DATA_FARMHOUSE_UPGRADE_2: {
        IndexedResourceGroupResult group;
        group = ResolveIndexedResourceGroup(&archive, MAP_TILE_ARCHIVE_KITCHEN_KNIFE);
        CopyMapPalette(group, this, index, 10);
        group = ResolveIndexedResourceGroup(&archive, MAP_TILE_ARCHIVE_KITCHEN_OVEN);
        CopyMapPalette(group, this, index, 11);
        group = ResolveIndexedResourceGroup(&archive, MAP_TILE_ARCHIVE_KITCHEN_MIXER);
        CopyMapPalette(group, this, index, 12);
        group = ResolveIndexedResourceGroup(&archive, MAP_TILE_ARCHIVE_KITCHEN_SEASONING_SET);
        CopyMapPalette(group, this, index, 13);
        break;
    }
    }

    if (map == MAP_ROSE_SQUARE) {
        if (static_cast<MaryFestivalActivityPhase>(events.new_years_eve_noodle_festival_event_state) == FESTIVAL_PHASE_INITIAL)
            CopyTimedFestivalPalette(this, index, period, gRoseSquareNewYearsEveNoodlesVisual);
        if (static_cast<MaryFestivalActivityPhase>(events.harvest_festival_active) == FESTIVAL_PHASE_INITIAL)
            CopyFestivalPalette(this, index, gRoseSquareHarvestFestivalVisual);
        if (static_cast<MaryFestivalActivityPhase>(events.cooking_festival_active) == FESTIVAL_PHASE_INITIAL)
            CopyFestivalPalette(this, index, gRoseSquareCookingFestivalVisual);
        if (static_cast<MaryFestivalActivityPhase>(events.cooking_festival_completed) == FESTIVAL_PHASE_INITIAL)
            CopyFestivalPalette(this, index, gRoseSquareCookingFestivalVisual);
        if (static_cast<MaryFestivalActivityPhase>(events.spring_festival_horse_race_festival_active) == FESTIVAL_PHASE_INITIAL) {
            CopyFestivalPalette(this, index, gRoseSquareContestReceptionVisual);
            CopyFestivalPalette(this, index, gRoseSquareHorseRaceVisual);
        }
        if (static_cast<MaryFestivalActivityPhase>(events.chicken_festival_active) == FESTIVAL_PHASE_INITIAL)
            CopyFestivalPalette(this, index, gRoseSquareChickenFestivalVisual);
        if (static_cast<MaryFestivalActivityPhase>(events.cow_festival_session_state) == FESTIVAL_PHASE_INITIAL)
            CopyFestivalPalette(this, index, gRoseSquareContestReceptionVisual);
        if (static_cast<MaryFestivalActivityPhase>(events.fall_festival_horse_race_festival_active) == FESTIVAL_PHASE_INITIAL) {
            CopyFestivalPalette(this, index, gRoseSquareContestReceptionVisual);
            CopyFestivalPalette(this, index, gRoseSquareHorseRaceVisual);
        }
        if (static_cast<MaryFestivalActivityPhase>(events.sheep_festival_active) == FESTIVAL_PHASE_INITIAL)
            CopyFestivalPalette(this, index, gRoseSquareContestReceptionVisual);
        if (static_cast<MaryFestivalActivityPhase>(events.new_year_rice_cake_festival_event_state) == FESTIVAL_PHASE_INITIAL) {
            CopyTimedFestivalPalette(this, index, period, gRoseSquareRiceCakeFestivalVisual);
            CopyTimedFestivalPalette(this, index, period, gRoseSquareCookingFestivalVisual);
        }
    }

    SavedMapTreeNode * it = GetFirstSavedMapTreeNode(&saved_tree);
    SavedMapTreeNode * end = GetSavedMapTreeEnd(&saved_tree);
    // Materialize the iterator comparison before branching.
    for (; (it != end) == true; it = static_cast<SavedMapTreeNode *>(NextRedBlackTreeNode(it))) {
        FieldItemKind kind = static_cast<FieldItemKind>(it->entry.key);
        SavedMapGraphicsSlot const & slot = it->entry.slot;
        u16 id = GetSavedMapFieldItemArchiveSelection(kind, period == TIME_OF_DAY_PERIOD_NIGHT);
        IndexedResourceGroupResult group = ResolveIndexedResourceGroup(&archive, id);
        CopyHardwareDma3(group.palettes.GetData(), time_palette_buffers[index] + slot.palette_index,
            group.palettes.GetByteCount());
    }
    ApplySavedWorldMapPaletteTint(this, period, index);
}

EC void ApplySavedWorldMapPaletteTint(GameSceneSavedMap * map, i32 period, u32 buffer_index)
{
    i32 season = GetCalendarEffectiveSeason(map->save->clock.calendar);
    u32 weather;
    MaryMapId current_map = static_cast<MaryMapId>(map->map);
    GameStateClock * clock = &map->save->clock;
    switch (current_map) {
    case MAP_MOTHERS_HILL_SUMMIT_CLEAR:
    case MAP_MOTHERS_HILL_SUMMIT_RAIN:
        weather = WEATHER_SUNNY;
        break;
    case MAP_MOTHERS_HILL_SUMMIT_SNOW:
        weather = WEATHER_RAIN;
        break;
    case MAP_MOTHERS_HILL_SUMMIT_WINTER:
        weather = WEATHER_SNOW;
        break;
    default:
        weather = clock->weather_today;
        break;
    }

    u32 time_tint = GetMapData(map->map_data_id)->environment ^ 1;
    u32 season_tint = GetMapData(map->map_data_id)->environment ^ 1;
    bool bad_weather = false;
    if (GetMapData(map->map_data_id)->environment == MAP_ENVIRONMENT_OUTDOOR_RULES
        && weather - WEATHER_RAIN <= WEATHER_SNOW - WEATHER_RAIN)
        bad_weather = true;

    typedef void (*BlendBank)(u16 *, u16 const *, u16 const *, Rgb5BlendWeights);
    IndexedResourcePaletteBank fill;
    u32 index;
    IndexedResourcePaletteBank * bank;

// Each pass blends all 15 map banks with a single solid-color bank.
// Keep the mixer and its weights in the registers used by the indirect Thumb calls.
#define TINT_SAVED_MAP(tint_weight, map_weight, tint_color, blend_register, ...) \
    { \
        u32 offset = buffer_index * sizeof(*map->time_palette_buffers); \
        IndexedResourcePaletteBank ** buffers = map->time_palette_buffers; \
        IndexedResourcePaletteBank ** slot = reinterpret_cast<IndexedResourcePaletteBank **>( \
            reinterpret_cast<u8 *>(buffers) + offset); \
        Rgb5BlendWeights weights; \
        Rgb5BlendWeights * factors = &weights; \
        u32 first = (tint_weight); \
        factors->first = first; \
        u32 second = (map_weight); \
        factors->second = second; \
        IndexedResourcePaletteBank * start = *slot; \
        register Rgb5BlendWeights * active __VA_ARGS__ = factors; \
        u32 color = (tint_color); \
        register BlendBank blend asm(blend_register); \
        std::fill(fill.colors, fill.colors + ARRAY_COUNT(fill.colors), color); \
        index = 0; \
        bank = start; \
        blend = BlendRgb5PaletteBank; \
        u32 limit; \
        do { \
            blend(bank->colors, fill.colors, bank->colors, *active); \
            ++bank; \
            ++index; \
            limit = GameSceneWorldMap::TIME_PALETTE_BANK_COUNT; \
        } while (index < limit); \
    }

    if (bad_weather) {
        TINT_SAVED_MAP(10, 20, RGB(14, 13, 12), "r7");
        return;
    }

    if (time_tint) {
        switch (period) {
        case TIME_OF_DAY_PERIOD_MORNING:
            // The morning green channel reuses the shifted map weight (21 + 1).
            TINT_SAVED_MAP(9, 21, (second << 5) + RGB(3, 1, 0), "r7", asm("r8"));
            break;
        case TIME_OF_DAY_PERIOD_AFTERNOON:
            break;
        case TIME_OF_DAY_PERIOD_EVENING:
            TINT_SAVED_MAP(3, 27, RGB(31, 0, 0), "r7", asm("r8"));
            break;
        }
    }

    // Keep the season test separate from the time-of-day test.
    register u32 seasonal asm("r1") = season_tint;
    asm("" : "+l"(seasonal));
    if (seasonal) {
        switch (season) {
        case SEASON_SPRING:
            TINT_SAVED_MAP(4, 26, RGB(31, 30, 0), "r6");
            break;
        case SEASON_SUMMER:
            break;
        case SEASON_FALL:
            TINT_SAVED_MAP(4, 26, RGB(31, 12, 21), "r6");
            break;
        }
    }

#undef TINT_SAVED_MAP
}

EC void RefreshMineCellTiles(GameSceneWorldMap * map, u32 x, u32 y,
    u32 cell_type, u16 const * tilemap)
{
    u32 width = GetMapData(map->map_data_id)->width;
    if (tilemap != nullptr) {
        memcpy(map->tile_layers[2] + x + (y - 1) * width, tilemap, 4);
        memcpy(map->tile_layers[1] + x + y * width, tilemap + 2, 4);
        memcpy(map->tile_layers[1] + x + (y + 1) * width, tilemap + 4, 4);
        map->view_changed = true;
    }
    bool blocked = false;
    switch (cell_type) {
    case MINE_CELL_DOWN_LADDER:
        map->tile_attributes[x + y * width].fields.step_script_id =
            map->tile_attributes[x + 1 + y * width].fields.step_script_id =
            map->tile_attributes[x + (y + 1) * width].fields.step_script_id =
            map->tile_attributes[x + 1 + (y + 1) * width].fields.step_script_id =
                EventScript_0978_MineEvent_DescendFloorAndReportDepth;
        blocked = false;
        break;
    case MINE_CELL_UP_LADDER:
        map->tile_attributes[x + y * width].fields.step_script_id =
            map->tile_attributes[x + 1 + y * width].fields.step_script_id =
            map->tile_attributes[x + (y + 1) * width].fields.step_script_id =
            map->tile_attributes[x + 1 + (y + 1) * width].fields.step_script_id =
                EventScript_0979_MineEvent_ReturnToSurfaceChoice;
        blocked = false;
        break;
    case MINE_CELL_ROCK:
        blocked = true;
        break;
    case MINE_CELL_SOIL:
    case MINE_CELL_DUG_SOIL:
    default:
        break;
    }
    map->tile_attributes[x + y * width].fields.blocks_movement =
        map->tile_attributes[x + 1 + y * width].fields.blocks_movement =
        map->tile_attributes[x + (y + 1) * width].fields.blocks_movement =
        map->tile_attributes[x + 1 + (y + 1) * width].fields.blocks_movement = blocked;
}

EC void RefreshFieldPlotTiles(GameSceneWorldMap * map, u32 x, u32 y,
    FieldPlot const * plot, FieldPlotRenderData const * render_data)
{
    u32 width = GetMapData(map->map_data_id)->width;
    u16 const * ground = plot->GetGroundTiles();
    if (ground != nullptr) {
        memcpy(map->tile_layers[0] + x + y * width, ground, 4);
        memcpy(map->tile_layers[0] + x + (y + 1) * width, ground + 2, 4);
        map->view_changed = true;
    }
    if (render_data != nullptr) {
        memcpy(map->tile_layers[2] + x + (y - 1) * width, render_data->tiles[0], 4);
        memcpy(map->tile_layers[1] + x + y * width, render_data->tiles[1], 4);
        memcpy(map->tile_layers[1] + x + (y + 1) * width, render_data->tiles[2], 4);
        map->view_changed = true;
    }
    map->tile_attributes[x + y * width].fields.blocks_movement =
        map->tile_attributes[x + 1 + y * width].fields.blocks_movement =
        map->tile_attributes[x + (y + 1) * width].fields.blocks_movement =
        map->tile_attributes[x + 1 + (y + 1) * width].fields.blocks_movement = plot->IsTerrainBlocking();
    map->tile_attributes[x + y * width].fields.interaction_script_id =
        map->tile_attributes[x + 1 + y * width].fields.interaction_script_id =
        map->tile_attributes[x + (y + 1) * width].fields.interaction_script_id =
        map->tile_attributes[x + 1 + (y + 1) * width].fields.interaction_script_id = plot->GetInteractionScriptId();
}

EC void RefreshWorldDoorPatch(GameSceneSavedMap * map, u32 index)
{
    Season season = static_cast<Season>(GetCalendarEffectiveSeason(map->save->clock.calendar));
    FieldRenderPatchPlacement placement = SelectMapDoorPatch(
        map->save->map_patch_flags, index, season == SEASON_WINTER);
    ApplyMapTilePatch(map, *placement.patch, placement.x, placement.y);
    map->view_changed = true;
}

EC void ClearSupermarketRucksackDisplay(GameSceneWorldMap * map)
{
    ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_SUPERMARKET_EMPTY_ITEM_DISPLAY], 0x21, 0x14);
    map->view_changed = true;
}

EC void ClearSupermarketBlueFeatherDisplay(GameSceneWorldMap * map)
{
    ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_SUPERMARKET_EMPTY_ITEM_DISPLAY], 0x21, 0x17);
    map->view_changed = true;
}

EC void QueueFarmhouseStockingTileRefresh(GameSceneSavedMap * map)
{
    if (map->map == MAP_FARMHOUSE)
        map->stocking_tile_refresh_pending = true;
}

bool ShouldDisplaySupermarketBlueFeather(GameSceneSavedMap const * map)
{
    GameStateSaveImage * const & image = map->save;
    NpcCollection const & npcs = image->npcs;
    if (npcs.IsMarried() || npcs.GetPartnerCharacterId() != 0)
        return false;
    ToolStack const & held = image->farmer.held_tool;
    bool owns_feather = (!held.IsEmpty() && held.GetTool().GetId() == ITEM_TOOL_BLUE_FEATHER)
        || image->farmer.rucksack.GetFirstSlotWithTool(ITEM_TOOL_BLUE_FEATHER) != u32(-1)
        || image->farm.farm_house.tool_chest.GetFirstSlotWith(ITEM_TOOL_BLUE_FEATHER) != u32(-1);
    if (owns_feather)
        return false;
    u32 candidates[6];
    memcpy(candidates, gMarriageCandidateCharacterIds, sizeof(candidates));
    for (u32 index = 0; index < ARRAY_COUNT(candidates); ++index) {
        Bachelorette const * candidate = npcs.GetBachelorette(candidates[index]);
        if (candidate && candidate->GetLove() >= LOVE_HEART_ORANGE_MIN
            && candidate->GetRivalEventCount() <= 3)
            return true;
    }
    return false;
}

EC u16 const gForestBranchesTilemap[];
EC u16 const gForestStumpTilemap[];
EC u16 const gForestWinterBranchesTilemap[];
EC u16 const gForestWinterStumpTilemap[];
EC u16 const gMothersHillMiddleBranchesTilemap[];
EC u16 const gMothersHillMiddleHugeStoneTilemap[];
EC u16 const gMothersHillMiddleLargeStoneTilemap[];
EC u16 const gMothersHillMiddleStumpTilemap[];
EC u16 const gMothersHillMiddleWinterBranchesTilemap[];
EC u16 const gMothersHillMiddleWinterHugeStoneTilemap[];
EC u16 const gMothersHillMiddleWinterLargeStoneTilemap[];
EC u16 const gMothersHillMiddleWinterStumpTilemap[];

EC void ApplySavedMapFieldItemGraphics(GameSceneSavedMap * map, FieldItemInstance const * item)
{
    if (item->map != map->map)
        return;

    SavedMapGraphicsSlot slot;
    bool fixed_tiles = false;
    u16 const * tiles = nullptr;
    u32 width = 0;
    u32 height = 0;
    MaryScriptId interaction = EventScript_None;
    switch (item->kind) {
    case FIELD_ITEM_BAMBOO_SHOOT:
    case FIELD_ITEM_WILD_GRAPES:
    case FIELD_ITEM_MUSHROOM:
    case FIELD_ITEM_POISONOUS_MUSHROOM:
    case FIELD_ITEM_TRUFFLE:
    case FIELD_ITEM_BLUE_GRASS:
    case FIELD_ITEM_GREEN_GRASS:
    case FIELD_ITEM_RED_GRASS:
    case FIELD_ITEM_YELLOW_GRASS:
    case FIELD_ITEM_ORANGE_GRASS:
    case FIELD_ITEM_PURPLE_GRASS:
    case FIELD_ITEM_INDIGO_GRASS:
    case FIELD_ITEM_WHITE_GRASS:
    case FIELD_ITEM_APPLE:
    case FIELD_ITEM_MOON_DROP:
    case FIELD_ITEM_PINK_CAT:
    case FIELD_ITEM_MAGIC_BLUE:
    case FIELD_ITEM_TOY:
        slot = GetOrAllocateSavedMapGraphicsSlot(&map->saved_tree, static_cast<FieldItemKind>(item->kind));
        break;
    case FIELD_ITEM_LARGE_STONE:
        fixed_tiles = true;
        switch (static_cast<i32>(map->map_data_id)) {
        case MAP_DATA_MOTHERS_HILL_MIDDLE: tiles = gMothersHillMiddleLargeStoneTilemap; break;
        case MAP_DATA_MOTHERS_HILL_MIDDLE_WINTER: tiles = gMothersHillMiddleWinterLargeStoneTilemap; break;
        default: return;
        }
        width = 4;
        height = 4;
        interaction = EventScript_0971_LocationInteraction_InspectUnbreakableStone;
        break;
    case FIELD_ITEM_BRANCHES:
        fixed_tiles = true;
        switch (static_cast<i32>(map->map_data_id)) {
        case MAP_DATA_MOTHERS_HILL_MIDDLE: tiles = gMothersHillMiddleBranchesTilemap; break;
        case MAP_DATA_MOTHERS_HILL_MIDDLE_WINTER: tiles = gMothersHillMiddleWinterBranchesTilemap; break;
        case MAP_DATA_FOREST: tiles = gForestBranchesTilemap; break;
        case MAP_DATA_FOREST_WINTER: tiles = gForestWinterBranchesTilemap; break;
        default: return;
        }
        width = 2;
        height = 2;
        break;
    case FIELD_ITEM_STUMP:
        fixed_tiles = true;
        switch (static_cast<i32>(map->map_data_id)) {
        case MAP_DATA_MOTHERS_HILL_MIDDLE: tiles = gMothersHillMiddleStumpTilemap; break;
        case MAP_DATA_MOTHERS_HILL_MIDDLE_WINTER: tiles = gMothersHillMiddleWinterStumpTilemap; break;
        case MAP_DATA_FOREST: tiles = gForestStumpTilemap; break;
        case MAP_DATA_FOREST_WINTER: tiles = gForestWinterStumpTilemap; break;
        default: return;
        }
        width = 4;
        height = 4;
        interaction = EventScript_0972_LocationInteraction_InspectUncuttableStump;
        break;
    case FIELD_ITEM_HUGE_STONE:
        fixed_tiles = true;
        switch (static_cast<i32>(map->map_data_id)) {
        case MAP_DATA_MOTHERS_HILL_MIDDLE: tiles = gMothersHillMiddleHugeStoneTilemap; break;
        case MAP_DATA_MOTHERS_HILL_MIDDLE_WINTER: tiles = gMothersHillMiddleWinterHugeStoneTilemap; break;
        default: return;
        }
        width = 6;
        height = 4;
        interaction = EventScript_0969_LocationInteraction_InspectHugeStoneUnbreakableWithLevel5Hammer;
        break;
    }

    u32 map_width = GetMapData(map->map_data_id)->width;
    Vec2 position(item->x / 8, item->y / 8);
    if (fixed_tiles) {
        if (tiles) {
            for (u32 y = 0; y < height; ++y) {
                u32 x = 0;
                if (x < width) {
                    u32 const row_index = y * width;
                    do {
                        u32 index = position.x + x + (position.y + y) * map_width;
                        u16 & destination = map->tile_layers[1][index];
                        destination = (tiles + x)[row_index];
                        map->tile_attributes[index].fields.blocks_movement = true;
                        map->tile_attributes[index].fields.interaction_script_id = interaction;
                    } while (++x < width);
                }
            }
        }
    } else {
        for (u32 y = 0; y < 2; ++y) {
            for (u32 x = 0; x < 2; ++x) {
                u32 index = position.x + x + (position.y + y) * map_width;
                u16 & destination = map->tile_layers[1][index];
                destination = (slot.tile_index + x + y * 2)
                    | ((slot.palette_index + 1) << 12);
                map->tile_attributes[index].fields.blocks_movement = true;
                map->tile_attributes[index].fields.interaction_script_id = interaction;
            }
        }
    }
    map->view_changed = true;
}


EC void ApplySavedMapFieldItemGraphics(GameSceneSavedMap * map, FieldItemInstance const * item);

EC void RebuildSavedMapFieldItemGraphics(GameSceneSavedMap * map)
{
    i32 season = GetCalendarEffectiveSeason(map->save->clock.calendar);
    switch (map->map_data_id) {
    case MAP_DATA_MOTHERS_HILL_MIDDLE:
        ResetSavedMapTree(&map->saved_tree, 0x3C8, 9);
        break;
    case MAP_DATA_MOTHERS_HILL_MIDDLE_WINTER:
        ResetSavedMapTree(&map->saved_tree, 0x3E4, 9);
        break;
    case MAP_DATA_MINERAL_BEACH:
        ResetSavedMapTree(&map->saved_tree, 0x2C0, 9);
        break;
    case MAP_DATA_NORTH_SIDE_TOWN:
        ResetSavedMapTree(&map->saved_tree, 0x3E6, 12);
        break;
    case MAP_DATA_BEHIND_CHURCH:
    case MAP_DATA_FOREST:
        ResetSavedMapTree(&map->saved_tree, 0x3E0, 9);
        break;
    case MAP_DATA_BEHIND_CHURCH_WINTER:
    case MAP_DATA_FOREST_WINTER:
        ResetSavedMapTree(&map->saved_tree, 0x2B4, 9);
        break;
    case MAP_DATA_FARM:
        ResetSavedMapTree(&map->saved_tree, 0, 0);
        if (season == SEASON_FALL)
            break;
        return;
    default:
        ResetSavedMapTree(&map->saved_tree, 0, 0);
        return;
    }

    FieldItemState const & items = map->save->field_items;
    u32 first = gFieldRenderSeasonalRecordRanges[season].first_record_index;
    u32 end = gFieldRenderSeasonalRecordRanges[season].past_last_record_index;
    for (u32 index = first; index < end; ++index) {
        if (items.IsAvailable(index, season)) {
            FieldItemInstance item = items.GetRecord(index);
            ApplySavedMapFieldItemGraphics(map, &item);
        }
    }
    for (u32 index = FIELD_ITEM_RECORD_SHARED_BEGIN; index < FIELD_ITEM_RECORD_SHARED_END; ++index) {
        if (items.IsAvailable(index, season)) {
            FieldItemInstance item = items.GetRecord(index);
            ApplySavedMapFieldItemGraphics(map, &item);
        }
    }
}

EC void ResetSavedMapTree(SavedMapTree * tree, u32 first_tile_index, u32 first_palette_index)
{
    tree->next_tile_index = first_tile_index;
    tree->next_palette_index = first_palette_index;
    SavedMapTreeState * state = &tree->state;
    if (state->node_count != 0) {
        EraseSavedMapTreeNodes(state, static_cast<SavedMapTreeNode *>(state->header->parent));
        state->header->left = state->header;
        state->header->parent = nullptr;
        state->header->right = state->header;
        state->node_count = 0;
    }
}

// Fall farm graphics already provide the apple tiles and palette.
#define FARM_FALL_APPLE_FIRST_TILE          0x03E6
#define FARM_FALL_APPLE_PALETTE_ROW         11
#define SAVED_MAP_FIELD_ITEM_TILE_COUNT     4

// The staged map pair outlives the copy passed to the insertion routine.
static inline SavedMapTreeEntry const & BorrowSavedMapInsertValue(SavedMapTreeEntry const & entry)
{
    return entry;
}
static inline SavedMapTreeIterator FindSavedMapSlot(SavedMapTree * owner,
    FieldItemKind const * input, SavedMapTreeState * & cache)
{
    SavedMapTreeState * state = &owner->state;
    FieldItemKind const & kind = *input;
    SavedMapTreeNode * candidate = static_cast<SavedMapTreeNode *>(state->header);
    SavedMapTreeNode * current = static_cast<SavedMapTreeNode *>(candidate->parent);
    // Keep the state live across the lookup and in the original argument register.
    register SavedMapTreeState * keep asm("r9") = state;
    asm ("" : "+h"(keep) : "l"(current), "l"(candidate));
    cache = keep;
    while (current != nullptr) {
        bool below = false;
        if (current->entry.key < kind)
            below = true;
        if (!below) {
            candidate = current;
            current = static_cast<SavedMapTreeNode *>(candidate->left);
        } else {
            current = static_cast<SavedMapTreeNode *>(current->right);
        }
    }
    // lower_bound may land on the sentinel or on the next greater key.
    register SavedMapTreeNode * header asm("r3") = static_cast<SavedMapTreeNode *>(state->header);
    asm ("" : "+l"(header));
    if (candidate == header)
        candidate = header;
    else {
        bool found_higher_key = false;
        if (kind < candidate->entry.key)
            found_higher_key = true;
        if (found_higher_key)
            candidate = header;
    }
    return SavedMapTreeIterator(candidate);
}

static inline SavedMapTreeInsertResult InsertReadySavedMapEntry(
    SavedMapTreeState * state, SavedMapTreeEntry const & entry)
{
    register SavedMapTreeState * arg asm("r1") = state;
    asm volatile ("" : "+l"(arg) : : "memory");
    return InsertSavedMapTreeEntry(arg, &entry);
}

extern "C" SavedMapGraphicsSlot GetOrAllocateSavedMapGraphicsSlot(SavedMapTree * tree, FieldItemKind kind)
{
    if (kind == FIELD_ITEM_APPLE)
        return SavedMapGraphicsSlot(FARM_FALL_APPLE_FIRST_TILE, FARM_FALL_APPLE_PALETTE_ROW);

    SavedMapTreeState * keep;
    SavedMapTreeIterator found = FindSavedMapSlot(tree, &kind, keep);
    SavedMapTreeState * state = keep;
    SavedMapTreeIterator end(static_cast<SavedMapTreeNode *>(state->header));
    if (found == end) {
        SavedMapTreeInsertResult result =
            InsertReadySavedMapEntry(state, SavedMapTreeEntry(BorrowSavedMapInsertValue(
                SavedMapTreeEntry(kind, SavedMapGraphicsSlot(
                    tree->next_tile_index, tree->next_palette_index)))));
        found = result.iterator;
        tree->next_tile_index += SAVED_MAP_FIELD_ITEM_TILE_COUNT;
        ++tree->next_palette_index;
    }
    return found.node->entry.slot;
}


extern "C" SavedMapTreeNode * GetFirstSavedMapTreeNode(SavedMapTree * tree)
{
    SavedMapTreeIterator position(static_cast<SavedMapTreeNode *>(tree->state.header->left));
    return position.node;
}

extern "C" SavedMapTreeNode * GetSavedMapTreeEnd(SavedMapTree * tree)
{
    SavedMapTreeIterator position(static_cast<SavedMapTreeNode *>(tree->state.header));
    return position.node;
}


#include "data/maps/farm/farmhouse_style_palettes.inc"
