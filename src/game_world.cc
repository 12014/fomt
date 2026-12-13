#include "rucksack.hh"
#include "prelude.h"
#include "thumb_register_scope.h"
#include "game_world.hh"
#include "time_of_day.hh"
#include "calendar.hh"
#include "new_game_menu.hh"
#include <new>
#include <iterator>
#include <string.h>
#include "hardware_blend.hh"
#include "hardware_manager.hh"
#include "hardware_dma.hh"
#include "hardware_dma_queue.hh"
#include "world_sprite_buffer.hh"
#include "hardware_context.hh"
#include "game_state.hh"
#include "field_item_data.hh"
#include "animal_data.hh"
#include "field_render_rect_descriptors.hh"
#include "field_render_farm_house_data.hh"
#include "field_render_resource_data.hh"
#include "map_patch_flags.hh"
#include "entity_actor.hh"
#include "npc_entity.hh"
#include "entity_ui.hh"
#include "fomt_constants.hh"
#include "data/scripts/fomt_scripts.mary.h"
#include "hardware_sound.hh"
#include "script_engine.hh"
#include "game_scene_script_queue.hh"
#include "font.hh"
#include "gbasvc.h"
#include "gbaio.h"

#include "game_scene.hh"
#include "game_scene_controller.hh"
#include "game_scene_state.hh"
#include "world_sprite_effects.hh"
#include "entity_auxiliary_sprites.hh"
#include "farm_terrain.hh"
#include "fishing_area.hh"
#include "npc_collection.hh"
#include "map_data.hh"
#include "map_selection.h"
#include "world_runtime.hh"
#include "scene_sprite.hh"
#include "player_actor.hh"
#include "world_prop_entities.hh"
#include "world_ambient_entity_factory.hh"
#include "roaming_npc_actor.hh"
#include "harvest_sprite_actor.hh"
#include "wild_dog_actor.hh"
#include "animal_actor.hh"

static inline HardwareMusicPlayerSlot * FindWorldExitSoundPlayer(GameSceneSongPlayerPool const & pool)
{
    HardwareMusicPlayerSlot ** current = pool.begin;
    HardwareMusicPlayerSlot ** end = pool.end;
    for (; current != end; ++current) {
        if (!(*current)->IsUnpaused())
            return *current;
    }
    // Native callers provide a nonempty pool; saturation reuses its last slot.
    return *(end - 1);
}

EC i32 GetLargeFieldPlotQuadrant(FieldPlot const & plot)
{
    switch (plot.GetContentsType()) {
    case 0x1B:
    case 0x1F:
    case 0x23:
    default:
        return 0;
    case 0x1C:
    case 0x20:
    case 0x24:
        return 1;
    case 0x1D:
    case 0x21:
    case 0x25:
        return 2;
    case 0x1E:
    case 0x22:
    case 0x26:
        return 3;
    }
}

EC u32 GetLargeFieldPlotObstacleKind(FieldPlot const & plot)
{
    switch (plot.GetContentsType()) {
    case 0x1B:
    case 0x1C:
    case 0x1D:
    case 0x1E:
    default:
        return 0;
    case 0x1F:
    case 0x20:
    case 0x21:
    case 0x22:
        return 1;
    case 0x23:
    case 0x24:
    case 0x25:
    case 0x26:
        return 2;
    }
}

EC bool ApplyToolHitToFieldItem(Farm & farm, FieldItemState & items, u32 index, i32 season,
    i32 power, bool hammer, GameSceneFieldItemToolResult & result)
{
    FieldItemInstance const & record = items.GetRecord(index);
    i32 minimum = 0;
    i32 remaining;
    if (hammer) {
        switch (record.kind) {
        case FIELD_ITEM_LARGE_STONE: minimum = 2; break;
        case FIELD_ITEM_HUGE_STONE: minimum = 7; break;
        default: goto failure;
        }
    } else {
        switch (record.kind) {
        case FIELD_ITEM_BRANCHES: break;
        case FIELD_ITEM_STUMP: minimum = 1; break;
        default: goto failure;
        }
    }

    // A valid target is accepted even if this hit does not remove it.
    result.rejected = false;
    remaining = power - minimum;
    if (remaining <= 0)
        goto failure;
    if (record.kind != FIELD_ITEM_BRANCHES)
        items.DecreaseResourceValue(index, remaining);
    if (record.kind != FIELD_ITEM_BRANCHES && items.GetResourceValue(index) != 0)
        goto failure;

    items.ClearAvailability(index, season);
    result.removed = true;
    result.x = record.x;
    result.y = record.y;
    switch (record.kind) {
    case FIELD_ITEM_STUMP:
        farm.AddStoredLumber(6);
        result.kind = GameSceneFieldItemToolResult::KIND_STUMP;
        break;
    case FIELD_ITEM_BRANCHES:
        farm.AddStoredLumber(1);
        result.kind = GameSceneFieldItemToolResult::KIND_BRANCHES;
        break;
    case FIELD_ITEM_LARGE_STONE:
        result.kind = GameSceneFieldItemToolResult::KIND_LARGE_STONE;
        break;
    case FIELD_ITEM_HUGE_STONE:
        result.kind = GameSceneFieldItemToolResult::KIND_HUGE_STONE;
        break;
    }
    return true;
failure:
    return false;
}

typedef void (*DestroyChangeMapIconEntry)(GameSceneGroupSprite *, i32);

// The legacy sprite ABI places its vtable pointer after the base fields.
enum
{
    GroupSpriteVtableOffset = sizeof(GameSceneSpriteBase) - sizeof(void *),
    DeletingDestructorOffset = 8,
    DestroyAndReleaseSprite = 3,
};
static inline void DestroyChangeMapIcon(GameSceneGroupSprite * sprite)
{
    u8 * const vtable = *reinterpret_cast<u8 **>(reinterpret_cast<u8 *>(sprite) + GroupSpriteVtableOffset);
    DestroyChangeMapIconEntry const destroy = *reinterpret_cast<DestroyChangeMapIconEntry *>(vtable + DeletingDestructorOffset);
    destroy(sprite, DestroyAndReleaseSprite);
}

static inline void ReplaceChangeMapIcon(SmartPtr<GameSceneGroupSprite> * owner, GameSceneGroupSprite * replacement)
{
    SmartPtr<GameSceneGroupSprite> * slot = owner;
    GameSceneGroupSprite * previous = slot->Get();
    if (replacement != previous && previous)
        DestroyChangeMapIcon(previous);
    // SmartPtr stores only the owned pointer. Keep the legacy destructor dispatch above.
    *reinterpret_cast<GameSceneGroupSprite **>(slot) = replacement;
    // This dead assignment keeps the native Thumb register allocation.
    owner = nullptr;
}

// The world already owns this storage. The ordinary placement overload
// makes agbcp check each member for a null address before construction.
enum WorldPlacement { WorldMember };

inline void * operator new(size_t, WorldPlacement, void * storage)
{
    return storage;
}

extern "C" {
extern char const gBaseObjectVtable[] asm("__vt_10GameObject");
extern char const gWorldVtable[] asm("__vt_14GameSceneWorld");
GameSceneWorld * ConstructGameSceneWorld(GameSceneWorld *, GameStateSaveImage *, GameScene *,
    GameSceneWorldMapOwner *, bool) asm("__14GameSceneWorldP18GameStateSaveImageP9GameSceneG22GameSceneWorldMapOwnerb");
}

// The constructor receives the map owner indirectly and releases it on return.
// Construct members in place so the weather slot is available before the winter sprites.
GameSceneWorld * ConstructGameSceneWorld(GameSceneWorld * world, GameStateSaveImage * save,
    GameScene * scene, GameSceneWorldMapOwner * map, bool update_audio)
{
    // The base and derived constructors install their vtables in the same word.
    void const ** table = reinterpret_cast<void const **>(world);
    *table = gBaseObjectVtable;
    *table = gWorldVtable;
    new (WorldMember, &world->data) GameSceneWorldData(*map);
    world->save = save;
    world->updates_suspended = 0;

    new (WorldMember, &world->calendar) WorldCalendarSource(world->save->clock.calendar);
    // Take the destination before the call so agbcp keeps it through both time lookups.
    i32 * period = &world->time_of_day_period;
    *period = GetWorldTimeOfDayPeriod(*world, world->calendar.Value().time.clock_hour);
    world->time_palette_blend = GetTimeOfDayTransitionValue(world->calendar.Value().time.clock_hour,
        world->calendar.Value().time.clock_minute, GetCalendarEffectiveSeason(world->save->clock.calendar),
        static_cast<TimeOfDayPeriod>(*period));

    world->farm_tile_attributes = new FieldRenderTileAttributes[128 * 88];
    world->scene = scene;

    typedef SmartPtr<GameSceneIndexedSprite> SpriteOwner;
    new (WorldMember, &world->television_sprite) SpriteOwner;
    new (WorldMember, &world->fireplace_sprite) SpriteOwner;
    new (WorldMember, &world->beach_house_sprite) SpriteOwner;
    new (WorldMember, &world->vase_sprite) SmartPtr<GameSceneGroupSprite>;

    // The array constructors count down while advancing through the slots.
    {
        SpriteOwner * sprite = world->hill_seasonal_sprites;
        i32 last = ARRAY_COUNT(world->hill_seasonal_sprites) - 1;
        do {
            new (WorldMember, sprite) SpriteOwner;
            ++sprite;
        } while (--last != -1);
    }

    SmartPtr<GameSceneWeatherEffect> * weather_slot;
    {
        SpriteOwner * seasonal = world->winter_and_fireplace_sprites;
        i32 last = ARRAY_COUNT(world->winter_and_fireplace_sprites) - 1;
        // Keep this address live until all entity slots have been refreshed.
        weather_slot = &world->weather_effect;
        do {
            new (WorldMember, seasonal) SpriteOwner;
            ++seasonal;
        } while (--last != -1);
    }
    new (WorldMember, &world->weather_effect) SmartPtr<GameSceneWeatherEffect>;

    {
        FarmMoleState * mole = world->farm_moles;
        i32 last = ARRAY_COUNT(world->farm_moles) - 1;
        do {
            new (WorldMember, mole) FarmMoleState;
            ++mole;
        } while (--last != -1);
    }
    new (WorldMember, &world->event_icon_sprites) GameSceneWorldEventIconSprites;
    world->dog_ball_removal_pending = 0;

    world->data.map->SetLocation(world->save->farmer.GetLocation(), world->time_of_day_period,
        world->time_palette_blend, 30 - world->time_palette_blend);
    if (world->data.map->map != MAP_FARM)
        InitializeFarmTerrain(world->farm_tile_attributes, world->save->farm,
            GetCalendarEffectiveSeason(world->save->clock.calendar) == SEASON_WINTER);
    if (update_audio && (!world->save->event_state.HasRegisteredEvents()
        || !world->scene->IsBackgroundMusicActive()))
        UpdateWorldBackgroundAudio(*world);

    world->data.entity_auxiliary_sprites = new EntityAuxiliarySprites(world);
    world->data.sprite_effects = nullptr;
    world->data.sprite_effects = new WorldSpriteEffects(world, world->data.map->map_data_id);
    for (u32 index = 0; index < ARRAY_COUNT(world->data.entities); ++index)
        world->GameSceneWorld::vfunc_38(index);

    // Bring the saved slot back into a low register for SmartPtr assignment.
    SmartPtr<GameSceneWeatherEffect> * effect_owner = weather_slot;
    *effect_owner = nullptr;
    if (GetMapData(world->data.map->map_data_id)->environment == MAP_ENVIRONMENT_OUTDOOR_RULES) {
        // Use the same low register for both halves of the summit range check.
        register MaryMapId const map_id asm("r1") = static_cast<MaryMapId>(world->data.map->map);
        u32 const & saved_weather = world->save->clock.weather_today;
        u32 weather;
        switch (map_id) {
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
            weather = saved_weather;
            break;
        }
        switch (weather) {
        case WEATHER_RAIN:
            SetWorldWeatherEffect(*world, GameSceneWeatherEffect::RAIN);
            break;
        case WEATHER_SNOW:
            SetWorldWeatherEffect(*world, GameSceneWeatherEffect::SNOW);
            break;
        }
    }

    RefreshWorldFireplaceSprite(*world);
    RefreshWorldVase(*world);
    RefreshWorldBeachHouseSprite(*world);
    RefreshWorldHillSeasonalSprites(*world);
    RefreshWorldWinterAndFireplaceSprites(*world);

    GameSceneScriptController const * controller = gCurrentGameSceneScriptController;
    u32 index = 0;
    IndexedResourceArchive * icon_archive = &world->data.object_icon_archive;
    GameSceneEventIconRecord const * icons = controller->event_icon_records;
    u32 icon_count;
    do {
        // Keep the active state across sprite construction for the initial upload flag.
        register u32 state asm("sl") = icons->state;
        if (state == 1 && icons->location.map == world->data.map->map) {
            SmartPtr<GameSceneGroupSprite> * slot = &world->event_icon_sprites[index];
            // Two scopes keep the group destination and icon owner in their original slots.
            THUMB_REGISTER_SCOPE(2,
                GameSceneGroupSprite * icon = new GameSceneGroupSprite(icon_archive,
                    icons->icon_id, world, 2, 0x1B);
                icon->upload_pending = state;
                ReplaceChangeMapIcon(slot, icon);
            );
        }
        ++icons;
        ++index;
        // Compare with the count directly, without folding it to the last index.
        icon_count = ARRAY_COUNT(controller->event_icon_records);
    } while (index < icon_count);

    if (save->scripted_npc_control) {
        world->GameSceneWorld::SuspendUpdates();
        world->GameSceneWorld::ResumeUpdates();
    }

    map->~GameSceneWorldMapOwner();
    return world;
}

GameSceneWorld::~GameSceneWorld()
{
    if (dog_ball_removal_pending != 0) {
        save->farmer.ClearDogBallOwnership();
        Location const & location = save->ball_location;
        if (dog_ball_removal_missing_terrain == 0) {
            FindWorldExitSoundPlayer(GetSongPlayerPool())->Start(AUDIO_SFX_THROWN_ITEM_LANDS);
            if (GetFishingArea(location) != FISHING_AREA_GODDESS_POND) {
                save->npcs.ApplyDroppedItemFriendshipPenalty(location, save->event_state);
            } else {
                GameSceneScriptRequest request;
                GameSceneWorld::QueueScript(
                    request.Assign(EventScript_0571_NPCEvent_HarvestGoddess_OfferingsAndMatchmakingChoices, 0), 0);
            }
        }
    }
    delete[] farm_tile_attributes;
}

bool GameSceneWorld::IsTimePaused() const
{
    GameSceneWorld const & world = *this;
    if (world.updates_suspended == 0
        && GetMapData(world.data.map.value->map_data_id)->environment == MAP_ENVIRONMENT_OUTDOOR_RULES)
        return false;
    return true;
}

static inline HardwareMusicPlayerSlot * FindWorldUpdateSoundPlayer(GameSceneSongPlayerPool const & pool)
{
    HardwareMusicPlayerSlot ** current = pool.begin;
    HardwareMusicPlayerSlot ** end = pool.end;
    for (; current != end; ++current) {
        if (!(*current)->IsUnpaused())
            return *current;
    }
    return *(end - 1);
}

inline void WorldItemLandingGraphic::Reset(IndexedResourceProvider * resource, u32 index,
    GameObject * world, Vec2 const & position)
{
    this->position = position;
    sprite = nullptr;
    timed = 0;
    sprite = new GameSceneIndexedSprite(resource, index, world, 2, 3, false);
}

void GameSceneWorld::Update(GameObjectUpdateContext const & input)
{
    u32 previous_condition = GetFarmerFatigue(save->farmer);
    if (dog_ball_removal_pending != 0) {
        dog_ball_removal_pending = 0;
        RemoveEntity(ENTITY_BALL);
        save->farmer.ClearDogBallOwnership();
        Location const & location = save->ball_location;
        if (dog_ball_removal_missing_terrain == 0) {
            FindWorldUpdateSoundPlayer(GetSongPlayerPool())->Start(AUDIO_SFX_THROWN_ITEM_LANDS);
            if (GetFishingArea(location) != FISHING_AREA_GODDESS_POND) {
                save->npcs.ApplyDroppedItemFriendshipPenalty(location, save->event_state);
                Vec2 position(location.x, location.y);
                data.item_landing_graphic.Reset(GetObjectIconArchive(), 0x1A9, this, position);
            } else {
                GameSceneScriptRequest request;
                QueueScript(
                    request.Assign(EventScript_0571_NPCEvent_HarvestGoddess_OfferingsAndMatchmakingChoices, 0), 0);
            }
        }
    }

    PlayerActor * player = static_cast<PlayerActor *>(GetEntity(ENTITY_PLAYER));
    data.map->Update();
    u32 environment = GetMapData(data.map.value->map_data_id)->environment;
    u32 current_map = data.map.value->map;
    bool minute_advanced = false;
    if (!updates_suspended && !save->scripted_npc_control && environment == MAP_ENVIRONMENT_OUTDOOR_RULES && !player->IsClockPausedByAction()) {
        if (calendar.Tick(25)) {
            GameCalendar current = calendar.Value();
            u32 hour = current.time.clock_hour;
            u32 minute = current.time.clock_minute;
            if (hour == 6 && minute == 0) {
                if (!player->ChangeStaminaAndFatigue(0, 10)) {
                    GameSceneScriptRequest request;
                    QueueScript(
                        request.Assign(EventScript_0981_SystemEvent_ReturnHomeAndAdvanceToNextDay, 0), 2);
                }
            } else {
                UpdateWorldTimeOfDayPalettes(*this, hour, minute, 0);
                if (hour == 20 && minute == 0) {
                    scene->PlaySong(0, AUDIO_SEQUENCE_158);
                    UpdateWorldBackgroundAudio(*this);
                } else if (hour == 0 && minute == 0) {
                    player->ChangeStaminaAndFatigue(0, 3);
                } else if (hour == 2 && minute == 0) {
                    player->ChangeStaminaAndFatigue(0, 4);
                } else if (hour == 4 && minute == 0) {
                    player->ChangeStaminaAndFatigue(0, 5);
                }
            }
            minute_advanced = true;
        }
    }
    AEntity ** entity = data.entities;
    AEntity ** entity_end = data.entities + ARRAY_COUNT(data.entities);
    EntityUpdateContext context(input.input, minute_advanced);
    for (; entity != entity_end; ++entity) {
        AEntity * const value = *entity;
        if (value != nullptr) {
            if (value->IsNormalUpdateSuspended())
                value->UpdateWhileSuspended(context);
            else if (environment == MAP_ENVIRONMENT_OUTDOOR_RULES || current_map == value->GetMap())
                value->Update(context);
        }
    }
    if (weather_effect.Get() != nullptr)
        weather_effect->UpdateParticles();
    if (data.sprite_effects.Get() != nullptr)
        data.sprite_effects->Update();
    for (u32 index = 0; index < ARRAY_COUNT(hill_seasonal_sprites); ++index) {
        if (hill_seasonal_sprites[index].Get() != nullptr)
            hill_seasonal_sprites[index]->UpdateAnimation();
    }
    for (u32 index = 0; index < ARRAY_COUNT(winter_and_fireplace_sprites); ++index) {
        if (winter_and_fireplace_sprites[index].Get() != nullptr)
            winter_and_fireplace_sprites[index]->UpdateAnimation();
    }
    for (u32 index = 0; index < ARRAY_COUNT(farm_moles); ++index) {
        FarmMoleState & entry = farm_moles[index];
        if (entry.State() != 1)
            continue;
        switch (entry.status.phase) {
        case 0:
            if (entry.sprite->UpdateAnimation().flags.wrapped) {
                entry.status.phase = 1;
                GameSceneIndexedSprite * sprite = entry.sprite.Get();
                sprite->SetAnimation(0x86B);
                entry.remaining_frames = 120;
            }
            break;
        case 1:
            if (--entry.remaining_frames == 0) {
                entry.status.phase = 2;
                GameSceneIndexedSprite * sprite = entry.sprite.Get();
                sprite->SetAnimation(0x873);
            }
            break;
        case 2:
            if (entry.sprite->UpdateAnimation().flags.wrapped) {
                entry.status.state = 0;
                entry.sprite = nullptr;
            }
            break;
        }
    }
    if (!updates_suspended) {
        AEntity * player = data.entities[ENTITY_PLAYER];
        SetWorldMapCameraPosition(data.map.value, player->GetQ16X() >> 16, player->GetQ16Y() >> 16);
    }
    if (GetFarmerFatigue(save->farmer) != previous_condition && scene->IsBackgroundMusicActive()
        && !save->event_state.HasRegisteredEvents())
        UpdateWorldBackgroundAudio(*this);
}

static inline u32 WorldSpritePriority(u32 layer, u32 index)
{
    // Keep the four priority fields separate until agbcp allocates the draw buffer.
    THUMB_REGISTER_SCOPE(1, layer = (layer & 3) << (index * 2););
    return layer;
}

static inline u32 WorldSpritePriorities(u32 layer)
{
    return WorldSpritePriority(layer, 0) | WorldSpritePriority(layer, 1)
        | WorldSpritePriority(layer, 2) | WorldSpritePriority(layer, 3);
}

static inline void SetWorldDrawContext(EntityDrawContext * context, HardwareDmaQueue * queue,
    HardwareDisplayState * display, WorldSpriteDrawBuffer * buffer, i32 camera_x, i32 camera_y)
{
    context->queue = queue;
    context->display = display;
    context->buffer = buffer;
    context->camera_x = camera_x;
    context->camera_y = camera_y;
}

static inline void PrepareWorldAuxiliarySprites(EntityAuxiliarySprites * sprites, HardwareDmaQueue * queue)
{
    if (sprites->resources_pending) {
        sprites->PrepareResources(*queue);
        sprites->resources_pending = 0;
    }
}

static inline void PrepareWorldWeatherSprites(GameSceneWeatherEffect * weather, HardwareDmaQueue * queue)
{
    if (weather->resources_need_upload) {
        weather->PrepareResources(*queue);
        weather->resources_need_upload = 0;
    }
}

static inline AEntity ** WorldEntityEnd(GameSceneWorld * world)
{
    return world->data.entities + ARRAY_COUNT(world->data.entities);
}

static inline void DrawWorldEntity(AEntity * entity, EntityDrawContext & context)
{
    if (entity) {
        // Limit the context borrow to the virtual call so the loop cursor stays live.
        EntityDrawContext * current;
        entity->Draw(*(current = &context));
        current = nullptr;
    }
}

// Keep the selected sprite separate from the slot while evaluating both camera coordinates.
static inline GameSceneGroupSprite * WorldIconSprite(GameSceneGroupSprite * sprite)
{
    return sprite;
}

