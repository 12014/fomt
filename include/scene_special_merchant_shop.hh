#ifndef SCENE_SPECIAL_MERCHANT_SHOP_HH
#define SCENE_SPECIAL_MERCHANT_SHOP_HH

#include "scene.hh"
#include "fomt_constants.hh"

struct GameStateSaveImage;
#include "shop_common.hh"
#include "utility/fixed_str.hh"

#pragma interface "scene_special_merchant_shop.hh"

struct SpecialMerchantShopSceneCore;

#pragma interface "src/scene_special_merchant_shop.cc"
struct SpecialMerchantShopSceneCoreOwner {
    explicit SpecialMerchantShopSceneCoreOwner(SpecialMerchantShopSceneCore * input) : value(input) {}
    ~SpecialMerchantShopSceneCoreOwner();
    SpecialMerchantShopSceneCore * value;
};
#pragma interface "scene_special_merchant_shop.hh"
struct SpecialMerchantShopScene : AScene {
    SpecialMerchantShopScene(SceneTransitionOwner next, GameStateSaveImage * image);
    virtual ~SpecialMerchantShopScene();
    virtual SceneTransitionOwner Run();

    SpecialMerchantShopSceneCoreOwner core;
    SceneTransitionOwner continuation;
};

struct SpecialMerchantShopSceneCore : ShopScreenCore {
    SpecialMerchantShopSceneCore(GameStateSaveImage * image);
    virtual ~SpecialMerchantShopSceneCore();
    void DrawCatalog();
    void UpdateDescription(u32 selection);
    void Run();

    i32 phase;
    bool has_purchased;
    // Native RAM capacity: 99 content bytes followed by the terminating NUL.
    FixedStr<99> description;
};

// Member order releases the continuation before this owned core.
#pragma interface "scene_special_merchant_shop.hh"

struct SpecialMerchantShopCatalogEntry
{
    u32 item_id;
    u32 price;
};

// The original entry at index 10 is handled as a Record Player rather than
// as an ArticleUi item.  Its first word is a catalog sentinel, not a tool ID.
enum
{
    SPECIAL_MERCHANT_RECORD_PLAYER_SENTINEL = 10,
};

extern SpecialMerchantShopCatalogEntry const gSpecialMerchantShopCatalog[];

extern char const gText_SpecialMerchantShop_RecordPlayerDescription[];
extern char const gText_SpecialMerchantShop_InsufficientGold[];
extern char const gText_SpecialMerchantShop_InventoryFull[];
extern char const gText_SpecialMerchantShop_BlankLinePair[];
extern char const gText_SpecialMerchantShop_PurchaseComplete[];
extern char const gText_SpecialMerchantShop_RecordPlayerDelivery[];
extern char const gText_SpecialMerchantShop_PurchaseCompleteShort[];
extern char const gText_SpecialMerchantShop_ArticleDelivery[];
extern char const gText_SpecialMerchantShop_PurchaseMorePrompt[];

#endif // SCENE_SPECIAL_MERCHANT_SHOP_HH
