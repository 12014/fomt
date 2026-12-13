#include "saved_map_graphics.hh"
#include "field_item_data.hh"

FieldRenderSeasonalRecordRange const gFieldRenderSeasonalRecordRanges[NUM_SEASONS] = {
        { FIELD_ITEM_RECORD_SPRING_BEGIN, FIELD_ITEM_RECORD_SPRING_END },
        { FIELD_ITEM_RECORD_SUMMER_BEGIN, FIELD_ITEM_RECORD_SUMMER_END },
        { FIELD_ITEM_RECORD_FALL_BEGIN, FIELD_ITEM_RECORD_FALL_END },
        { FIELD_ITEM_RECORD_WINTER_BEGIN, FIELD_ITEM_RECORD_WINTER_END },
    };

// The tile loader and daytime palettes use the first selection.
// The nighttime palette loader uses the second.
u16 const gSavedMapFieldItemArchiveSelections[FIELD_ITEM_TOY + 1][2] = {
    /* FIELD_ITEM_BAMBOO_SHOOT       */ { 0x0032, 0x0033 },
    /* FIELD_ITEM_WILD_GRAPES        */ { 0x0135, 0x0136 },
    /* FIELD_ITEM_MUSHROOM           */ { 0x0132, 0x0133 },
    /* FIELD_ITEM_POISONOUS_MUSHROOM */ { 0x00F5, 0x00F6 },
    /* FIELD_ITEM_TRUFFLE            */ { 0x0119, 0x011A },
    /* FIELD_ITEM_BLUE_GRASS         */ { 0x0041, 0x0042 },
    /* FIELD_ITEM_GREEN_GRASS        */ { 0x00D8, 0x00D9 },
    /* FIELD_ITEM_RED_GRASS          */ { 0x0178, 0x0179 },
    /* FIELD_ITEM_YELLOW_GRASS       */ { 0x01EA, 0x01EB },
    /* FIELD_ITEM_ORANGE_GRASS       */ { 0x0142, 0x0143 },
    /* FIELD_ITEM_PURPLE_GRASS       */ { 0x0165, 0x0166 },
    /* FIELD_ITEM_INDIGO_GRASS       */ { 0x0100, 0x0101 },
    /* FIELD_ITEM_WHITE_GRASS        */ { 0x01D9, 0x01DA },
    /* FIELD_ITEM_APPLE              */ { 0x0008, 0x0009 },
    /* FIELD_ITEM_MOON_DROP          */ { 0x012F, 0x0130 },
    /* FIELD_ITEM_PINK_CAT           */ { 0x0151, 0x0152 },
    /* FIELD_ITEM_MAGIC_BLUE         */ { 0x0110, 0x0111 },
    /* FIELD_ITEM_TOY                */ { 0x01C4, 0x01C5 },
};

// These native readers use the real saved-image and map-selection APIs.
// Keep their implementation dependencies after the physically earlier tables.
#include "calendar.hh"
#include "world_saved_map.hh"
#include "game_state.hh"
#include "map_data.hh"
#include "map_selection.h"
#include "hardware_dma.hh"

u16 GetSavedMapFieldItemArchiveSelection(FieldItemKind kind, u8 use_night_palette)
{
    return gSavedMapFieldItemArchiveSelections[kind][use_night_palette];
}

EC u32 SelectSavedWorldMapData(GameSceneSavedMap * map)
{
    u32 season = GetCalendarEffectiveSeason(map->save->clock.calendar);
    u32 house = map->save->farm.farm_house.GetUpgradeLevel();
    u32 coop = map->save->farm.coop.GetUpgradeLevel();
    u32 barn = map->save->farm.barn.GetUpgradeLevel();
    return SelectMapDataId(map->map, season, house, coop, barn);
}

#include "hardware_dma.hh"
void CopyFarmMapTileAttributes(GameSceneWorldMap * map, u32 destination)
{
    if (destination == 0)
        return;
    if (map->map != MAP_FARM)
        return;
    CopyHardwareDma3(map->tile_attributes, (void *)destination, 0xB000);
}

#include "world_map.hh"
#include "map_data.hh"
u8 GetWorldMapEnvironment(GameSceneWorldMap * map)
{
    return GetMapData(map->map_data_id)->environment;
}
