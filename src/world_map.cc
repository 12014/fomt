#include "calendar.hh"
#include "hardware_blend.hh"
#include "map_terrain.hh"
#include "world_map.hh"
#include "map_patch_flags.hh"
#include "compression.hh"
#include "actor.hh"
#include "map_data.hh"
#include "map_selection.h"
#include "field_render_rect_descriptors.hh"
#include "field_render_resource_data.hh"
#include "hardware_dma.hh"
#include "hardware_context.hh"
#include "hardware_dma_queue.hh"
#include "resource_archive.hh"
#include "time_of_day_types.hh"
#include "gbasvc.h"
#include "gbaio.h"
#include <string.h>
#include <algorithm>

GameSceneWorldMap::GameSceneWorldMap()
    : map(MAP_NONE), map_data_id(MAP_DATA_COUNT), x(), y(),
      tiles_changed(0), view_changed(false), time_palette_changed(false),
      tile_attributes(nullptr), shipment_box_animation_frames(0), movement_frames(0)
{
    for (u32 layer = 0; layer < ARRAY_COUNT(time_palette_buffers); ++layer)
        time_palette_buffers[layer] = new IndexedResourcePaletteBank[TIME_PALETTE_BANK_COUNT];
    for (u32 layer = 0; layer < ARRAY_COUNT(tile_layers); ++layer)
        tile_layers[layer] = new u16[0x3C80];
    tile_attributes = new FieldRenderTileAttributes[0x3C80];
}

GameSceneWorldMap::~GameSceneWorldMap()
{
    delete[] tile_attributes;
    for (u32 layer = 0; layer < ARRAY_COUNT(tile_layers); ++layer)
        delete[] tile_layers[layer];
    for (u32 layer = 0; layer < ARRAY_COUNT(time_palette_buffers); ++layer)
        delete[] time_palette_buffers[layer];
}

void GameSceneWorldMap::Update()
{
    GameSceneWorldMap * map = this;
    if (map->movement_frames != 0) {
        map->x.q16 += map->step_x_q16;
        map->y.q16 += map->step_y_q16;
        --map->movement_frames;
        map->view_changed = true;
    }
    // These are layout indices, not the logical MAP_* identifiers.
    switch (map->map_data_id) {
    case 14:
        map->mothers_hill_water_animation.Tick(gMothersHillWaterSurfaceTileAnimation);
        map->mothers_hill_waterfall_animation.Tick(gMothersHillWaterfallTileAnimation);
        map->mothers_hill_hot_spring_animation.Tick(gMothersHillHotSpringTileAnimation);
        break;
    case 15:
        map->mothers_hill_water_animation.Tick(gMothersHillWaterSurfaceWinterTileAnimation);
        map->mothers_hill_waterfall_animation.Tick(gMothersHillWaterfallWinterTileAnimation);
        map->mothers_hill_hot_spring_animation.Tick(gMothersHillHotSpringWinterTileAnimation);
        break;
    case 60:
        map->lake_mine_water_animation.Tick(gLakeMineEntranceWaterTileAnimation);
        break;
    case 31:
        map->church_side_wall_animation.Tick(gChurchSideWallTileAnimation);
        break;
    case 8:
        map->mineral_beach_surf_animation.Tick(gMineralBeachSurfTileAnimation);
        break;
    case 9:
        map->mineral_beach_surf_animation.Tick(gMineralBeachSurfWinterTileAnimation);
        break;
    case 6:
        map->south_town_river_animation.Tick(gSouthTownRiverTileAnimation);
        map->south_town_platform_animation.Tick(gSouthTownRiversidePlatformTileAnimation);
        break;
    case 7:
        map->south_town_river_animation.Tick(gSouthTownRiverWinterTileAnimation);
        map->south_town_platform_animation.Tick(gSouthTownRiversidePlatformWinterTileAnimation);
        break;
    case 0:
    case MAP_DATA_TUTORIAL_CROP_FIELD:
    case MAP_DATA_TUTORIAL_PASTURE:
        map->farm_river_animation.Tick(gFarmRiverTileAnimation);
        map->farm_west_riverbank_animation.Tick(gFarmWestRiverbankTileAnimation);
        break;
    case 1:
        map->farm_river_animation.Tick(gFarmRiverWinterTileAnimation);
        map->farm_west_riverbank_animation.Tick(gFarmWestRiverbankWinterTileAnimation);
        break;
    }
}