static inline void DrawWorldEventIcon(GameSceneGroupSprite * sprite,
    GameSceneSpriteDrawContext const & context, i32 x, i32 y, u32 layer, i32 order)
{
    u32 priorities = (layer << 2) | layer | (layer << 4) | (layer << 6);
    sprite->Draw(context, x, y, priorities, order, 1);
}

static inline void ClearWorldPaletteBanks(u8 * bank, i32 count, i32 const & value)
{
    for (; count > 0; --count, ++bank)
        *bank = value;
}

static inline GameScenePaletteResource & WorldPalette(GameScenePaletteResource * resources, i32 index)
{
    return resources[index];
}

static inline void ExpireWorldPalette(GameScenePaletteResource & palette, u32 index)
{
    // Clear the entire slot byte. The zero term keeps the sentinel inside the Thumb loop.
    reinterpret_cast<u8 *>(&palette)[offsetof(GameScenePaletteResource, claimed) - 1]
        = 0xFF + (static_cast<u32>(static_cast<u16>(index)) >> 16);
}

static inline void BeginWorldPalettes(GameScenePaletteCache & cache)
{
    cache.previous_slots = cache.used_slots;
    for (u32 i = 0; i < cache.previous_slots; ++i) {
        GameScenePaletteSlot & slot = cache.slot_pool.entries[i];
        if (!(static_cast<u8>(slot.resource_index) >> 7))
            ExpireWorldPalette(WorldPalette(cache.resources, slot.resource_index), i);
    }
    cache.used_slots = 0;
}

static inline void UploadWorldPalettes(GameScenePaletteCache & cache, HardwareDmaQueue * queue, u32 tinted)
{
    u32 i = 0;
    u32 count = cache.used_slots;
    for (; i < count; ++i) {
        GameScenePaletteSlot * slots = cache.slot_pool.entries;
        GameScenePaletteSlot & entry = *(slots + i);
        if (static_cast<u8>(entry.resource_index) >> 7)
            continue;
        GameScenePaletteResource & palette = WorldPalette(cache.resources, entry.resource_index);
        if (!palette.palette_dirty && entry.uploaded)
            continue;
        IndexedResourcePaletteBank * source = &palette.blended_palette;
        if (!tinted)
            source = &palette.base_palette;
        DmaTransferDescriptor transfer;
        transfer.SetCopy(source, OBJ_PLTT_BANKS[entry.palette_bank], PLTT_SIZE_4BPP);
        queue->PushBack(transfer);
        palette.palette_dirty = false;
        if (!entry.uploaded && !(static_cast<u8>(entry.resource_index) >> 7))
            entry.uploaded = true;
    }
}

static inline void ReleaseWorldPalettes(GameScenePaletteCache & cache)
{
    for (u32 i = cache.used_slots; i < cache.previous_slots; ++i) {
        GameScenePaletteSlot & entry = cache.slot_pool.entries[i];
        // The zero term preserves the index register across the final slot scan.
        if (!((static_cast<u8>(entry.resource_index) >> 7) + (static_cast<u16>(i) >> 16)))
            entry.resource_index = -1;
    }
}

static inline void UpdateWorldLandingSprite(WorldItemLandingGraphic & item)
{
    if (item.timed) {
        if (--item.remaining_frames == 0)
            item.sprite = nullptr;
        else
            item.sprite->UpdateAnimation();
        item.flicker_phase = (item.flicker_phase + 1) & 7;
    } else if (item.sprite->UpdateAnimation().flags.wrapped) {
        item.sprite = nullptr;
    }
}

static inline bool HasWorldLandingSprite(WorldItemLandingGraphic const & item)
{
    return item.sprite.Get() != nullptr;
}

static inline void DrawWorldLandingSprite(WorldItemLandingGraphic & item,
    GameSceneSpriteDrawContext const & sprites, i32 x, i32 y)
{
    if (HasWorldLandingSprite(item)) {
        if (item.timed) {
            if (item.flicker_phase > 2)
                item.sprite->Draw(sprites, item.position.x - x, item.position.y - y,
                    WorldSpritePriorities(2), 0x8000 - item.position.y);
        } else {
            item.sprite->Draw(sprites, item.position.x - x, item.position.y - y,
                WorldSpritePriorities(2), 0x8000 - item.position.y);
        }
    }
}

void GameSceneWorld::Draw(GameObjectDrawContext const & context)
{
    ClearWorldPaletteBanks(data.palette_cache.encoded_palette_banks,
        ARRAY_COUNT(data.palette_cache.encoded_palette_banks), 0);
    PrepareWorldAuxiliarySprites(data.entity_auxiliary_sprites.Get(), context.queue);
    GameSceneWeatherEffect * weather = weather_effect.Get();
    if (weather)
        PrepareWorldWeatherSprites(weather, context.queue);
    data.map->Draw(*context.queue, *context.display, *context.commands);
    BeginWorldPalettes(data.palette_cache);

    u32 capacity = 124 - context.sprites->sprite_count;
    if (capacity <= 128) {
        WorldSpriteDrawBuffer batch;
        EntityDrawContext draw;
        SetWorldDrawContext(&draw, context.queue, context.display, &batch, GetCameraX(), GetCameraY());
        AEntity ** head = data.entities;
        AEntity ** entities = head;
        if (*entities)
            (*entities)->Draw(draw);
        if (weather_effect.Get())
            weather_effect->Draw(&batch);
        if (data.sprite_effects.Get())
            data.sprite_effects->Draw(&batch, *draw.queue);

        GameSceneSpriteDrawContext sprites(draw.queue, draw.buffer);
        GameSceneIndexedSprite * fireplace = fireplace_sprite.Get();
        if (fireplace) {
            if (fireplace->UpdateAnimation().flags.wrapped && fireplace_animation_pending) {
                fireplace_animation_pending = 0;
                fireplace_sprite->SetAnimation(1);
            }
            switch (static_cast<i32>(vfunc_14()) - MAP_POULTRY_FARM_HOUSE_1F) {
            case MAP_FARMHOUSE - MAP_POULTRY_FARM_HOUSE_1F:
                fireplace_sprite->Draw(sprites, 48 - GetCameraX(), 48 - GetCameraY(),
                    WorldSpritePriorities(3), 0x1FFFFFF);
                break;
            case MAP_MOUNTAIN_COTTAGE - MAP_POULTRY_FARM_HOUSE_1F:
                fireplace_sprite->Draw(sprites, 104 - GetCameraX(), 48 - GetCameraY(),
                    WorldSpritePriorities(3), 0x1FFFFFF);
                break;
            case MAP_TOWN_COTTAGE - MAP_POULTRY_FARM_HOUSE_1F:
                fireplace_sprite->Draw(sprites, 24 - GetCameraX(), 48 - GetCameraY(),
                    WorldSpritePriorities(3), 0x1FFFFFF);
                break;
            case MAP_POULTRY_FARM_HOUSE_1F - MAP_POULTRY_FARM_HOUSE_1F:
                fireplace_sprite->Draw(sprites, 56 - GetCameraX(), 48 - GetCameraY(),
                    WorldSpritePriorities(3), 0x1FFFFFF);
                break;
            case MAP_BASIL_HOUSE_2F - MAP_POULTRY_FARM_HOUSE_1F:
                fireplace_sprite->Draw(sprites, 104 - GetCameraX(), 48 - GetCameraY(),
                    WorldSpritePriorities(3), 0x1FFFFFF);
                break;
            }
        }

        GameSceneIndexedSprite * beach = beach_house_sprite.Get();
        if (beach) {
            beach->UpdateAnimation();
            beach_house_sprite->Draw(sprites, 88 - GetCameraX(), 16 - GetCameraY(),
                WorldSpritePriorities(2), 0x1FFFFFF);
        }
        for (u32 i = 0; i < ARRAY_COUNT(hill_seasonal_sprites); ++i) {
            SmartPtr<GameSceneIndexedSprite> * slot = &hill_seasonal_sprites[i];
            if (slot->Get()) {
                i32 x = 888 + i * 40;
                slot->Get()->Draw(sprites, x - GetCameraX(), 480 - GetCameraY(), 0x55, 0x1FFFFFF);
            }
        }
        if (winter_and_fireplace_sprites[0].Get()) {
            switch (static_cast<i32>(vfunc_14())) {
            case MAP_SOUTH_SIDE_TOWN:
                winter_and_fireplace_sprites[0]->Draw(sprites, 556 - GetCameraX(), 134 - GetCameraY(),
                    WorldSpritePriorities(1), 0x1FFFFFF);
                break;
            case MAP_FOREST:
                winter_and_fireplace_sprites[0]->Draw(sprites, 620 - GetCameraX(), 118 - GetCameraY(),
                    WorldSpritePriorities(1), 0x1FFFFFF);
                break;
            case MAP_MOTHERS_HILL_MIDDLE:
                winter_and_fireplace_sprites[0]->Draw(sprites, 352 - GetCameraX(), 35 - GetCameraY(),
                    WorldSpritePriorities(1), 0x1FFFFFF);
                break;
            case MAP_FARM:
                winter_and_fireplace_sprites[0]->Draw(sprites, 136 - GetCameraX(), 35 - GetCameraY(),
                    WorldSpritePriorities(1), 0x1FFFFFF);
                break;
            }
        }
        if (winter_and_fireplace_sprites[1].Get())
            winter_and_fireplace_sprites[1]->Draw(sprites, 565 - GetCameraX(), 19 - GetCameraY(),
                WorldSpritePriorities(1), 0x1FFFFFF);

        GameSceneIndexedSprite * television;
        // Keep the television handle live across the animation and house-level calls.
        THUMB_REGISTER_SCOPE(3, television = television_sprite.Get(););
        if (television) {
            television->UpdateAnimation();
            u32 level = save->farm.farm_house.GetUpgradeLevel();
            switch (static_cast<i32>(vfunc_14())) {
            case MAP_FARMHOUSE:
                television_sprite->Draw(sprites, gFarmHouseUpgradeDrawPositions[level].x * 8 - GetCameraX(),
                    gFarmHouseUpgradeDrawPositions[level].y * 8 - GetCameraY(),
                    WorldSpritePriorities(2), 0x1FFFFFF);
                break;
            case MAP_TOWN_COTTAGE:
                television_sprite->Draw(sprites, gFarmHouseUpgradeDrawPositions[0].x * 8 - GetCameraX(),
                    gFarmHouseUpgradeDrawPositions[0].y * 8 - GetCameraY(),
                    WorldSpritePriorities(2), 0x1FFFFFF);
                break;
            }
        }

        if (vase_sprite.Get() && vfunc_14() == MAP_FARMHOUSE) {
            switch (save->farm.farm_house.GetUpgradeLevel()) {
            case 0:
                vase_sprite->Draw(sprites, 160 - GetCameraX(), 48 - GetCameraY(),
                    WorldSpritePriorities(2), 0x1FFFFFF);
                break;
            case 1:
                vase_sprite->Draw(sprites, 280 - GetCameraX(), 48 - GetCameraY(),
                    WorldSpritePriorities(2), 0x1FFFFFF);
                break;
            case 2:
                vase_sprite->Draw(sprites, 344 - GetCameraX(), 48 - GetCameraY(),
                    WorldSpritePriorities(2), 0x1FFFFFF);
                break;
            }
        }

        if (HasWorldLandingSprite(data.item_landing_graphic)) {
            UpdateWorldLandingSprite(data.item_landing_graphic);
            i32 x = GetCameraX();
            i32 y = GetCameraY();
            DrawWorldLandingSprite(data.item_landing_graphic, sprites, x, y);
        }

        for (u32 i = 0; i < ARRAY_COUNT(farm_moles); ++i) {
            // The tile cursor advances by a whole mole record, independently of the status byte.
            FarmMoleTile * tile = reinterpret_cast<FarmMoleTile *>(
                reinterpret_cast<u8 *>(&farm_moles[0].tile) + i * sizeof(FarmMoleState));
            if (farm_moles[i].status.state == 1) {
                i32 x = tile->x * 8 + 8;
                i32 y = tile->y * 8 + 8;
                GameSceneIndexedSprite * sprite = farm_moles[i].sprite.Get();
                i32 draw_x = x - GetCameraX();
                i32 draw_y = y - GetCameraY();
                sprite->Draw(sprites, draw_x, draw_y, 0xAA, 0x8000 - y);
            }
        }

        GameSceneScriptController * script = gCurrentGameSceneScriptController;
        u32 icon_count = ARRAY_COUNT(event_icon_sprites.slots);
        for (u32 i = 0; i < icon_count; ++i) {
            GameSceneEventIconRecord & icon = script->event_icon_records[i];
            if (icon.State() == 1 && icon.location.map == vfunc_14()) {
                i32 x = icon.location.GetX();
                i32 y = icon.location.y;
                u32 layer = icon.layer;
                GameSceneGroupSprite * sprite = event_icon_sprites[i].Get();
                i32 draw_x = x - GetCameraX();
                i32 draw_y = y - GetCameraY();
                DrawWorldEventIcon(WorldIconSprite(sprite), sprites, draw_x, draw_y, layer, 0x8000 - y);
            }
        }

        // Resume at the first deferred entity. The head has already drawn this frame.
        u32 cursor = data.entity_draw_cursor;
        u32 limit = ARRAY_COUNT(data.entities);
        if (cursor >= limit)
            cursor = 0;
        AEntity ** const & base = entities;
        AEntity ** start = base + cursor;
        AEntity ** end = WorldEntityEnd(this);
        AEntity ** it = start;
        if (batch.count >= capacity) {
            cursor = it - entities;
        } else {
            do {
                if (it != head)
                    DrawWorldEntity(*it, draw);
                if (++it == end)
                    it = entities;
                if (it == start)
                    break;
                if (batch.count >= capacity) {
                    cursor = it - entities;
                    break;
                }
            } while (true);
        }
        data.entity_draw_cursor = cursor;
        batch.WriteSprites(*context.sprites);
    }

    MapData const * map = GetMapData(data.map->map_data_id);
    UploadWorldPalettes(data.palette_cache, context.queue, map->environment ^ 1);
    ReleaseWorldPalettes(data.palette_cache);
}

void GameSceneWorld::RefreshMapTimeOfDayPalette()
{
    GameSceneWorld & world = *this;
    world.data.map.value->RefreshAppearance(world.time_of_day_period,
        world.time_palette_blend, 30 - world.time_palette_blend);
    if (GetMapData(world.data.map.value->map_data_id)->environment == MAP_ENVIRONMENT_OUTDOOR_RULES) {
        GameCalendar const & calendar = *world.calendar;
        UpdateWorldTimeOfDayPalettes(world, calendar.time.clock_hour,
            calendar.time.clock_minute, 1);
    }
}

extern "C" void RepositionBlockedFarmHouseEntities(GameSceneWorld & world);

static inline void ClearChangeMapIcon(SmartPtr<GameSceneGroupSprite> * slot, GameSceneGroupSprite * replacement)
{
    GameSceneGroupSprite * previous = slot->Get();
    if (replacement != previous && previous)
        DestroyChangeMapIcon(previous);
    // SmartPtr stores only the owned pointer. Keep the legacy destructor dispatch above.
    *reinterpret_cast<GameSceneGroupSprite **>(slot) = replacement;
}

// Keep the original Thumb entry and its byte-sized audio flag.
extern "C" void ChangeWorldMap(GameSceneWorld * world, Location const * location, u8 update_audio) asm(
    "ChangeMap__14GameSceneWorldRC8Locationb");
void ChangeWorldMap(GameSceneWorld * world, Location const * location, u8 update_audio)
{
    AEntity ** entity;
    AEntity ** entity_end;
    GameSceneEventIconRecord const * icon_records;
    u32 icon_index;
    u32 icon_count;
    u32 icon_state;
    void ** weather_slot;
    AEntity ** first_entity;
    AEntity ** end_entity;
    {
        entity = world->data.entities;
        entity_end = world->data.EntitiesEnd();
        if (entity != entity_end)
            do
            {
                AEntity * current_entity = *entity;
                if (current_entity)
                    current_entity->vfunc_14();
                entity++;
            } while (entity != entity_end);
    }
    icon_records = gCurrentGameSceneScriptController->event_icon_records;

    {
        u32 slot_index = 0;
        first_entity = world->data.entities;
        end_entity = world->data.EntitiesEnd();
        weather_slot = reinterpret_cast<void **>(&world->weather_effect);
        u32 slot_count;
        do
        {
            ClearChangeMapIcon(world->event_icon_sprites.Begin() + slot_index, nullptr);
            slot_index++;
            slot_count = ARRAY_COUNT(((GameSceneWorldEventIconSprites *)nullptr)->slots);
        } while (slot_index < slot_count);
    }
    if (location->map != MAP_FARM)
    {
        GameSceneWorldMap * map = world->data.map.value;
        if (map->map == MAP_FARM)
        {
            void * farm_tiles = world->farm_tile_attributes;
            if (farm_tiles)
                CopyHardwareDma3(map->tile_attributes, farm_tiles, 128 * 88 * sizeof(FieldRenderTileAttributes));
        }
    }
    {
        GameSceneWorldMap * map = world->data.map.value;
        map->SetLocation(
            *location, world->time_of_day_period, world->time_palette_blend,
            30 - world->time_palette_blend);
    }
    world->data.entity_auxiliary_sprites = nullptr;
    {
        SmartPtr<GameSceneWeatherEffect> * weather = reinterpret_cast<SmartPtr<GameSceneWeatherEffect> *>(weather_slot);
        *weather = nullptr;
    }
    world->data.sprite_effects = nullptr;
    icon_index = 0;
    do
    {
        GameSceneEventIconRecord const * entry = &icon_records[icon_index];
        icon_state = entry->state;
        if (icon_state == 1)
        {
            u32 icon_map = entry->location.map;
            if (icon_map == world->vfunc_14())
            {
                SmartPtr<GameSceneGroupSprite> * slot;
                slot = world->event_icon_sprites.Begin();
                slot += icon_index;
                // These scopes keep the owning slot live across the sprite construction.
                do
                {
                    do
                    {
                        ReplaceChangeMapIcon(
                            slot,
                            new GameSceneGroupSprite(
                                world->GetObjectIconArchive(), entry->icon_id,
                                world, 2, 0x1B));
                    } while (0);
                } while (0);
            }
        }

        icon_index++;
        icon_count = ARRAY_COUNT(((GameSceneWorldEventIconSprites *)nullptr)->slots);
    } while (icon_index < icon_count);
    world->data.entity_auxiliary_sprites =
        new EntityAuxiliarySprites(world);
    if (GetMapData(world->data.map->map_data_id)->environment == MAP_ENVIRONMENT_OUTDOOR_RULES)
    {
        i32 map_id = world->data.map->map;
        u32 const * saved_weather = &world->save->clock.weather_today;
        i32 weather;
        switch (static_cast<MaryMapId>(map_id))
        {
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
                weather = *saved_weather;
                break;
        }
        switch (weather)
        {
            case WEATHER_RAIN:
                SetWorldWeatherEffect(*world, GameSceneWeatherEffect::RAIN);
                break;
            case WEATHER_SNOW:
                SetWorldWeatherEffect(*world, GameSceneWeatherEffect::SNOW);
                break;
        }
    }
    world->data.sprite_effects =
        new WorldSpriteEffects(world, world->data.map->map_data_id);
    RefreshWorldFireplaceSprite(*world);
    RefreshWorldVase(*world);
    RefreshWorldBeachHouseSprite(*world);
    RefreshWorldHillSeasonalSprites(*world);
    RefreshWorldWinterAndFireplaceSprites(*world);
    RepositionBlockedFarmHouseEntities(*world);
    {
        AEntity ** entity = first_entity;
        AEntity ** entity_end = end_entity;
        if (entity != entity_end)
            do
            {
                AEntity * current_entity = *entity;
                if (current_entity)
                    current_entity->vfunc_10();
                entity++;
            } while (entity != entity_end);
    }
    if (update_audio &&
        (!world->save->event_state.HasRegisteredEvents() ||
         !world->scene->IsBackgroundMusicActive()))
        UpdateWorldBackgroundAudio(*world);
    if (GetMapData(world->data.map->map_data_id)->environment == MAP_ENVIRONMENT_OUTDOOR_RULES)
    {
        GameCalendar const & calendar = *world->calendar;
        UpdateWorldTimeOfDayPalettes(*world, calendar.time.clock_hour, calendar.time.clock_minute, 1);
    }
}

bool GameSceneWorld::CanLeaveFootprints(Location const & location)
{
    GameSceneWorld & world = *this;
    if (GetMapData(world.data.map.value->map_data_id)->environment != MAP_ENVIRONMENT_OUTDOOR_RULES
        || (GetCalendarEffectiveSeason(world.save->clock.calendar) != SEASON_WINTER
            && !CanLeaveBeachFootprints(world.data.map.value, location)))
        return false;
    return true;
}

i32 GameSceneWorld::GetMapPixelWidth(u32 map)
{
    GameSceneWorld & world = *this;
    u32 season = GetCalendarEffectiveSeason(world.save->clock.calendar);
    u32 house = world.save->farm.farm_house.GetUpgradeLevel();
    u32 coop = world.save->farm.coop.GetUpgradeLevel();
    u32 barn = world.save->farm.barn.GetUpgradeLevel();
    u32 data_id = SelectMapDataId(map, season, house, coop, barn);
    return GetMapData(data_id)->width * 8;
}

i32 GameSceneWorld::GetMapPixelHeight(u32 map)
{
    GameSceneWorld & world = *this;
    u32 season = GetCalendarEffectiveSeason(world.save->clock.calendar);
    u32 house = world.save->farm.farm_house.GetUpgradeLevel();
    u32 coop = world.save->farm.coop.GetUpgradeLevel();
    u32 barn = world.save->farm.barn.GetUpgradeLevel();
    u32 data_id = SelectMapDataId(map, season, house, coop, barn);
    return GetMapData(data_id)->height * 8;
}

MapTerrainView GameSceneWorld::GetMapTerrain(u32 map_id)
{
    if (map_id > MAP_LAKE_MINE_FLOOR_255)
        return MapTerrainView(nullptr, 0, 0);
    GameSceneWorldMap * current = this->data.map.value;
    u32 current_map = current->map;
    if (map_id == MAP_FARM && current_map != MAP_FARM)
        return MapTerrainView(this->farm_tile_attributes, 128, 88);

    u32 data_id;
    if (current_map == map_id) {
        data_id = current->map_data_id;
    } else {
        u32 season = GetCalendarEffectiveSeason(this->save->clock.calendar);
        u32 house = this->save->farm.farm_house.GetUpgradeLevel();
        u32 coop = this->save->farm.coop.GetUpgradeLevel();
        u32 barn = this->save->farm.barn.GetUpgradeLevel();
        data_id = SelectMapDataId(map_id, season, house, coop, barn);
    }
    MapData const * data = GetMapData(data_id);
    u32 width = data->width;
    u32 height = data->height;
    FieldRenderTileAttributes const * attributes;
    u8 const * indices;
    if (current_map == map_id) {
        GameSceneWorldMap * active = this->data.map.value;
        // The native branch performs this lookup even though its result is unused.
        GetMapData(active->map_data_id);
        indices = nullptr;
        attributes = active->tile_attributes;
    } else {
        indices = data->GetTerrainIndices();
        attributes = data->terrain_attributes;
    }
    return MapTerrainView(attributes, indices, width, height);
}

