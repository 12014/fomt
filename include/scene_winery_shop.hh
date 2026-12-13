#ifndef SCENE_WINERY_SHOP_HH
#define SCENE_WINERY_SHOP_HH

#include "scene.hh"
#include "fomt_constants.hh"

struct GameStateSaveImage;
#include "shop_common.hh"
#include "utility/fixed_str.hh"

#pragma interface "scene_winery_shop.hh"

struct WineryShopSceneCore;

#pragma interface "src/scene_winery_shop.cc"
struct WineryShopSceneCoreOwner {
    explicit WineryShopSceneCoreOwner(WineryShopSceneCore * input) : value(input) {}
    ~WineryShopSceneCoreOwner();
    WineryShopSceneCore * value;
};
#pragma interface "scene_winery_shop.hh"
struct WineryShopScene : AScene {
    WineryShopScene(SceneTransitionOwner next, GameStateSaveImage * image);
    virtual ~WineryShopScene();
    virtual SceneTransitionOwner Run();

    WineryShopSceneCoreOwner core;
    SceneTransitionOwner continuation;
};

struct WineryShopSceneCore : ShopScreenCore {
    WineryShopSceneCore(GameStateSaveImage * image);
    virtual ~WineryShopSceneCore();
    void Run();

    i32 phase;
    bool has_purchased;
    // Native RAM capacity: 99 content bytes followed by the terminating NUL.
    FixedStr<99> description;
};

// Member order releases the continuation before this owned core.
#pragma interface "scene_winery_shop.hh"

struct WineryShopCatalogEntry
{
    u32 food_id;
    u32 price;
};

extern WineryShopCatalogEntry const gWineryShopCatalog[];

extern char const gText_WineryShop_InventoryFull[];
extern char const gText_WineryShop_BlankLinePair[];
extern char const gText_WineryShop_InsufficientGold[];
extern char const gText_WineryShop_ReturnCustomer[];
extern char const gText_WineryShop_NoPurchase[];
extern char const gText_WineryShop_Delivery[];
#if defined(REGION_JP) || defined(REGION_DE)
extern char const gText_WineryShop_Delivery_2[];
#endif
extern char const gText_WineryShop_PurchaseComplete[];
extern char const gText_WineryShop_PurchaseMorePrompt[];

#endif // SCENE_WINERY_SHOP_HH
