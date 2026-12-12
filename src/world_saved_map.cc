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
#include "resource_archive_lifetimes.hh"
#include "resource_sprite_cache.hh"
#include "saved_map_graphics.hh"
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

EC u8 const gCommonIndexedResourceArchive[];
EC u8 const gFarmNonWinterFieldBaseTiles[];
EC u8 const gFarmWinterFieldBaseTiles[];
EC u8 const gFarmSpringFieldDetailTiles[];
EC u8 const gFarmSummerFieldDetailTiles[];
EC u8 const gFarmFallFieldDetailTiles[];

enum SavedMapTileDestination {
    FARM_FIELD_BASE_TILE = 766,
    FARM_FIELD_DETAIL_TILE = 881,
    FARMHOUSE_KITCHEN_WHISK_TILE = 0x22D,
    FARMHOUSE_KITCHEN_KNIFE_TILE = 0x231,
    FARMHOUSE_KITCHEN_POT_TILE = 0x235,
    FARMHOUSE_KITCHEN_FRYING_PAN_TILE = 0x239,
    FARMHOUSE_KITCHEN_OVEN_TILE = 0x23D,
    FARMHOUSE_KITCHEN_ROLLING_PIN_TILE = 0x241,
    FARMHOUSE_KITCHEN_MIXER_TILE = 0x245,
    FARMHOUSE_KITCHEN_SEASONING_SET_TILE = 0x249,
    ELLEN_HOUSE_SEASONAL_TILE = 0x180,
    TOWN_SEASONAL_TILE = 0x3E0,
    SOUTH_TOWN_SUMMER_TILE_COPY_SOURCE = 0x3E8,
    SOUTH_TOWN_SUMMER_TILE_COPY_DESTINATION = 0x3E4,
};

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

enum {
    FARM_FIELD_BASE_TILE_COUNT = 115,
    FARM_FIELD_DETAIL_TILE_COUNT = 143,
    SOUTH_TOWN_SUMMER_TILE_COPY_COUNT = 4,
};

extern "C" void * CopyMapGroup(void *, void const *, u32) asm("memcpy");

static inline void AssignMapResource(IndexedResourceGroupResult & group,
    IndexedResourceGroupResult const & result)
{
    // agbcp copies the virtual return slot in place before assigning the group.
    // Keep its address in a low register through that copy.
    asm ("" : : "l"(&result));
    IndexedResourceGroupResult * slot = const_cast<IndexedResourceGroupResult *>(&result);
    CopyMapGroup(slot, slot, sizeof(result));
    group = result;
}

static inline void QueueSavedMapArchiveTiles(HardwareDmaQueue & queue,
    IndexedResourceProvider const & archive, IndexedResourceGroupResult & group,
    u32 selection, u32 destination)
{
    AssignMapResource(group, archive.GetGroupData(archive.Resolve(selection)[0].group_index));
    DmaTransferDescriptor transfer;
    transfer.SetCopy(group.tiles.GetData(), BG_VRAM_TILES[destination], group.tiles.GetByteCount());
    queue.PushBack(transfer);
}

static inline void QueueSavedMapSeasonalTiles(HardwareDmaQueue & queue,
    IndexedResourceProvider const & archive, Season season, u32 destination)
{
    IndexedResourceGroupResult group;
    switch (season) {
    case SEASON_SPRING:
        QueueSavedMapArchiveTiles(queue, archive, group, MAP_TILE_ARCHIVE_SPRING, destination);
        break;
    case SEASON_SUMMER:
        QueueSavedMapArchiveTiles(queue, archive, group, MAP_TILE_ARCHIVE_SUMMER, destination);
        break;
    case SEASON_FALL:
        QueueSavedMapArchiveTiles(queue, archive, group, MAP_TILE_ARCHIVE_FALL, destination);
        break;
    default:
        break;
    }
}

static inline void UnpackFestivalBgTiles(FestivalMapVisual const & visual)
{
    if (visual.tiles_lz != nullptr)
        Unpack(visual.tiles_lz, BG_VRAM_TILES[visual.destination_tile]);
}

struct PACKED SavedMapBgTile {
    u16 tile_index : 10;
    u16 flip_x : 1;
    u16 flip_y : 1;
    u16 palette : 4;
};