static inline u8 * NextSpritePaletteBank(u8 * bank)
{
    return bank + sizeof(IndexedResourcePaletteBank);
}

extern "C" void CopySpritePaletteBank(void *, void const *, u32) asm("memcpy");

static inline void FillSpritePaletteTint(u16 * first, u16 * last, u32 const * value)
{
    for (; first != last; ++first)
        *first = *value;
}

static inline void FillSpritePaletteTintWithScopedEnd(u16 * first, u16 * tint_colors, u32 const * value)
{
    u16 * last;
    // Keep the address of the end of the tint bank separate from the running cursor.
    THUMB_REGISTER_SCOPE(2, last = tint_colors + sizeof(IndexedResourcePaletteBank) / sizeof(u16););
    for (; first != last; ++first)
        *first = *value;
}

static inline Rgb5BlendWeights MakeSpritePaletteBlendWeights(u32 first_weight, u32 second_weight)
{
    Rgb5BlendWeights value;
    Rgb5BlendWeights * fields = &value;
    fields->first = first_weight;
    fields->second = second_weight;
    return value;
}

// Keep the second bank relative to the first when both use the same source.
static inline IndexedResourcePaletteBank * NextSpritePaletteBank(IndexedResourcePaletteBank * bank)
{
    return bank + 1;
}

static inline void FillTransitionTint(u16 * first, u16 * last, u32 const * color)
{
    // Give the second fill its own store scope so its cursor survives the blend.
    for (; first != last; ++first)
        THUMB_REGISTER_SCOPE(1, *first = *color;);
}

static inline void FillEveningTint(u16 * first, u32 const * color)
{
    u16 * last;
    // The evening fill retains the end address across the first bank.
    THUMB_REGISTER_SCOPE(7, last = first + sizeof(IndexedResourcePaletteBank) / sizeof(u16););
    for (; first != last; ++first)
        *first = *color;
}

// RGB(0, 9, 8), with the green component built before adding blue.
#define EVENING_TINT_COLOR \
    ({ \
        u32 channel = 8; \
        u32 green = RGB(0, channel, 0) | RGB(0, 1, 0); \
        green | RGB(0, 0, channel); \
    })

// Each blend builds its own two bitfields on the stack. Passing a returned
// weight object here introduces an additional copy for each bank.
#define SET_TINT_WEIGHTS(WEIGHTS, TINT, SOURCE) \
    { \
        Rgb5BlendWeights * fields = &(WEIGHTS); \
        { \
            u32 tint_weight = (TINT); \
            fields->first = tint_weight; \
        } \
        { \
            u32 source_weight = (SOURCE); \
            fields->second = source_weight; \
        } \
    }

#define TINT_WORLD_BANK(DEST, SOURCE, FIRST, SECOND, COLOR, FILL) \
    do { \
        Rgb5BlendWeights weights; \
        SET_TINT_WEIGHTS(weights, FIRST, SECOND) \
        u16 * destination = (DEST); \
        { \
            Rgb5BlendWeights * packed = &weights; \
            u32 color = (COLOR); \
            FILL(tint.colors, tint.colors + ARRAY_COUNT(tint.colors), &color); \
            BlendRgb5PaletteBank(destination, tint.colors, (SOURCE)->base_palette.colors, *packed); \
        } \
    } while (0)

// Hold the rain color across the weight load. The second bank reuses it,
// leaving the first destination in the high register until the mixer call.
#define TINT_RAIN_BANK(SOURCE) \
    do { \
        Rgb5BlendWeights weights; \
        SET_TINT_WEIGHTS(weights, 10, 20) \
        u16 * destination = (SOURCE)->transition_palettes[0].colors; \
        { \
            Rgb5BlendWeights * packed = &weights; \
            u32 rain; \
            THUMB_REGISTER_SCOPE(2, rain = RGB(18, 17, 26);); \
            u32 color = rain; \
            FillSpritePaletteTint(tint.colors, tint.colors + ARRAY_COUNT(tint.colors), &color); \
            asm("" : : "r"(rain)); \
            Rgb5BlendWeights factors = *packed; \
            asm("" : : "l"(rain)); \
            BlendRgb5PaletteBank(destination, tint.colors, (SOURCE)->base_palette.colors, factors); \
        } \
    } while (0)

EC void UpdateWorldTimeOfDayPalettes(GameSceneWorld & world, u32 hour, u32 minute, u8 force)
{
    IndexedResourcePaletteBank tint;
    TimeOfDayPeriod period = GetWorldTimeOfDayPeriod(world, hour);
    if (world.time_of_day_period != period || force) {
        world.time_of_day_period = period;
        SetWorldMapTimeOfDayPalette(*world.data.map.value, period);
        i32 map = world.data.map.value->map;
        GameStateClock const * clock = &world.save->clock;
        i32 lighting;
        switch (static_cast<MaryMapId>(map)) {
        case MAP_MOTHERS_HILL_SUMMIT_CLEAR:
        case MAP_MOTHERS_HILL_SUMMIT_RAIN:
            lighting = WEATHER_SUNNY;
            break;
        case MAP_MOTHERS_HILL_SUMMIT_SNOW:
            lighting = WEATHER_RAIN;
            break;
        case MAP_MOTHERS_HILL_SUMMIT_WINTER:
            lighting = WEATHER_SNOW;
            break;
        default:
            lighting = clock->weather_today;
            break;
        }
        GameScenePaletteCache * cache = &world.data.palette_cache;
        i32 phase = world.time_of_day_period;
        // Retain the selected weather separately while iterating over the palette cache.
        i32 weather = lighting;

        u32 count = cache->ResourceCount();
        for (u32 i = 0; i < count; ++i) {
            GameScenePaletteResource * resources = cache->resources;
            GameScenePaletteResource * resource = &resources[i];
            if (!resource->apply_environment_tint) {
                // Keep the base bank live for both copies, then advance to the dirty flag.
                THUMB_REGISTER_SCOPE(8, THUMB_REGISTER_SCOPE(8, THUMB_REGISTER_SCOPE(8,
                    resource->transition_palettes[0] = resource->base_palette;);););
                resource->transition_palettes[1] = resource->base_palette;
                GameScenePaletteResource * updated = resource;
                asm("" : "+l"(updated));
                updated->palette_dirty = true;
                continue;
            }

            switch (weather) {
            case WEATHER_SUNNY:
            case WEATHER_TYPHOON:
            case WEATHER_SNOWSTORM:
                switch (phase) {
                case TIME_OF_DAY_PERIOD_NIGHT:
                    // The first fill needs its own register scope before the morning colors.
                    do {
                        Rgb5BlendWeights weights;
                        SET_TINT_WEIGHTS(weights, 10, 20)
                        u16 * destination = resource->transition_palettes[0].colors;
                        {
                            Rgb5BlendWeights * packed = &weights;
                            // Keep the night color in r3 through the fill of the first bank.
                            register u32 night asm("r3") = RGB(9, 9, 9);
                            u32 color = night;
                            FillSpritePaletteTint(tint.colors, tint.colors + ARRAY_COUNT(tint.colors), &color);
                            asm("" : : "r"(night));
                            BlendRgb5PaletteBank(destination, tint.colors, resource->base_palette.colors, *packed);
                        }
                    } while (0);
                    TINT_WORLD_BANK(NextSpritePaletteBank(resource->transition_palettes)->colors,
                        resource, 9, 21, RGB(10, 29, 6), FillTransitionTint);
                    break;
                case TIME_OF_DAY_PERIOD_MORNING:
                    TINT_WORLD_BANK(resource->transition_palettes[0].colors,
                        resource, 9, 21, RGB(10, 29, 6), FillTransitionTint);
                    {
                        u16 * next;
                        // Preserve the bank address through the morning mixer call.
                        THUMB_REGISTER_SCOPE(8, THUMB_REGISTER_SCOPE(8,
                            next = NextSpritePaletteBank(resource->transition_palettes)->colors;););
                        CopySpritePaletteBank(next, resource->base_palette.colors, sizeof(IndexedResourcePaletteBank));
                    }
                    break;
                case TIME_OF_DAY_PERIOD_AFTERNOON:
                    CopySpritePaletteBank(resource->transition_palettes[0].colors,
                        resource->base_palette.colors, sizeof(IndexedResourcePaletteBank));
                    TINT_WORLD_BANK(NextSpritePaletteBank(resource->transition_palettes)->colors,
                        resource, 3, 27, EVENING_TINT_COLOR, FillSpritePaletteTint);
                    break;
                case TIME_OF_DAY_PERIOD_EVENING:
                    // Keep the first blend separate from the night fill.
                    do {
                        Rgb5BlendWeights weights;
                        SET_TINT_WEIGHTS(weights, 3, 27)
                        u16 * destination = resource->transition_palettes[0].colors;
                        {
                            Rgb5BlendWeights * packed = &weights;
                            u32 color = EVENING_TINT_COLOR;
                            FillEveningTint(tint.colors, &color);
                            BlendRgb5PaletteBank(destination, tint.colors, resource->base_palette.colors, *packed);
                        }
                    } while (0);
                    TINT_WORLD_BANK(NextSpritePaletteBank(resource->transition_palettes)->colors,
                        resource, 10, 20, RGB(9, 9, 9), FillTransitionTint);
                    break;
                }
                break;
            case WEATHER_RAIN:
            case WEATHER_SNOW:
                switch (phase) {
                case TIME_OF_DAY_PERIOD_NIGHT:
                    // Retain the first destination while preparing the second bank.
                    THUMB_REGISTER_SCOPE(1, TINT_WORLD_BANK(resource->transition_palettes[0].colors,
                        resource, 10, 20, RGB(9, 9, 9), FillSpritePaletteTint););
                    TINT_WORLD_BANK(NextSpritePaletteBank(resource->transition_palettes)->colors,
                        resource, 10, 20, RGB(18, 17, 26), FillTransitionTint);
                    break;
                // Morning and afternoon use the same colors but have distinct bank slots on the stack.
                case TIME_OF_DAY_PERIOD_MORNING:
                    TINT_RAIN_BANK(resource);
                    TINT_WORLD_BANK(NextSpritePaletteBank(resource->transition_palettes)->colors,
                        resource, 10, 20, RGB(18, 17, 26), FillTransitionTint);
                    break;
                case TIME_OF_DAY_PERIOD_AFTERNOON:
                    TINT_RAIN_BANK(resource);
                    TINT_WORLD_BANK(NextSpritePaletteBank(resource->transition_palettes)->colors,
                        resource, 10, 20, RGB(18, 17, 26), FillTransitionTint);
                    break;
                case TIME_OF_DAY_PERIOD_EVENING:
                    TINT_WORLD_BANK(resource->transition_palettes[0].colors,
                        resource, 10, 20, RGB(18, 17, 26), FillSpritePaletteTint);
                    TINT_WORLD_BANK(NextSpritePaletteBank(resource->transition_palettes)->colors,
                        resource, 10, 20, RGB(9, 9, 9), FillTransitionTint);
                    // The evening blend has a separate return path from the daytime blends.
                    asm("");
                    break;
                }
                break;
            }
            resource->palette_dirty = true;
        }
        force = 1;
    }

    u32 blend = static_cast<u8>(GetTimeOfDayTransitionValue(hour, minute,
        GetCalendarEffectiveSeason(world.save->clock.calendar), static_cast<TimeOfDayPeriod>(world.time_of_day_period)));
    if (world.time_palette_blend != blend || force) {
        world.time_palette_blend = blend;
        world.data.map.value->BlendTimeOfDayPalettes(world.time_palette_blend, 30 - world.time_palette_blend);
        u32 first = world.time_palette_blend;
        u32 second = 30 - first;
        u32 count = world.data.palette_cache.ResourceCount();
        for (u32 i = 0; i < count; ++i) {
            GameScenePaletteResource & resource = world.data.palette_cache.resources[i];
            Rgb5BlendWeights weights = MakeSpritePaletteBlendWeights(first, second);
            BlendRgb5PaletteBank(resource.blended_palette.colors, resource.transition_palettes[0].colors,
                resource.transition_palettes[1].colors, weights);
            resource.palette_dirty = true;
        }
    }
}

#undef EVENING_TINT_COLOR
#undef SET_TINT_WEIGHTS
#undef TINT_WORLD_BANK
#undef TINT_RAIN_BANK


EC TimeOfDayPeriod GetWorldTimeOfDayPeriod(GameSceneWorld &, u32 hour)
{
    if (hour <= 5)
        return TIME_OF_DAY_PERIOD_NIGHT;
    else if (hour <= 11)
        return TIME_OF_DAY_PERIOD_MORNING;
    else if (hour > 17)
        return TIME_OF_DAY_PERIOD_EVENING;
    else
        return TIME_OF_DAY_PERIOD_AFTERNOON;
}

extern "C" PlayerActor * CreateWorldPlayerEntity(GameObject *, GameStateSaveImage *);

void GameSceneWorld::vfunc_38(u32 entity_id)
{
    // Slots 76-93 are native IDs not yet represented in MaryEntityId.
    // The retail object factory uses 45 for the wild dog, not the Frisbee.
    enum {
        WildDogSlot = 45, FirstEggSlot = 76, LastEggSlot = 83, AmbientSlot = 84,
        FirstSouthTownSlot = 85, LastSouthTownSlot = 87, SecondSouthTownSlot = 88,
        LastSecondSouthTownSlot = 90, YodelRanchVisitorSlot = 91, InnVisitorSlot = 92,
        EventEffectSlot = 93
    };
    AEntity ** const slots = data.entities;
    AEntity ** const slot = slots + entity_id;
    if (AEntity * old_entity = *slot) {
        delete old_entity;
        *slot = 0;
    }

    AEntity * entity = 0;

    switch (entity_id) {
        case ENTITY_PLAYER:
            entity = CreateWorldPlayerEntity(this, save);
            break;
        case ENTITY_FARM_DOG:
        {
            if (save->event_state.frisbee_tournament_player_dog_entry_selected)
                break;
            HeldItem const & hand = save->farmer.held_item;
            if (!IsHeldItemEmpty(&hand) && hand.GetKind() == HeldItem::KIND_DOG)
                break;
            entity = new DogActor(this, &save->dog, &save->ball_location);
            break;
        }
        case ENTITY_FARM_HORSE:
            if (!save->event_state.festival_horse_race_player_entry_selected &&
                !save->event_state.fall_festival_horse_race_player_entry_selected)
                if (Horse * horse = save->farm.GetHorse())
                    entity = new HorseActor(this, horse);
            break;
        case ENTITY_ANIMAL_CHICKEN_SLOT_1:
        case ENTITY_ANIMAL_CHICKEN_SLOT_2:
        case ENTITY_ANIMAL_CHICKEN_SLOT_3:
        case ENTITY_ANIMAL_CHICKEN_SLOT_4:
        case ENTITY_ANIMAL_CHICKEN_SLOT_5:
        case ENTITY_ANIMAL_CHICKEN_SLOT_6:
        case ENTITY_ANIMAL_CHICKEN_SLOT_7:
        case ENTITY_ANIMAL_CHICKEN_SLOT_8:
        {
            u32 const index = entity_id - ENTITY_ANIMAL_CHICKEN_SLOT_1;
            HeldItem const & hand = save->farmer.held_item;
            if (!IsHeldItemEmpty(&hand) && hand.GetKind() == HeldItem::KIND_CHICKEN &&
                GetHeldChickenSlot(&hand) == index)
                break;
            if (index == static_cast<u32>(save->farm.coop.GetContestAnimalIndex()))
                break;
            if (index >= save->farm.coop.GetCapacity())
                break;
            Chicken * chicken = save->farm.coop.GetChicken(index);
            if (chicken)
                entity = new ChickenActor(this, chicken);
        }
            break;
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
            u32 const index = entity_id - ENTITY_BARN_ANIMAL_SLOT_1;
            if (index == static_cast<u32>(save->farm.barn.GetContestAnimalIndex()))
                break;
            if (index >= save->farm.barn.GetCapacity())
                break;
            if (Cow * cow = save->farm.barn.GetCow(index))
                entity = new CowActor(this, cow);
            else if (Sheep * sheep = save->farm.barn.GetSheep(index))
                entity = new SheepActor(this, sheep);
        }
            break;
        case FirstEggSlot:
        case 77:
        case 78:
        case 79:
        case 80:
        case 81:
        case 82:
        case LastEggSlot:
        {
            u32 const index = entity_id - FirstEggSlot;
            if (index < save->farm.coop.GetCapacity())
                if (Coop::Egg const * egg = save->farm.coop.GetEgg(index))
                    entity = new CoopEggEntity(this, egg->location);
        }
            break;
        case ENTITY_BALL:
        {
            if (!save->farmer.HasDogBall())
                break;
            HeldItem const & hand = save->farmer.held_item;
            if (!IsHeldItemEmpty(&hand) && hand.GetKind() == HeldItem::KIND_ARTICLE &&
                hand.GetArticle().GetId() == ITEM_ARTICLE_BALL)
                break;
            i32 missing = save->farmer.rucksack.GetFirstSlotWithArticle(ITEM_ARTICLE_BALL);
            if (missing != -1)
                break;
            if (Shelf * shelf = save->farm.farm_house.GetShelf())
                if (shelf->GetFirstSlotWith(ITEM_ARTICLE_BALL) != missing)
                    break;
            entity = new DogBallEntity(this, &save->ball_location);
            break;
        }
        case ENTITY_BASKET:
        {
            if (!save->farmer.HasShippingBasket())
                break;
            HeldItem const & hand = save->farmer.held_item;
            if (!IsHeldItemEmpty(&hand) && hand.GetKind() == HeldItem::KIND_BASKET)
                break;
            entity = new ShippingBasketEntity(this, &save->shipping_basket);
            break;
        }
        case ENTITY_STAID:
            entity = new HarvestSpriteActor(this, ENTITY_STAID - ENTITY_STAID, &save->npcs, &save->farm);
            break;
        case ENTITY_NAPPY:
            entity = new HarvestSpriteActor(this, ENTITY_NAPPY - ENTITY_STAID, &save->npcs, &save->farm);
            break;
        case ENTITY_BOLD:
            entity = new HarvestSpriteActor(this, ENTITY_BOLD - ENTITY_STAID, &save->npcs, &save->farm);
            break;
        case ENTITY_CHEF:
            entity = new HarvestSpriteActor(this, ENTITY_CHEF - ENTITY_STAID, &save->npcs, &save->farm);
            break;
        case ENTITY_AQUA:
            entity = new HarvestSpriteActor(this, ENTITY_AQUA - ENTITY_STAID, &save->npcs, &save->farm);
            break;
        case ENTITY_HOGGY:
            entity = new HarvestSpriteActor(this, ENTITY_HOGGY - ENTITY_STAID, &save->npcs, &save->farm);
            break;
        case ENTITY_TIMID:
            entity = new HarvestSpriteActor(this, ENTITY_TIMID - ENTITY_STAID, &save->npcs, &save->farm);
            break;
        case ENTITY_LILLIA:
            entity = new LilliaNpcActor(this, &save->npcs.lillia, save);
            break;
        case ENTITY_RICK:
            entity = new RickNpcActor(this, &save->npcs.rick, save);
            break;
        case ENTITY_POPURI:
            entity = new PopuriNpcActor(this, &save->npcs.popuri, save);
            break;
        case ENTITY_BARLEY:
            entity = new BarleyNpcActor(this, &save->npcs.barley, save);
            break;
        case ENTITY_MAY:
            entity = new MayNpcActor(this, &save->npcs.may, save);
            break;
        case ENTITY_SAIBARA:
            entity = new SaibaraNpcActor(this, &save->npcs.saibara, save);
            break;
        case ENTITY_GRAY:
            entity = new GrayNpcActor(this, &save->npcs.gray, save);
            break;
        case ENTITY_DUKE:
            entity = new DukeNpcActor(this, &save->npcs.duke, save);
            break;
        case ENTITY_MANNA:
            entity = new MannaNpcActor(this, &save->npcs.manna, save);
            break;
        case ENTITY_BASIL:
            entity = new BasilNpcActor(this, &save->npcs.basil, save);
            break;
        case ENTITY_ANNA:
            entity = new AnnaNpcActor(this, &save->npcs.anna, save);
            break;
        case ENTITY_MARY:
            entity = new MaryNpcActor(this, &save->npcs.mary, save);
            break;
        case ENTITY_THOMAS:
            entity = new ThomasNpcActor(this, &save->npcs.thomas, save);
            break;
        case ENTITY_HARRIS:
            entity = new HarrisNpcActor(this, &save->npcs.harris, save);
            break;
        case ENTITY_ELLEN:
            entity = new EllenNpcActor(this, &save->npcs.ellen, save);
            break;
        case ENTITY_STU:
            entity = new StuNpcActor(this, &save->npcs.stu, save);
            break;
        case ENTITY_JEFF:
            entity = new JeffNpcActor(this, &save->npcs.jeff, save);
            break;
        case ENTITY_SASHA:
            entity = new SashaNpcActor(this, &save->npcs.sasha, save);
            break;
        case ENTITY_KAREN:
            entity = new KarenNpcActor(this, &save->npcs.karen, save);
            break;
        case ENTITY_DOCTOR:
            entity = new DoctorNpcActor(this, &save->npcs.doctor, save);
            break;
        case ENTITY_ELLI:
            entity = new ElliNpcActor(this, &save->npcs.elli, save);
            break;
        case ENTITY_CARTER:
            entity = new CarterNpcActor(this, &save->npcs.carter, save);
            break;
        case ENTITY_CLIFF:
            entity = new CliffNpcActor(this, &save->npcs.cliff, save);
            break;
        case ENTITY_DOUG:
            entity = new DougNpcActor(this, &save->npcs.doug, save);
            break;
        case ENTITY_ANN:
            entity = new AnnNpcActor(this, &save->npcs.ann, save);
            break;
        case ENTITY_KAI:
            entity = new KaiNpcActor(this, &save->npcs.kai, save);
            break;
        case ENTITY_GOTZ:
            entity = new GotzNpcActor(this, &save->npcs.gotz, save);
            break;
        case ENTITY_ZACK:
            entity = new ZackNpcActor(this, &save->npcs.zack, save);
            break;
        case ENTITY_WON:
            entity = new WonNpcActor(this, &save->npcs.won, save);
            break;
        case ENTITY_GOURMET:
            entity = new GourmetNpcActor(this, &save->npcs.gourmet, save);
            break;
        case ENTITY_HARVEST_GODDESS:
            entity = new HarvestGoddessNpcActor(this, &save->npcs.harvest_goddess, save);
            break;
        case ENTITY_KAPPA:
            entity = new KappaNpcActor(this, &save->npcs.kappa, save);
            break;
        case ENTITY_VAN:
            entity = new VanNpcActor(this, &save->npcs.van, save);
            break;
        case ENTITY_LOU_OR_RUBY:
            entity = new LouOrRubyNpcActor(this, &save->npcs.lou, save);
            break;
        case ENTITY_CHILD:
            if (Child * child = save->npcs.GetChild())
                entity = new ChildNpcActor(this, child, save);
            break;
        case AmbientSlot:
            entity = CreateWorldAmbientEntity(this, &save->ambient_records);
            break;
        case WildDogSlot:
            entity = new WildDogActor(this, &save->wild_dog);
            break;
        case ENTITY_SCRIPT_VISUAL_EFFECT_SLOT_0:
        case ENTITY_SCRIPT_VISUAL_EFFECT_SLOT_1:
        case ENTITY_SCRIPT_VISUAL_EFFECT_SLOT_2:
        case ENTITY_SCRIPT_VISUAL_EFFECT_SLOT_3:
        {
            u32 const index = entity_id - ENTITY_SCRIPT_VISUAL_EFFECT_SLOT_0;
            GameSceneControllerActorRecord * records = gCurrentGameSceneScriptController->actor_records;
            entity = new ScriptVisualEffectActor(this, records + index);
        }
            break;
        case FirstSouthTownSlot:
        case 86:
        case LastSouthTownSlot:
        {
            u32 const index = entity_id - FirstSouthTownSlot;
            entity = CreateSouthTownRoamingNpc1(this, save->npcs.GetSouthTownNpcLocation1(index), index);
        }
            break;
        case SecondSouthTownSlot:
        case 89:
        case LastSecondSouthTownSlot:
        {
            u32 const index = entity_id - SecondSouthTownSlot;
            entity = CreateSouthTownRoamingNpc2(this, save->npcs.GetSouthTownNpcLocation2(index), index);
        }
            break;
        case YodelRanchVisitorSlot:
            entity = CreateYodelRanchHouseRoamingNpc(this, save->npcs.GetYodelRanchHouseNpcLocation());
            break;
        case InnVisitorSlot:
            entity = CreateInnSecondFloorRoamingNpc(this, save->npcs.GetInnSecondFloorNpcLocation());
            break;
        case EventEffectSlot:
            entity = new EntityEventEffectHost(this, &save->event_state);
            break;
    }

    if (!entity)
        return;
    AEntity ** finish = data.entities;
    std::advance(finish, entity_id);
    *finish = entity;
    entity->vfunc_10();
}