void GameSceneWorldMap::Draw(HardwareDmaQueue & queue, HardwareDisplayState & display,
    HardwareLinkedList & commands)
{
    if (view_changed) {
        MapData const * layout = GetMapData(map_data_id);
        i32 camera_x = x.parts.integer;
        i32 camera_y = y.parts.integer;
        i32 width = layout->width;
        i32 source_index = camera_x / 8 + camera_y / 8 * width;
        for (u32 layer = 0; layer < ARRAY_COUNT(tile_layers); ++layer) {
            u16 const * tiles = tile_layers[layer];
            if (tiles != nullptr) {
                u32 control_register = gWorldMapViewportControlRegisters[layer];
                u32 priority = gWorldMapViewportPriorities[layer];
                u32 screen_block = gWorldMapViewportScreenBlocks[layer];
                WriteHardwareDisplayRegister(display, control_register,
                    priority | ((BGCNT_SCREENBASE(screen_block) & BGCNT_SCREENBASE(31))
                        | BGCNT_MOSAIC));
                WriteHardwareDisplayRegister(display, gWorldMapViewportHorizontalScrollRegisters[layer], camera_x % 8);
                WriteHardwareDisplayRegister(display, gWorldMapViewportVerticalScrollRegisters[layer], camera_y % 8);
                viewport_command.layers[layer].source = tiles + source_index;
                viewport_command.layers[layer].destination = BG_SCREEN_BLOCKS[screen_block];
            } else {
                viewport_command.layers[layer].source = nullptr;
            }
        }
        viewport_command.source_width = width;
        commands.Append(&viewport_command);
        view_changed = false;
    }
    if (tiles_changed) {
        LoadTiles(queue);
        tiles_changed = 0;
    }
    if (time_palette_changed) {
        QueueHardwareDmaTransfer(&queue, time_palette_buffers[2],
            BG_PLTT_BANKS[1], TIME_PALETTE_BANK_COUNT * sizeof(IndexedResourcePaletteBank));
        time_palette_changed = false;
    }
    switch (map_data_id) {
    case 14:
        QueueMapAnimationFrame(mothers_hill_water_animation, this, gMothersHillWaterSurfaceTileAnimation, queue);
        QueueMapAnimationFrame(mothers_hill_waterfall_animation, this, gMothersHillWaterfallTileAnimation, queue);
        QueueMapAnimationFrame(mothers_hill_hot_spring_animation, this, gMothersHillHotSpringTileAnimation, queue);
        break;
    case 15:
        QueueMapAnimationFrame(mothers_hill_water_animation, this, gMothersHillWaterSurfaceWinterTileAnimation, queue);
        QueueMapAnimationFrame(mothers_hill_waterfall_animation, this, gMothersHillWaterfallWinterTileAnimation, queue);
        QueueMapAnimationFrame(mothers_hill_hot_spring_animation, this, gMothersHillHotSpringWinterTileAnimation, queue);
        break;
    case 60:
        QueueMapAnimationFrame(lake_mine_water_animation, this, gLakeMineEntranceWaterTileAnimation, queue);
        break;
    case 31:
        QueueMapAnimationFrame(church_side_wall_animation, this, gChurchSideWallTileAnimation, queue);
        break;
    case 8:
        QueueMapAnimationFrame(mineral_beach_surf_animation, this, gMineralBeachSurfTileAnimation, queue);
        break;
    case 9:
        QueueMapAnimationFrame(mineral_beach_surf_animation, this, gMineralBeachSurfWinterTileAnimation, queue);
        break;
    case 6:
        QueueMapAnimationFrame(south_town_river_animation, this, gSouthTownRiverTileAnimation, queue);
        QueueMapAnimationFrame(south_town_platform_animation, this, gSouthTownRiversidePlatformTileAnimation, queue);
        break;
    case 7:
        QueueMapAnimationFrame(south_town_river_animation, this, gSouthTownRiverWinterTileAnimation, queue);
        QueueMapAnimationFrame(south_town_platform_animation, this, gSouthTownRiversidePlatformWinterTileAnimation, queue);
        break;
    case 0:
    case MAP_DATA_TUTORIAL_CROP_FIELD:
    case MAP_DATA_TUTORIAL_PASTURE:
        if (shipment_box_animation_frames) {
            --shipment_box_animation_frames;
            if (shipment_box_animation_frames == 0)
                QueueMapTilePatch(this, gFarmShipmentBoxDepositTilePatch, 0, queue);
            else if (shipment_box_animation_frames == 10)
                QueueMapTilePatch(this, gFarmShipmentBoxDepositTilePatch, 1, queue);
        }
        QueueMapAnimationFrame(farm_river_animation, this, gFarmRiverTileAnimation, queue);
        QueueMapAnimationFrame(farm_west_riverbank_animation, this, gFarmWestRiverbankTileAnimation, queue);
        break;
    case 1:
        if (shipment_box_animation_frames) {
            --shipment_box_animation_frames;
            if (shipment_box_animation_frames == 0)
                QueueMapTilePatch(this, gFarmShipmentBoxDepositWinterTilePatch, 0, queue);
            else if (shipment_box_animation_frames == 10)
                QueueMapTilePatch(this, gFarmShipmentBoxDepositWinterTilePatch, 1, queue);
        }
        QueueMapAnimationFrame(farm_river_animation, this, gFarmRiverWinterTileAnimation, queue);
        QueueMapAnimationFrame(farm_west_riverbank_animation, this, gFarmWestRiverbankWinterTileAnimation, queue);
        break;
    case 36:
    case 37:
    case 38:
    case 39:
    case MAP_DATA_TUTORIAL_CHICKEN_COOP:
    case MAP_DATA_TUTORIAL_BARN:
        if (shipment_box_animation_frames) {
            --shipment_box_animation_frames;
            if (shipment_box_animation_frames == 0)
                QueueMapTilePatch(this, gIndoorShipmentBoxDepositTilePatch, 0, queue);
            else if (shipment_box_animation_frames == 10)
                QueueMapTilePatch(this, gIndoorShipmentBoxDepositTilePatch, 1, queue);
        }
        break;
    }
}