void GameSceneSavedMap::LoadTiles(HardwareDmaQueue & queue)
{
    GameSceneWorldMap::LoadTiles(queue);
    GameEventState const & events = save->event_state;
    Season season = static_cast<Season>(GetCalendarEffectiveSeason(save->clock.calendar));
    IndexedResourceArchive archive(gCommonIndexedResourceArchive);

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

    // Keep these row counters in the enclosing scope for the original Thumb spill order.
    u32 mailbox_y;
    u32 doghouse_y;
    u32 winter_mailbox_y;
    switch (static_cast<i32>(map_data_id)) {
    case MAP_DATA_FARMHOUSE_UPGRADE_1:
    case MAP_DATA_FARMHOUSE_UPGRADE_2: {
        IndexedResourceGroupResult group;
        FarmHouse const & farm_house = save->farm.farm_house;
        if (farm_house.HasKitchenWhisk())
            QueueSavedMapArchiveTiles(queue, archive, group,
                MAP_TILE_ARCHIVE_KITCHEN_WHISK, FARMHOUSE_KITCHEN_WHISK_TILE);
        if (farm_house.HasKitchenKnife())
            QueueSavedMapArchiveTiles(queue, archive, group,
                MAP_TILE_ARCHIVE_KITCHEN_KNIFE, FARMHOUSE_KITCHEN_KNIFE_TILE);
        if (farm_house.HasKitchenPot())
            QueueSavedMapArchiveTiles(queue, archive, group,
                MAP_TILE_ARCHIVE_KITCHEN_POT, FARMHOUSE_KITCHEN_POT_TILE);
        if (farm_house.HasKitchenFryingPan())
            QueueSavedMapArchiveTiles(queue, archive, group,
                MAP_TILE_ARCHIVE_KITCHEN_FRYING_PAN, FARMHOUSE_KITCHEN_FRYING_PAN_TILE);
        if (farm_house.HasKitchenOven())
            QueueSavedMapArchiveTiles(queue, archive, group,
                MAP_TILE_ARCHIVE_KITCHEN_OVEN, FARMHOUSE_KITCHEN_OVEN_TILE);
        if (farm_house.HasKitchenRollingPin())
            QueueSavedMapArchiveTiles(queue, archive, group,
                MAP_TILE_ARCHIVE_KITCHEN_ROLLING_PIN, FARMHOUSE_KITCHEN_ROLLING_PIN_TILE);
        if (farm_house.HasKitchenMixer())
            QueueSavedMapArchiveTiles(queue, archive, group,
                MAP_TILE_ARCHIVE_KITCHEN_MIXER, FARMHOUSE_KITCHEN_MIXER_TILE);
        if (farm_house.HasKitchenSeasoningSet())
            QueueSavedMapArchiveTiles(queue, archive, group,
                MAP_TILE_ARCHIVE_KITCHEN_SEASONING_SET, FARMHOUSE_KITCHEN_SEASONING_SET_TILE);
        break;
    }
    case MAP_DATA_FARM: {
        QueueHardwareDmaTransfer(&queue, gFarmNonWinterFieldBaseTiles,
            BG_VRAM_TILES[FARM_FIELD_BASE_TILE], FARM_FIELD_BASE_TILE_COUNT * TILE_SIZE_4BPP);
        switch (season) {
        case SEASON_SPRING:
            QueueHardwareDmaTransfer(&queue, gFarmSpringFieldDetailTiles,
                BG_VRAM_TILES[FARM_FIELD_DETAIL_TILE], FARM_FIELD_DETAIL_TILE_COUNT * TILE_SIZE_4BPP);
            break;
        case SEASON_SUMMER:
            QueueHardwareDmaTransfer(&queue, gFarmSummerFieldDetailTiles,
                BG_VRAM_TILES[FARM_FIELD_DETAIL_TILE], FARM_FIELD_DETAIL_TILE_COUNT * TILE_SIZE_4BPP);
            break;
        case SEASON_FALL:
            QueueHardwareDmaTransfer(&queue, gFarmFallFieldDetailTiles,
                BG_VRAM_TILES[FARM_FIELD_DETAIL_TILE], FARM_FIELD_DETAIL_TILE_COUNT * TILE_SIZE_4BPP);
            break;
        default:
            break;
        }

        QueueMapTilePatch(this, gFarmShipmentBoxDepositTilePatch, 0, queue);
        QueueMapTilePatch(this, gFarmMailboxStyleTilePatch,
            save->farm.farm_house.GetMailboxStyle(), queue);
        for (mailbox_y = 6; mailbox_y <= 8; ++mailbox_y) {
            for (u32 x = 34; x <= 35; ++x) {
                u8 styles[3];
                memcpy(styles, gFarmMailboxStylePaletteBanks, sizeof(styles));
                u32 tile = mailbox_y * GetMapData(map_data_id)->width + x;
                SavedMapBgTile * target = reinterpret_cast<SavedMapBgTile *>(tile_layers[1]) + tile;
                target->palette = styles[save->farm.farm_house.GetMailboxStyle()];
                target = reinterpret_cast<SavedMapBgTile *>(tile_layers[2]) + tile;
                target->palette = styles[save->farm.farm_house.GetMailboxStyle()];
            }
        }

        QueueMapTilePatch(this, gFarmDoghouseStyleTilePatch,
            save->farm.farm_house.GetDoghouseStyle(), queue);
        for (doghouse_y = 7; doghouse_y <= 10; ++doghouse_y) {
            for (u32 x = 49; x <= 51; ++x) {
                u8 styles[3];
                memcpy(styles, gFarmDoghouseStylePaletteBanks, sizeof(styles));
                u32 tile = doghouse_y * GetMapData(map_data_id)->width + x;
                SavedMapBgTile * target = reinterpret_cast<SavedMapBgTile *>(tile_layers[1]) + tile;
                target->palette = styles[save->farm.farm_house.GetDoghouseStyle()];
                target = reinterpret_cast<SavedMapBgTile *>(tile_layers[2]) + tile;
                target->palette = styles[save->farm.farm_house.GetDoghouseStyle()];
            }
        }

        QueueMapTilePatch(this, gFarmHouseWindowStyleTilePatch,
            save->farm.farm_house.GetWindowStyle(), queue);
        break;
    }
    case MAP_DATA_FARM_WINTER: {
        QueueHardwareDmaTransfer(&queue, gFarmWinterFieldBaseTiles,
            BG_VRAM_TILES[FARM_FIELD_BASE_TILE], FARM_FIELD_BASE_TILE_COUNT * TILE_SIZE_4BPP);

        QueueMapTilePatch(this, gFarmShipmentBoxDepositWinterTilePatch, 0, queue);
        QueueMapTilePatch(this, gFarmWinterMailboxStyleTilePatch,
            save->farm.farm_house.GetMailboxStyle(), queue);
        for (winter_mailbox_y = 6; winter_mailbox_y <= 8; ++winter_mailbox_y) {
            for (u32 x = 34; x <= 35; ++x) {
                u8 styles[3];
                memcpy(styles, gFarmWinterMailboxStylePaletteBanks, sizeof(styles));
                u32 tile = winter_mailbox_y * GetMapData(map_data_id)->width + x;
                SavedMapBgTile * target = reinterpret_cast<SavedMapBgTile *>(tile_layers[1]) + tile;
                target->palette = styles[save->farm.farm_house.GetMailboxStyle()];
                target = reinterpret_cast<SavedMapBgTile *>(tile_layers[2]) + tile;
                target->palette = styles[save->farm.farm_house.GetMailboxStyle()];
            }
        }

        QueueMapTilePatch(this, gFarmWinterDoghouseStyleTilePatch,
            save->farm.farm_house.GetDoghouseStyle(), queue);
        for (u32 winter_doghouse_y = 7; winter_doghouse_y <= 10; ++winter_doghouse_y) {
            for (u32 x = 49; x <= 51; ++x) {
                u8 styles[3];
                memcpy(styles, gFarmDoghouseStylePaletteBanks, sizeof(styles));
                u32 tile = winter_doghouse_y * GetMapData(map_data_id)->width + x;
                SavedMapBgTile * target = reinterpret_cast<SavedMapBgTile *>(tile_layers[1]) + tile;
                target->palette = styles[save->farm.farm_house.GetDoghouseStyle()];
                target = reinterpret_cast<SavedMapBgTile *>(tile_layers[2]) + tile;
                target->palette = styles[save->farm.farm_house.GetDoghouseStyle()];
            }
        }

        QueueMapTilePatch(this, gFarmWinterHouseWindowStyleTilePatch,
            save->farm.farm_house.GetWindowStyle(), queue);
        break;
    }
    case MAP_DATA_ELLEN_HOUSE:
        QueueSavedMapSeasonalTiles(queue, archive, season, ELLEN_HOUSE_SEASONAL_TILE);
        break;
    case MAP_DATA_SOUTH_SIDE_TOWN:
        if (season == SEASON_SUMMER)
            QueueHardwareDmaTransfer(&queue, BG_VRAM_TILES[SOUTH_TOWN_SUMMER_TILE_COPY_SOURCE],
                BG_VRAM_TILES[SOUTH_TOWN_SUMMER_TILE_COPY_DESTINATION],
                SOUTH_TOWN_SUMMER_TILE_COPY_COUNT * TILE_SIZE_4BPP);
        // North and south use the same seasonal graphics.
    case MAP_DATA_NORTH_SIDE_TOWN:
        QueueSavedMapSeasonalTiles(queue, archive, season, TOWN_SEASONAL_TILE);
        break;
    case MAP_DATA_CHICKEN_COOP:
    case MAP_DATA_CHICKEN_COOP_UPGRADE_1:
    case MAP_DATA_BARN:
    case MAP_DATA_BARN_UPGRADE_1:
        QueueMapTilePatch(this, gIndoorShipmentBoxDepositTilePatch, 0, queue);
        break;
    }

    switch (static_cast<MaryMapId>(map)) {
    case MAP_MOTHERS_HILL_SUMMIT:
        break;
    case MAP_FARMHOUSE:
        stocking_tile_refresh_pending = true;
        break;
    case MAP_ROSE_SQUARE:
        if (static_cast<MaryFestivalActivityPhase>(events.new_years_eve_noodle_festival_event_state)
            == FESTIVAL_PHASE_INITIAL)
            UnpackFestivalBgTiles(gRoseSquareNewYearsEveNoodlesVisual);
        if (static_cast<MaryFestivalActivityPhase>(events.harvest_festival_active)
            == FESTIVAL_PHASE_INITIAL)
            UnpackFestivalBgTiles(gRoseSquareHarvestFestivalVisual);
        if (static_cast<MaryFestivalActivityPhase>(events.cooking_festival_active)
            == FESTIVAL_PHASE_INITIAL)
            UnpackFestivalBgTiles(gRoseSquareCookingFestivalVisual);
        if (static_cast<MaryFestivalActivityPhase>(events.cooking_festival_completed)
            == FESTIVAL_PHASE_INITIAL)
            UnpackFestivalBgTiles(gRoseSquareCookingFestivalVisual);
        if (static_cast<MaryFestivalActivityPhase>(events.spring_festival_horse_race_festival_active)
            == FESTIVAL_PHASE_INITIAL) {
            UnpackFestivalBgTiles(gRoseSquareContestReceptionVisual);
            UnpackFestivalBgTiles(gRoseSquareHorseRaceVisual);
        }
        if (static_cast<MaryFestivalActivityPhase>(events.chicken_festival_active)
            == FESTIVAL_PHASE_INITIAL)
            UnpackFestivalBgTiles(gRoseSquareChickenFestivalVisual);
        if (static_cast<MaryFestivalActivityPhase>(events.cow_festival_session_state)
            == FESTIVAL_PHASE_INITIAL)
            UnpackFestivalBgTiles(gRoseSquareContestReceptionVisual);
        if (static_cast<MaryFestivalActivityPhase>(events.fall_festival_horse_race_festival_active)
            == FESTIVAL_PHASE_INITIAL) {
            UnpackFestivalBgTiles(gRoseSquareContestReceptionVisual);
            UnpackFestivalBgTiles(gRoseSquareHorseRaceVisual);
        }
        if (static_cast<MaryFestivalActivityPhase>(events.sheep_festival_active)
            == FESTIVAL_PHASE_INITIAL)
            UnpackFestivalBgTiles(gRoseSquareContestReceptionVisual);
        if (static_cast<MaryFestivalActivityPhase>(events.new_year_rice_cake_festival_event_state)
            == FESTIVAL_PHASE_INITIAL) {
            UnpackFestivalBgTiles(gRoseSquareRiceCakeFestivalVisual);
            UnpackFestivalBgTiles(gRoseSquareCookingFestivalVisual);
        }
        break;
    }

    SavedMapTreeNode * node = GetFirstSavedMapTreeNode(&saved_tree);
    SavedMapTreeNode * end = GetSavedMapTreeEnd(&saved_tree);

    // Compare the iterator result as a boolean to retain the Thumb loop test.
    while ((node != end) == true) {
        u16 selection = GetSavedMapFieldItemArchiveSelection(
            static_cast<FieldItemKind>(node->entry.key), 0);
        IndexedResourceGroupResult group = ResolveIndexedResourceGroup(&archive, selection);
        DmaTransferDescriptor transfer;
        IndexedResourceTileUnit const * data = group.tiles.GetData();
        u32 tile = node->entry.slot.tile_index;
        u32 count = group.tiles.GetByteCount();
        transfer.SetCopy(data, BG_VRAM_TILES[tile], count);

        // The zero displacement keeps the descriptor address separate across SetCopy.
        u32 const offset = static_cast<u16>(reinterpret_cast<uptr>(&queue)) >> 16;
        queue.PushBack(*(&transfer + offset));
        node = static_cast<SavedMapTreeNode *>(NextRedBlackTreeNode(node));
    }
}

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