u32 GameSceneWorld::FindNearestOverlappingEntitySlot(Location const & location, Box const & bounds)
{
    u32 nearest = ARRAY_COUNT(data.entities);
    u32 id = 1;
    AEntity ** entities = data.entities;
    // Reuse the same return storage for every entity box.
    Box result;
    Box const & box = result;
    AEntity ** slot = entities;
    std::advance(slot, id);
    do {
        AEntity * entity = *slot;
        if (entity == nullptr || location.GetMap() != entity->GetMap())
            continue;
        new (&result) Box(entity->GetBox());
        if (((bounds.x1 - box.x2) & (box.x1 - bounds.x2)
            & (bounds.y1 - box.y2) & (box.y1 - bounds.y2)) >= 0)
            continue;
        if (nearest != ARRAY_COUNT(data.entities)) {
            AEntity ** previous_slot = entities;
            std::advance(previous_slot, nearest);
            AEntity * previous = *previous_slot;
            i32 previous_x = previous->GetQ16X() >> 16;
            i32 x = location.GetX();
            i32 dx = abs(previous_x - x);
            i32 previous_y = previous->GetQ16Y() >> 16;
            i32 y = location.GetY();
            i32 dy = abs(previous_y - y);
            i32 previous_distance = dx * dx + dy * dy;
            dx = abs((entity->GetQ16X() >> 16) - x);
            dy = abs((entity->GetQ16Y() >> 16) - y);
            if (previous_distance < dx * dx + dy * dy)
                continue;
        }
        nearest = id;
    } while (++slot, ++id < ARRAY_COUNT(data.entities));
    return nearest;
}


u32 GameSceneWorld::ClaimSpritePaletteResource(i32 kind)
{
    switch (kind) {
    case 0: return 0;
    case 1:
    case 2:
    case 4: return 1;
    case 3:
    case 5: return 2;
    case 14: return 3;
    case 15:
    case 16:
    case 17:
    case 18: return 4;
    case 6:
    case 7:
    case 8:
    case 26: return 5;
    }

    u32 first = 6;
    switch (this->vfunc_14()) {
    case MAP_FARM:
        switch (kind) {
        case 9:
        case 10:
        case 11: return 6;
        case 12: return 10;
        case 13: return 11;
        case 19:
        case 21:
        case 22: return 7;
        case 20:
        case 23:
        case 25: return 8;
        case 24: return 9;
        default: first = 12;
        }
        break;
    case MAP_HARVEST_SPRITES_HUT:
        switch (kind) {
        case 19:
        case 21:
        case 22: return 6;
        case 20:
        case 23:
        case 25: return 7;
        case 24: return 8;
        default: first = 9;
        }
        break;
    case MAP_BARN:
        switch (kind) {
        case 9:
        case 10:
        case 11: return 6;
        case 12: return 10;
        case 19:
        case 21:
        case 22: return 7;
        case 20:
        case 23:
        case 25: return 8;
        case 24: return 9;
        default: first = 11;
        }
        break;
    case MAP_CHICKEN_COOP:
        switch (kind) {
        case 9:
        case 10:
        case 11: return 6;
        case 19:
        case 21:
        case 22: return 7;
        case 20:
        case 23:
        case 25: return 8;
        case 24: return 9;
        default: first = 10;
        }
        break;
    case MAP_HORSE_STABLE:
        switch (kind) {
        case 9:
        case 10:
        case 11: return 6;
        case 13: return 7;
        default: first = 8;
        }
        break;
    case MAP_FARMHOUSE:
        switch (kind) {
        case 9:
        case 10:
        case 11: return 6;
        default: first = 7;
        }
        break;
    case MAP_SOUTH_SIDE_TOWN:
        switch (kind) {
        case 9:
        case 10:
        case 11: return 6;
        case 12: return 7;
        case 31: return 8;
        default: first = 9;
        }
        break;
    case MAP_MOTHERS_HILL_SUMMIT: {
        if (kind == 29)
            return 6;
        first = 7;
        u32 wish_state = this->save->event_state.shooting_star_wish_event_state;
        if (wish_state == 1) {
            if (kind == 28)
                return 7;
            first = 8;
        }
        break;
    }
    case MAP_CHURCH:
        if (this->save->event_state.IsActiveRomanceEvent(VAR_HARVEST_GODDESS_WEDDING_AND_NICKNAME_EVENT_STATE)) {
            switch (kind) {
            case 19:
            case 21:
            case 22: return 6;
            case 20:
            case 23:
            case 25: return 7;
            case 24: return 8;
            default: first = 9;
            }
        }
        break;
    case MAP_MOTHERS_HILL_MIDDLE:
        if (kind == 30)
            return 6;
        first = 7;
        break;
    case MAP_KAI_RESTAURANT: {
        GameEventState const & events = this->save->event_state;
        u32 cafe_state = events.popuri_brings_customers_to_kais_beach_cafe_event_state;
        if (cafe_state == 1) {
            switch (kind) {
            case 19:
            case 21:
            case 22: return 6;
            case 20:
            case 23:
            case 25: return 7;
            case 24: return 8;
            default: first = 9;
            }
        }
        break;
    }
    case MAP_ROSE_SQUARE:
        if (kind == 32)
            return 6;
        first = 7;
        break;
    case MAP_MINERAL_BEACH:
    case MAP_FOREST:
    case MAP_BEHIND_CHURCH:
    case MAP_NORTH_SIDE_TOWN:
    case MAP_POULTRY_FARM_HOUSE_1F:
    case MAP_POULTRY_FARM_HOUSE_2F:
    case MAP_ZACK_HOUSE:
    case MAP_ELLEN_HOUSE:
    case MAP_SUPERMARKET:
    case MAP_SUPERMARKET_BACK_ROOM:
    case MAP_MOUNTAIN_COTTAGE:
    case MAP_MINERAL_CLINIC_1F:
    case MAP_MINERAL_CLINIC_2F:
    case MAP_INN_1F:
    case MAP_INN_BACK_ROOM:
    case MAP_INN_2F:
    case MAP_LIBRARY_1F:
    case MAP_LIBRARY_2F:
    case MAP_BASIL_HOUSE_1F:
    case MAP_BASIL_HOUSE_2F:
    case MAP_MAYOR_HOUSE:
    case MAP_AJA_WINERY_1F:
    case MAP_AJA_WINERY_2F:
    case MAP_AJA_WINERY_STORAGE_1F:
    case MAP_AJA_WINERY_STORAGE_B1F:
    case MAP_BEACH_HOUSE:
    case MAP_BLACKSMITH:
    case MAP_TOWN_COTTAGE:
    case MAP_GOTZ_HOUSE:
    case MAP_YODEL_RANCH_HOUSE_1F:
    case MAP_YODEL_RANCH_HOUSE_2F:
    case MAP_LAKE_MINE_ENTRANCE:
    case MAP_MOTHERS_HILL_SUMMIT_CLEAR:
    case MAP_MOTHERS_HILL_SUMMIT_RAIN:
    case MAP_MOTHERS_HILL_SUMMIT_SNOW:
    case MAP_MOTHERS_HILL_SUMMIT_WINTER:
        break;
    }
    GameScenePaletteCache & cache = this->data.palette_cache;
    for (u32 index = first; index < cache.ResourceCount(); ++index) {
        GameScenePaletteResource & resource = cache.resources[index];
        if (resource.claimed == 0) {
            resource.claimed = 1;
            return index;
        }
    }
    return ARRAY_COUNT(cache.resources) - 1;
}

// Each call owns a blend-weight slot, keeping the two tint banks separate in agbcp.
#define TINT_SPRITE_PALETTE_BANK(DST, SRC, TINT_WEIGHT, PALETTE_WEIGHT, TINT) \
    do \
    { \
        Rgb5BlendWeights weights; \
        u32 color; \
        u8 * destination; \
        { \
            Rgb5BlendWeights * fields = &weights; \
            { \
                u32 tint_weight = (TINT_WEIGHT); \
                fields->first = tint_weight; \
            } \
            { \
                u32 palette_weight = (PALETTE_WEIGHT); \
                fields->second = palette_weight; \
            } \
        } \
        destination = (DST); \
        { \
            Rgb5BlendWeights * packed_weights = &weights; \
            color = (TINT); \
            FillSpritePaletteTint(tint_colors, tint_colors + sizeof(IndexedResourcePaletteBank) / sizeof(u16), &color); \
            BlendRgb5PaletteBank(reinterpret_cast<u16 *>(destination), tint_colors, reinterpret_cast<u16 const *>((SRC)), *packed_weights); \
        } \
    } while (0)

// The byte receiver keeps the original ARM ABI's argument setup order.
extern "C" void SetWorldSpritePaletteColors(u8 * world_bytes, u16 const * colors, u32 palette_resource, u8 apply_environment_tint)
{
    u16 tint_colors[sizeof(IndexedResourcePaletteBank) / sizeof(u16)];
    u8 * resource_bytes;
    u8 * transition_base;
    u8 * output_resource;
    u32 temporary_channel;
    u32 palette_word;
    u32 dirty;
    u32 blend_factor;
    u32 transition_weight;
    u32 first_weight;
    u32 second_weight;
    u32 weather;
    i32 period;

    // Interior maps only receive the source bank.
    if (GetMapData(*reinterpret_cast<i32 const *>(
            *reinterpret_cast<u8 * const *>(world_bytes + offsetof(GameSceneWorld, data) + offsetof(GameSceneWorldData, map))
            + offsetof(GameSceneWorldMap, map_data_id)))->environment != MAP_ENVIRONMENT_OUTDOOR_RULES)
    {
        u8 * resource = world_bytes + offsetof(GameSceneWorld, data) + offsetof(GameSceneWorldData, palette_cache) + offsetof(GameScenePaletteCache, resources);
        resource = resource + palette_resource * sizeof(GameScenePaletteResource);
        CopySpritePaletteBank(resource, colors, sizeof(IndexedResourcePaletteBank));
        resource[offsetof(GameScenePaletteResource, palette_dirty)] = 1;
        // Keep the tint flag in its argument register through the copy.
        THUMB_REGISTER_SCOPE(2, resource[offsetof(GameScenePaletteResource, apply_environment_tint)] = apply_environment_tint;);
        return;
    }
    {
        i32 map = *reinterpret_cast<i32 const *>(
            *reinterpret_cast<u8 * const *>(world_bytes + offsetof(GameSceneWorld, data) + offsetof(GameSceneWorldData, map))
            + offsetof(GameSceneWorldMap, map));
        u32 const * saved_weather = reinterpret_cast<u32 const *>(
            *reinterpret_cast<u8 * const *>(world_bytes + offsetof(GameSceneWorld, save))
            + offsetof(GameStateSaveImage, clock) + offsetof(GameStateClock, weather_today));
        // The summit maps select their weather independently of the saved weather.
        switch (static_cast<MaryMapId>(map))
        {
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
                weather = *saved_weather;
                break;
        }
    }
    {
        blend_factor = *reinterpret_cast<u8 const *>(world_bytes + offsetof(GameSceneWorld, time_palette_blend));
        transition_weight = 30;
        // Keep the transition-bank base and period in separate registers.
        THUMB_REGISTER_SCOPE(8,
                             transition_base = world_bytes + offsetof(GameSceneWorld, data) + offsetof(GameSceneWorldData, palette_cache) +
                                 offsetof(GameScenePaletteCache, resources) - sizeof(IndexedResourcePaletteBank););
        THUMB_REGISTER_SCOPE(8, period = *reinterpret_cast<i32 const *>(world_bytes + offsetof(GameSceneWorld, time_of_day_period)););
        first_weight = static_cast<u8>(blend_factor);
        second_weight = transition_weight - blend_factor;
    }
    {
        u8 * resource = world_bytes + offsetof(GameSceneWorld, data) + offsetof(GameSceneWorldData, palette_cache) + offsetof(GameScenePaletteCache, resources);
        resource = resource + palette_resource * sizeof(GameScenePaletteResource);
        CopySpritePaletteBank(resource, colors, sizeof(IndexedResourcePaletteBank));
        {
            u8 * dirty_flag = resource + offsetof(GameScenePaletteResource, palette_dirty);
            dirty = 1;
            *dirty_flag = dirty;
        }
        resource[offsetof(GameScenePaletteResource, apply_environment_tint)] = apply_environment_tint;
        resource_bytes = resource;
    }
    if (apply_environment_tint == 0)
    {
        *reinterpret_cast<IndexedResourcePaletteBank *>(resource_bytes + sizeof(IndexedResourcePaletteBank)) = *reinterpret_cast<IndexedResourcePaletteBank const *>(resource_bytes);
        *reinterpret_cast<IndexedResourcePaletteBank *>(NextSpritePaletteBank(resource_bytes + sizeof(IndexedResourcePaletteBank))) =
            *reinterpret_cast<IndexedResourcePaletteBank const *>(resource_bytes);
        resource_bytes[offsetof(GameScenePaletteResource, palette_dirty)] = dirty;
        goto blend_transitions;
    }
    switch (weather)
    {
        case WEATHER_SUNNY:
        case WEATHER_TYPHOON:
        case WEATHER_SNOWSTORM:
            switch (period)
            {
                case TIME_OF_DAY_PERIOD_NIGHT:
                    TINT_SPRITE_PALETTE_BANK(resource_bytes + sizeof(IndexedResourcePaletteBank), resource_bytes, 10, 20, RGB(9, 9, 9));
                    // Keep the second bank separate as agbcp assigns the call registers.
                    do
                    {
                        TINT_SPRITE_PALETTE_BANK(
                            NextSpritePaletteBank(resource_bytes + sizeof(IndexedResourcePaletteBank)), resource_bytes, 9, 21, RGB(10, 29, 6));
                    } while (0);
                    break;
                case TIME_OF_DAY_PERIOD_MORNING:
                {
                    Rgb5BlendWeights weights;
                    u32 color;
                    u8 * destination;
                    {
                        Rgb5BlendWeights * fields = &weights;
                        {
                            u32 tint_weight = 9;
                            fields->first = tint_weight;
                        }
                        {
                            u32 palette_weight = 21;
                            fields->second = palette_weight;
                        }
                    }
                    destination = resource_bytes + sizeof(IndexedResourcePaletteBank);
                    {
                        Rgb5BlendWeights * packed_weights = &weights;
                        color = RGB(10, 29, 6);
                        FillSpritePaletteTint(tint_colors, tint_colors + sizeof(IndexedResourcePaletteBank) / sizeof(u16), &color);
                        BlendRgb5PaletteBank(reinterpret_cast<u16 *>(destination), tint_colors, reinterpret_cast<u16 const *>(resource_bytes), *packed_weights);
                    }
                    CopySpritePaletteBank(
                        NextSpritePaletteBank(resource_bytes + sizeof(IndexedResourcePaletteBank)), resource_bytes, sizeof(IndexedResourcePaletteBank));
                    break;
                }
                case TIME_OF_DAY_PERIOD_AFTERNOON:
                {
                    Rgb5BlendWeights weights;
                    u32 color;
                    u8 * destination;
                    CopySpritePaletteBank(resource_bytes + sizeof(IndexedResourcePaletteBank), resource_bytes, sizeof(IndexedResourcePaletteBank));
                    {
                        Rgb5BlendWeights * fields = &weights;
                        {
                            u32 tint_weight = 3;
                            fields->first = tint_weight;
                        }
                        {
                            u32 palette_weight = 27;
                            fields->second = palette_weight;
                        }
                    }
                    destination = NextSpritePaletteBank(resource_bytes + sizeof(IndexedResourcePaletteBank));
                    {
                        Rgb5BlendWeights * packed_weights = &weights;
                        temporary_channel = 8;
                        color = ((temporary_channel << 5) | (palette_word = 0x20)) | (temporary_channel << 10);
                        palette_word = reinterpret_cast<uptr>(resource_bytes);
                        FillSpritePaletteTintWithScopedEnd(tint_colors, tint_colors, &color);
                        BlendRgb5PaletteBank(reinterpret_cast<u16 *>(destination), tint_colors, reinterpret_cast<u16 const *>(resource_bytes), *packed_weights);
                    }
                    break;
                }
                case TIME_OF_DAY_PERIOD_EVENING:
                {
                    Rgb5BlendWeights weights;
                    u32 color;
                    {
                        u8 * destination;
                        {
                            Rgb5BlendWeights * fields = &weights;
                            {
                                u32 tint_weight = 3;
                                fields->first = tint_weight;
                            }
                            {
                                u32 palette_weight = 27;
                                fields->second = palette_weight;
                            }
                        }
                        destination = resource_bytes + sizeof(IndexedResourcePaletteBank);
                        {
                            Rgb5BlendWeights * packed_weights = &weights;
                            u32 tint_channel;
                            u32 packed_tint;
                            u16 * first_color;
                            u16 * last_color;
                            u32 const * tint_value;
                            // Materialize the repeated channel before bringing in the tint pointer.
                            THUMB_REGISTER_SCOPE(4, tint_channel = 8;);
                            packed_tint = (tint_channel << 5) | 0x20;
                            packed_tint |= (tint_channel << 10);
                            color = packed_tint;
                            first_color = tint_colors;
                            last_color = tint_colors + sizeof(IndexedResourcePaletteBank) / sizeof(u16);
                            tint_value = &color;
                            for (; first_color != last_color; ++first_color)
                            {
                                do
                                {
                                    *first_color = *tint_value;
                                } while (0);
                            }
                            // agbcp sees these palette temporaries before folding the always-zero test.
                            if (((reinterpret_cast<uptr>(destination) & (1u << 6)) >> 7))
                            {
                                u32 first_address;
                                u32 second_address;
                                // Keep the alternative palette bases distinct during allocation.
                                THUMB_REGISTER_SCOPE(8, first_address = reinterpret_cast<uptr>(resource_bytes) + 1;);
                                THUMB_REGISTER_SCOPE(4, second_address = reinterpret_cast<uptr>(resource_bytes) + 2;);
                                asm("" : "=m"(*reinterpret_cast<u32 *>(destination)) : "g"(first_address));
                                THUMB_REGISTER_SCOPE(2, asm("" : "=m"(*reinterpret_cast<u32 *>(destination + 4)) : "g"(second_address)););
                                asm(""
                                    : "=m"(*reinterpret_cast<u32 *>(tint_colors + 4))
                                    : "g"(reinterpret_cast<uptr>(first_color) ^ reinterpret_cast<uptr>(last_color)));
                            }
                            BlendRgb5PaletteBank(
                                reinterpret_cast<u16 *>(destination), tint_colors, reinterpret_cast<u16 const *>(resource_bytes), *packed_weights);
                        }
                    }
                    // Keep the second bank separate as agbcp assigns the call registers.
                    do
                    {
                        TINT_SPRITE_PALETTE_BANK(
                            NextSpritePaletteBank(resource_bytes + sizeof(IndexedResourcePaletteBank)), resource_bytes, 10, 20, RGB(9, 9, 9));
                    } while (0);
                    break;
                }
            }
            break;
        case WEATHER_RAIN:
        case WEATHER_SNOW:
            switch (period)
            {
                case TIME_OF_DAY_PERIOD_NIGHT:
                    TINT_SPRITE_PALETTE_BANK(resource_bytes + sizeof(IndexedResourcePaletteBank), resource_bytes, 10, 20, RGB(9, 9, 9));
                    // Keep the second bank separate as agbcp assigns the call registers.
                    do
                    {
                        TINT_SPRITE_PALETTE_BANK(
                            NextSpritePaletteBank(resource_bytes + sizeof(IndexedResourcePaletteBank)), resource_bytes, 10, 20, RGB(18, 17, 26));
                    } while (0);
                    break;
                case TIME_OF_DAY_PERIOD_MORNING:
                    TINT_SPRITE_PALETTE_BANK(resource_bytes + sizeof(IndexedResourcePaletteBank), resource_bytes, 10, 20, RGB(18, 17, 26));
                    // Keep the second bank separate as agbcp assigns the call registers.
                    do
                    {
                        TINT_SPRITE_PALETTE_BANK(
                            NextSpritePaletteBank(resource_bytes + sizeof(IndexedResourcePaletteBank)), resource_bytes, 10, 20, RGB(18, 17, 26));
                    } while (0);
                    break;
                case TIME_OF_DAY_PERIOD_AFTERNOON:
                    TINT_SPRITE_PALETTE_BANK(resource_bytes + sizeof(IndexedResourcePaletteBank), resource_bytes, 10, 20, RGB(18, 17, 26));
                    // Keep the second bank separate as agbcp assigns the call registers.
                    do
                    {
                        TINT_SPRITE_PALETTE_BANK(
                            NextSpritePaletteBank(resource_bytes + sizeof(IndexedResourcePaletteBank)), resource_bytes, 10, 20, RGB(18, 17, 26));
                    } while (0);
                    break;
                case TIME_OF_DAY_PERIOD_EVENING:
                    TINT_SPRITE_PALETTE_BANK(resource_bytes + sizeof(IndexedResourcePaletteBank), resource_bytes, 10, 20, RGB(18, 17, 26));
                    // Keep the second bank separate as agbcp assigns the call registers.
                    do
                    {
                        TINT_SPRITE_PALETTE_BANK(
                            NextSpritePaletteBank(resource_bytes + sizeof(IndexedResourcePaletteBank)), resource_bytes, 10, 20, RGB(9, 9, 9));
                    } while (0);
                    break;
            }
            break;
    }
    resource_bytes[offsetof(GameScenePaletteResource, palette_dirty)] = 1;
blend_transitions:
    {
        u8 * palette_base = transition_base + sizeof(IndexedResourcePaletteBank);
        // Both color temporaries must reach register allocation before this test is folded away.
        // The copies are within the local tint bank and produce no runtime stores.
        if (((reinterpret_cast<uptr>(palette_base) & (1u << 6)) >> 7))
        {
            THUMB_REGISTER_SCOPE(4, temporary_channel = 8;);
            memcpy(tint_colors + 4, &temporary_channel, sizeof(temporary_channel));
            asm("" : : "m"(tint_colors[4]));
            palette_word = 0x20;
            memcpy(tint_colors + 8, &palette_word, sizeof(palette_word));

        }
        {
            i32 resource_offset = palette_resource * sizeof(GameScenePaletteResource);
            THUMB_REGISTER_SCOPE(8, output_resource = palette_base + resource_offset;);
        }
        // Preserve the palette address assignment through the same late dead-code pass.
        if (((reinterpret_cast<uptr>(output_resource) & (1u << 6)) >> 7))
        {
            THUMB_REGISTER_SCOPE(8, asm("" : "+g"(output_resource) : "g"(palette_base)););
        }
    }
    BlendRgb5PaletteBank(
        reinterpret_cast<u16 *>(output_resource + 3 * sizeof(IndexedResourcePaletteBank)),
        reinterpret_cast<u16 const *>(output_resource + sizeof(IndexedResourcePaletteBank)),
        reinterpret_cast<u16 const *>(output_resource + 2 * sizeof(IndexedResourcePaletteBank)), MakeSpritePaletteBlendWeights(first_weight, second_weight));
    output_resource[offsetof(GameScenePaletteResource, palette_dirty)] = 1;
}