bool MapViewportTilemapCommand::Run()
{
    u32 source_stride = source_width * sizeof(u16);
    volatile HardwareDmaRegisters * registers = &REG_DMA3;
    for (u32 layer = 0; layer < ARRAY_COUNT(layers); ++layer) {
        u16 const * input = layers[layer].source;
        if (input != nullptr) {
            u8 const * source = reinterpret_cast<u8 const *>(input);
            u16 * destination = layers[layer].destination;
            u16 * end = destination + 32 * 21;
            do {
                WriteHardwareDmaRegisters(source, destination,
                    (static_cast<u32>(DMA_ENABLE) << 16) | 31, registers);
                source += source_stride;
                destination += 32;
            } while (destination != end);
        }
    }
    return false;
}

void GameSceneWorldMap::SetLocation(Location const & location, i32 period,
    u32 first_weight, u32 second_weight)
{
    map = location.GetMap();
    x.q16 = location.GetX() << 16;
    y.q16 = location.GetY() << 16;
    RefreshAppearance(period, first_weight, second_weight);
    SetWorldMapCameraPosition(this, location.GetX(), location.GetY());
}

void GameSceneWorldMap::RefreshAppearance(i32 period, u32 first_weight, u32 second_weight)
{
    map_data_id = SelectMapData();
    MapData const * data = GetMapData(map_data_id);
    if (data->GetTerrainIndices() != nullptr && data->terrain_attributes != nullptr) {
        for (u32 row = 0; row < data->height; ++row) {
            for (u32 column = 0; column < data->width; ++column) {
                u32 index = column + row * data->width;
                u8 attribute = data->GetTerrainIndices()[index];
                tile_attributes[index] = data->terrain_attributes[attribute];
            }
        }
    } else {
        FieldRenderTileAttributes empty = { { false, false, 0, 0 } };
        std::fill(tile_attributes, tile_attributes + 0x3C80, empty);
    }
    LoadTilemaps();
    SetWorldMapTimeOfDayPalette(*this, period);
    BlendTimeOfDayPalettes(first_weight, second_weight);
    tiles_changed = 1;
    farm_river_animation.ResetFrame();
    farm_west_riverbank_animation.ResetFrame();
    south_town_river_animation.ResetFrame();
    south_town_platform_animation.ResetFrame();
    mothers_hill_water_animation.ResetFrame();
    mothers_hill_waterfall_animation.ResetFrame();
    mothers_hill_hot_spring_animation.ResetFrame();
    mineral_beach_surf_animation.ResetFrame();
    lake_mine_water_animation.ResetFrame();
    church_side_wall_animation.ResetFrame();
    shipment_box_animation_frames = 0;
}

EC Vec2 ClampWorldMapCameraPosition(GameSceneWorldMap const * map, i32 x, i32 y)
{
    i32 old_x = map->x.parts.integer;
    i32 old_y = map->y.parts.integer;
    i32 center_x = old_x + 120;
    i32 center_y = old_y + 80;
    MapData const * data = GetMapData(map->map_data_id);
    i32 width = data->width * 8;
    i32 height = data->height * 8;
    i32 dx = x - center_x;
    i32 dy = y - center_y;
    i32 next_x = old_x + dx;
    if (next_x < 0)
        next_x = 0;
    else if (next_x > width - 240)
        next_x = width - 240;
    i32 next_y = old_y + dy;
    if (next_y < 0)
        next_y = 0;
    else if (next_y > height - 160)
        next_y = height - 160;
    return Vec2(next_x, next_y);
}

