#ifndef WORLD_SAVED_MAP_HH
#define WORLD_SAVED_MAP_HH

#include "world_map.hh"
#include "saved_map_graphics.hh"

// The native saved-map constructor calls the base constructor, replaces its
// vtable at +0x90, then stores the save pointer at +0x94 and this flag at +0x98.
// The allocation is 0xBC bytes. The runtime member at +0x9C is now
// modeled by SavedMapTree; the two animation states begin at +0xB4/+0xB8.
// Every byte of the native 0xBC allocation is covered by this class.
// Its constructor uses normal C++ member initialization. The native
// destructor adapter and generated ABI table belong to saved_map_tree.cc.
#pragma interface "saved_map_tree.hh"
struct GameSceneSavedMap : GameSceneWorldMap {
    // These declarations bind the existing native ABI entries directly.
    // The flag-taking destructor adapter remains the real destructor entry.
    virtual ~GameSceneSavedMap() asm("DestroySavedWorldMap");
    virtual void Update();
    virtual void Draw(HardwareDmaQueue & queue, HardwareDisplayState & display,
        HardwareLinkedList & commands);
    virtual void RefreshAppearance(i32 period, u32 first_weight, u32 second_weight);
    virtual u32 SelectMapData();
    virtual void LoadTiles(HardwareDmaQueue & queue);
    virtual void LoadTilemaps();
    virtual void LoadTimeOfDayPalette(i32 period, u32 buffer_index);

    GameStateSaveImage * save;
    bool stocking_tile_refresh_pending;
    SavedMapTree saved_tree;
    MapTilePatchAnimationState harvest_festival_soup_animation;
    MapTilePatchAnimationState harvest_festival_fire_animation;

    GameSceneSavedMap(GameStateSaveImage * image);
};


EXTERN_C

void ResetSavedMapTree(SavedMapTree * tree, u32 first_tile_index, u32 first_palette_index);
// The fall apple uses the farm's reserved graphics. Other kinds share
// one cached slot per kind, allocated on first use.
SavedMapGraphicsSlot GetOrAllocateSavedMapGraphicsSlot(SavedMapTree * tree, FieldItemKind kind);
SavedMapTreeNode * GetFirstSavedMapTreeNode(SavedMapTree * tree);
SavedMapTreeNode * GetSavedMapTreeEnd(SavedMapTree * tree);
void RefreshWorldDoorPatch(GameSceneSavedMap * map, u32 index);
void ClearSupermarketRucksackDisplay(GameSceneWorldMap * map);
void ClearSupermarketBlueFeatherDisplay(GameSceneWorldMap * map);
void QueueFarmhouseStockingTileRefresh(GameSceneSavedMap * map);
bool ShouldDisplaySupermarketBlueFeather(GameSceneSavedMap const * map);
void RefreshFieldPlotTiles(GameSceneWorldMap * map, u32 x, u32 y,
    FieldPlot const * plot, FieldPlotRenderData const * render_data);

EXTERN_C_END

extern u8 const gFarmMailboxStylePaletteBanks[3];
extern u8 const gFarmDoghouseStylePaletteBanks[3];
extern u8 const gFarmWinterMailboxStylePaletteBanks[3];

#endif // WORLD_SAVED_MAP_HH