#undef TINT_SPRITE_PALETTE_BANK


void GameSceneWorld::QueueDogBallRemoval(u8 missing_terrain)
{
    GameSceneWorld & world = *this;
    world.dog_ball_removal_pending = 1;
    world.dog_ball_removal_missing_terrain = missing_terrain;
}

EC bool TryGetFarmPlotAtLocation(GameSceneWorld & world, Location const & location,
    GameSceneFarmPlotLocation & output)
{
    // Each farm plot spans two 8-pixel tiles from the field origin.
    u32 first_x = 34;
    u32 first_y = 22;
    bool found = false;
    if (location.GetMap() == MAP_FARM) {
        u32 x = location.GetX() / 8;
        u32 y = location.GetY() / 8;
        if (x >= first_x && y >= first_y &&
            x <= first_x + Farm::FIELD_WIDTH * 2 - 1 &&
            y <= first_y + Farm::FIELD_HEIGHT * 2 - 1) {
            u32 column = (x - first_x) / 2;
            u32 row = (y - first_y) / 2;
            output.plot = &world.save->farm.field.PlotAt(column, row);
            output.tile_x = column * 2 + first_x;
            output.tile_y = row * 2 + first_y;
            output.column = column;
            output.row = row;
            found = true;
        }
    }
    return found;
}

EC bool TryGetMineCellAtLocation(GameSceneWorld & world, Location const & location,
    GameSceneMineCellLocation & output)
{
    bool found = false;
    if (location.GetMap() - MAP_SPRING_MINE_FLOOR_0 <= MAP_LAKE_MINE_FLOOR_255 - MAP_SPRING_MINE_FLOOR_0) {
        MineFloorState & floor = world.save->mine_floor;
        u32 x = location.GetX() / 8;
        u32 y = location.GetY() / 8;
        u32 first_x;
        u32 first_y;
        // Every native layout currently uses this same tile origin.
        switch (floor.GetLayoutKind()) {
        case 0:
            first_x = 2;
            first_y = 7;
            break;
        case 1:
            first_x = 2;
            first_y = 7;
            break;
        case 2:
            first_x = 2;
            first_y = 7;
            break;
        case 3:
            first_x = 2;
            first_y = 7;
            break;
        case 4:
        default:
            first_x = 2;
            first_y = 7;
            break;
        }
        if (x >= first_x && y >= first_y && floor.GetWidth() * 2 + first_x > x
            && first_y + floor.GetHeight() * 2 > y) {
            u32 column = (x - first_x) / 2;
            u32 row = (y - first_y) / 2;
            output.tile_x = column * 2 + first_x;
            output.tile_y = first_y + row * 2;
            output.column = column;
            output.row = row;
            found = true;
        }
    }
    return found;
}


u32 GameSceneWorld::DigFarmSoil(Location const & location)
{
    u32 result = 0;
    GameSceneFarmPlotLocation hit;
    if (TryGetFarmPlotAtLocation(*this, location, hit)) {
        result = hit.plot->TillSoil(this->save->clock.weather_today == WEATHER_SUNNY);
        if (this->vfunc_14() == location.GetMap()) {
            GameSceneWorldMap * map = this->data.map.value;
            FieldPlotRenderData const * render_data =
                this->save->farm.field.PlotRenderDataAt(hit.column, hit.row);
            RefreshFieldPlotTiles(map, hit.tile_x, hit.tile_y, hit.plot, render_data);
        }
        if (result == 3) {
            for (u32 index = 0; index < ARRAY_COUNT(this->farm_moles); ++index) {
                if (this->farm_moles[index].status.state == 0) {
                    this->farm_moles[index].status.state = 2;
                    this->farm_moles[index].tile.x = hit.tile_x;
                    this->farm_moles[index].tile.y = hit.tile_y;
                    break;
                }
            }
        }
    }
    return result;
}

extern "C" void func_0801C3DC(void * self)
{
}

void GameSceneWorld::SpawnPendingFarmMoles()
{
    bool created = false;
    for (u32 index = 0; index < ARRAY_COUNT(farm_moles); ++index) {
        FarmMoleState & entry = farm_moles[index];
        if (entry.State() == 2) {
            entry.status.state = 1;
            entry.status.phase = 0;
            entry.sprite = new GameSceneIndexedSprite(GetActorAnimationArchive(),
                ANIMATION_ID_2159, this, 3, 26, false);
            created = true;
        }
    }
    if (created)
        StartActorSpriteEffect(*static_cast<AActorEntity *>(data.entities[ENTITY_PLAYER]), 2, false);
}

bool GameSceneWorld::DigMineSoil(Location const & location, u32 & item_code)
{
    item_code = 0;
    GameSceneMineCellLocation hit;
    if (TryGetMineCellAtLocation(*this, location, hit)) {
        MineFloorState & mine = save->mine_floor;
        u32 type = mine.GetCellType(hit.column, hit.row);
        bool was_soil = false;
        if (type == MINE_CELL_SOIL)
            was_soil = true;
        item_code = mine.DigSoil(hit.column, hit.row, *save);
        if (vfunc_14() == location.GetMap()) {
            GameSceneWorldMap * map = data.map.value;
            u32 type = mine.GetCellType(hit.column, hit.row);
            u16 const * tilemap = mine.GetCellTilemap(hit.column, hit.row);
            RefreshMineCellTiles(map, hit.tile_x, hit.tile_y, type, tilemap);
        }
        return was_soil;
    }
    return false;
}

static inline GameSceneEventIconRecord * GetWorldEventIconRecordData()
{
    return gCurrentGameSceneScriptController->event_icon_records;
}

static inline GameSceneEventIconRecord & GetWorldEventIconRecord(MaryEventIconSlot slot)
{
    return GetWorldEventIconRecordData()[slot];
}

void GameSceneWorld::CreateEventIcon(MaryEventIconSlot slot, MaryMapSpaceX x,
    MaryMapSpaceY y, MaryEventIconLayer layer, u16 icon_id)
{
    GameSceneEventIconRecord & record = GetWorldEventIconRecord(slot);
    record.state = 1;
    record.location.map = static_cast<MaryMapId>(vfunc_14());
    record.location.x = x;
    record.location.y = y;
    record.layer = layer;
    record.icon_id = icon_id;
    event_icon_sprites[slot] = new GameSceneGroupSprite(GetObjectIconArchive(), icon_id, this, 2, 0x1B);
}

void GameSceneWorld::RemoveEventIcon(MaryEventIconSlot slot)
{
    GetWorldEventIconRecord(slot).state = 0;
    event_icon_sprites[slot] = nullptr;
}

EC u32 ApplyHammerToFarmPlot(GameSceneWorld & world, i32 column, i32 row, i32 power)
{
    u32 result = 0;
    if (world.vfunc_14() == MAP_FARM) {
        u32 tile_x = column * 2 + 34;
        u32 tile_y = row * 2 + 22;
        bool handled = false;
        for (u32 index = 0; index < ARRAY_COUNT(world.farm_moles); ++index) {
            FarmMoleState & entry = world.farm_moles[index];
            if (entry.State() == 1 && tile_x == entry.tile.x && tile_y == entry.tile.y) {
                if (entry.Phase() != 2) {
                    world.scene->PlaySong(0, 192);
                    entry.status.phase = 2;
                    entry.sprite->SetAnimation(ANIMATION_ID_2163);
                    func_0800EEF8(world.save->farmer);
                }
                handled = true;
                break;
            }
        }
        if (!handled) {
            FieldPlot & plot = world.save->farm.field.PlotAt(column, row);
            result = plot.HitWithHammer(power);
            GameSceneWorldMap * map = world.data.map.value;
            FieldPlotRenderData const * render_data =
                world.save->farm.field.PlotRenderDataAt(column, row);
            RefreshFieldPlotTiles(map, tile_x, tile_y, &plot, render_data);
        }
    }
    return result;
}

EC bool HitFarmPlotWithHammer(GameSceneWorld & world, i32 column, i32 row, i32 power)
{
    FieldPlot const & plot = world.save->farm.field.PlotAt(column, row);
    i32 left = column;
    i32 top = row;
    i32 result;
    if (plot.HasLargeObstacle()) {
        switch (GetLargeFieldPlotQuadrant(plot)) {
        case 1:
            --left;
            break;
        case 2:
            --top;
            break;
        case 3:
            --left;
            --top;
            break;
        case 0:
        default:
            break;
        }
        result = ApplyHammerToFarmPlot(world, left, top, power);
        ApplyHammerToFarmPlot(world, left + 1, top, power);
        ApplyHammerToFarmPlot(world, left, top + 1, power);
        ApplyHammerToFarmPlot(world, left + 1, top + 1, power);
    } else {
        result = ApplyHammerToFarmPlot(world, left, top, power);
    }
    if (world.vfunc_14() == MAP_FARM) {
        switch (result) {
        case 3:
            SpawnWorldSpriteEffect(world.data.sprite_effects.Get(),
                left * 16 + 280, top * 16 + 192, WORLD_SPRITE_EFFECT_BREAK_SMALL_STONE);
            break;
        case 4:
            SpawnWorldSpriteEffect(world.data.sprite_effects.Get(),
                left * 16 + 280, top * 16 + 192, WORLD_SPRITE_EFFECT_BREAK_GOLDEN_LUMBER);
            break;
        case 5:
            SpawnWorldSpriteEffect(world.data.sprite_effects.Get(),
                left * 16 + 280, top * 16 + 192, WORLD_SPRITE_EFFECT_BREAK_LUMBER);
            break;
        case 7:
            SpawnWorldSpriteEffect(world.data.sprite_effects.Get(),
                left * 16 + 288, top * 16 + 208, WORLD_SPRITE_EFFECT_BREAK_LARGE_PLOT_STONE);
            break;
        case 8:
            SpawnWorldSpriteEffect(world.data.sprite_effects.Get(),
                left * 16 + 288, top * 16 + 208, WORLD_SPRITE_EFFECT_BREAK_LARGE_STONE);
            break;
        case 0:
        case 1:
        case 2:
        case 6:
        default:
            break;
        }
    }
    return false;
}



bool GameSceneWorld::UseHammerAtLocation(Location const & location, u32 level)
{
    GameSceneFarmPlotLocation hit;
    if (TryGetFarmPlotAtLocation(*this, location, hit)) {
        bool accepted = HitFarmPlotWithHammer(*this, hit.column, hit.row, gHammerPowerByChargeLevel[level]);
        return accepted;
    }

    GameSceneFieldItemToolResult result;
    ApplyFieldItemToolAtLocation(*this, location, gHammerPowerByChargeLevel[level], true, result);
    if (result.removed) {
        switch (result.kind) {
        case GameSceneFieldItemToolResult::KIND_LARGE_STONE:
            SpawnWorldSpriteEffect(data.sprite_effects.Get(), result.x + 16, result.y + 32, WORLD_SPRITE_EFFECT_BREAK_LARGE_STONE);
            break;
        case GameSceneFieldItemToolResult::KIND_HUGE_STONE:
            SpawnWorldSpriteEffect(data.sprite_effects.Get(), result.x + 24, result.y + 32, WORLD_SPRITE_EFFECT_BREAK_HUGE_STONE);
            break;
        default:
            return false;
        }
    }
    return !result.rejected;
}

bool GameSceneWorld::BreakMineRock(Location const & location, u32 & item_code)
{
    item_code = 0;
    GameSceneMineCellLocation hit;
    if (TryGetMineCellAtLocation(*this, location, hit)) {
        MineFloorState & mine = save->mine_floor;
        bool was_rock = mine.GetCellType(hit.column, hit.row) == MINE_CELL_ROCK;
        item_code = mine.BreakRock(hit.column, hit.row, *save);
        if (vfunc_14() == location.GetMap()) {
            GameSceneWorldMap * map = data.map.value;
            u32 type = mine.GetCellType(hit.column, hit.row);
            u16 const * tilemap = mine.GetCellTilemap(hit.column, hit.row);
            RefreshMineCellTiles(map, hit.tile_x, hit.tile_y, type, tilemap);
            if (was_rock)
                SpawnWorldSpriteEffect(data.sprite_effects.Get(),
                    hit.tile_x * 8 + 8, hit.tile_y * 8 + 16, WORLD_SPRITE_EFFECT_BREAK_MINE_ROCK);
        }
        return was_rock;
    }
    return false;
}

bool GameSceneWorld::vfunc_EC(u32 map_id, u32 level)
{
    bool hit = false;
    if (map_id == MAP_FARM) {
        u32 row = 0;
        u8 const & power = gHammerPowerByChargeLevel[level];
        for (; row < Farm::FIELD_HEIGHT; ++row) {
            for (u32 column = 0; column < Farm::FIELD_WIDTH; ++column) {
                u32 effect = save->farm.field.PlotAt(column, row).HitWithHammer(power);
                hit |= effect != 0;
            }
        }
    } else {
        i32 season = GetCalendarEffectiveSeason(save->clock.calendar);
        FieldItemState & items = save->field_items;
        for (u32 index = FIELD_ITEM_RECORD_SHARED_BEGIN; index < FIELD_ITEM_RECORD_SHARED_END; ++index) {
            if (items.IsAvailable(index, season)) {
                FieldItemInstance item = items.GetRecord(index);
                if (item.map == map_id) {
                    GameSceneFieldItemToolResult result;
                    ApplyToolHitToFieldItem(save->farm, save->field_items, index, season,
                        gHammerPowerByChargeLevel[level], true, result);
                    hit |= !result.rejected;
                }
            }
        }
    }
    if (hit) {
        GameSceneScriptRequest request;
        QueueScript(
            request.Assign(0x3DD, 0), 0);
    }
    return hit;
}

EC u32 ApplyAxeToFarmPlot(GameSceneWorld & world, i32 column, i32 row, i32 power)
{
    FieldPlot & plot = world.save->farm.field.PlotAt(column, row);
    u32 result = plot.HitWithAxe(power);
    if (world.vfunc_14() == MAP_FARM) {
        GameSceneWorldMap * map = world.data.map.value;
        FieldPlotRenderData const * render_data =
            world.save->farm.field.PlotRenderDataAt(column, row);
        RefreshFieldPlotTiles(map, column * 2 + 34, row * 2 + 22, &plot, render_data);
    }
    return result;
}

EC bool HitFarmPlotWithAxe(GameSceneWorld & world, i32 column, i32 row, i32 power)
{
    FieldPlot const & plot = world.save->farm.field.PlotAt(column, row);
    i32 left = column;
    i32 top = row;
    i32 result;
    if (plot.HasLargeObstacle()) {
        switch (GetLargeFieldPlotQuadrant(plot)) {
        case 1:
            --left;
            break;
        case 2:
            --top;
            break;
        case 3:
            --left;
            --top;
            break;
        case 0:
        default:
            break;
        }
        result = ApplyAxeToFarmPlot(world, left, top, power);
        ApplyAxeToFarmPlot(world, left + 1, top, power);
        ApplyAxeToFarmPlot(world, left, top + 1, power);
        ApplyAxeToFarmPlot(world, left + 1, top + 1, power);
    } else {
        result = ApplyAxeToFarmPlot(world, left, top, power);
    }
    if (world.vfunc_14() == MAP_FARM) {
        switch (result) {
        case 1:
            world.save->farm.AddStoredLumber(1);
            SpawnWorldSpriteEffect(world.data.sprite_effects.Get(),
                left * 16 + 280, top * 16 + 187, WORLD_SPRITE_EFFECT_BREAK_BRANCH);
            break;
        case 2:
            world.save->farm.AddStoredLumber(6);
            SpawnWorldSpriteEffect(world.data.sprite_effects.Get(),
                left * 16 + 288, top * 16 + 208, WORLD_SPRITE_EFFECT_BREAK_STUMP);
            break;
        case 0:
        default:
            break;
        }
    }
    return false;
}


bool GameSceneWorld::UseAxeAtLocation(Location const & location, u32 level)
{
    GameSceneFarmPlotLocation hit;
    if (TryGetFarmPlotAtLocation(*this, location, hit)) {
        bool accepted = HitFarmPlotWithAxe(*this, hit.column, hit.row, gAxePowerByChargeLevel[level]);
        return accepted;
    }

    GameSceneFieldItemToolResult result;
    ApplyFieldItemToolAtLocation(*this, location, gAxePowerByChargeLevel[level], false, result);
    if (result.removed) {
        switch (result.kind) {
        default:
            return false;
        case GameSceneFieldItemToolResult::KIND_STUMP:
            SpawnWorldSpriteEffect(data.sprite_effects.Get(), result.x + 16, result.y + 32, WORLD_SPRITE_EFFECT_BREAK_STUMP);
            break;
        case GameSceneFieldItemToolResult::KIND_BRANCHES:
            SpawnWorldSpriteEffect(data.sprite_effects.Get(), result.x + 8, result.y + 11, WORLD_SPRITE_EFFECT_BREAK_BRANCH);
            break;
        }
    }
    return !result.rejected;
}

bool GameSceneWorld::vfunc_F0(u32 map_id, u32 level)
{
    bool hit = false;
    if (map_id == MAP_FARM) {
        u32 row = 0;
        GameStateSaveImage * const & saveData = save;
        u8 const & power = gAxePowerByChargeLevel[level];
        for (; row < Farm::FIELD_HEIGHT; ++row) {
            for (u32 column = 0; column < Farm::FIELD_WIDTH; ++column) {
                u32 effect = saveData->farm.field.PlotAt(column, row).HitWithAxe(power);
                if (effect == 1 || effect == 2)
                    saveData->farm.AddStoredLumber(1);
                hit |= effect != 0;
            }
        }
    } else {
        i32 season = GetCalendarEffectiveSeason(save->clock.calendar);
        FieldItemState & items = save->field_items;
        for (u32 index = FIELD_ITEM_RECORD_SHARED_BEGIN; index < FIELD_ITEM_RECORD_SHARED_END; ++index) {
            if (items.IsAvailable(index, season)) {
                FieldItemInstance item = items.GetRecord(index);
                if (item.map == map_id) {
                    GameSceneFieldItemToolResult result;
                    ApplyToolHitToFieldItem(save->farm, save->field_items, index, season,
                        gAxePowerByChargeLevel[level], false, result);
                    hit |= !result.rejected;
                }
            }
        }
    }
    if (hit) {
        GameSceneScriptRequest request;
        QueueScript(
            request.Assign(0x3CF, 0), 0);
    }
    return hit;
}

extern "C" bool ApplyFieldItemToolAtLocation(GameSceneWorld & world, Location const & location,
    i32 power, bool hammer, GameSceneFieldItemToolResult & result)
{
    FieldItemState & items = world.save->field_items;
    i32 season = GetCalendarEffectiveSeason(world.save->clock.calendar);
    Box area(location.GetX(), location.GetY(), 1, 1);
    i32 index = items.Find(location.GetMap(), area, season);
    if (index != -1) {
        FieldItemInstance record = items.GetRecord(index);
        FieldItemInstance * record_data = &record;
        GameStateSaveImage * current = world.save;
        ApplyToolHitToFieldItem(current->farm, current->field_items, index, season, power, hammer, result);

        if (result.removed) {
            u32 requested_map = location.GetMap();
            GameSceneWorld * current_world = &world;
            GameSceneWorldMap * current_map = current_world->data.map.value;
            u32 actual_map = current_map->map;
            GameSceneWorldMap * map = current_map;
            if (requested_map == actual_map) {
                i32 width, height;
                switch (result.kind) {
                case GameSceneFieldItemToolResult::KIND_BRANCHES:
                    width = 2;
                    height = 2;
                    break;
                case GameSceneFieldItemToolResult::KIND_STUMP:
                    width = 4;
                    height = 4;
                    break;
                case GameSceneFieldItemToolResult::KIND_LARGE_STONE:
                    width = 4;
                    height = 4;
                    break;
                case GameSceneFieldItemToolResult::KIND_HUGE_STONE:
                    width = 6;
                    height = 4;
                    break;
                default:
                    goto failure;
                }
                Vec2 tile(record_data->x / 8, record_data->y / 8);
                ClearWorldMapTileRectangle(map, 1, tile, width, height);
            }
        }
        return true;
    }
failure:
    return false;
}