EC void SetWorldMapCameraPosition(GameSceneWorldMap * map, i32 x, i32 y)
{
    Vec2 target;
    target = ClampWorldMapCameraPosition(map, x, y);
    Vec2 const & position = target;
    if (map->x.parts.integer != position.x) {
        map->view_changed = true;
        map->x.q16 = position.x << 16;
    }
    i32 current_y = map->y.parts.integer;
    if (current_y != position.y) {
        map->view_changed = true;
        map->y.q16 = position.y << 16;
    }
}

EC void PanWorldMapCameraTo(GameSceneWorldMap * map, i32 x, i32 y, u32 speed)
{
    Vec2 target;
    target = ClampWorldMapCameraPosition(map, x, y);
    Vec2 const & position = target;
    if (speed == 0)
        speed = 1;
    i32 old_x = map->x.parts.integer;
    i32 dx = position.x - old_x;
    i32 old_y = map->y.parts.integer;
    i32 dy = position.y - old_y;
    if (dx != 0 || dy != 0) {
        u32 squared = dx * dx + dy * dy;
        i32 shift = 0;
        while ((squared << (shift * 2)) <= 0x3FFFFFFF)
            ++shift;
        squared <<= shift * 2;
        i32 distance = Sqrt(squared) >> shift;
        i32 frames = static_cast<u32>(distance) / speed;
        if (frames == 0)
            frames = 1;
        map->step_x_q16 = ((position.x << 16) - map->x.q16) / frames;
        map->step_y_q16 = ((position.y << 16) - map->y.q16) / frames;
        map->movement_frames = frames;
    } else {
        map->movement_frames = 0;
    }
}

EC bool IsWorldMapCameraMovementComplete(GameSceneWorldMap const * map)
{
    return map->movement_frames == 0;
}

EC void QueueMapTilePatch(GameSceneWorldMap *,
    FarmHouseTilePatchDescriptor const & patch, u32 frame, HardwareDmaQueue & queue)
{
    // The unused receiver and unchecked frame number preserve the native ABI.
    MapTilePatchFrameHeader const * header = patch.frames;
    u32 tile_count = header->tiles_per_frame;
    u8 const * data = reinterpret_cast<u8 const *>(header + 1);
    data += tile_count * frame * TILE_SIZE_4BPP;
    u32 destination_tile = patch.destination_tile;
    u32 byte_count = tile_count * TILE_SIZE_4BPP;
    DmaTransferDescriptor transfer;
    transfer.SetCopy(data, BG_VRAM_TILES[destination_tile], byte_count);
    queue.PushBack(transfer);
}

EC void ApplyMapTilePatch(GameSceneWorldMap * map,
    FieldRenderRectDescriptor const & patch, u32 x, u32 y)
{
    u32 map_width = GetMapData(map->map_data_id)->width;
    u32 width = patch.width;
    u32 height = patch.height;
    u16 const * const * tilemaps = patch.tilemap_layers;
    for (u32 layer = 0; layer < 3; ++layer) {
        if (tilemaps[layer] != nullptr) {
            for (u32 row = 0; row < height; ++row) {
                memcpy(map->tile_layers[layer] + x + (y + row) * map_width,
                    tilemaps[layer] + row * width,
                    width * sizeof(u16));
            }
        }
    }
    if (patch.terrain_indices != nullptr && patch.terrain_attributes != nullptr) {
        for (u32 row = 0; row < height; ++row) {
            u8 const * source = patch.terrain_indices + row * width;
            FieldRenderTileAttributes * destination = map->tile_attributes + x + (y + row) * map_width;
            for (u32 column = 0; column < width; ++column) {
                *destination++ = patch.terrain_attributes[*source++];
            }
        }
    }
}

void GameSceneWorldMap::LoadTilemaps()
{
    GameSceneWorldMap & map = *this;
    MapData const * data = GetMapData(map.map_data_id);
    u32 layer = 0;
    u16 ** destination = map.tile_layers;
    for (; layer < 3; ++destination, ++layer) {
        u8 const * source = data->tilemaps[layer];
        if (source != nullptr)
            Unpack(source, *destination);
        else
            FillHardwareDma3(0x03FF03FF, *destination, static_cast<u32>(data->width) * (data->height << 1));
    }
    map.view_changed = true;
}

