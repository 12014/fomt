#ifndef GAME_WORLD_HH
#define GAME_WORLD_HH

#include "prelude.h"
#include "game_world_interface.hh"
#include "map_terrain.hh"
#include "world_runtime.hh"
#include "world_weather.hh"
#include "entity_actor.hh"
#include "obj_palette_collection.hh"
#include "obj_tile_collection.hh"
#include "resource_handle.hh"
#include "time_of_day_types.hh"
#include "world_map.hh"
#include "scene_sprite_indexed.hh"
#include "scene_sprite_group.hh"


struct GameScene;
struct GameSceneSongPlayerPool;
struct GameSceneScriptRequest;
struct GameStateClock;
struct GameStateSaveImage;
struct RucksackItem;
struct Article;
struct Product;

// Four transient farm moles share a 12-byte record. State tracks pending or
// active sprites; phase tracks appearance, waiting, and retreat.
struct PACKED FarmMoleStatus {
    FarmMoleStatus() : state(0) {}

    u8 state : 2;
    u8 phase : 2;
    u8 unk_01_04 : 4;
};

struct FarmMoleTile {
    u16 x;
    u16 y;
};

struct FarmMoleState {
    FarmMoleState() : sprite(nullptr) {}

    u8 State() const { return status.state; }
    u8 Phase() const { return status.phase; }

    u8 remaining_frames;
    FarmMoleStatus status;
    u8 unk_02[2];
    FarmMoleTile tile;
    SmartPtr<GameSceneIndexedSprite> sprite;
};

// A borrowed save calendar advances after 25 update ticks. Its packed
// minute/hour/date/year carries retain the native save representation.
struct WorldCalendarSource {
    explicit WorldCalendarSource(GameCalendar & input) : source(&input), tick_count(0) {}
    GameCalendar Value() const { return *source; }
    GameCalendar const & operator*() const { return *source; }
    GameCalendar * source;
    bool Tick(u32 updates_per_minute)
    {
        u32 ticks = tick_count + 1;
        if (ticks < updates_per_minute) {
            tick_count = ticks;
            return false;
        }
        tick_count = 0;
        if ((source->time.clock_minute = Value().time.clock_minute + 1) > 59) {
            source->time.clock_minute = 0;
            if ((source->time.clock_hour = Value().time.clock_hour + 1) > 23) {
                source->time.clock_hour = 0;
                source->date.AdvanceDay(30);
                if (source->date == GameDate(SEASON_SPRING, 0)) {
                    EncodedGameYear & year = source->year;
                    u32 remainder = year.digits.remainder + 1;
                    if (remainder > 6) {
                        remainder = 0;
                        u32 quotient = year.encoded >> 3;
                        if (quotient <= 28)
                            year.digits.quotient = quotient + 1;
                    }
                    year.digits.remainder = remainder;
                }
            }
        }
        return true;
    }

    u8 tick_count;
};


// Six retained event-icon sprite slots, with ordinary indexed access.
struct GameSceneWorldEventIconSprites {
    SmartPtr<GameSceneGroupSprite> slots[6];
    SmartPtr<GameSceneGroupSprite> * Begin() { return slots; }
    SmartPtr<GameSceneGroupSprite> & operator[](u32 index) { return *(Begin() + index); }
};


// The native factory allocates exactly 0x10CC bytes. The complete storage
// boundary is covered below; members without proven roles remain unknown.
#pragma interface "game_world.hh"