bool GameSceneWorld::UseSickleAtLocation(Location const & location)
{
    GameSceneFarmPlotLocation hit;
    if (TryGetFarmPlotAtLocation(*this, location, hit)) {
        i32 result = hit.plot->CutWithSickle();
        switch (result) {
        case 1:
            save->farm.barn.AddStoredBushels(1);
        case 2:
            if (vfunc_14() == MAP_FARM)
                SpawnWorldSpriteEffect(data.sprite_effects.Get(), hit.tile_x * 8 + 8, hit.tile_y * 8 + 16, WORLD_SPRITE_EFFECT_CUT_VEGETATION);
            if (vfunc_14() == location.GetMap()) {
                Farm & farm = save->farm;
                i32 column = hit.column;
                i32 row = hit.row;
                u32 tile_x = hit.tile_x;
                u32 tile_y = hit.tile_y;
                for (i32 offset = -1; offset <= 1; ++offset) {
                    if (FieldPlot const * plot = farm.field.TryPlotAt(column, row + offset)) {
                        GameSceneWorldMap * map = data.map.value;
                        FieldPlotRenderData const * render_data = farm.field.PlotRenderDataAt(column, row + offset);
                        RefreshFieldPlotTiles(map, tile_x, tile_y + offset * 2, plot, render_data);
                    }
                }
            }
            break;
        case 0:
        default:
            break;
        }
        return result != 0;
    }
    return false;
}



u32 GameSceneWorld::vfunc_D8(Location const & location)
{
    GameSceneWorld & world = *this;
    GameSceneFarmPlotLocation hit;
    if (TryGetFarmPlotAtLocation(world, location, hit)) {
        u32 result = hit.plot->WaterSoil();
        if (world.vfunc_14() == location.GetMap()) {
            GameSceneWorldMap * map = world.data.map.value;
            FieldPlotRenderData const * render_data =
                world.save->farm.field.PlotRenderDataAt(hit.column, hit.row);
            RefreshFieldPlotTiles(map, hit.tile_x, hit.tile_y, hit.plot, render_data);
        }
        if (result == 1)
            return 1;
    }
    return 0;
}

void GameSceneWorld::vfunc_DC(Location const & location, i32 id)
{
    GameSceneWorld & world = *this;
    GameSceneFarmPlotLocation hit;
    if (TryGetFarmPlotAtLocation(world, location, hit)) {
        hit.plot->PlantSeeds(id);
        if (world.vfunc_14() == location.GetMap()) {
            GameSceneWorldMap * map = world.data.map.value;
            FieldPlotRenderData const * render_data =
                world.save->farm.field.PlotRenderDataAt(hit.column, hit.row);
            RefreshFieldPlotTiles(map, hit.tile_x, hit.tile_y, hit.plot, render_data);
        }
    }
}

void GameSceneWorld::vfunc_E0(Location const & location, RucksackItem & output)
{
    GameSceneWorld & world = *this;
    GameSceneFarmPlotLocation hit;
    if (TryGetFarmPlotAtLocation(world, location, hit)) {
        output = hit.plot->PickUpContents();
        if (world.vfunc_14() == location.GetMap()) {
            GameSceneWorldMap * map = world.data.map.value;
            FieldPlotRenderData const * render_data =
                world.save->farm.field.PlotRenderDataAt(hit.column, hit.row);
            RefreshFieldPlotTiles(map, hit.tile_x, hit.tile_y, hit.plot, render_data);
        }
    } else {
        output = PickUpFieldItemAtLocation(world, location);
    }
}

EC RucksackItem PickUpFieldItemAtLocation(GameSceneWorld & world, Location const & location)
{
    FieldItemState & items = world.save->field_items;
    i32 season = GetCalendarEffectiveSeason(world.save->clock.calendar);
    Box area(location.GetX(), location.GetY(), 1, 1);
    i32 index = items.Find(location.GetMap(), area, season);
    RucksackItem item;
    if (index != -1) {
        item = items.PickUp(location.GetMap(), area, season);
        if (!item.IsEmpty() && location.GetMap() == world.data.map.value->map) {
            FieldItemInstance record = items.GetRecord(index);
            GameSceneWorldMap * map = world.data.map.value;
            Vec2 position(record.x / 8, record.y / 8);
            ClearWorldMapTileRectangle(map, 1, position, 2, 2);
        }
    }
    return item;
}

void GameSceneWorld::PlaceFarmPlotArticle(Location const & location, Article const & article)
{
    GameSceneWorld & world = *this;
    GameSceneFarmPlotLocation hit;
    if (TryGetFarmPlotAtLocation(world, location, hit)) {
        hit.plot->PlaceArticle(article);
        if (world.vfunc_14() == location.GetMap()) {
            GameSceneWorldMap * map = world.data.map.value;
            FieldPlotRenderData const * render_data =
                world.save->farm.field.PlotRenderDataAt(hit.column, hit.row);
            RefreshFieldPlotTiles(map, hit.tile_x, hit.tile_y, hit.plot, render_data);
        }
    }
}

FarmPlotArticlePlacement GameSceneWorld::CheckFarmPlotArticlePlacement(Location const & location, Article const & article)
{
    GameSceneWorld & world = *this;
    GameSceneFarmPlotLocation hit;
    if (TryGetFarmPlotAtLocation(world, location, hit)) {
        if (hit.plot->CanPlaceArticle(article))
            return FARM_PLOT_ARTICLE_CAN_PLACE;
        return FARM_PLOT_ARTICLE_BLOCKED;
    }
    return FARM_PLOT_ARTICLE_OUTSIDE_PLOT;
}

void GameSceneWorld::SuspendUpdates()
{
    GameSceneWorld & world = *this;
    world.updates_suspended = 1;
    if (world.save->scripted_npc_control) {
        // The original control path still notifies every actor here.
        AEntity ** it = world.data.entities;
        AEntity ** end = world.data.entities + ARRAY_COUNT(world.data.entities);
        for (; it != end; ++it) {
            if (*it != nullptr)
                (*it)->SuspendNormalUpdates();
        }
    } else {
        AEntity ** it = world.data.entities;
        AEntity ** end = world.data.entities + ARRAY_COUNT(world.data.entities);
        for (; it != end; ++it) {
            if (*it != nullptr)
                (*it)->SuspendNormalUpdates();
        }
    }
}

void GameSceneWorld::ResumeUpdates()
{
    GameSceneWorld & world = *this;
    world.updates_suspended = 0;
    if (world.save->scripted_npc_control) {
        world.data.entities[0]->ResumeNormalUpdates();
    } else {
        AEntity ** it = world.data.entities;
        AEntity ** end = world.data.entities + ARRAY_COUNT(world.data.entities);
        for (; it != end; ++it) {
            if (*it != nullptr)
                (*it)->ResumeNormalUpdates();
        }
    }
}

void GameSceneWorld::QueueScript(GameSceneScriptRequest const & request, i32 queue_kind)
{
    GameSceneWorld & world = *this;
    world.scene->QueueScript(request, queue_kind);
}

u32 GameSceneWorld::GetDefaultAudioSequence()
{
    GameSceneWorld & world = *this;
    GameStateClock const & clock = world.save->clock;
    if (clock.weather_today == WEATHER_RAIN)
        return AUDIO_AMBIENCE_RAIN;
    if (clock.weather_today == WEATHER_TYPHOON || clock.weather_today == WEATHER_SNOWSTORM)
        return AUDIO_AMBIENCE_STORM;

    RecordPlayer * record_player = world.save->farm.farm_house.GetRecordPlayer();
    u32 map = world.vfunc_14();
    if (map >= MAP_SPRING_MINE_FLOOR_0 && map <= MAP_LAKE_MINE_FLOOR_255)
        map = MAP_FARM;
    switch (map) {
    case MAP_MOTHERS_HILL_MIDDLE:
    case MAP_FARM:
    case MAP_FOREST:
    case MAP_MOTHERS_HILL_SUMMIT:
    case MAP_HORSE_STABLE:
    case MAP_CHICKEN_COOP:
    case MAP_MOUNTAIN_COTTAGE:
    case MAP_FARMHOUSE:
    case MAP_BARN:
    case MAP_LAKE_MINE_ENTRANCE:
    {
        u8 hour = clock.calendar.time.clock_hour;
        if (static_cast<u8>(hour - 6) <= 13) {
            if (record_player != nullptr && record_player->HasAlbum())
                return record_player->GetAudioSequenceId();
            switch (static_cast<i32>(GetCalendarEffectiveSeason(clock.calendar))) {
            case SEASON_SPRING:
            default:
                return AUDIO_BGM_SPRING;
            case SEASON_SUMMER:
                return AUDIO_BGM_SUMMER;
            case SEASON_FALL:
                return AUDIO_BGM_AUTUMN;
            case SEASON_WINTER:
                return AUDIO_BGM_WINTER;
            }
        }
        goto night;
    }
    case MAP_MINERAL_BEACH:
    case MAP_ZACK_HOUSE:
    case MAP_BEACH_HOUSE:
    case MAP_KAI_RESTAURANT:
        return AUDIO_AMBIENCE_BEACH;
    }
    {
        u8 hour = clock.calendar.time.clock_hour;
        if (static_cast<u8>(hour - 6) <= 13)
            return AUDIO_BGM_MINERAL_TOWN;
    }
night:
    return AUDIO_AMBIENCE_NIGHT;
}

GameSceneSongPlayerPool & GameSceneWorld::GetSongPlayerPool()
{
    return GetSceneSongPlayerPool(*scene);
}

EC void UpdateWorldBackgroundAudio(GameSceneWorld & world)
{
    GameSceneBgmSettings settings;
    i32 map = world.vfunc_14();
    if ((map >= MAP_SPRING_MINE_FLOOR_0 && map <= MAP_LAKE_MINE_FLOOR_255)
        || map == MAP_LAKE_MINE_ENTRANCE) {
        i32 floor;
        if (map != MAP_LAKE_MINE_ENTRANCE) {
            if (map > MAP_SPRING_MINE_FLOOR_255)
                floor = map - MAP_LAKE_MINE_FLOOR_0;
            else
                floor = map - MAP_SPRING_MINE_FLOOR_0;
        } else {
            floor = 9;
        }
        i32 pitch = settings.pitch;
        settings.pitch = pitch + (-0xA00 - pitch) * (floor + 1) / 0x100;
    }
    i32 fatigue = GetFarmerFatigue(world.save->farmer);
    if (fatigue > 79) {
        settings.modulation_depth = fatigue - 79;
        settings.lfo_speed = 3;
    }
    GameScene * scene = world.scene;
    u32 sequence = world.GetDefaultAudioSequence();
    scene->PlayBGM(AUDIO_START_WEAK, sequence, settings);
}

void GameSceneWorld::SetTelevisionProgram(MaryTelevisionProgramId index)
{
    GameSceneWorld & world = *this;
    GameSceneIndexedSprite * sprite = world.television_sprite.Get();
    if (sprite != nullptr) {
        sprite->SetAnimation(index);
    } else {
        world.television_sprite = new GameSceneIndexedSprite(
            world.GetTelevisionProgramArchive(),
            index, &world, 3, 0x1B, true);
    }
}

void GameSceneWorld::EndTelevisionProgram()
{
    GameSceneWorld & world = *this;
    world.television_sprite = nullptr;
}

void GameSceneWorld::vfunc_114()
{
    GameSceneWorld & world = *this;
    i32 value = world.save->farm.shipping_bin.GetValueShipped();
    world.save->CollectShippingRevenue();
    GameSceneScriptRequest request;
    world.QueueScript(
        request.Assign(EventScript_0987_FarmEvent_Zack_DailyShippingPickup, value), 1);
}

void GameSceneWorld::PrepareClockMenuTransition()
{
    GameSceneWorld & world = *this;
    PrepareWorldMapClockMenu(world.data.map.value);
}

void GameSceneWorld::RestoreAfterClockMenu()
{
    GameSceneWorld & world = *this;
    RestoreWorldMapAfterClockMenu(world.data.map.value);
}

void GameSceneWorld::PrepareCookingMenuTransition()
{
    GameSceneWorld & world = *this;
    PrepareWorldMapCookingMenu(world.data.map.value);
}

void GameSceneWorld::RestoreAfterCookingMenu()
{
    GameSceneWorld & world = *this;
    RestoreWorldMapAfterCookingMenu(world.data.map.value);
}

void GameSceneWorld::PrepareRecipeMenuTransition()
{
    GameSceneWorld & world = *this;
    PrepareWorldMapRecipeMenu(world.data.map.value);
}

void GameSceneWorld::RestoreAfterRecipeMenu()
{
    GameSceneWorld & world = *this;
    RestoreWorldMapAfterRecipeMenu(world.data.map.value);
}

void GameSceneWorld::RefreshBarnFeedTrough(MaryBarnFeedTroughIndex index)
{
    GameSceneWorld & world = *this;
    ::RefreshBarnFeedTrough(world.data.map.value, index);
}

void GameSceneWorld::RefreshChickenFeedTrough(MaryChickenCoopFeedTroughIndex index)
{
    GameSceneWorld & world = *this;
    RefreshCoopFeedTrough(world.data.map.value, index);
}

void GameSceneWorld::StartShipmentBoxDepositAnimation()
{
    GameSceneWorld & world = *this;
    StartWorldMapShipmentBoxAnimation(world.data.map.value);
}

MaryItemArticleId GameSceneWorld::RemoveRecordPlayerAlbum()
{
    GameSceneWorld & world = *this;
    RecordPlayer * record_player = world.save->farm.farm_house.GetRecordPlayer();
    ShowWorldMapEmptyRecordPlayer(world.data.map.value);
    ArticleStack album = record_player->RemoveAlbum();
    UpdateWorldBackgroundAudio(world);
    return static_cast<MaryItemArticleId>(album.GetArticle().GetId());
}

void GameSceneWorld::OpenDoor(MaryDoorIndex index)
{
    GameSceneWorld & world = *this;
    world.save->map_patch_flags.Set(index);
    RefreshWorldDoorPatch(static_cast<GameSceneSavedMap *>(world.data.map.value), index);
}

void GameSceneWorld::CloseDoor(MaryDoorIndex index)
{
    GameSceneWorld & world = *this;
    world.save->map_patch_flags.Clear(index);
    RefreshWorldDoorPatch(static_cast<GameSceneSavedMap *>(world.data.map.value), index);
}

void GameSceneWorld::RefreshChickenCoopIncubator(MaryChickenCoopIncubatorIndex incubator)
{
    GameSceneWorld & world = *this;
    RefreshWorldMapCoopIncubator(world.data.map.value, incubator);
}

void GameSceneWorld::RedrawRucksackShelfAfterPurchase()
{
    GameSceneWorld & world = *this;
    ClearSupermarketRucksackDisplay(world.data.map.value);
}

void GameSceneWorld::RedrawBlueFeatherShelfAfterPurchase()
{
    GameSceneWorld & world = *this;
    ClearSupermarketBlueFeatherDisplay(world.data.map.value);
}

void GameSceneWorld::vfunc_104()
{
    GameSceneWorld & world = *this;
    QueueFarmhouseStockingTileRefresh(static_cast<GameSceneSavedMap *>(world.data.map.value));
}

MaryItemArticleId GameSceneWorld::SwapRecordPlayerAlbum(MaryItemArticleId article_id)
{
    GameSceneWorld & world = *this;
    RecordPlayer * record_player = world.save->farm.farm_house.GetRecordPlayer();
    ShowWorldMapRecordPlayerWithAlbum(world.data.map.value);
    ArticleStack album = record_player->SetAlbum(Article(article_id));
    UpdateWorldBackgroundAudio(world);
    return static_cast<MaryItemArticleId>(album.GetArticle().GetId());
}

static inline FieldPlot const * GetGrazingPlot(Field<Farm::FIELD_WIDTH, Farm::FIELD_HEIGHT> const & field,
    i32 column, i32 row, i32 index)
{
    return field.Contains(column, row) ? &field.plots[index] : nullptr;
}

static inline FieldPlot const * GetGrazingNeighbor(Field<Farm::FIELD_WIDTH, Farm::FIELD_HEIGHT> const & field,
    i32 column, i32 other_row, i32 width)
{
    // Keep the neighbor row separate from the redraw cursor until the bounds check.
    i32 row = other_row;
    return field.Contains(column, row) ? &field.plots[row * width + column] : nullptr;
}

static inline FieldPlotRenderData const * GetGrazingOverlay(Field<Farm::FIELD_WIDTH, Farm::FIELD_HEIGHT> const & field,
    i32 column, i32 row, i32 index, i32 width)
{
    FieldPlot const & center = field.plots[index];
    FieldPlot const * below = GetGrazingNeighbor(field, column, row + 1, width);
    --row;
    FieldPlot const * above = GetGrazingNeighbor(field, column, row, width);
    return center.GetOverlayTiles(below, above);
}

bool GameSceneWorld::GrazeNearestMatureGrass(Vec2 const & position)
{
    enum {
        GRASS_PLOT_CONTENTS = 20,
        MATURE_GRASS_STAGE = 5,
        FIRST_PLOT_X = 280,
        FIRST_PLOT_Y = 184,
        PLOT_SIZE = 16,
    };

    i32 best_distance = 0;
    i32 best_column = 0;
    i32 best_row = 0;

    // Reserve the redraw locals before the scan to keep the original spill order.
    u32 tile_x;
    GameSceneWorldMap * map;
    i32 remaining;

    bool found = false;
    u32 row = 0;
    i32 width = Farm::FIELD_WIDTH;
    FieldPlot const * plots = save->farm.field.plots;

    do {
        u32 column = 0;
        u32 next_row = row + 1;
        i32 x = FIRST_PLOT_X;
        // Add the row stride first to preserve the Thumb operand order.
        FieldPlot const * plot = reinterpret_cast<FieldPlot const *>(
            row * sizeof(FieldPlot[Farm::FIELD_WIDTH]) + reinterpret_cast<uptr>(plots));
        i32 y = row * PLOT_SIZE + FIRST_PLOT_Y;
        do {
            if (plot->GetContentsType() == GRASS_PLOT_CONTENTS
                && plot->GetContentsStage() == MATURE_GRASS_STAGE) {
                i32 dx = x - position.x;
                i32 dy = y - position.y;
                i32 distance = static_cast<i32>(static_cast<u32>(dx) * dx + static_cast<u32>(dy) * dy);
                // The comparison and the saved distance use separate registers.
                register i32 candidate asm("r0") = distance;
                asm("" : "+l"(candidate));
                if (!found || distance < best_distance) {
                    found = true;
                    best_column = column;
                    // Preserve the scan row across the inner loop.
                    THUMB_REGISTER_SCOPE(1, best_row = row);
                    best_distance = candidate;
                }
            }
            x += PLOT_SIZE;
            ++plot;
            ++column;
        } while (column < Farm::FIELD_WIDTH);
        row = next_row;
    } while (row < Farm::FIELD_HEIGHT);

    if (found) {
        FieldPlot * field = save->farm.field.plots;
        i32 selected = best_column + Farm::FIELD_WIDTH * best_row;
        field[selected].CutWithSickle();

        // Six empty statements preserve the live ranges across the virtual map query.
        // Shorter sequences spill the scan coordinates and increase the stack frame.
        asm volatile("");
        asm volatile("");
        asm volatile("");
        asm volatile("");
        asm volatile("");
        asm volatile("");
        if (vfunc_14() == MAP_FARM) {
            tile_x = best_column * 2 + 34;
            u32 first_tile_y = best_row * 2 + 20;
            map = data.map.value;
            u32 tile_y = first_tile_y;

            // Redraw the row above the cut grass, the plot itself and the row below.
            i32 index = selected - Farm::FIELD_WIDTH;
            i32 redraw_row = best_row - 1;
            remaining = 2;
            do {
                FieldPlot const * plot = GetGrazingPlot(save->farm.field, best_column,
                    redraw_row, index);
                if (plot != nullptr) {
                    RefreshFieldPlotTiles(map, tile_x, tile_y, plot,
                        GetGrazingOverlay(save->farm.field, best_column, redraw_row, index, width));
                }
                tile_y += 2;
                index += Farm::FIELD_WIDTH;
                // Keep the row advance independent of the neighbor calculation.
                i32 step;
                THUMB_REGISTER_SCOPE(1, step = 1);
                redraw_row += step;
            } while (--remaining >= 0);
        }
        return true;
    }
    return false;
}

extern "C" void ClearWeedsUnderFarmEntities(GameSceneWorld & world);

// Use the library copy for the six-byte location prefix of an actor location.
extern "C" void CopyRecoveryLocationBytes(void *, void const *, size_t) asm("memcpy");

// The packed location starts with the map ID, followed by two signed coordinates.
struct RecoveryLocationBits
{
    u32 map : 10;
    u32 x_low : 6;
    u32 x_high : 10;
    u32 y_low : 6;
    u32 y_high : 10;
    u32 padding : 6;
};

typedef void (*RecoveryBoxEntry)(Box *, AEntity const *);
extern "C" void ReadRecoveryBoxViaR2(Box *, AEntity const *, RecoveryBoxEntry) asm("_call_via_r2");

static inline void GetRecoveryBox(Box * result, u8 * entity, u8 * vtable)
{
    register Box * target asm("r0") = result;
    register RecoveryBoxEntry method asm("r2");
    // Load the legacy hidden Box-return entry into its Thumb call register.
    asm("ldr %0, %2" : "=l"(method) : "l"(target), "m"(*reinterpret_cast<RecoveryBoxEntry *>(vtable + 0x0C)));
    ReadRecoveryBoxViaR2(target, reinterpret_cast<AEntity const *>(entity), method);
}

// This call passes the return storage before the Farmer receiver.
extern "C" void ReadRecoveryPlayerLocation(void *, void *) asm("GetLocation__C6Farmer");