EC void SetWorldMapTimeOfDayPalette(GameSceneWorldMap & map, i32 period)
{
    switch (period) {
    case TIME_OF_DAY_PERIOD_NIGHT:
        map.LoadTimeOfDayPalette(TIME_OF_DAY_PERIOD_NIGHT, 0);
        map.LoadTimeOfDayPalette(TIME_OF_DAY_PERIOD_MORNING, 1);
        break;
    case TIME_OF_DAY_PERIOD_MORNING:
        map.LoadTimeOfDayPalette(TIME_OF_DAY_PERIOD_MORNING, 0);
        map.LoadTimeOfDayPalette(TIME_OF_DAY_PERIOD_AFTERNOON, 1);
        break;
    case TIME_OF_DAY_PERIOD_AFTERNOON:
        map.LoadTimeOfDayPalette(TIME_OF_DAY_PERIOD_AFTERNOON, 0);
        map.LoadTimeOfDayPalette(TIME_OF_DAY_PERIOD_EVENING, 1);
        break;
    case TIME_OF_DAY_PERIOD_EVENING:
        map.LoadTimeOfDayPalette(TIME_OF_DAY_PERIOD_EVENING, 0);
        map.LoadTimeOfDayPalette(TIME_OF_DAY_PERIOD_NIGHT, 1);
        break;
    }
    map.time_palette_changed = true;
}

void GameSceneWorldMap::LoadTimeOfDayPalette(i32 period, u32 buffer_index)
{
    GameSceneWorldMap & map = *this;
    MapData const * data = GetMapData(map.map_data_id);
    // The native loader first decodes the default palette even when the
    // selected period will decode that same resource again below.
    Unpack(data->palettes[0], map.time_palette_buffers[buffer_index]);
    switch (period) {
    case TIME_OF_DAY_PERIOD_MORNING:
    case TIME_OF_DAY_PERIOD_AFTERNOON:
    case TIME_OF_DAY_PERIOD_EVENING:
        Unpack(data->palettes[0], map.time_palette_buffers[buffer_index]);
        break;
    case TIME_OF_DAY_PERIOD_NIGHT:
        Unpack(data->palettes[1], map.time_palette_buffers[buffer_index]);
        break;
    }
}

void GameSceneWorldMap::BlendTimeOfDayPalettes(u32 first_weight, u32 second_weight)
{
    u32 bank = 0;
    u32 first_bits = first_weight & 31;
    IndexedResourcePaletteBank const * second = time_palette_buffers[1];
    IndexedResourcePaletteBank const * first = time_palette_buffers[0];
    IndexedResourcePaletteBank * destination = time_palette_buffers[2];
    i32 second_bits = static_cast<u8>(static_cast<i32>(second_weight) & 31) << 5;

    // The native call leaves the upper 22 bits unspecified. Keep the
    // register's existing bits and write both weights before each call.
    register u32 incoming asm("r5");
    __asm__ volatile ("" : "=l"(incoming));
    Rgb5BlendWeights weights;
    reinterpret_cast<u32 &>(weights) = incoming;
    for (; bank < TIME_PALETTE_BANK_COUNT; ++bank) {
        u8 & low_byte = reinterpret_cast<u8 &>(weights);
        u32 narrow = (static_cast<i8>(low_byte) & ~31) | first_bits;
        low_byte = narrow;
        u16 & low_halfword = reinterpret_cast<u16 &>(weights);
        narrow = (static_cast<i16>(low_halfword) & ~0x3e0) | second_bits;
        low_halfword = narrow;
        BlendRgb5PaletteBank(destination->colors, first->colors, second->colors, weights);
        ++second;
        ++first;
        ++destination;
    }
    time_palette_changed = true;
}

void GameSceneWorldMap::LoadTiles(HardwareDmaQueue &)
{
    GameSceneWorldMap & map = *this;
    MapData const * data = GetMapData(map.map_data_id);
    Unpack(data->tiles, BG_CHAR_BLOCKS[0]);
}

EC bool CanLeaveBeachFootprints(GameSceneWorldMap * map, Location const & location)
{
    if (location.GetMap() != MAP_MINERAL_BEACH || map->map != MAP_MINERAL_BEACH
        || map->map_data_id != MAP_DATA_MINERAL_BEACH)
        return false;

    Vec2 position(location.GetX() / 8, location.GetY() / 8);
    u32 width = GetMapData(MAP_DATA_MINERAL_BEACH)->width;
    for (u32 layer = 0; layer < 3; ++layer) {
        u16 const * column = map->tile_layers[2 - layer] + position.x;
        column += position.y * width;
        u32 tile = *column & 0x3FF;
        if (tile != 0x3FF) {
            if (tile - 0x58 <= 0x3C || tile <= 0x33)
                return true;
            return false;
        }
    }
    return false;
}

EC void ClearWorldMapTileRectangle(GameSceneWorldMap * map, u32 layer,
    Vec2 const & position, u32 width, u32 height)
{
    u32 map_width = GetMapData(map->map_data_id)->width;
    for (u32 row = 0; row < height; ++row) {
        for (u32 column = 0; column < width; ++column) {
            u32 index = position.x + column + (position.y + row) * map_width;
            u16 & tile = map->tile_layers[layer][index];
            tile = 0x3FF;
            map->tile_attributes[index].fields.blocks_movement = false;
            map->tile_attributes[index].fields.interaction_script_id = 0;
        }
    }
    map->view_changed = true;
}