struct GameSceneWorld : GameObject {
    virtual ~GameSceneWorld();
    virtual void Update(GameObjectUpdateContext const & input);
    virtual void Draw(GameObjectDrawContext const & context);
    virtual u32 vfunc_14();
    virtual i32 GetCameraX();
    virtual i32 GetCameraY();
    virtual void SetCameraPosition(i32 x, i32 y);
    virtual void PanCameraTo(i32 x, i32 y, u32 speed);
    virtual bool IsCameraMovementComplete();
    virtual i32 GetMapPixelWidth(u32 map_id);
    virtual i32 GetMapPixelHeight(u32 map_id);
    virtual MapTerrainView GetMapTerrain(u32 map_id);
    virtual void vfunc_38(u32 entity_id);
    virtual void RemoveEntity(u32 index);
    virtual AEntity * GetEntity(u32 id);
    virtual AEntity * GetEntity(u32 id) const;
    virtual u32 ClaimSpritePaletteResource(i32 kind);
    // Resource byte +0x81 is cleared; its complete role remains unknown.
    virtual void ClearSpritePaletteResourceFlag(u32 index);
    virtual i32 GetSpritePaletteBank(u32 index);
    // The final byte is retained by the resource; its role remains unknown.
    virtual void SetSpritePaletteColors(u16 const * colors, u32 palette_resource, u8 apply_environment_tint);
    virtual EntityAuxiliarySprites * GetEntityAuxiliarySprites();
    virtual IndexedResourceArchive * GetTelevisionProgramArchive();
    virtual IndexedResourceArchive * GetFireplaceSpriteArchive();
    virtual IndexedResourceArchive * GetObjectIconArchive();
    virtual IndexedResourceArchive * GetActorAnimationArchive();
    virtual IndexedResourceArchive * GetEmotionBubbleArchive();
    virtual IndexedResourceArchive * GetNewYearSunriseArchive();
    virtual IndexedResourceArchive * GetMoonViewingArchive();
    virtual IndexedResourceArchive * GetEventStarSparkleArchive();
    virtual IndexedResourceArchive * GetEventScrollingSpriteArchive();
    virtual void StartShipmentBoxDepositAnimation();
    virtual void PrepareClockMenuTransition();
    virtual void RestoreAfterClockMenu();
    virtual void PrepareCookingMenuTransition();
    virtual void RestoreAfterCookingMenu();
    virtual void PrepareRecipeMenuTransition();
    virtual void RestoreAfterRecipeMenu();
    virtual void RefreshBarnFeedTrough(MaryBarnFeedTroughIndex trough);
    virtual void RefreshChickenFeedTrough(MaryChickenCoopFeedTroughIndex trough);
    virtual MaryItemArticleId RemoveRecordPlayerAlbum();
    virtual MaryItemArticleId SwapRecordPlayerAlbum(MaryItemArticleId article);
    virtual void RefreshChickenCoopIncubator(MaryChickenCoopIncubatorIndex incubator);
    virtual bool IsTimePaused() const;
    virtual void ChangeMap(Location const & location, bool unk);
    virtual void RefreshMapTimeOfDayPalette();
    virtual void AdvanceClockTo(GameTime const & time);
    virtual u32 DigFarmSoil(Location const & location);
    virtual bool UseHammerAtLocation(Location const & location, u32 level);
    virtual bool DigMineSoil(Location const & location, u32 & item_code);
    virtual bool BreakMineRock(Location const & location, u32 & item_code);
    virtual bool UseAxeAtLocation(Location const & location, u32 level);
    virtual bool UseSickleAtLocation(Location const & location);
    virtual u32 vfunc_D8(Location const & location);
    virtual void vfunc_DC(Location const & location, i32 id);
    virtual void vfunc_E0(Location const & location, RucksackItem & output);
    virtual void PlaceFarmPlotArticle(Location const & location, Article const & article);
    virtual FarmPlotArticlePlacement CheckFarmPlotArticlePlacement(Location const & location, Article const & article);
    virtual bool vfunc_EC(u32 map_id, u32 level);
    virtual bool vfunc_F0(u32 map_id, u32 level);
    virtual void vfunc_F4();
    virtual void SpawnPendingFarmMoles();
    virtual void RedrawRucksackShelfAfterPurchase();
    virtual void RedrawBlueFeatherShelfAfterPurchase();
    virtual void vfunc_104();
    virtual bool GrazeNearestMatureGrass(Vec2 const & position);
    virtual void OpenDoor(MaryDoorIndex door_index);
    virtual void CloseDoor(MaryDoorIndex door_index);
    virtual void vfunc_114();
    virtual void SetTelevisionProgram(MaryTelevisionProgramId program);
    virtual void EndTelevisionProgram();
    virtual bool CanLeaveFootprints(Location const & location);
    virtual void SuspendUpdates();
    virtual void ResumeUpdates();
    // Separate native bridges dispatch to the non-const and const GetEntity slots.
    virtual AEntity * vfunc_12C(u32 id);
    virtual AEntity * vfunc_130(u32 id);
    virtual u32 FindNearestOverlappingEntitySlot(Location const & location, Box const & bounds);
    virtual void RecoverWorldEntitiesForNewDay();
    virtual void QueueDogBallRemoval(u8 missing_terrain);
    virtual void QueueScript(GameSceneScriptRequest const & request, i32 queue_kind);
    virtual GameStateClock const * GetClock();
    virtual u32 GetDefaultAudioSequence();
    virtual GameSceneSongPlayerPool & GetSongPlayerPool();
    virtual void LightFireplaceAtLocation(MaryMapId map);
    virtual void SetVaseArticleId(MaryItemArticleId article);
    virtual u32 ShowItemLanding(Location const & location, RucksackItem const & item);
    virtual void ShipProduct(Product const & product);
    virtual void CreateEventIcon(MaryEventIconSlot slot, MaryMapSpaceX x, MaryMapSpaceY y, MaryEventIconLayer layer, u16 icon_id);
    virtual void RemoveEventIcon(MaryEventIconSlot slot);