static inline void InitializeRecoveryTerrain(MapTerrainView * out, u8 * world)
{
    u16 width;
    u16 height;
    u8 * map_bytes;
    FieldRenderTileAttributes const * attributes;
    MapTerrainView * destination;
    u8 ** map_slot = reinterpret_cast<u8 **>(world + offsetof(GameSceneWorld, data) + offsetof(GameSceneWorldData, map));
    MapData const * descriptor = GetMapData(*reinterpret_cast<i32 *>(*map_slot + offsetof(GameSceneWorldMap, map_data_id)));
    width = descriptor->width;
    height = descriptor->height;
    map_bytes = *map_slot;
    // The original refreshes the map lookup before borrowing its tile attributes.
    GetMapData(*reinterpret_cast<i32 *>(map_bytes + offsetof(GameSceneWorldMap, map_data_id)));
    u8 const * indices = nullptr;
    attributes = *reinterpret_cast<FieldRenderTileAttributes const **>(map_bytes + offsetof(GameSceneWorldMap, tile_attributes));
    destination = out;
    new (destination) MapTerrainView(attributes, indices, width, height);
}

static inline void InitializeFarmRecoveryTerrain(MapTerrainView * terrain, FieldRenderTileAttributes const * attributes, u16 width, u16 height)
{
    new (terrain) MapTerrainView;
    terrain->attributes = attributes;
    terrain->indices = nullptr;
    terrain->width = width;
    terrain->height = height;
}

static inline void CopyRecoveryActorLocation(ActorLocation * out, RecoveryLocationBits * encoded, u8 flag)
{
    new (out) ActorLocation;
    CopyRecoveryLocationBytes(out, encoded, sizeof(Location));
    out->facing = flag;
}

static inline void PackRecoveryLocation(RecoveryLocationBits * encoded, u32 map, i16 x, i16 y)
{
    u32 coordinate_bits = map;
    new (encoded) RecoveryLocationBits;
    encoded->map = coordinate_bits;
    coordinate_bits = static_cast<u16>(x);
    coordinate_bits &= 63;
    encoded->x_low = coordinate_bits;
    coordinate_bits = static_cast<u16>(x) >> 6;
    encoded->x_high = coordinate_bits;
    coordinate_bits = static_cast<u16>(y);
    coordinate_bits &= 63;
    encoded->y_low = coordinate_bits;
    coordinate_bits = static_cast<u16>(y) >> 6;
    encoded->y_high = coordinate_bits;
}

static inline void SetRecoveryMapOrigin(Location * position, u32 map, u32 zero)
{
    position->map = static_cast<MaryMapId>(map);
    position->x = zero;
    position->y = zero;
}
// Stall coordinates use separate temporaries for the original halfword write order.
static inline void PackRecoveryLocationFromStall(RecoveryLocationBits * encoded, u32 map, i16 x, i16 y)
{
    new (encoded) RecoveryLocationBits;
    encoded->map = map;
    {
        u32 coordinate_bits = static_cast<u16>(x);
        coordinate_bits &= 63;
        encoded->x_low = coordinate_bits;
    }
    {
        u32 coordinate_bits = static_cast<u16>(x) >> 6;
        encoded->x_high = coordinate_bits;
    }
    {
        u32 coordinate_bits = static_cast<u16>(y);
        coordinate_bits &= 63;
        encoded->y_low = coordinate_bits;
    }
    {
        u32 coordinate_bits = static_cast<u16>(y) >> 6;
        encoded->y_high = coordinate_bits;
    }
}

static inline void CopyRecoveryLocationFacingDown(ActorLocation * out, RecoveryLocationBits * encoded)
{
    u8 facing = 0;
    new (out) ActorLocation;
    CopyRecoveryLocationBytes(out, encoded, sizeof(Location));
    out->facing = facing;
}

