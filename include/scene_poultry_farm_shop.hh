#ifndef SCENE_POULTRY_FARM_SHOP_HH
#define SCENE_POULTRY_FARM_SHOP_HH

#include "scene.hh"
#include "fomt_constants.hh"

struct GameStateSaveImage;
#include "shop_common.hh"
#include "utility/fixed_str.hh"

struct Animal;

struct PoultryShopChickenSaleEntry {
    i32 chicken_index;
    u32 price;
};

// The name labels use the shared 12 x 2 4bpp text buffer.
typedef NewGameTextTileBuffer<12> PoultryShopNameTiles;

#pragma interface "scene_poultry_farm_shop.hh"
struct PoultryFarmShopSceneCore;

#pragma interface "src/scene_poultry_farm_shop.cc"
struct PoultryFarmShopSceneCoreOwner {
    explicit PoultryFarmShopSceneCoreOwner(PoultryFarmShopSceneCore * input) : value(input) {}
    ~PoultryFarmShopSceneCoreOwner();
    PoultryFarmShopSceneCore * value;
};
#pragma interface "scene_poultry_farm_shop.hh"
struct PoultryFarmShopScene : AScene {
    PoultryFarmShopScene(SceneTransitionOwner next, GameStateSaveImage * image, u32 input);
    virtual ~PoultryFarmShopScene();
    virtual SceneTransitionOwner Run();
    PoultryFarmShopSceneCoreOwner core;
    SceneTransitionOwner continuation;
    u32 unk_0C;
    GameStateSaveImage * save;
};

struct PoultryFarmShopSceneCore : ShopScreenCore {
    PoultryFarmShopSceneCore(GameStateSaveImage * image, u32 input);
    virtual ~PoultryFarmShopSceneCore();
    u32 DrawCatalog();
    u32 DrawChickenSaleList();
    u32 GetChickenAffectionHearts(Animal const * chicken) const;
    void UpdateDescription(u32 selection);
    u32 GetChickenSalePrice(u32 chicken_index) const;
    i32 Run();

    i32 phase;
    u8 has_purchased;
    // Native capacity is eight chickens; -1 marks an unused sale entry.
    PoultryShopChickenSaleEntry chickens[8];
    ShopScreenList<u32, 8> chicken_menu;
    PoultryShopNameTiles name_tiles[9];
    // Original append paths enforce these byte limits, including one NUL.
    FixedStr<127> description;
    FixedStr<99> purchase_description;
    i32 naming_chicken_index;
};


// Member order releases the continuation before this owned core.
#pragma interface "scene_poultry_farm_shop.hh"

EXTERN_C

// Direct reference to the real GCC 2.9 continuation-slot constructor ABI.
PoultryFarmShopScene * __20PoultryFarmShopSceneG20SceneTransitionOwnerP18GameStateSaveImageUi(
    void * object, SceneTransition ** next, GameStateSaveImage * image, u32 input);

EXTERN_C_END

#pragma interface "scene_poultry_farm_shop.hh"


// The original shop directory consists of five contiguous 32-bit fields.
// Keep both text pointers: some entries intentionally point at one text twice.
struct PoultryShopCatalogEntry
{
    u32 code;
    char const * primary_text;
    u32 price;
    char const * secondary_text;
    u32 mode;
};

extern char const gText_PoultryShop_Empty[];
extern char const gText_PoultryShop_BuyChicken[];
extern char const gText_PoultryShop_SellChicken[];
extern PoultryShopCatalogEntry const gPoultryShopCatalog[];

extern char const gText_PoultryShop_PageBreak[];
extern char const gText_PoultryShop_StatusSick[];
extern char const gText_PoultryShop_StatusUnhappy[];
extern char const gText_PoultryShop_StatusHealthy[];
extern char const gText_PoultryShop_StatusSpacer[];
extern char const gText_PoultryShop_Age[];
extern char const gText_PoultryShop_Spring[];
extern char const gText_PoultryShop_Summer[];
extern char const gText_PoultryShop_Autumn[];
extern char const gText_PoultryShop_Winter[];
extern char const gText_PoultryShop_DailySellingPrice[];
extern char const gText_PoultryShop_Currency[];

extern char const gText_PoultryShop_InsufficientGold[];
extern char const gText_PoultryShop_FeedBinFull[];
extern char const gText_PoultryShop_BlankLinePair[];
extern char const gText_PoultryShop_InventoryFull[];
extern char const gText_PoultryShop_CoopFull[];
extern char const gText_PoultryShop_NameChickenPrompt[];
extern char const gText_PoultryShop_NoChickensToSell[];
extern char const gText_PoultryShop_NotInterested[];
extern char const gText_PoultryShop_PurchaseDeclined[];
extern char const gText_PoultryShop_Yes[];
extern char const gText_PoultryShop_No[];
extern char const gText_PoultryShop_FeedPurchaseComplete[];
extern char const gText_PoultryShop_PurchaseDeliveryPartial[];
extern char const gText_PoultryShop_MedicinePurchaseComplete[];
extern char const gText_PoultryShop_PurchaseComplete[];
extern char const gText_PoultryShop_ChickenPurchaseComplete[];
extern char const gText_PoultryShop_PurchaseMorePrompt[];
extern char const gText_PoultryShop_ChickenSold[];

extern char const gText_PoultryShop_PricePrompt[];
#if defined(REGION_DE)
extern char const gText_PoultryShop_PricePrompt_2[];
#endif

#endif // SCENE_POULTRY_FARM_SHOP_HH