    GameSceneWorld(GameStateSaveImage * save, GameScene * scene,
        GameSceneWorldMapOwner map, bool unk);

    GameSceneWorldData data;
    GameStateSaveImage * save;
    u8 updates_suspended;
    u8 unk_103D[3];
    WorldCalendarSource calendar;
    i32 time_of_day_period;
    u8 time_palette_blend;
    u8 unk_104D[3];
    FieldRenderTileAttributes * farm_tile_attributes;
    GameScene * scene;
    SmartPtr<GameSceneIndexedSprite> television_sprite;
    SmartPtr<GameSceneIndexedSprite> fireplace_sprite;
    u8 fireplace_animation_pending;
    u8 unk_1061[3];
    SmartPtr<GameSceneIndexedSprite> beach_house_sprite;
    SmartPtr<GameSceneGroupSprite> vase_sprite;
    SmartPtr<GameSceneIndexedSprite> hill_seasonal_sprites[2];
    SmartPtr<GameSceneIndexedSprite> winter_and_fireplace_sprites[2];
    SmartPtr<GameSceneWeatherEffect> weather_effect;
    FarmMoleState farm_moles[4];
    // Rebuild retained event icons from the scene controller during construction.
    GameSceneWorldEventIconSprites event_icon_sprites;
    u8 dog_ball_removal_pending;
    u8 dog_ball_removal_missing_terrain;
};



// A successful farm lookup returns the plot and both tile/grid coordinates.
struct FieldPlot;
struct FieldPlotRenderData;
struct GameSceneFarmPlotLocation {
    GameSceneFarmPlotLocation()
        : plot(nullptr), tile_x(0), tile_y(0), column(0), row(0) {}

    FieldPlot * plot;
    u16 tile_x;
    u16 tile_y;
    u16 column;
    u16 row;
};

// Tile anchor and logical mine-cell coordinates, written only on success.
struct GameSceneMineCellLocation {
    u16 tile_x;
    u16 tile_y;
    u16 column;
    u16 row;
};

// Tool hits distinguish an unsupported target from a supported but unfinished
// removal. Kind and coordinates are valid only when removed is true.
struct Farm;
struct FieldItemState;
struct GameSceneFieldItemToolResult {
    enum Kind {
        KIND_BRANCHES = 4,
        KIND_LARGE_STONE = 6,
        KIND_STUMP = 7,
        KIND_HUGE_STONE = 9,
    };

    GameSceneFieldItemToolResult() : removed(false), rejected(true) {}

    bool removed;
    i32 kind;
    i32 x;
    i32 y;
    bool rejected;
};









EXTERN_C

u32 ApplyHammerToFarmPlot(GameSceneWorld & world, i32 column, i32 row, i32 power);
u32 ApplyAxeToFarmPlot(GameSceneWorld & world, i32 column, i32 row, i32 power);
bool HitFarmPlotWithHammer(GameSceneWorld & world, i32 column, i32 row, i32 power);
bool HitFarmPlotWithAxe(GameSceneWorld & world, i32 column, i32 row, i32 power);
bool ApplyFieldItemToolAtLocation(GameSceneWorld & world, Location const & location,
    i32 power, bool hammer, GameSceneFieldItemToolResult & result);