EC void StartWorldMapShipmentBoxAnimation(GameSceneWorldMap * map)
{
    map->shipment_box_animation_frames = 0x14;
}

struct PACKED FeedTroughTilePosition
{
    u8 x;
    u8 y;
};

struct FieldRenderPatchArgumentData
{
    u8 coop_feed_x[8];
    u8 tutorial_chicken_coop_feed_x[4];
    FeedTroughTilePosition barn_pregnancy_feed[16];
    // The basic and expanded barns use 16 positions starting at entries 0 and 8.
    FeedTroughTilePosition barn_feed[24];
    u8 tutorial_barn_feed_x[4];
};

extern FieldRenderPatchArgumentData const gFieldRenderPatchArgumentData;

EC void RefreshCoopFeedTrough(GameSceneWorldMap * map, u32 index)
{
    switch (static_cast<i32>(map->map_data_id)) {
    case MAP_DATA_CHICKEN_COOP:
    case MAP_DATA_CHICKEN_COOP_UPGRADE_1:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_COOP_FEED_TROUGH],
            gFieldRenderPatchArgumentData.coop_feed_x[index], 8);
        break;
    case MAP_DATA_TUTORIAL_CHICKEN_COOP:
    {
        FieldRenderRectDescriptor const & patch = gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_COOP_FEED_TROUGH];
        u8 const * coordinates = gFieldRenderPatchArgumentData.tutorial_chicken_coop_feed_x;
        ApplyMapTilePatch(map, patch,
            coordinates[index], 4);
        break;
    }
    }
    map->view_changed = true;
}

EC void RefreshBarnFeedTrough(GameSceneWorldMap * map, u32 trough)
{
    switch (static_cast<i32>(map->map_data_id)) {
    case MAP_DATA_BARN:
        if (trough >= BARN_PREGNANCY_FEED_TROUGH_NORTH) {
            FieldRenderRectDescriptor const & patch =
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_BARN_FEED_TROUGH];
            u8 const * coordinates =
                reinterpret_cast<u8 const *>(&gFieldRenderPatchArgumentData.barn_pregnancy_feed);
            u32 byte_offset = (trough - BARN_PREGNANCY_FEED_TROUGH_NORTH) * sizeof(FeedTroughTilePosition);
            u32 x = coordinates[byte_offset];
            u8 const * y_coordinates = coordinates + offsetof(FeedTroughTilePosition, y);
            u32 y = y_coordinates[byte_offset];
            ApplyMapTilePatch(map, patch, x, y);
            break;
        }
        {
            FieldRenderRectDescriptor const & patch =
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_BARN_FEED_TROUGH];
            u8 const * coordinates =
                reinterpret_cast<u8 const *>(&gFieldRenderPatchArgumentData.barn_feed);
            u32 byte_offset = trough * sizeof(FeedTroughTilePosition);
            u32 x = coordinates[byte_offset];
            u8 const * y_coordinates = coordinates + offsetof(FeedTroughTilePosition, y);
            u32 y = y_coordinates[byte_offset];
            ApplyMapTilePatch(map, patch, x, y);
        }
        break;
    case MAP_DATA_BARN_UPGRADE_1:
        if (trough >= BARN_PREGNANCY_FEED_TROUGH_NORTH) {
            FieldRenderRectDescriptor const & patch =
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_BARN_FEED_TROUGH];
            u8 const * coordinates =
                reinterpret_cast<u8 const *>(&gFieldRenderPatchArgumentData.barn_pregnancy_feed);
            u32 byte_offset = (trough - BARN_PREGNANCY_FEED_TROUGH_NORTH) * sizeof(FeedTroughTilePosition);
            u32 x = coordinates[byte_offset];
            u8 const * y_coordinates = coordinates + offsetof(FeedTroughTilePosition, y);
            u32 y = y_coordinates[byte_offset];
            ApplyMapTilePatch(map, patch, x, y);
            break;
        }
        {
            FieldRenderRectDescriptor const & patch =
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_BARN_FEED_TROUGH];
            u8 const * coordinates =
                reinterpret_cast<u8 const *>(&gFieldRenderPatchArgumentData.barn_feed)
                + BARN_FEED_TROUGH_NORTH_ROW_SLOT_05 * sizeof(FeedTroughTilePosition);
            u32 byte_offset = trough * sizeof(FeedTroughTilePosition);
            u32 x = coordinates[byte_offset];
            u8 const * y_coordinates = coordinates + offsetof(FeedTroughTilePosition, y);
            u32 y = y_coordinates[byte_offset];
            ApplyMapTilePatch(map, patch, x, y);
        }
        break;
    case MAP_DATA_TUTORIAL_BARN:
        {
            FieldRenderRectDescriptor const & patch =
                gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_BARN_FEED_TROUGH];
            u8 const * tutorial_coordinates = gFieldRenderPatchArgumentData.tutorial_barn_feed_x;
            ApplyMapTilePatch(map, patch, tutorial_coordinates[trough], 5);
        }
        break;
    }
    map->view_changed = true;
}

