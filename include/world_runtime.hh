#ifndef WORLD_RUNTIME_HH
#define WORLD_RUNTIME_HH

#include "prelude.h"
#include "scene_sprite_indexed.hh"
#include "obj_palette_collection.hh"
#include "obj_tile_collection.hh"
#include "resource_archive.hh"
#include "world_map.hh"
#include <string.h>
#include "smart_ptr.hh"


struct AEntity;
struct GameObject;
struct GameSceneWorld;
struct EntityAuxiliarySprites;
struct WorldSpriteEffects;
struct GameObjectBase;

// The native palette cache has 22 resource records and 13 retained banks.
struct GameScenePaletteResource {
    GameScenePaletteResource()
        : palette_slot(-1), claimed(0), palette_dirty(false), apply_environment_tint(1) {}

    IndexedResourcePaletteBank base_palette;
    IndexedResourcePaletteBank transition_palettes[2];
    IndexedResourcePaletteBank blended_palette;
    i8 palette_slot;
    u8 claimed; // Dynamic resource ID ownership, independent of hardware banks.
    bool palette_dirty;
    u8 apply_environment_tint;
};

struct GameScenePaletteSlot {
    GameScenePaletteSlot()
        : palette_bank(allocation.GetIndex()), resource_index(-1), uploaded(false) {}

    ObjPaletteCollectionEntry allocation;
    u8 palette_bank;
    i8 resource_index;
    bool uploaded;
    u8 unk_0B;
};

// Retained entries own their hardware handles independently of the cache counters.
// Entries release their hardware handles in reverse order on destruction.
struct GameScenePaletteSlotPool {
    GameScenePaletteSlot entries[13];
};

struct GameScenePaletteCache {
    enum { BANK_CACHE_BIAS = 16 };
    GameScenePaletteCache() : used_slots(0), previous_slots(0) {}

    u8 encoded_palette_banks[32];
    GameScenePaletteResource resources[22];
    GameScenePaletteSlotPool slot_pool;
    u8 used_slots;
    u8 previous_slots;

    // Returns a retained or newly assigned OBJ bank, or -1 when the pool is full.
    i32 AcquirePaletteBank(u32 index);

    u32 ResourceCount() const { return ARRAY_COUNT(resources); }
};


// This one-word owner is passed by value to the native data constructor.
// Transfer clears the source slot; destruction uses the map's real virtual ABI.
struct GameSceneWorldMapOwner {
    GameSceneWorldMap * value;

    explicit GameSceneWorldMapOwner(GameSceneWorldMap * input) : value(input) {}
    GameSceneWorldMap * operator->() const { return value; }

    GameSceneWorldMapOwner(GameSceneWorldMapOwner & source)
    {
        GameSceneWorldMap * map = source.value;
        source.value = nullptr;
        value = map;
    }

    ~GameSceneWorldMapOwner() { delete value; }

private:
    GameSceneWorldMapOwner & operator=(GameSceneWorldMapOwner const &);
};

// A landed item either blinks until its timer expires or plays a splash once.
struct WorldItemLandingGraphic {
    WorldItemLandingGraphic();

    void Reset(IndexedResourceProvider * resource, u32 index,
        GameObject * world, Vec2 const & position);
    u32 Reset(IndexedResourceProvider * resource, u32 index,
        GameObjectBase * world, Vec2 const & position, bool timed)
    {
        this->position = position;
        sprite = nullptr;
        this->timed = timed;
        if (this->timed) {
            sprite = new GameSceneIndexedSprite(resource, index, world, 2, 3, false);
            remaining_frames = 16;
            flicker_phase = 0;
            return remaining_frames;
        }
        sprite = new GameSceneIndexedSprite(resource, 0x1A9, world, 2, 3, false);
        return 0;
    }

    bool HasSprite() const { return sprite.Get() != nullptr; }

    SmartPtr<GameSceneIndexedSprite> sprite;
    Vec2 position;
    bool timed;
    u8 remaining_frames;
    u8 flicker_phase;
};


// The native constructor receives this member at world+4, not the complete
// world object. Each archive has its own source and reverse-order destruction.
// Construction takes the map owner and initializes the retained resources.
// Destruction releases entities first, then the owned members in reverse order.
struct GameSceneWorldData {
    GameSceneWorldMapOwner map;
    AEntity * entities[100];
    u32 entity_draw_cursor;
    GameScenePaletteCache palette_cache;
    IndexedResourceArchive actor_archive;
    IndexedResourceArchive object_icon_archive;
    IndexedResourceArchive television_program_archive;
    IndexedResourceArchive fireplace_sprite_archive;
    IndexedResourceArchive emotion_bubble_archive;
    IndexedResourceArchive snow_archive;
    IndexedResourceArchive rain_archive;
    IndexedResourceArchive map_sprite_archive;
    IndexedResourceArchive new_year_sunrise_archive;
    IndexedResourceArchive moon_viewing_archive;
    IndexedResourceArchive event_star_sparkle_archive;
    IndexedResourceArchive event_scrolling_sprite_archive;
    IndexedResourceArchive beach_house_sprite_archive;
    SmartPtr<EntityAuxiliarySprites> entity_auxiliary_sprites;
    SmartPtr<WorldSpriteEffects> sprite_effects;
    WorldItemLandingGraphic item_landing_graphic;

    AEntity ** EntitiesEnd() { return entities + ARRAY_COUNT(entities); }

    IndexedResourceArchive * GetMapSpriteArchive() { return &map_sprite_archive; }

    GameSceneWorldData(GameSceneWorldMapOwner source);
    ~GameSceneWorldData();

private:
    GameSceneWorldData(GameSceneWorldData const &);
    GameSceneWorldData & operator=(GameSceneWorldData const &);
};




EXTERN_C
extern u8 const gActorIndexedResourceArchive[];
extern u8 const gCommonIndexedResourceArchive[];
extern u8 const gWorldTelevisionProgramArchive[];
extern u8 const gWorldFireplaceSpriteArchive[];
extern u8 const gCharacterEmotionBubbleArchive[];
extern u8 const gWorldSnowSpriteArchive[];
extern u8 const gWorldRainSpriteArchive[];
extern u8 const gWorldMapSpriteArchive[];
extern u8 const gNewYearSunriseSpriteArchive[];
extern u8 const gMoonViewingSpriteArchive[];
extern u8 const gEventStarSparkleSpriteArchive[];
extern u8 const gEventScrollingSpriteArchive[];
extern u8 const gWorldBeachHouseSpriteArchive[];
EXTERN_C_END

#endif // WORLD_RUNTIME_HH
