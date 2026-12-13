#ifndef SAVED_MAP_GRAPHICS_HH
#define SAVED_MAP_GRAPHICS_HH

#include "prelude.h"
#include "fomt_constants.hh"
#include "field_item_records.h"

struct GameSceneSavedMap;
struct GameSceneWorldMap;

// agbcp pads an ordinary two-u8 aggregate. The ROM stores each range in two
// bytes, so keep the necessary layout constraint directly at the type.
struct __attribute__((packed)) FieldRenderSeasonalRecordRange
{
    u8 first_record_index;
    u8 past_last_record_index;
};

extern FieldRenderSeasonalRecordRange const gFieldRenderSeasonalRecordRanges[NUM_SEASONS];
extern u16 const gSavedMapFieldItemArchiveSelections[FIELD_ITEM_TOY + 1][2];

EXTERN_C
u16 GetSavedMapFieldItemArchiveSelection(FieldItemKind kind, u8 use_night_palette);
void CopyFarmMapTileAttributes(GameSceneWorldMap * map, u32 destination);
u8 GetWorldMapEnvironment(GameSceneWorldMap * map);
EXTERN_C_END

#endif // SAVED_MAP_GRAPHICS_HH
