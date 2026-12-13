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
// Construction is shared C++; unrecovered virtual methods keep their native entries.
#pragma interface "game_world.hh"

struct GameSceneWorld : GameObject {
    virtual ~GameSceneWorld();
    virtual void Update(GameObjectUpdateContext const & input);
    virtual void Draw(GameObjectDrawContext const & context);
    virtual u32 vfunc_14() asm("GetWorldCurrentMapId");
    virtual i32 GetCameraX() asm("GetWorldCameraX");
    virtual i32 GetCameraY() asm("GetWorldCameraY");
    virtual void SetCameraPosition(i32 x, i32 y) asm("SetWorldCameraPosition");
    virtual void PanCameraTo(i32 x, i32 y, u32 speed) asm("PanWorldCameraTo");
    virtual bool IsCameraMovementComplete() asm("IsWorldCameraMovementComplete");
    virtual i32 GetMapPixelWidth(u32 map_id) asm("GetWorldMapPixelWidth");
    virtual i32 GetMapPixelHeight(u32 map_id) asm("GetWorldMapPixelHeight");
    virtual MapTerrainView GetMapTerrain(u32 map_id) asm("GetWorldMapTerrain");
    virtual void vfunc_38(u32 entity_id) asm("RefreshWorldEntitySlot");
    virtual void RemoveEntity(u32 index) asm("RemoveWorldEntity");
    virtual AEntity * GetEntity(u32 id);
    virtual AEntity * GetEntity(u32 id) const;
    virtual u32 ClaimSpritePaletteResource(i32 kind) asm("ClaimWorldSpritePaletteResource");
    // Resource byte +0x81 is cleared; its complete role remains unknown.
    virtual void ClearSpritePaletteResourceFlag(u32 index) asm("ClearWorldSpritePaletteResourceFlag");
    virtual i32 GetSpritePaletteBank(u32 index) asm("GetWorldSpritePaletteBank");
    // The final byte is retained by the resource; its role remains unknown.
    virtual void SetSpritePaletteColors(u16 const * colors, u32 palette_resource, u8 apply_environment_tint) asm("SetWorldSpritePaletteColors");
    virtual EntityAuxiliarySprites * GetEntityAuxiliarySprites() asm("GetWorldEntityAuxiliarySprites");
    virtual IndexedResourceArchive * GetTelevisionProgramArchive() asm("GetWorldTelevisionProgramArchive");
    virtual IndexedResourceArchive * GetFireplaceSpriteArchive() asm("GetWorldFireplaceSpriteArchive");
    virtual IndexedResourceArchive * GetObjectIconArchive() asm("GetWorldObjectIconArchive");
    virtual IndexedResourceArchive * GetActorAnimationArchive() asm("GetWorldActorAnimationArchive");
    virtual IndexedResourceArchive * GetEmotionBubbleArchive() asm("GetWorldEmotionBubbleArchive");
    virtual IndexedResourceArchive * GetNewYearSunriseArchive();
    virtual IndexedResourceArchive * GetMoonViewingArchive();
    virtual IndexedResourceArchive * GetEventStarSparkleArchive();
    virtual IndexedResourceArchive * GetEventScrollingSpriteArchive();
    virtual void StartShipmentBoxDepositAnimation() asm("func_0801DD78");
    virtual void PrepareClockMenuTransition() asm("func_0801DD18");
    virtual void RestoreAfterClockMenu() asm("func_0801DD24");
    virtual void PrepareCookingMenuTransition() asm("func_0801DD30");
    virtual void RestoreAfterCookingMenu() asm("func_0801DD3C");
    virtual void PrepareRecipeMenuTransition() asm("func_0801DD48");
    virtual void RestoreAfterRecipeMenu() asm("func_0801DD54");
    virtual void RefreshBarnFeedTrough(MaryBarnFeedTroughIndex trough) asm("func_0801DD60");
    virtual void RefreshChickenFeedTrough(MaryChickenCoopFeedTroughIndex trough) asm("func_0801DD6C");
    virtual MaryItemArticleId RemoveRecordPlayerAlbum() asm("RemoveRecordPlayerAlbum");
    virtual MaryItemArticleId SwapRecordPlayerAlbum(MaryItemArticleId article) asm("SwapRecordPlayerAlbum");
    virtual void RefreshChickenCoopIncubator(MaryChickenCoopIncubatorIndex incubator) asm("func_0801DE24");
    virtual bool IsTimePaused() const asm("IsWorldTimePaused");
    virtual void ChangeMap(Location const & location, bool unk);
    virtual void RefreshMapTimeOfDayPalette() asm("RefreshWorldMapTimeOfDayPalette");
    virtual void AdvanceClockTo(GameTime const & time) asm("AdvanceWorldClockTo");
    virtual u32 DigFarmSoil(Location const & location);
    virtual bool UseHammerAtLocation(Location const & location, u32 level);
    virtual bool DigMineSoil(Location const & location, u32 & item_code);
    virtual bool BreakMineRock(Location const & location, u32 & item_code);
    virtual bool UseAxeAtLocation(Location const & location, u32 level);
    virtual bool UseSickleAtLocation(Location const & location);
    virtual u32 vfunc_D8(Location const & location) asm("func_0801D3FC");
    virtual void vfunc_DC(Location const & location, i32 id) asm("func_0801D4E0");
    virtual void vfunc_E0(Location const & location, RucksackItem & output) asm("func_0801D5BC");
    virtual void PlaceFarmPlotArticle(Location const & location, Article const & article) asm("PlaceWorldFarmPlotArticle");
    virtual FarmPlotArticlePlacement CheckFarmPlotArticlePlacement(Location const & location, Article const & article)
        asm("CheckWorldFarmPlotArticlePlacement");
    virtual bool vfunc_EC(u32 map_id, u32 level) asm("func_0801CBB0");
    virtual bool vfunc_F0(u32 map_id, u32 level) asm("func_0801CFB8");
    virtual void vfunc_F4() asm("func_0801C3DC");
    virtual void SpawnPendingFarmMoles();
    virtual void RedrawRucksackShelfAfterPurchase() asm("func_0801DE30");
    virtual void RedrawBlueFeatherShelfAfterPurchase() asm("func_0801DE3C");
    virtual void vfunc_104() asm("func_0801DE48");
    virtual bool GrazeNearestMatureGrass(Vec2 const & position) asm("GrazeNearestMatureGrass");
    virtual void OpenDoor(MaryDoorIndex door_index) asm("SetWorldMapPatchFlag");
    virtual void CloseDoor(MaryDoorIndex door_index) asm("ClearWorldMapPatchFlag");
    virtual void vfunc_114() asm("CollectDailyShippingRevenue");
    virtual void SetTelevisionProgram(MaryTelevisionProgramId program) asm("func_0801DC24");
    virtual void EndTelevisionProgram() asm("func_0801DCA8");
    virtual bool CanLeaveFootprints(Location const & location);
    virtual void SuspendUpdates() asm("SuspendWorldUpdates");
    virtual void ResumeUpdates() asm("ResumeWorldUpdates");
    // Separate native bridges dispatch to the non-const and const GetEntity slots.
    virtual AEntity * vfunc_12C(u32 id) asm("GetWorldEntity");
    virtual AEntity * vfunc_130(u32 id) asm("GetWorldEntityConst");
    virtual u32 FindNearestOverlappingEntitySlot(Location const & location, Box const & bounds) asm("FindNearestOverlappingWorldEntitySlot");
    virtual void RecoverWorldEntitiesForNewDay() asm("RecoverWorldEntitiesForNewDay");
    virtual void QueueDogBallRemoval(u8 missing_terrain) asm("QueueWorldDogBallRemoval");
    virtual void QueueScript(GameSceneScriptRequest const & request, i32 queue_kind) asm("QueueWorldScript");
    virtual GameStateClock const * GetClock() asm("GetWorldClock");
    virtual u32 GetDefaultAudioSequence() asm("SelectWorldBackgroundAudio");
    virtual GameSceneSongPlayerPool & GetSongPlayerPool();
    virtual void LightFireplaceAtLocation(MaryMapId map);
    virtual void SetVaseArticleId(MaryItemArticleId article);
    virtual u32 ShowItemLanding(Location const & location, RucksackItem const & item) asm("ShowWorldItemLanding");
    virtual void ShipProduct(Product const & product);
    virtual void CreateEventIcon(MaryEventIconSlot slot, MaryMapSpaceX x, MaryMapSpaceY y, MaryEventIconLayer layer, u16 icon_id) asm("CreateWorldEventIcon");
    virtual void RemoveEventIcon(MaryEventIconSlot slot) asm("RemoveWorldEventIcon");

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