bool TryGetMineCellAtLocation(GameSceneWorld & world, Location const & location,
    GameSceneMineCellLocation & output);

bool TryGetFarmPlotAtLocation(GameSceneWorld & world, Location const & location,
    GameSceneFarmPlotLocation & output);
i32 GetLargeFieldPlotQuadrant(FieldPlot const & plot);
u32 GetLargeFieldPlotObstacleKind(FieldPlot const & plot);
bool ApplyToolHitToFieldItem(Farm & farm, FieldItemState & items, u32 index, i32 season,
    i32 power, bool hammer, GameSceneFieldItemToolResult & result);
RucksackItem PickUpFieldItemAtLocation(GameSceneWorld & world, Location const & location);
// Native world sprite refresh implementations.
void SetWorldWeatherEffect(GameSceneWorld & world, GameSceneWeatherEffect::Kind kind);
void RefreshWorldFireplaceSprite(GameSceneWorld & world);
void RefreshWorldBeachHouseSprite(GameSceneWorld & world);

void UpdateWorldBackgroundAudio(GameSceneWorld & world);

// Still native: update/create the vase sprite in the farmhouse, or release it
// outside that map. ITEM_ARTICLE_NONE leaves an existing vase sprite alone.
void RefreshWorldVase(GameSceneWorld & world);

TimeOfDayPeriod GetWorldTimeOfDayPeriod(GameSceneWorld & world, u32 hour);
// Native palette/cache rebuild; force is a byte, not a new boolean restriction.
void UpdateWorldTimeOfDayPalettes(GameSceneWorld & world, u32 hour, u32 minute, u8 force);

// Release the old two owners first, then create the map/season variants.
void RefreshWorldHillSeasonalSprites(GameSceneWorld & world);
// The supported maps combine winter state and the three actual fireplace bits.
void RefreshWorldWinterAndFireplaceSprites(GameSceneWorld & world);

EXTERN_C_END

// Transfer from the factory's concrete world slot to the base-world owner.
struct GameSceneWorldOwnerTransfer {
    GameSceneWorld * & source;
    GameObject * value;
    GameSceneWorldOwnerTransfer(GameSceneWorld * & input, GameObject * world)
        : source(input), value(world)
    {
        // Cache the base pointer before releasing the concrete source slot.
        input = nullptr;
    }
    GameObject * release() const
    {
        return value;
    }
};

// Own the complete native world. Return adoption clears the source slot
// through its eight-byte transfer record; assignment to the base owner uses
// the separate transfer contract above.
struct GameSceneWorldInstanceTransfer {
    GameSceneWorld * & source;
    GameSceneWorld * value;
    GameSceneWorldInstanceTransfer(GameSceneWorld * & input, GameSceneWorld * world)
        : source(input), value(world) {}
    GameSceneWorld * release() const
    {
        GameSceneWorld * world = value;
        source = nullptr;
        return world;
    }
};

struct GameSceneWorldInstanceOwner {
    GameSceneWorld * value;
    GameSceneWorld * release()
    {
        GameSceneWorld * world = value;
        value = nullptr;
        return world;
    }
    explicit GameSceneWorldInstanceOwner(GameSceneWorld * input = nullptr) : value(input) {}
    GameSceneWorldInstanceOwner(GameSceneWorldInstanceOwner & other) : value(other.release()) {}
    GameSceneWorldInstanceOwner(GameSceneWorldInstanceTransfer input) : value(input.release()) {}
    operator GameSceneWorldInstanceTransfer()
    {
        return GameSceneWorldInstanceTransfer(value, value);
    }
    ~GameSceneWorldInstanceOwner() { delete value; }
    operator GameSceneWorldOwnerTransfer()
    {
        GameSceneWorld * world = value;
        return GameSceneWorldOwnerTransfer(value, world);
    }
};



#endif // GAME_WORLD_HH
