#include "world_weather.hh"
#include "gbaio.h"
#include "game_world.hh"
#include "scene_sprite.hh"
#include "hardware_dma_queue.hh"
#include <memory>
#include <stdlib.h>

template <typename T, u32 Capacity>
static inline void AppendWeatherRecord(WorldWeatherRecords<T, Capacity> & records,
    T const & value)
{
    if ((records.count) < Capacity) {
        std::construct(records.End(), value);
        ++records.count;
    }
}

GameSceneWeatherEffect::GameSceneWeatherEffect(GameObject * source,
    IndexedResourceProvider * archive, Kind mode, u32 count)
    : world(source), palette_indices(), kind(mode), resources_need_upload(1), draw_second_half(0)
{
    IndexedResourceResult entries = archive->Resolve(0);
    u32 resource_count = entries.Count();
    for (u32 index = 0; index < resource_count; ++index) {
        WorldWeatherResource resource(archive->GetGroupData(entries[index].group_index));
        AppendWeatherRecord(resources, resource);
    }
    i32 palette_kind;
    switch (mode) {
    default:
    case SNOW:
        palette_kind = 16;
        break;
    case RAIN:
        palette_kind = 17;
        break;
    }
    u32 palette = source->ClaimSpritePaletteResource(palette_kind);
    if (palette_indices.count < ARRAY_COUNT(palette_indices.resource_indices)) {
        std::construct(palette_indices.End(), palette);
        ++palette_indices.count;
    }
    u32 frames = 0;
    for (u32 index = 0; index < resource_count; ++index)
        frames += entries[index].metric;
    i32 camera_x = source->GetCameraX();
    i32 camera_y = source->GetCameraY();
    for (u32 index = 0; index < count; ++index) {
        IndexedResourceHandle animation(archive, 0, 0x100);
        u32 phase = frames != 0 ? rand() % frames : 0;
        if (phase != 0) {
            i32 delta = animation.scroll_delta;
            animation.scroll_delta = phase << 8;
            UpdateIndexedResourceHandle(&animation);
            animation.scroll_delta = delta;
        }
        WorldWeatherParticle particle(animation, camera_x, camera_y);
        AppendWeatherRecord(particles, particle);
    }
}

GameSceneWeatherEffect::~GameSceneWeatherEffect()
{
    world->ClearSpritePaletteResourceFlag(palette_indices[0]);
    std::destroy(particles.Begin(), particles.End());
    std::destroy(resources.Begin(), resources.End());
}

void GameSceneWeatherEffect::PrepareResources(HardwareDmaQueue & queue)
{
    WorldWeatherResource * entry = resources.Begin();
    WorldWeatherResource * end = resources.End();
    for (; entry != end; ++entry) {
        IndexedResourceTileRange const & range = entry->group.tiles;
        IndexedResourceTileUnit const * source = range.data;
        u32 byte_count = source ? range.byte_count : 0;
        if (byte_count != 0) {
            u32 tile_index = entry->tiles.GetTileIndex();
            DmaTransferDescriptor transfer;
            transfer.SetCopy(source, OBJ_VRAM_TILES[tile_index], byte_count);
            queue.PushBack(transfer);
        }
    }
    world->SetSpritePaletteColors(resources[0].group.palettes.data->colors, palette_indices[0], 1);
}

void GameSceneWeatherEffect::UpdateParticles()
{
    WorldWeatherMotion const * motion = gWorldWeatherParticleMotion[kind];
    u32 group = 0;
    u32 group_particles = 0;
    u32 group_size;
    switch (kind) {
    default:
    case SNOW:
        group_size = 2;
        break;
    case RAIN:
        group_size = 3;
        break;
    }
    i32 camera_x = world->GetCameraX();
    i32 camera_y = world->GetCameraY();
    u32 count = particles.count;
    for (u32 index = 0; index < count; ++index) {
        WorldWeatherParticle & particle = particles[index];
        // Restart each particle after its animation wraps.
        if (UpdateIndexedResourceHandle(&particle.animation).flags.wrapped)
            particle.ResetPosition(camera_x, camera_y);
        ++group_particles;
        if (group_particles >= group_size) {
            ++group;
            if (group > 1)
                group = 0;
            group_particles = 0;
        }
        particle.x_q16 += motion[group].x_q16;
        particle.y_q16 += motion[group].y_q16;
    }
}

void GameSceneWeatherEffect::Draw(WorldSpriteDrawBuffer * buffer)
{
    // Alternate particle ranges on successive draw calls.
    u32 count = particles.count;
    u32 half = count / 2;
    u32 first;
    u32 end;
    switch (draw_second_half) {
    default:
    case 0:
        first = 0;
        end = half;
        draw_second_half = 1;
        break;
    case 1:
        first = half;
        end = count;
        draw_second_half = 0;
        break;
    }
    i32 camera_x = world->GetCameraX();
    i32 camera_y = world->GetCameraY();
    for (u32 index = first; index < end; ++index) {
        WorldWeatherRecords<WorldWeatherResource, 5> const & groups = resources;
        WorldWeatherParticle const & particle = particles[index];
        u32 group = particle.animation.CurrentGroupIndex();
        // Wrap camera-relative pixels to the native [-8, 247] range.
        i32 x = (((particle.x_q16 >> 16) - camera_x + 8) & 255) - 8;
        i32 y = (((particle.y_q16 >> 16) - camera_y + 8) & 255) - 8;
        WorldWeatherResource const & resource = groups[group];
        u32 tile_index = resource.tiles.GetTileIndex();
        u32 sort_key = 0;
        GameObject * source = world;
        GameScenePaletteIndices const & palettes = palette_indices;
        // All source priorities use hardware OBJ priority 1.
        SubmitWorldSpriteRecords(buffer, x, y, 0x55, sort_key, resource.group.sprites,
            source, tile_index, palettes);
    }
}

WorldWeatherParticle::WorldWeatherParticle(IndexedResourceHandle const & source,
    i32 camera_x, i32 camera_y) : animation(source)
{
    ResetPosition(camera_x, camera_y);
}

void WorldWeatherParticle::ResetPosition(i32 camera_x, i32 camera_y)
{
    x_q16 = (camera_x + rand() % 240) << 16;
    y_q16 = (camera_y + rand() % 160) << 16;
    animation.scroll_delta = rand();
    animation.scroll_delta &= 0x90;
    animation.scroll_delta += 0x60;
}

// Q16.16 particle steps: two alternating directions for snow and rain.
extern "C" WorldWeatherMotion const gWorldWeatherParticleMotion[2][2] = {
    { { -0x3333, 0x10000 }, { 0x3333, 0x10000 } },
    { { -0x3333, 0x40000 }, { 0xCCCC, 0x40000 } },
};

// Preserve this native runtime literal until its original emission site is recovered.