EC void PrepareWorldMapClockMenu(GameSceneWorldMap * map)
{
    switch (static_cast<i32>(map->map_data_id)) {
    case MAP_DATA_FARMHOUSE:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_CLOCK_MENU], 0x19, 0xF);
        break;
    case MAP_DATA_FARMHOUSE_UPGRADE_1:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_CLOCK_MENU], 0x28, 0xF);
        break;
    case MAP_DATA_FARMHOUSE_UPGRADE_2:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_CLOCK_MENU], 0x36, 0xF);
        break;
    }
    map->view_changed = true;
}

EC void RestoreWorldMapAfterClockMenu(GameSceneWorldMap * map)
{
    switch (static_cast<i32>(map->map_data_id)) {
    case MAP_DATA_FARMHOUSE:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_CLOCK_RESTORE], 0x19, 0xF);
        break;
    case MAP_DATA_FARMHOUSE_UPGRADE_1:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_CLOCK_RESTORE], 0x28, 0xF);
        break;
    case MAP_DATA_FARMHOUSE_UPGRADE_2:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_CLOCK_RESTORE], 0x36, 0xF);
        break;
    }
    map->view_changed = true;
}

EC void PrepareWorldMapCookingMenu(GameSceneWorldMap * map)
{
    switch (static_cast<i32>(map->map_data_id)) {
    case MAP_DATA_FARMHOUSE_UPGRADE_1:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_COOKING_MENU], 0xB, 3);
        break;
    case MAP_DATA_FARMHOUSE_UPGRADE_2:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_COOKING_MENU], 0x13, 3);
        break;
    }
    map->view_changed = true;
}

EC void RestoreWorldMapAfterCookingMenu(GameSceneWorldMap * map)
{
    switch (static_cast<i32>(map->map_data_id)) {
    case MAP_DATA_FARMHOUSE_UPGRADE_1:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_COOKING_RESTORE], 0xB, 3);
        break;
    case MAP_DATA_FARMHOUSE_UPGRADE_2:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_COOKING_RESTORE], 0x13, 3);
        break;
    }
    map->view_changed = true;
}

EC void PrepareWorldMapRecipeMenu(GameSceneWorldMap * map)
{
    switch (static_cast<i32>(map->map_data_id)) {
    case MAP_DATA_FARMHOUSE_UPGRADE_1:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_RECIPE_MENU], 0xF, 2);
        break;
    case MAP_DATA_FARMHOUSE_UPGRADE_2:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_RECIPE_MENU], 0x17, 2);
        break;
    }
    map->view_changed = true;
}

EC void RestoreWorldMapAfterRecipeMenu(GameSceneWorldMap * map)
{
    switch (static_cast<i32>(map->map_data_id)) {
    case MAP_DATA_FARMHOUSE_UPGRADE_1:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_RECIPE_RESTORE], 0xF, 2);
        break;
    case MAP_DATA_FARMHOUSE_UPGRADE_2:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_RECIPE_RESTORE], 0x17, 2);
        break;
    }
    map->view_changed = true;
}

EC void ShowWorldMapEmptyRecordPlayer(GameSceneWorldMap * map)
{
    switch (static_cast<i32>(map->map_data_id)) {
    case MAP_DATA_FARMHOUSE:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_RECORD_PLAYER_EMPTY], 1, 0x11);
        break;
    case MAP_DATA_FARMHOUSE_UPGRADE_1:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_RECORD_PLAYER_EMPTY], 0x10, 0x11);
        break;
    case MAP_DATA_FARMHOUSE_UPGRADE_2:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_RECORD_PLAYER_EMPTY], 0x18, 0x11);
        break;
    default:
        return;
    }
    map->view_changed = true;
}

EC void ShowWorldMapRecordPlayerWithAlbum(GameSceneWorldMap * map)
{
    switch (static_cast<i32>(map->map_data_id)) {
    case MAP_DATA_FARMHOUSE:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_RECORD_PLAYER_WITH_ALBUM], 1, 0x11);
        break;
    case MAP_DATA_FARMHOUSE_UPGRADE_1:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_RECORD_PLAYER_WITH_ALBUM], 0x10, 0x11);
        break;
    case MAP_DATA_FARMHOUSE_UPGRADE_2:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_FARMHOUSE_RECORD_PLAYER_WITH_ALBUM], 0x18, 0x11);
        break;
    default:
        return;
    }
    map->view_changed = true;
}