void GameSceneWorld::RecoverWorldEntitiesForNewDay()
{
    // Byte-based member addressing preserves the legacy world pointer's register allocation.
    u8 * world = reinterpret_cast<u8 *>(this);
    enum
    {
        RemoveEntityEntry = 0x3C,
        GetEntityEntry = 0x40,
        ChangeMapEntry = 0xB4,
    };
    // The terrain view and relocation data occupy the same stack storage in separate phases.
    u8 recovery_storage[sizeof(MapTerrainView) + sizeof(ActorLocation)] ALIGN(4);
    Box current_map_box;
    Box farm_box;
    Box other_map_box;
    Box * local_box;
    u8 * entity_vtable;
    u8 * map_storage;
    u32 entity_map;
    ClearWeedsUnderFarmEntities(*this);
    i32 map_changed = 0;
    for (i32 slot = 0; slot < static_cast<i32>(ARRAY_COUNT(data.entities)); slot++)
    {
        i32 slot_id = slot;
        u8 * entity = (*reinterpret_cast<u8 * (**)(void *, i32)>(*reinterpret_cast<u8 **>(world) + GetEntityEntry))(world, slot);
        if (!entity)
            continue;
        i32 needs_recovery = 0;
        switch (slot)
        {
            case ENTITY_BALL:
                // Storms remove the ball without consulting the terrain.
                if ((u32)(*reinterpret_cast<i32 *>(
                              *reinterpret_cast<u8 **>(world + offsetof(GameSceneWorld, save)) + offsetof(GameStateSaveImage, clock) +
                              offsetof(GameStateClock, weather_today)) -
                          WEATHER_TYPHOON) <= WEATHER_SNOWSTORM - WEATHER_TYPHOON)
                    goto RepositionEntity;
                // Fall through to the same terrain test as the animals.
            case ENTITY_FARM_DOG:
            case ENTITY_FARM_HORSE:
            case ENTITY_ANIMAL_CHICKEN_SLOT_1:
            case ENTITY_ANIMAL_CHICKEN_SLOT_2:
            case ENTITY_ANIMAL_CHICKEN_SLOT_3:
            case ENTITY_ANIMAL_CHICKEN_SLOT_4:
            case ENTITY_ANIMAL_CHICKEN_SLOT_5:
            case ENTITY_ANIMAL_CHICKEN_SLOT_6:
            case ENTITY_ANIMAL_CHICKEN_SLOT_7:
            case ENTITY_ANIMAL_CHICKEN_SLOT_8:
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
            case ENTITY_BASKET:
            case COOP_EGG_ENTITY_SLOT_1:
            case COOP_EGG_ENTITY_SLOT_2:
            case COOP_EGG_ENTITY_SLOT_3:
            case COOP_EGG_ENTITY_SLOT_4:
            case COOP_EGG_ENTITY_SLOT_5:
            case COOP_EGG_ENTITY_SLOT_6:
            case COOP_EGG_ENTITY_SLOT_7:
            case COOP_EGG_ENTITY_SLOT_8:
                entity_map = reinterpret_cast<AEntity const *>(entity)->location_map;
                if (entity_map == MAP_NONE)
                    goto RepositionEntity;
                map_storage = *reinterpret_cast<u8 **>(world + offsetof(GameSceneWorld, data) + offsetof(GameSceneWorldData, map));
                if (entity_map == *reinterpret_cast<i32 *>(map_storage + offsetof(GameSceneWorldMap, map)))
                {
                    InitializeRecoveryTerrain(reinterpret_cast<MapTerrainView *>(recovery_storage), world);
                    entity_vtable = *reinterpret_cast<u8 **>(entity + offsetof(AEntity, unk_10) + sizeof(SmartPtr<EntityVisualController>));
                    local_box = &current_map_box;
                    // Both loaded terrain paths use this collision test.
                    goto TestCurrentTerrain;
                }
                else if (entity_map == MAP_FARM)
                {
                    {
                        MapTerrainView * terrain = reinterpret_cast<MapTerrainView *>(recovery_storage);
                        InitializeFarmRecoveryTerrain(
                            terrain, *reinterpret_cast<FieldRenderTileAttributes **>(world + offsetof(GameSceneWorld, farm_tile_attributes)), 128, 88);
                    }

                    entity_vtable = *reinterpret_cast<u8 **>(entity + offsetof(AEntity, unk_10) + sizeof(SmartPtr<EntityVisualController>));
                    local_box = &farm_box;
                TestCurrentTerrain:
                    GetRecoveryBox(local_box, entity, entity_vtable);
                    if (!IsMapTerrainBoxBlocked(*reinterpret_cast<MapTerrainView *>(recovery_storage), *local_box))
                        break;
                    goto RepositionEntity;
                }
                else
                {
                    // Temporarily open the entity map so its terrain can be tested.
                    new (recovery_storage) Location;
                    SetRecoveryMapOrigin(reinterpret_cast<Location *>(recovery_storage), entity_map, 0);
                    reinterpret_cast<GameSceneWorldMap *>(map_storage)->SetLocation(*reinterpret_cast<Location *>(recovery_storage), 3, 0, 30);
                    map_changed = 1;
                    InitializeRecoveryTerrain(reinterpret_cast<MapTerrainView *>(recovery_storage), world);
                    {
                        u8 * other_entity_vtable = *reinterpret_cast<u8 **>(entity + offsetof(AEntity, unk_10) + sizeof(SmartPtr<EntityVisualController>));
                        GetRecoveryBox(&other_map_box, entity, other_entity_vtable);
                    }
                    if (IsMapTerrainBoxBlocked(*reinterpret_cast<MapTerrainView *>(recovery_storage), other_map_box))
                        needs_recovery = 1;
                }
                break;
        }
        if (!needs_recovery)
            continue;
        // Missing map assignments and blocked terrain share the relocation cases.
    RepositionEntity:
        switch (slot_id)
        {
            case ENTITY_FARM_DOG:
                if (entity)
                {
                    PackRecoveryLocation(reinterpret_cast<RecoveryLocationBits *>(recovery_storage + sizeof(MapTerrainView)), MAP_FARM, 382, 82);
                    CopyRecoveryLocationFacingDown(
                        reinterpret_cast<ActorLocation *>(recovery_storage),
                        reinterpret_cast<RecoveryLocationBits *>(recovery_storage + sizeof(MapTerrainView)));
                    reinterpret_cast<AActorEntity *>(entity)->SetLocation(*reinterpret_cast<ActorLocation *>(recovery_storage));
                }
                break;
            case ENTITY_FARM_HORSE:
                if (entity)
                {
                    PackRecoveryLocation(reinterpret_cast<RecoveryLocationBits *>(recovery_storage + sizeof(ActorLocation)), MAP_FARM, 752, 132);
                    CopyRecoveryLocationFacingDown(
                        reinterpret_cast<ActorLocation *>(recovery_storage),
                        reinterpret_cast<RecoveryLocationBits *>(recovery_storage + sizeof(ActorLocation)));
                    reinterpret_cast<AActorEntity *>(entity)->SetLocation(*reinterpret_cast<ActorLocation *>(recovery_storage));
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
                if (entity)
                {
                    if (reinterpret_cast<AEntity const *>(entity)->location_map == MAP_CHICKEN_COOP ||
                        reinterpret_cast<AEntity const *>(entity)->location_map == MAP_NONE)
                    {
                        Vec2 stall_location;
                    Vec2 location_copy;
                        i32 stall_index = slot_id - ENTITY_ANIMAL_CHICKEN_SLOT_1;
                        stall_location =
                            (*reinterpret_cast<GameStateSaveImage **>(world + offsetof(GameSceneWorld, save)))->farm.coop.method_0800C6F0(stall_index);
                        location_copy = stall_location;
                        {
                            Vec2 * position = &location_copy;
                            PackRecoveryLocationFromStall(
                                reinterpret_cast<RecoveryLocationBits *>(recovery_storage + sizeof(ActorLocation)), MAP_CHICKEN_COOP, position->x, position->y);
                        }
                        CopyRecoveryActorLocation(
                            reinterpret_cast<ActorLocation *>(recovery_storage),
                            reinterpret_cast<RecoveryLocationBits *>(recovery_storage + sizeof(ActorLocation)), 1);
                    }
                    else
                    {
                        PackRecoveryLocation(reinterpret_cast<RecoveryLocationBits *>(recovery_storage + sizeof(ActorLocation)), MAP_FARM, 143, 524);
                        CopyRecoveryLocationFacingDown(
                            reinterpret_cast<ActorLocation *>(recovery_storage),
                            reinterpret_cast<RecoveryLocationBits *>(recovery_storage + sizeof(ActorLocation)));
                    }
                    reinterpret_cast<AActorEntity *>(entity)->SetLocation(*reinterpret_cast<ActorLocation *>(recovery_storage));
                }
                break;
            case COOP_EGG_ENTITY_SLOT_1:
            case COOP_EGG_ENTITY_SLOT_2:
            case COOP_EGG_ENTITY_SLOT_3:
            case COOP_EGG_ENTITY_SLOT_4:
            case COOP_EGG_ENTITY_SLOT_5:
            case COOP_EGG_ENTITY_SLOT_6:
            case COOP_EGG_ENTITY_SLOT_7:
            case COOP_EGG_ENTITY_SLOT_8:
                if (entity)
                {
                    (*reinterpret_cast<void (**)(void *, i32)>(*reinterpret_cast<u8 **>(world) + RemoveEntityEntry))(world, slot_id);
                    (*reinterpret_cast<GameStateSaveImage **>(world + offsetof(GameSceneWorld, save)))
                        ->farm.coop.method_0800C9B8(slot_id - COOP_EGG_ENTITY_SLOT_1);
                }
                break;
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
                if (entity)
                {
                    if (reinterpret_cast<AEntity const *>(entity)->location_map == MAP_BARN ||
                        reinterpret_cast<AEntity const *>(entity)->location_map == MAP_NONE)
                    {
                        Vec2 stall_location;
                    Vec2 location_copy;
                        i32 stall_index = slot_id - ENTITY_BARN_ANIMAL_SLOT_1;
                        stall_location =
                            (*reinterpret_cast<GameStateSaveImage **>(world + offsetof(GameSceneWorld, save)))->farm.barn.method_0800D074(stall_index);
                        location_copy = stall_location;
                        {
                            Vec2 * position = &location_copy;
                            PackRecoveryLocationFromStall(
                                reinterpret_cast<RecoveryLocationBits *>(recovery_storage + sizeof(ActorLocation)), MAP_BARN, position->x, position->y);
                        }
                        stall_index = (u32)stall_index >> 2;
                        stall_index &= 1;
                        CopyRecoveryActorLocation(
                            reinterpret_cast<ActorLocation *>(recovery_storage),
                            reinterpret_cast<RecoveryLocationBits *>(recovery_storage + sizeof(ActorLocation)), stall_index);
                    }
                    else
                    {
                        PackRecoveryLocation(reinterpret_cast<RecoveryLocationBits *>(recovery_storage + sizeof(ActorLocation)), MAP_FARM, 504, 132);
                        CopyRecoveryLocationFacingDown(
                            reinterpret_cast<ActorLocation *>(recovery_storage),
                            reinterpret_cast<RecoveryLocationBits *>(recovery_storage + sizeof(ActorLocation)));
                    }
                    reinterpret_cast<AActorEntity *>(entity)->SetLocation(*reinterpret_cast<ActorLocation *>(recovery_storage));
                }
                break;
            case ENTITY_BASKET:
                reinterpret_cast<AEntity *>(entity)->SetLocation(MAP_FARM, 224, 168);
                break;
            case ENTITY_BALL:
                (*reinterpret_cast<void (**)(void *, i32)>(*reinterpret_cast<u8 **>(world) + RemoveEntityEntry))(world, slot_id);
                (*reinterpret_cast<GameStateSaveImage **>(world + offsetof(GameSceneWorld, save)))->farmer.ClearDogBallOwnership();
                break;
        }
    }
    if (map_changed)
    {
        // Return to the saved player map after inspecting any off-map entities.
        u8 * callback = *reinterpret_cast<u8 **>(world) + ChangeMapEntry;
        ReadRecoveryPlayerLocation(recovery_storage, *reinterpret_cast<u8 **>(world + offsetof(GameSceneWorld, save)) + offsetof(GameStateSaveImage, farmer));
        (*reinterpret_cast<void (**)(void *, void *, i32)>(callback))(world, recovery_storage, 0);
    }
}


static inline void RelocateFarmHouseEntity(AEntity * entity,
    FarmHouseEntityPosition const * positions, u32 position_count)
{
    if (entity != nullptr) {
        u32 index = static_cast<u32>(rand()) % position_count;
        FarmHouseEntityPosition const & position = positions[index];
        entity->SetLocation(MAP_FARMHOUSE, position.x, position.y);
    }
}

EC void RepositionBlockedFarmHouseEntities(GameSceneWorld & world)
{
    FarmHouseEntityPosition const * positions;
    u32 position_count;
    i32 map_data_id = world.data.map.value->map_data_id;
    switch (map_data_id) {
    case MAP_DATA_FARMHOUSE:
        positions = gFarmHouseOriginalRelocationPositions;
        position_count = 5;
        break;
    case MAP_DATA_FARMHOUSE_UPGRADE_1:
        positions = gFarmHouseFirstExtensionRelocationPositions;
        position_count = 6;
        break;
    case MAP_DATA_FARMHOUSE_UPGRADE_2:
        positions = gFarmHouseSecondExtensionRelocationPositions;
        position_count = 6;
        break;
    default:
        return;
    }

    MapData const * descriptor = GetMapData(map_data_id);
    u32 width = descriptor->width;
    u32 height = descriptor->height;
    GameSceneWorldMap * active = world.data.map.value;
    // The active-grid lookup is also performed during normal terrain retrieval.
    GetMapData(active->map_data_id);
    u8 const * indices = nullptr;
    FieldRenderTileAttributes const * attributes = active->tile_attributes;
    MapTerrainView terrain(attributes, indices, width, height);

    for (i32 slot = 0; slot < static_cast<i32>(ARRAY_COUNT(world.data.entities)); ++slot) {
        u32 entity_id = slot;
        AEntity * entity = world.GetEntity(entity_id);
        if (entity == nullptr)
            continue;

        bool blocked = false;
        switch (slot) {
        case ENTITY_FARM_DOG:
        case ENTITY_ANIMAL_CHICKEN_SLOT_1:
        case ENTITY_ANIMAL_CHICKEN_SLOT_2:
        case ENTITY_ANIMAL_CHICKEN_SLOT_3:
        case ENTITY_ANIMAL_CHICKEN_SLOT_4:
        case ENTITY_ANIMAL_CHICKEN_SLOT_5:
        case ENTITY_ANIMAL_CHICKEN_SLOT_6:
        case ENTITY_ANIMAL_CHICKEN_SLOT_7:
        case ENTITY_ANIMAL_CHICKEN_SLOT_8:
        case ENTITY_BASKET:
        case ENTITY_BALL:
        case COOP_EGG_ENTITY_SLOT_1:
        case COOP_EGG_ENTITY_SLOT_2:
        case COOP_EGG_ENTITY_SLOT_3:
        case COOP_EGG_ENTITY_SLOT_4:
        case COOP_EGG_ENTITY_SLOT_5:
        case COOP_EGG_ENTITY_SLOT_6:
        case COOP_EGG_ENTITY_SLOT_7:
        case COOP_EGG_ENTITY_SLOT_8:
            if (entity->GetMap() == MAP_FARMHOUSE) {
                Box bounds = entity->GetBox();
                if (IsMapTerrainBoxBlocked(terrain, bounds))
                    blocked = true;
            }
            break;
        }
        if (!blocked)
            continue;

        switch (entity_id) {
        case ENTITY_FARM_DOG:
        case ENTITY_ANIMAL_CHICKEN_SLOT_1:
        case ENTITY_ANIMAL_CHICKEN_SLOT_2:
        case ENTITY_ANIMAL_CHICKEN_SLOT_3:
        case ENTITY_ANIMAL_CHICKEN_SLOT_4:
        case ENTITY_ANIMAL_CHICKEN_SLOT_5:
        case ENTITY_ANIMAL_CHICKEN_SLOT_6:
        case ENTITY_ANIMAL_CHICKEN_SLOT_7:
        case ENTITY_ANIMAL_CHICKEN_SLOT_8:
        case ENTITY_BASKET:
        case ENTITY_BALL:
        default:
            RelocateFarmHouseEntity(entity, positions, position_count);
            break;
        case COOP_EGG_ENTITY_SLOT_1:
        case COOP_EGG_ENTITY_SLOT_2:
        case COOP_EGG_ENTITY_SLOT_3:
        case COOP_EGG_ENTITY_SLOT_4:
        case COOP_EGG_ENTITY_SLOT_5:
        case COOP_EGG_ENTITY_SLOT_6:
        case COOP_EGG_ENTITY_SLOT_7:
        case COOP_EGG_ENTITY_SLOT_8:
            if (entity != nullptr) {
                world.RemoveEntity(entity_id);
                world.save->farm.coop.method_0800C9B8(entity_id - COOP_EGG_ENTITY_SLOT_1);
            }
            break;
        }
    }
}


// Remove weeds from plots covered by farm entities, then refresh the terrain.
extern "C" void ClearWeedsUnderFarmEntities(GameSceneWorld & world)
{
    enum { WEED_PLOT_TYPE = 0x15 };
    bool changed = false;
    for (i32 index = 0; index < static_cast<i32>(ARRAY_COUNT(world.data.entities)); ++index) {
        AEntity * entity = world.GetEntity(index);
        if (entity && entity->GetMap() == MAP_FARM) {
            Box entity_bounds = entity->GetBox();
            Box coverage;
            coverage = entity_bounds;
            Box const & bounds = coverage;
            i32 left = std::max(0, ((bounds.x1 >> 3) - 34) >> 1);
            i32 right = std::min(Farm::FIELD_WIDTH - 1, (((bounds.x2 - 1) >> 3) - 34) >> 1);
            i32 top = std::max(0, ((bounds.y1 >> 3) - 22) >> 1);
            i32 bottom = std::min(Farm::FIELD_HEIGHT - 1, (((bounds.y2 - 1) >> 3) - 22) >> 1);
            for (i32 y = top; y <= bottom; ++y) {
                for (i32 x = left; x <= right; ++x) {
                    FieldPlot & plot = world.save->farm.field.PlotAt(x, y);
                    if (plot.GetContentsType() == WEED_PLOT_TYPE) {
                        plot.PickUpContents();
                        changed = true;
                    }
                }
            }
        }
    }
    if (changed) {
        GameSceneWorldMap * map = world.data.map.value;
        if (map->map == MAP_FARM) {
            map->RefreshAppearance(world.time_of_day_period,
                world.time_palette_blend, 30 - world.time_palette_blend);
        } else {
            FieldRenderTileAttributes * attributes = world.farm_tile_attributes;
            Farm & farm = world.save->farm;
            bool winter = GetCalendarEffectiveSeason(world.save->clock.calendar) == SEASON_WINTER;
            InitializeFarmTerrain(attributes, farm, winter);
        }
    }
}

extern "C" void * DispatchClockEntityMethod(void *, void *) asm("_call_via_r1");
extern "C" void DispatchClockEntityUpdate(void *, void *, void *) asm("_call_via_r2");
extern "C" u8 GetClockBackgroundMusicActive(void *) asm("IsBackgroundMusicActive__9GameScene");
extern "C" u8 ClockHasActiveEvents(void *) asm("HasRegisteredEvents__C14GameEventState");
struct WorldClockEntityList
{
    u32 count;
    void * entities[100];
};
// The native entity dispatcher takes the input pointer and minute flag by reference.
struct WorldClockEntityUpdate
{
    HardwareInputState * input;
    bool minute_advanced;
};
static inline void AppendClockCatchupEntity(WorldClockEntityList * list, void * entity)
{
    if (list->count < ARRAY_COUNT(list->entities))
    {
        void ** slot = &list->entities[list->count];
        if (slot != nullptr)
            *slot = entity;
        ++list->count;
    }
}
static inline void ** ClockCatchupEntityEnd(WorldClockEntityList * list)
{
    return &list->entities[list->count];
}
static inline u32 IsClockCatchupDay(GameCalendar * calendar, GameDate const * reference)
{
    return (*reinterpret_cast<u8 *>(&calendar->date) & 127) == (*reinterpret_cast<u8 const *>(reference) & 127);
}
static inline bool AdvanceCatchupClockTick(WorldCalendarSource * clock)
{
    // Keep the season and year-boundary date in separate native carry slots.
    GameDate next_season;
    u32 ticks_per_minute = 25;
    {
        u32 elapsed = clock->tick_count + 1;
        if (elapsed < ticks_per_minute)
        {
            clock->tick_count = elapsed;
            return false;
        }
    }

    clock->tick_count = 0;
    u32 updated_field;
    {
        u32 minute = clock->source->time.clock_minute + 1;
        {
            u32 minute_field_mask = 63;
            minute_field_mask &= minute;
            clock->source->time.clock_minute = minute_field_mask;
        }
        updated_field = minute;
    }
    if (static_cast<u8>(updated_field & 63u) > 59)
    {
        clock->source->time.clock_minute = 0;
        {
            u32 hour = clock->source->time.clock_hour + 1;
            clock->source->time.clock_hour = hour;
            updated_field = static_cast<u8>(hour) & 31;
        }
        if (updated_field > 23)
        {
            clock->source->time.clock_hour = 0;
            {
                GameDate * date = &clock->source->date;
                u32 day = date->day + 1;
                if (day == 30)
                {
                    next_season.season = date->season;
                    next_season.season = static_cast<Season>(next_season.season + 1);
                    date->season = next_season.season;
                    day = 0;
                }
                date->day = day;
            }
            GameDate first_day;
            first_day.season = SEASON_SPRING;
            first_day.day = 0;
            {
                GameCalendar * calendar = clock->source;
                if (IsClockCatchupDay(calendar, &first_day))
                {
                    EncodedGameYear * year = &calendar->year;
                    u32 remainder = year->digits.remainder + 1;
                    if (remainder > 6)
                    {
                        remainder = 0;
                        if ((year->encoded >> 3) <= 28)
                            year->digits.quotient++;
                    }
                    year->digits.remainder = remainder;
                }
            }
        }
    }

    return true;
}

void GameSceneWorld::AdvanceClockTo(GameTime const & time)
{
    u8 * world_storage = reinterpret_cast<u8 *>(this);
    u16 const * target_time = reinterpret_cast<u16 const *>(&time);
    struct
    {
        WorldClockEntityList subminute;
        WorldClockEntityList minute;
        WorldClockEntityUpdate input;
    } frame;
    u16 const * saved_time;
    u32 restore_suspension;
    void ** begin;
    void ** end;
    void ** cursor;
    void ** subminute_end;
    void ** minute_end;
    WorldClockEntityUpdate * context;
    void ** entity_slots;
    void * minute_entity;
    u32 target_time_bits;
    WorldCalendarSource * clock;

    saved_time = reinterpret_cast<u16 const *>(&save->clock.calendar.time);
    restore_suspension = updates_suspended;
    if (restore_suspension)
        ResumeUpdates();
    begin = reinterpret_cast<void **>(data.entities);
    end = reinterpret_cast<void **>(data.EntitiesEnd());
    cursor = begin;
    minute_entity = nullptr;
    entity_slots = cursor;
    target_time_bits = *target_time;
    context = &frame.input;

    for (; cursor != end; ++cursor)
    {
        void * entity = *cursor;
        if (entity != nullptr)
        {
            // The zero displacement keeps the first entity cursor distinct during register allocation.
            u32 const address_adjustment = static_cast<u16>(target_time_bits + reinterpret_cast<uptr>(entity)) >> 16;
            void ** entries = *reinterpret_cast<void ***>(
                static_cast<u8 *>(entity) + offsetof(AEntity, unk_10) + sizeof(SmartPtr<EntityVisualController>) + address_adjustment);
            DispatchClockEntityMethod(entity, entries[5]);
        }
    }

    frame.subminute.count = 0;
    {
        u32 slot_index;
        u32 const * slots;
        void ** entities;
        for (slot_index = 0, entities = entity_slots, slots = gWorldSubminuteTickEntitySlots; slot_index <= 9; ++slots, ++slot_index)
        {
            void * entity = *reinterpret_cast<void **>(reinterpret_cast<uptr>(entities) + (*slots << 2));
            if (entity)
                AppendClockCatchupEntity(&frame.subminute, entity);
        }
    }
    subminute_end = ClockCatchupEntityEnd(&frame.subminute);
    frame.minute.count = 0;
    {
        u32 slot_index;
        for (slot_index = 0; slot_index <= 35; ++slot_index)
        {
            minute_entity = *reinterpret_cast<void **>(reinterpret_cast<uptr>(entity_slots) + (gWorldMinuteTickEntitySlots[slot_index] << 2));
            if (minute_entity)
                AppendClockCatchupEntity(&frame.minute, minute_entity);
        }
    }
    minute_end = ClockCatchupEntityEnd(&frame.minute);
    {
        u32 reset = 0;
        frame.input.input = nullptr;
        context->minute_advanced = reset;
    }

    clock = reinterpret_cast<WorldCalendarSource *>(world_storage + offsetof(GameSceneWorld, calendar));
    for (;;)
    {
        while (!AdvanceCatchupClockTick(clock))
        {
            for (cursor = frame.subminute.entities; cursor != subminute_end; ++cursor)
            {
                void * entity = *cursor;
                DispatchClockEntityUpdate(
                    entity, context,
                    (*reinterpret_cast<void ***>(static_cast<u8 *>(entity) + offsetof(AEntity, unk_10) + sizeof(SmartPtr<EntityVisualController>)))[6]);
            }
        }
        context->minute_advanced = true;
        for (cursor = frame.minute.entities; cursor != minute_end; ++cursor)
        {
            void * entity = *cursor;
            DispatchClockEntityUpdate(
                entity, context,
                (*reinterpret_cast<void ***>(static_cast<u8 *>(entity) + offsetof(AEntity, unk_10) + sizeof(SmartPtr<EntityVisualController>)))[6]);
        }
        if ((*target_time & 0x07FF) == (*saved_time & 0x07FF))
            break;
        context->minute_advanced = false;
    }

    for (cursor = begin; cursor != end; ++cursor)
    {
        void * entity;
        entity = *cursor;
        if (entity)
            static_cast<AEntity *>(entity)->vfunc_10();
    }
    if (restore_suspension)
        DispatchClockEntityMethod(world_storage, (*reinterpret_cast<void ***>(world_storage))[0x124 / sizeof(void *)]);
    if (GetMapData(reinterpret_cast<GameSceneWorld *>(world_storage)->data.map.value->map_data_id)->environment == MAP_ENVIRONMENT_OUTDOOR_RULES)
    {
        UpdateWorldTimeOfDayPalettes(
            *reinterpret_cast<GameSceneWorld *>(world_storage),
            reinterpret_cast<WorldCalendarSource *>(world_storage + offsetof(GameSceneWorld, calendar))->source->time.clock_hour,
            reinterpret_cast<WorldCalendarSource *>(world_storage + offsetof(GameSceneWorld, calendar))->source->time.clock_minute, 0);
    }
    {
        void * player = *reinterpret_cast<void **>(world_storage + offsetof(GameSceneWorld, data) + offsetof(GameSceneWorldData, entities));
        DispatchClockEntityMethod(
            player,
            (*reinterpret_cast<void ***>(
                static_cast<u8 *>(player) + offsetof(AEntity, unk_10) + sizeof(SmartPtr<EntityVisualController>)))[0xA4 / sizeof(void *)]);
    }
    if (GetClockBackgroundMusicActive(*reinterpret_cast<void **>(world_storage + offsetof(GameSceneWorld, scene))) &&
        !ClockHasActiveEvents(*reinterpret_cast<u8 **>(world_storage + offsetof(GameSceneWorld, save)) + offsetof(GameStateSaveImage, event_state)))
    {
        UpdateWorldBackgroundAudio(*reinterpret_cast<GameSceneWorld *>(world_storage));
    }
    // Keep the initial range comparison on the preserved entity-list cursor.
    minute_entity = entity_slots;
}

u32 GameSceneWorld::ShowItemLanding(Location const & location, RucksackItem const & item)
{
    enum {
        ICON_ALEXANDRITE_INSIDE = 3,
        ICON_ALEXANDRITE_OUTSIDE = 4,
        ICON_WRAPPED_GIFT = 352,
    };

    bool on_land = !IsMapTerrainFootprintOnWater(GetMapTerrain(location.map), location.x, location.y);
    i32 script = 0;
    bool litter = true;
    if (!on_land) {
        FindWorldUpdateSoundPlayer(GetSongPlayerPool())->Start(AUDIO_SFX_THROWN_ITEM_LANDS);
        switch (static_cast<i32>(GetFishingArea(location))) {
        case FISHING_AREA_SEA:
            if (item.GetKind() == RucksackItem::KIND_FOOD
                && item.GetFood().GetId() == ITEM_FOOD_SMALL_FISH)
                save->MarkSmallFishOfferedAtBeach();
            break;
        case FISHING_AREA_HOT_SPRING:
            if (item.GetKind() == RucksackItem::KIND_FOOD
                && item.GetFood().GetId() >= ITEM_FOOD_REGULAR_QUALITY_EGG
                && item.GetFood().GetId() <= ITEM_FOOD_X_EGG) {
                static_cast<PlayerActor *>(data.entities[ENTITY_PLAYER])->SetHeldItem(
                    RucksackItem(Food(ITEM_FOOD_SPA_BOILED_EGG)), false);
                litter = false;
            }
            break;
        case FISHING_AREA_GODDESS_POND:
            script = EventScript_0571_NPCEvent_HarvestGoddess_OfferingsAndMatchmakingChoices;
            litter = false;
            break;
        case FISHING_AREA_MOUNTAIN_LAKE:
            if (item.GetKind() == RucksackItem::KIND_FOOD
                && item.GetFood().GetId() == ITEM_FOOD_CUCUMBER) {
                script = EventScript_0572_NPCEvent_Kappa_CucumberOffering;
                litter = false;
            }
            break;
        }
    }
    if (script) {
        GameSceneScriptRequest request;
        QueueScript(request.Assign(script, 0), 0);
    }
    if (litter)
        save->npcs.ApplyDroppedItemFriendshipPenalty(location, save->event_state);

    u32 icon;
    if (!item.IsWrapped()) {
        switch (item.GetKind()) {
        default:
        case RucksackItem::KIND_FOOD:
            icon = item.GetFood().GetIconId();
            break;
        case RucksackItem::KIND_ARTICLE:
            Article article = item.GetArticle();
            if (article.GetId() != ITEM_ARTICLE_ALEXANDRITE) {
                icon = article.GetIconId();
            } else {
                i32 map = location.map;
                icon = ICON_ALEXANDRITE_INSIDE;
                if (map <= MAP_MOTHERS_HILL_SUMMIT)
                    icon = ICON_ALEXANDRITE_OUTSIDE;
            }
            break;
        }
    } else {
        icon = ICON_WRAPPED_GIFT;
    }
    Vec2 position(location.x, location.y);
    register IndexedResourceArchive * archive_result asm("r0") = GetObjectIconArchive();
    WorldItemLandingGraphic * graphic = &data.item_landing_graphic;
    // Keep the archive in the return register until the landing state is addressed.
    asm ("" : "+l"(archive_result) : "l"(graphic));
    return graphic->Reset(archive_result, static_cast<u16>(icon), this, position, on_land);
}

void RefreshWorldFireplaceSprite(GameSceneWorld & world)
{
    world.fireplace_animation_pending = 0;
    world.fireplace_sprite = nullptr;
    u32 animation = 0;
    switch (static_cast<i32>(world.vfunc_14())) {
    case MAP_FARMHOUSE:
        if (world.save->farm.farm_house.GetUpgradeLevel() != 2)
            return;
        animation = world.save->farm.farm_house.IsFireplaceLighted() ? 1 : 0;
        break;
    case MAP_MOUNTAIN_COTTAGE:
        animation = world.save->mountain_cottage_fireplace_lit;
        break;
    case MAP_TOWN_COTTAGE:
        animation = world.save->town_cottage_fireplace_lit;
        break;
    case MAP_POULTRY_FARM_HOUSE_1F:
    case MAP_BASIL_HOUSE_2F:
        animation = GetCalendarEffectiveSeason(world.save->clock.calendar) == SEASON_WINTER;
        break;
    default:
        return;
    }
    world.fireplace_sprite = new GameSceneIndexedSprite(world.GetFireplaceSpriteArchive(), animation,
        &world, 2, 0x1B, false);
}

void RefreshWorldBeachHouseSprite(GameSceneWorld & world)
{
    if (world.vfunc_14() == MAP_BEACH_HOUSE) {
        u32 hour = world.save->clock.calendar.time.clock_hour;
        if (hour <= 3) {
            world.beach_house_sprite = new GameSceneIndexedSprite(&world.data.beach_house_sprite_archive, 3,
                &world, 5, 0x1B, false);
        } else if (hour <= 8) {
            world.beach_house_sprite = new GameSceneIndexedSprite(&world.data.beach_house_sprite_archive, 0,
                &world, 5, 0x1B, false);
        } else if (hour <= 15) {
            world.beach_house_sprite = new GameSceneIndexedSprite(&world.data.beach_house_sprite_archive, 1,
                &world, 5, 0x1B, false);
        } else if (hour <= 18) {
            world.beach_house_sprite = new GameSceneIndexedSprite(&world.data.beach_house_sprite_archive, 2,
                &world, 5, 0x1B, false);
        } else {
            world.beach_house_sprite = new GameSceneIndexedSprite(&world.data.beach_house_sprite_archive, 3,
                &world, 5, 0x1B, false);
        }
    } else {
        world.beach_house_sprite = nullptr;
    }
}

static inline IndexedResourceGroupResult ReadWorldVaseResourceGroup(
    IndexedResourceProvider * resource, u32 icon_id)
{
    IndexedResourceHandle handle(resource, icon_id, 0x100);
    return handle.GetGroupData();
}

void RefreshWorldVase(GameSceneWorld & world)
{
    if (world.vfunc_14() == MAP_FARMHOUSE) {
        u32 article_id = world.save->farm.farm_house.GetVaseArticleId();
        if (article_id != ITEM_ARTICLE_NONE) {
            Article article(article_id);
            u16 icon_id = article.GetIconId();
            GameSceneGroupSprite * sprite = world.vase_sprite.Get();
            if (sprite != nullptr) {
                sprite->group = ReadWorldVaseResourceGroup(world.GetObjectIconArchive(), icon_id);
                sprite->upload_pending = 1;
            } else {
                world.vase_sprite = new GameSceneGroupSprite(world.GetObjectIconArchive(), icon_id,
                    &world, 2, 0x1B);
            }
        }
    } else {
        world.vase_sprite = nullptr;
    }
}

void GameSceneWorld::LightFireplaceAtLocation(MaryMapId map)
{
    switch (map) {
    case MAP_FARMHOUSE:
        if (!save->farm.farm_house.IsFireplaceLighted())
            save->farm.farm_house.LightFireplace();
        break;
    case MAP_MOUNTAIN_COTTAGE:
        save->mountain_cottage_fireplace_lit = true;
        break;
    case MAP_TOWN_COTTAGE:
        save->town_cottage_fireplace_lit = true;
        break;
    default:
        return;
    }
    if (vfunc_14() == map) {
        fireplace_animation_pending = 1;
        fireplace_sprite = new GameSceneIndexedSprite(GetFireplaceSpriteArchive(), 2, this,
            2, 0x1B, false);
    }
}

void GameSceneWorld::SetVaseArticleId(MaryItemArticleId article)
{
    save->farm.farm_house.SetVaseArticleId(article);
    RefreshWorldVase(*this);
}

EC void RefreshWorldHillSeasonalSprites(GameSceneWorld & world)
{
    world.hill_seasonal_sprites[0] = nullptr;
    world.hill_seasonal_sprites[1] = nullptr;
    if (world.vfunc_14() == MAP_MOTHERS_HILL_MIDDLE) {
        u32 season = GetCalendarEffectiveSeason(world.save->clock.calendar);
        if (season != SEASON_WINTER) {
            world.hill_seasonal_sprites[0] = new GameSceneIndexedSprite(world.data.GetMapSpriteArchive(), 0,
                &world, 3, 0x1E, false);
            world.hill_seasonal_sprites[1] = new GameSceneIndexedSprite(world.data.GetMapSpriteArchive(), 0,
                &world, 3, 0x1E, false);
        } else {
            world.hill_seasonal_sprites[0] = new GameSceneIndexedSprite(world.data.GetMapSpriteArchive(), 1,
                &world, 3, 0x1E, false);
            world.hill_seasonal_sprites[1] = new GameSceneIndexedSprite(world.data.GetMapSpriteArchive(), 1,
                &world, 3, 0x1E, false);
        }
    }
}

EC void RefreshWorldWinterAndFireplaceSprites(GameSceneWorld & world)
{
    world.winter_and_fireplace_sprites[0] = nullptr;
    world.winter_and_fireplace_sprites[1] = nullptr;
    switch (static_cast<i32>(world.vfunc_14())) {
    case MAP_SOUTH_SIDE_TOWN:
        if (world.save->town_cottage_fireplace_lit) {
            world.winter_and_fireplace_sprites[1] = new GameSceneIndexedSprite(world.data.GetMapSpriteArchive(), 2,
                &world, 2, 0x1F, false);
        }
        if (GetCalendarEffectiveSeason(world.save->clock.calendar) == SEASON_WINTER) {
            world.winter_and_fireplace_sprites[0] = new GameSceneIndexedSprite(world.data.GetMapSpriteArchive(), 2,
                &world, 2, 0x1F, false);
        }
        break;
    case MAP_FOREST:
        if (GetCalendarEffectiveSeason(world.save->clock.calendar) == SEASON_WINTER) {
            world.winter_and_fireplace_sprites[0] = new GameSceneIndexedSprite(world.data.GetMapSpriteArchive(), 2,
                &world, 2, 0x1F, false);
        }
        break;
    case MAP_MOTHERS_HILL_MIDDLE:
        if (world.save->mountain_cottage_fireplace_lit) {
            world.winter_and_fireplace_sprites[0] = new GameSceneIndexedSprite(world.data.GetMapSpriteArchive(), 2,
                &world, 2, 0x1F, false);
        }
        break;
    case MAP_FARM:
        if (world.save->farm.farm_house.IsFireplaceLighted()) {
            world.winter_and_fireplace_sprites[0] = new GameSceneIndexedSprite(world.data.GetMapSpriteArchive(), 2,
                &world, 2, 0x1F, false);
        }
        break;
    }
}

void GameSceneWorld::ShipProduct(Product const & product)
{
    ShippingBin & shipping = save->farm.shipping_bin;
    i32 product_id = product.GetId();
    u32 previous = shipping.IsDisplayEnabled(product_id)
        ? shipping.GetAmountShipped(product_id) : 0;
    shipping.Ship(product);
    u32 count = shipping.GetAmountShipped(product_id);
    if (previous < count) {
        switch (count) {
        case 10000: {
            GameSceneScriptRequest request;
            QueueScript(
                request.Assign(EventScript_0828_AchievementEvent_Shipping_10000Items, product_id), 1);
            break;
        }
        case 100000: {
            GameSceneScriptRequest request;
            QueueScript(
                request.Assign(EventScript_0829_AchievementEvent_Shipping_100000Items, product_id), 1);
            break;
        }
        case 1000000: {
            GameSceneScriptRequest request;
            QueueScript(
                request.Assign(EventScript_0830_AchievementEvent_Shipping_1000000Items, product_id), 1);
            break;
        }
        case 10000000: {
            GameSceneScriptRequest request;
            QueueScript(
                request.Assign(EventScript_0831_AchievementEvent_Shipping_10000000Items, product_id), 1);
            break;
        }
        case 100000000: {
            GameSceneScriptRequest request;
            QueueScript(
                request.Assign(EventScript_0832_AchievementEvent_Shipping_100000000Items, product_id), 1);
            break;
        }
        case 1000000000: {
            GameSceneScriptRequest request;
            QueueScript(
                request.Assign(EventScript_0833_AchievementEvent_Shipping_1000000000Items, product_id), 1);
            break;
        }
        }
    }
    if (save->event_state.achievement_shipped_every_item_kind_state == 0
        && shipping.HasShippedOneOfEachProduct()) {
        GameSceneScriptRequest request;
        QueueScript(
            request.Assign(EventScript_0834_AchievementEvent_Shipping_EveryItemKind, 0), 1);
    }
}

AEntity * GameSceneWorld::vfunc_12C(u32 id)
{
    GameObject * world = this;
    return world->GetEntity(id);
}

AEntity * GameSceneWorld::vfunc_130(u32 id)
{
    GameObject const * world = this;
    return world->GetEntity(id);
}

static inline u32 CountEntitiesOnMap(GameSceneWorldData const & data, u32 map)
{
    u32 count = 0;
    AEntity * const * first = data.entities;
    AEntity * const * last = first + ARRAY_COUNT(data.entities);
    for (; first != last; ++first) {
        AEntity const * entity = *first;
        if (entity != nullptr && entity->GetMap() == map)
            ++count;
    }
    return count;
}

void SetWorldWeatherEffect(GameSceneWorld & world, GameSceneWeatherEffect::Kind kind)
{
    IndexedResourceProvider * archive = nullptr;
    switch (kind) {
    case GameSceneWeatherEffect::RAIN:
        archive = &world.data.rain_archive;
        break;
    case GameSceneWeatherEffect::SNOW:
        archive = &world.data.snow_archive;
        break;
    default:
        break;
    }
    if (archive != nullptr) {
        u32 particle_count = 32;
        u32 map = world.data.map.value->map;
        if (map == MAP_FARM) {
            u32 entities = CountEntitiesOnMap(world.data, map);
            // Keep at least ten particles as the farm fills with entities.
            if (entities + 10 > 10) {
                if (entities <= 21)
                    particle_count = 32 - entities;
                else
                    particle_count = 10;
            }
        }
        world.weather_effect = new GameSceneWeatherEffect(&world, archive, kind, particle_count);
    }
}
