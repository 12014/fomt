#include "game_world_interface.hh"
#include "game_world.hh"
#include "game_state_types.hh"
#include "world_saved_map.hh"
#include <new>
#include <iterator>

EC GameSceneWorldInstanceOwner CreateGameWorld(GameStateSaveImage * save, GameScene * scene, bool update_audio)
{
    return GameSceneWorldInstanceOwner(new GameSceneWorld(save, scene,
        GameSceneWorldMapOwner(new GameSceneSavedMap(save)), update_audio));
}

EC IndexedResourceArchive * func_0801FBDC(GameSceneWorld & world)
{
    return &world.data.beach_house_sprite_archive;
}

IndexedResourceArchive * GameSceneWorld::GetEventScrollingSpriteArchive()
{
    GameSceneWorld & world = *this;
    return &world.data.event_scrolling_sprite_archive;
}

IndexedResourceArchive * GameSceneWorld::GetEventStarSparkleArchive()
{
    GameSceneWorld & world = *this;
    return &world.data.event_star_sparkle_archive;
}

IndexedResourceArchive * GameSceneWorld::GetMoonViewingArchive()
{
    GameSceneWorld & world = *this;
    return &world.data.moon_viewing_archive;
}

IndexedResourceArchive * GameSceneWorld::GetNewYearSunriseArchive()
{
    GameSceneWorld & world = *this;
    return &world.data.new_year_sunrise_archive;
}

EC IndexedResourceArchive * GetWorldMapSpriteArchive(GameSceneWorld & world)
{
    return world.data.GetMapSpriteArchive();
}

EC IndexedResourceArchive * func_0801FC24(GameSceneWorld & world)
{
    return &world.data.rain_archive;
}

EC IndexedResourceArchive * func_0801FC30(GameSceneWorld & world)
{
    return &world.data.snow_archive;
}

IndexedResourceArchive * GameSceneWorld::GetEmotionBubbleArchive()
{
    GameSceneWorld & world = *this;
    return &world.data.emotion_bubble_archive;
}

IndexedResourceArchive * GameSceneWorld::GetFireplaceSpriteArchive()
{
    GameSceneWorld & world = *this;
    return &world.data.fireplace_sprite_archive;
}

IndexedResourceArchive * GameSceneWorld::GetTelevisionProgramArchive()
{
    GameSceneWorld & world = *this;
    return &world.data.television_program_archive;
}

IndexedResourceArchive * GameSceneWorld::GetObjectIconArchive()
{
    GameSceneWorld & world = *this;
    return &world.data.object_icon_archive;
}

IndexedResourceArchive * GameSceneWorld::GetActorAnimationArchive()
{
    GameSceneWorld & world = *this;
    return &world.data.actor_archive;
}

EC void ClearWorldWeatherEffect(GameSceneWorld & world)
{
    world.weather_effect = nullptr;
}

EC GameSceneWorldMap * func_0801FC9C(GameSceneWorld & world)
{
    return world.data.map.value;
}

EC GameSceneWorldMap * func_0801FCA0(GameSceneWorld & world)
{
    return world.data.map.value;
}

GameStateClock const * GameSceneWorld::GetClock()
{
    GameSceneWorld const & world = *this;
    return &world.save->clock;
}

i32 GameSceneWorld::GetSpritePaletteBank(u32 index)
{
    GameSceneWorld & world = *this;
    GameScenePaletteCache & cache = world.data.palette_cache;
    u8 & encoded = cache.encoded_palette_banks[index];
    i32 bank = encoded - GameScenePaletteCache::BANK_CACHE_BIAS;
    if (bank < 0) {
        bank = cache.AcquirePaletteBank(index);
        encoded = bank + GameScenePaletteCache::BANK_CACHE_BIAS;
    }
    return bank;
}

void GameSceneWorld::ClearSpritePaletteResourceFlag(u32 index)
{
    GameSceneWorld & world = *this;
    world.data.palette_cache.resources[index].claimed = 0;
}

AEntity * GameSceneWorld::GetEntity(u32 index) const
{
    AEntity * const * first = data.entities;
    std::advance(first, index);
    return *first;
}

AEntity * GameSceneWorld::GetEntity(u32 index)
{
    AEntity ** first = data.entities;
    std::advance(first, index);
    return *first;
}

void GameSceneWorld::RemoveEntity(u32 index)
{
    GameSceneWorld & world = *this;
    AEntity ** entity = world.data.entities;
    std::advance(entity, index);
    if (*entity != nullptr) {
        delete *entity;
        *entity = nullptr;
    }
}

EntityAuxiliarySprites * GameSceneWorld::GetEntityAuxiliarySprites()
{
    GameSceneWorld & world = *this;
    return world.data.entity_auxiliary_sprites.Get();
}

bool GameSceneWorld::IsCameraMovementComplete()
{
    GameSceneWorld const & world = *this;
    return IsWorldMapCameraMovementComplete(world.data.map.value);
}

i32 GameSceneWorld::GetCameraY()
{
    GameSceneWorld const & world = *this;
    return world.data.map.value->y.parts.integer;
}

i32 GameSceneWorld::GetCameraX()
{
    GameSceneWorld const & world = *this;
    return world.data.map.value->x.parts.integer;
}

u32 GameSceneWorld::vfunc_14()
{
    GameSceneWorld const & world = *this;
    return world.data.map.value->map;
}

void GameSceneWorld::PanCameraTo(i32 x, i32 y, u32 speed)
{
    GameSceneWorld & world = *this;
    PanWorldMapCameraTo(world.data.map.value, x, y, speed);
}

void GameSceneWorld::SetCameraPosition(i32 x, i32 y)
{
    GameSceneWorld & world = *this;
    SetWorldMapCameraPosition(world.data.map.value, x, y);
}