EC void RefreshWorldMapCoopIncubator(GameSceneWorldMap * map, u32 incubator)
{
    switch (static_cast<i32>(map->map_data_id)) {
    case MAP_DATA_TUTORIAL_CHICKEN_COOP:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_COOP_INCUBATOR], 1, 0xD);
        break;
    case MAP_DATA_CHICKEN_COOP:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_COOP_INCUBATOR], 1, 0x11);
        break;
    case MAP_DATA_CHICKEN_COOP_UPGRADE_1:
        ApplyMapTilePatch(map, gFieldRenderRectDescriptors[FIELD_RENDER_PATCH_COOP_INCUBATOR], 1, incubator == 0 ? 0x11 : 0xD);
        break;
    default:
        return;
    }
    map->view_changed = true;
}

u32 GameSceneWorldMap::SelectMapData()
{
    GameSceneWorldMap const * map = this;
    return SelectMapDataId(map->map, SEASON_SUMMER, 0, 0, 0);
}

EC FieldRenderTileAttributes * GetWorldMapTileAttributes(GameSceneWorldMap * map,
    u32 x, u32 y)
{
    u32 width = GetMapData(map->map_data_id)->width;
    return &map->tile_attributes[x + y * width];
}

EC u32 GetWorldMapDataId(GameSceneWorldMap const * map)
{
    return map->map_data_id;
}

EC u32 GetWorldMapId(GameSceneWorldMap const * map)
{
    return map->map;
}

EC i32 GetWorldMapViewY(GameSceneWorldMap const * map)
{
    return map->y.parts.integer;
}

EC i32 GetWorldMapViewX(GameSceneWorldMap const * map)
{
    return map->x.parts.integer;
}

// The three logical map layers use BG3, BG2 and BG1 respectively.
u32 const gWorldMapViewportScreenBlocks[3] = { 28, 29, 30 };
u32 const gWorldMapViewportPriorities[3] = { 3, 2, 1 };

u32 const gWorldMapViewportControlRegisters[3] = {
    REG_BASE + REG_OFFSET_BG3CNT, REG_BASE + REG_OFFSET_BG2CNT, REG_BASE + REG_OFFSET_BG1CNT,
};

u32 const gWorldMapViewportHorizontalScrollRegisters[3] = {
    REG_BASE + REG_OFFSET_BG3HOFS, REG_BASE + REG_OFFSET_BG2HOFS, REG_BASE + REG_OFFSET_BG1HOFS,
};

u32 const gWorldMapViewportVerticalScrollRegisters[3] = {
    REG_BASE + REG_OFFSET_BG3VOFS, REG_BASE + REG_OFFSET_BG2VOFS, REG_BASE + REG_OFFSET_BG1VOFS,
};

FieldRenderPatchArgumentData const gFieldRenderPatchArgumentData = {
        { 0x10, 0x13, 0x16, 0x19, 0x1C, 0x1F, 0x22, 0x25 },
        { 0x10, 0x13, 0x16, 0x19 },
        {
            { 0x03, 0x08 },
            { 0x03, 0x14 },
            { 0x00, 0x00 },
            { 0x00, 0x00 },
            { 0x00, 0x00 },
            { 0x00, 0x00 },
            { 0x00, 0x00 },
            { 0x00, 0x00 },
            { 0x00, 0x00 },
            { 0x00, 0x00 },
            { 0x00, 0x00 },
            { 0x00, 0x00 },
            { 0x00, 0x00 },
            { 0x00, 0x00 },
            { 0x00, 0x00 },
            { 0x00, 0x00 },
        },
        {
            { 0x1A, 0x08 }, { 0x1F, 0x08 }, { 0x24, 0x08 }, { 0x29, 0x08 },
            { 0x1A, 0x14 }, { 0x1F, 0x14 }, { 0x24, 0x14 }, { 0x29, 0x14 },
            { 0x1A, 0x08 }, { 0x1F, 0x08 }, { 0x24, 0x08 }, { 0x29, 0x08 },
            { 0x1A, 0x14 }, { 0x1F, 0x14 }, { 0x24, 0x14 }, { 0x29, 0x14 },
            { 0x38, 0x08 }, { 0x3D, 0x08 }, { 0x42, 0x08 }, { 0x47, 0x08 },
            { 0x38, 0x14 }, { 0x3D, 0x14 }, { 0x42, 0x14 }, { 0x47, 0x14 },
        },
        { 0x14, 0x19, 0x03, 0x00 },
    };
