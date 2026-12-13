#ifndef FARMING_TUTORIAL_WORLD_HH
#define FARMING_TUTORIAL_WORLD_HH

#include "game_object.hh"
#include "world_runtime.hh"
#include "entity_actor.hh"
#include "farming_tutorial_map.hh"
#include "smart_ptr.hh"

#pragma interface "farming_tutorial_world.hh"

// The tutorial shares the first 44 virtual-table words with GameObjectBase,
// then extends the interface with its four tutorial-specific operations.
struct FarmingTutorialWorldBase : GameObjectBase {
    virtual void Update(GameObjectUpdateContext const & input) = 0;
    virtual void Draw(GameObjectDrawContext const & context) = 0;
    virtual u32 vfunc_14() = 0;
    virtual i32 GetCameraX() = 0;
    virtual i32 GetCameraY() = 0;
    virtual void SetCameraPosition(i32 x, i32 y) = 0;
    virtual void PanCameraTo(i32 x, i32 y, u32 speed) = 0;
    virtual bool IsCameraMovementComplete() = 0;
    virtual i32 GetMapPixelWidth(u32 map_id) = 0;
    virtual i32 GetMapPixelHeight(u32 map_id) = 0;
    virtual MapTerrainView GetMapTerrain(u32 map_id) = 0;
    virtual void vfunc_38(u32 entity_id) = 0;
    virtual void RemoveEntity(u32 index) = 0;
    virtual AEntity * GetEntity(u32 id) = 0;
    virtual AEntity * GetEntity(u32 id) const = 0;
    virtual u32 ClaimSpritePaletteResource(i32 kind) = 0;
    virtual void ClearSpritePaletteResourceFlag(u32 index) = 0;
    virtual i32 GetSpritePaletteBank(u32 index) = 0;
    virtual void SetSpritePaletteColors(u16 const * colors, u32 palette_resource, u8 apply_environment_tint) = 0;
    virtual EntityAuxiliarySprites * GetEntityAuxiliarySprites() = 0;
    virtual IndexedResourceArchive * GetTelevisionProgramArchive() = 0;
    virtual IndexedResourceArchive * GetFireplaceSpriteArchive() = 0;
    virtual IndexedResourceArchive * GetObjectIconArchive() = 0;
    virtual IndexedResourceArchive * GetActorAnimationArchive() = 0;
    virtual IndexedResourceArchive * GetEmotionBubbleArchive() = 0;
    virtual IndexedResourceArchive * GetNewYearSunriseArchive() = 0;
    virtual IndexedResourceArchive * GetMoonViewingArchive() = 0;
    virtual IndexedResourceArchive * GetEventStarSparkleArchive() = 0;
    virtual IndexedResourceArchive * GetEventScrollingSpriteArchive() = 0;
    virtual void StartShipmentBoxDepositAnimation() = 0;
    virtual void PrepareClockMenuTransition() = 0;
    virtual void RestoreAfterClockMenu() = 0;
    virtual void PrepareCookingMenuTransition() = 0;
    virtual void RestoreAfterCookingMenu() = 0;
    virtual void PrepareRecipeMenuTransition() = 0;
    virtual void RestoreAfterRecipeMenu() = 0;
    virtual void RefreshBarnFeedTrough(MaryBarnFeedTroughIndex trough) = 0;
    virtual void RefreshChickenFeedTrough(MaryChickenCoopFeedTroughIndex trough) = 0;
    virtual MaryItemArticleId RemoveRecordPlayerAlbum() = 0;
    virtual MaryItemArticleId SwapRecordPlayerAlbum(MaryItemArticleId article) = 0;
    virtual void RefreshChickenCoopIncubator(MaryChickenCoopIncubatorIndex incubator) = 0;
    virtual void ChangeMap(Location const & location) = 0;
    virtual void SetPlot(i32 x, i32 y, FieldPlot const & plot) = 0;
    virtual void SpawnEffect(i32 x, i32 y, u32 kind) = 0;
    virtual u32 ShowItemLanding(Location const & location, u16 resource_index) = 0;
};

// Tutorial livestock use the ordinary actor state and a dedicated visual setup.
struct FarmingTutorialActor : AActorEntity {
    explicit FarmingTutorialActor(FarmingTutorialWorldBase * world);

    virtual EntityVisualController * CreateVisualController()
    {
        return new EntitySpriteController(this, 5, 0x1B, 1, 0, 0, false);
    }
};

// The persistent and tutorial worlds both own this data at +4, but expose
// different extended virtual interfaces. They are not interchangeable types.
struct FarmingTutorialWorld : FarmingTutorialWorldBase {
    FarmingTutorialWorld(GameSceneWorldMapOwner map);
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
    virtual void ClearSpritePaletteResourceFlag(u32 index);
    virtual i32 GetSpritePaletteBank(u32 index);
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
    virtual void ChangeMap(Location const & location);
    virtual void SetPlot(i32 x, i32 y, FieldPlot const & plot);
    virtual void SpawnEffect(i32 x, i32 y, u32 kind);
    virtual u32 ShowItemLanding(Location const & location, u16 resource_index);

    GameSceneWorldData data;
};

extern "C" SmartPtr<FarmingTutorialWorldBase> CreateFarmingTutorialWorld();

#endif // FARMING_TUTORIAL_WORLD_HH
