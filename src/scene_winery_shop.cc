#include "decimal_text.hh"
#include "font_decimal.hh"
#include "font_draw.hh"
#include "game_menu_panels.hh"
#include "game_state_types.hh"
#include "hardware_blend.hh"
#include "item.hh"
#include "money_account.hh"
#include "prelude.h"
#include "scene_winery_shop.hh"
#include "shop_ui.hh"
#include "thumb_register_scope.h"

enum WineryShopPhase {
    BrowseCatalog,
    ReturnAfterMessage,
    AfterPurchase,
    ChooseQuantity,
    LeaveAfterMessage,
};

enum { WineryFadeStep = 0x889 };

WineryShopSceneCore::WineryShopSceneCore(GameStateSaveImage * image)
    : ShopScreenCore(image), phase(BrowseCatalog), has_purchased(false), description()
{
}

WineryShopSceneCore::~WineryShopSceneCore()
{
}

void WineryShopSceneCore::Run()
{
    EnableHardwareForcedBlank(this);
    InitializeShopScreenDisplay(this);
    catalog.PushBack(0);
    catalog.PushBack(1);

    ShopScreenRow row;
    row.x = 16;
    u32 tile_y = 4;
    IndexedResourceArchive archive(gCommonIndexedResourceArchive);
    ShopScreenSprite sprite(&archive);
    IndexedResourceGroupResult group;

    // The food preview, display halfword and fade pointer occupy the same slot in turn.
    typedef HardwareBlendObject * BlendPointer;
    u8 storage[sizeof(BlendPointer)] ALIGN(4);
    WineryShopCatalogEntry entry;

    u32 i = 0;
    if (i < catalog.Size()) {
        u32 const * count;
        ShopScreenList<ShopScreenRow, 40> * list;
        WineryShopCatalogEntry * selected;
        do {
            count = &catalog.count;
            list = &rows;
            row.y = tile_y * 8;

            WineryShopCatalogEntry const offer = gWineryShopCatalog[catalog[i]];
            // Keep the address of the catalog copy in r2, separate from the later price lookup.
            register WineryShopCatalogEntry * destination asm("r2") = &entry;
            *destination = offer;
            selected = &entry;

            IndexedResourceHandle * handle = &sprite.handle;
            u32 const food_id = destination->food_id;
            // Reload the preview from its slot after construction to preserve the call sequence.
            new (storage) Food(food_id);
            Food const * preview = reinterpret_cast<Food *>(storage);
            ResolveIndexedResourceHandle(handle, preview->GetIconId());
            group = handle->GetGroupData();
            row.tiles = group.tiles.GetData();
            row.palette = group.palettes.GetData();
            list->PushBack(row);

            u16 * price_tile = &scroll.value->rows[tile_y][25];
            u32 price;
            // Keep the offer address live across icon resolution.
            THUMB_REGISTER_SCOPE(3, price = selected->price);
#if defined(REGION_JP)
            DrawDecimalTo2x2Tilemap(price, price_tile, 160, 0, 32);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
            DrawDecimalTo1x2Tilemap(price, price_tile, 160, 0, 32);
#endif
            Fill2DGfxTilemapRect(&scroll.value->rows[tile_y][26], 32, 2, 2, 0, 32);
            tile_y += 2;
            // Keep the index in a low register alongside the catalog cursor.
            do {
                ++i;
            } while (0);
        } while (i < *count);
    }

    SetScrollPosition(scroll.value, scroll_y);
    SetScrollBottomLimit(scroll.value, (tile_y + 8) * 8);
    {
        new (storage) Food(gWineryShopCatalog[catalog[selected_row]].food_id);
        SetShopDescriptionText(this, reinterpret_cast<Food *>(storage)->GetDesc());
    }

    HardwareDisplayState * display = GetHardwareDisplayState(&state);
    HardwareDisplayRegisterValue * control = new (storage) HardwareDisplayRegisterValue;
    display->SetBlendControl(*control = BLDCNT_TGT1_ALL);

    HardwareBlendObject * fade = new HardwareBlendObject(GetHardwareDisplayState(&state));
    BlendPointer * owner = new (storage) BlendPointer(fade);
    fade->blend.Begin(WineryFadeStep, 1, 1);
    GetHardwareCommandList(&state)->Append(*owner);

    bool exiting = false;
    for (;;) {
        UpdateHardwareFrame(this);
        UpdateHardwareInput(&state);
        // Reload the owner from the shared slot after each frame update.
        HardwareBlendObject * active = *reinterpret_cast<BlendPointer *>(storage);
        if (!active->IsLinked()) {
            if (exiting) {
                delete active;
                return;
            }

            switch (phase) {
            case BrowseCatalog:
                if (previous_selected_row != selected_row) {
                    SetShopDescriptionText(this,
                        Food(gWineryShopCatalog[catalog[selected_row]].food_id).GetDesc());
                }

                if (confirm_ready) {
                    WineryShopCatalogEntry const product = gWineryShopCatalog[catalog[selected_row]];
                    WineryShopCatalogEntry * chosen = &entry;
                    // Keep the catalog copy address in a low register until the fridge check.
                    asm("" : "+l"(chosen));
                    *chosen = product;

                    u32 price = chosen->price;
                    u32 available;
                    u32 held_space = 0;
                    u32 fridge_space = 0;
                    u32 bag_space = save->farmer.rucksack.GetEmptyItemSlotCount();

                    Fridge * fridge = save->farm.farm_house.GetFridge();
                    WineryShopCatalogEntry * offer = chosen;
                    // Keep r6 free for the held item while the offer survives both inventory queries.
                    asm("" : "+r"(offer) : : "r6");
                    if (fridge != nullptr)
                        fridge_space = save->farm.farm_house.GetFridge()->GetAvailableSpaceFor(chosen->food_id);
                    if (IsHeldItemEmpty(&save->farmer.held_item))
                        held_space = 1;
                    available = bag_space + held_space + fridge_space;

                    bool const affordable = (save->money_account.GetBalance() >= offer->price);
                    if (affordable) {
                        if (available == 0) {
                            SetShopMessageText(this, gText_WineryShop_InventoryFull);
                            dialog.ShowPortrait(TALK_PORTRAIT_MANNA_AFRAID);
                            phase = ReturnAfterMessage;
                        } else {
                            u32 held_amount = 0;
                            u32 fridge_amount = 0;
                            u32 bag_amount = save->farmer.rucksack.GetAmountOfFood(offer->food_id);
                            if (save->farm.farm_house.GetFridge() != nullptr)
                                fridge_amount = save->farm.farm_house.GetFridge()->GetAmountOf(offer->food_id);
                            if (!IsHeldItemEmpty(&save->farmer.held_item)
                                && save->farmer.held_item.GetKind() == HeldItem::KIND_FOOD
                                && GetHeldFood(&save->farmer.held_item).GetId() == offer->food_id)
                                held_amount = 1;

                            char amount[16];
#if defined(REGION_JP)
                            FormatFullWidthDecimal(bag_amount + held_amount + fridge_amount, amount, 7);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                            FormatSignedDecimal(bag_amount + held_amount + fridge_amount, amount, 7);
#endif

                            Food selected(offer->food_id);
                            char & first = description[0];
                            u32 terminator = '\0';
                            first = terminator;
                            char const * name = selected.GetName();
                            FixedStr<99> & text = description;
                            // Keep the name in r5 across the first length check.
                            register char const * length_source asm("r5") = name;
                            u32 used = strlen(text);
                            char * end = &text[used];
                            u32 remaining = FixedStr<99>::MAX_LENGTH - used;
                            if (remaining != 0) {
                                u32 length = min_inl<u32>(strlen(length_source), remaining);
                                memcpy(end, name, length);
                                end[length] = terminator;
                            }

                            text += gText_WineryShop_BlankLinePair;
                            text += gShopCommonOwnedQuantityLabelTextRef;
                            text += amount;
                            text += gShopCommonQuantitySuffixTextRef;
                            SetShopDescriptionText(this, description);

                            quantity_selector.Configure(price, available, 5);
                            phase = ChooseQuantity;
                        }
                    } else {
                        SetShopMessageText(this, gText_WineryShop_InsufficientGold);
                        dialog.ShowPortrait(TALK_PORTRAIT_MANNA_HAPPY);
                        phase = ReturnAfterMessage;
                    }
                } else if (static_cast<u16>(GetHardwarePressedKeys(&state)) & B_BUTTON) {
                    if (has_purchased)
                        SetShopMessageText(this, gText_WineryShop_ReturnCustomer);
                    else
                        SetShopMessageText(this, gText_WineryShop_NoPurchase);
                    dialog.ShowPortrait(TALK_PORTRAIT_MANNA_HAPPY);
                    phase = LeaveAfterMessage;
                }
                previous_selected_row = selected_row;
                UpdateShopInputState(this, catalog.Size());
                break;

            case ReturnAfterMessage:
                if (dialog_state == 3) {
                    HideUiWindowPortrait(&dialog);
                    phase = BrowseCatalog;
                    previous_selected_row = -1;
                }
                break;

            case ChooseQuantity:
                if (GetHardwarePressedKeys(&state) & A_BUTTON) {
                    u32 quantity = quantity_selector.GetQuantity();
                    quantity_selector.Hide();
                    entry = gWineryShopCatalog[catalog[selected_row]];
                    SubtractMoneyFromAccount(&save->money_account, entry.price * quantity);
                    DrawShopMoney(this);

                    bool carried = false;
                    if (IsHeldItemEmpty(&save->farmer.held_item)) {
                        --quantity;
                        SetHeldFood(&save->farmer.held_item, Food(entry.food_id));
                        carried = true;
                    }

                    if (quantity != 0) {
                        u32 remainder = save->farmer.rucksack.AddAmountOfFood(entry.food_id, quantity);
                        if (quantity != remainder)
                            carried = true;
                        if (remainder != 0) {
                            save->farm.farm_house.GetFridge()->AddAmountOf(entry.food_id, remainder);
#if defined(REGION_US) || defined(REGION_EU)
                            SetShopMessageText(this, gText_WineryShop_Delivery);
#elif defined(REGION_JP) || defined(REGION_DE)
                            if (carried)
                                SetShopMessageText(this, gText_WineryShop_Delivery);
                            else
                                SetShopMessageText(this, gText_WineryShop_Delivery_2);
#endif
                            // Share one portrait update without moving the delivery branch past the message pool.
                            goto show_purchase;
                        }
                    }
                    SetShopMessageText(this, gText_WineryShop_PurchaseComplete);

                show_purchase:
                    dialog.ShowPortrait(TALK_PORTRAIT_MANNA_HAPPY);
                    phase = AfterPurchase;
#if defined(REGION_US) || defined(REGION_EU)
                    // Both deliveries use one line here, but still track items received in person.
                    asm("" : : "l"(carried));
#endif
                    has_purchased = true;
                } else if (static_cast<u16>(GetHardwarePressedKeys(&state)) & B_BUTTON) {
                    quantity_selector.Hide();
                    phase = BrowseCatalog;
                    previous_selected_row = -1;
                } else if (quantity_selector.IsActive())
                    quantity_selector.Update();
                break;

            case AfterPurchase:
                if (dialog_state == 3) {
                    SetShopMessageText(this, gText_WineryShop_PurchaseMorePrompt);
                    dialog.ShowPortrait(TALK_PORTRAIT_MANNA_HAPPY);
                    phase = ReturnAfterMessage;
                }
                break;

            case LeaveAfterMessage:
                if (dialog_state == 3) {
                    // Keep the slot address across the final fade and queue calls.
                    BlendPointer * slot = reinterpret_cast<BlendPointer *>(storage);
                    HardwareBlendObject * closing = *slot;
                    if (closing->IsLinked())
                        break;

                    exiting = true;
                    // Load the fade step before preparing the two mode arguments.
                    u32 step = WineryFadeStep;
                    closing->blend.End(step, 1, 1);
                    GetHardwareCommandList(&state)->Append(*slot);
                }
                break;
            }
        }
        UpdateShopScreenDisplay(this);
    }
}

WineryShopScene::WineryShopScene(SceneTransitionOwner next, GameStateSaveImage * image)
    : core(new WineryShopSceneCore(image)), continuation(next)
{
}

inline WineryShopSceneCoreOwner::~WineryShopSceneCoreOwner() { delete value; }

WineryShopScene::~WineryShopScene()
{
}

SceneTransitionOwner WineryShopScene::Run()
{
    core.value->Run();
    return continuation;
}

WineryShopCatalogEntry const gWineryShopCatalog[] = {
    { ITEM_FOOD_WINE       , 300 },
    { ITEM_FOOD_GRAPE_JUICE, 200 },
};

#include FOMT_TEXT_INCLUDE(scene_winery_shop.cc)
