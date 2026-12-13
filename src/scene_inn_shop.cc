#include "font_decimal.hh"
#include "new.hh"
#include "font_draw.hh"
#include "game_state_types.hh"
#include "hardware_blend.hh"
#include "money_account.hh"
#include "prelude.h"
#include "scene_inn_shop.hh"
#include "shop_ui.hh"
#include "item.hh"

InnShopSceneCore::InnShopSceneCore(GameStateSaveImage * image)
    : ShopScreenCore(image), phase(0), has_ordered(false), order()
{
}

InnShopSceneCore::~InnShopSceneCore()
{
}

InnShopOrderOwner InnShopSceneCore::TakeOrder()
{
    return order;
}

void InnShopSceneCore::UpdateDescription(u32 selection)
{
    if (gInnShopMenu[this->catalog[this->selected_row]]
            .uses_description_override == 0)
    {
        Food food(gInnShopMenu[this->catalog[selection]].food_ui_id);

        SetShopDescriptionText(this, food.GetDesc());
    }
    else
    {
        SetShopDescriptionText(this,
            gInnShopMenu[this->catalog[selection]].description_override);
    }
}

extern "C" u8 const gCommonIndexedResourceArchive[];

namespace {

enum InnMenuSlot {
    InnWater,
    InnBoxLunch,
    InnSalad,
    InnApplePie,
    InnCheeseCake,
    InnCookies,
    InnGrapeJuice,
    InnPineappleJuice,
    InnMilk,
};

enum InnShopPhase {
    BrowseMenu,
    ShowOrderNotice,
    PayForOrder,
    LeaveInnShop,
};

enum {
    LastLunchHour = 17,
    PriceFirstTile = 160,
    InnFadeStep = 0x889,
    InnNoticeComplete = 3,
};

} // namespace

void InnShopSceneCore::Run()
{
    EnableHardwareForcedBlank(this);
    InitializeShopScreenDisplay(this);
    catalog.PushBack(InnWater);
    if (save->clock.calendar.time.clock_hour <= LastLunchHour) {
        catalog.PushBack(InnBoxLunch);
        catalog.PushBack(InnSalad);
        catalog.PushBack(InnApplePie);
        catalog.PushBack(InnCheeseCake);
        catalog.PushBack(InnCookies);
    } else {
        catalog.PushBack(InnGrapeJuice);
        catalog.PushBack(InnPineappleJuice);
        catalog.PushBack(InnMilk);
    }

    ShopScreenRow row;
    InnShopMenuEntry offer;
    InnShopMenuEntry const * selected;
    row.x = 16;
    u32 tile_row = 4;
    IndexedResourceArchive archive(gCommonIndexedResourceArchive);
    ShopScreenSprite icon(&archive);
    IndexedResourceGroupResult group;
    typedef HardwareBlendObject * BlendPointer;
    // The icon preview, blend control and fade pointer use this slot in succession.
    u8 storage[sizeof(BlendPointer)] ALIGN(4);

    u32 i = 0;
    u32 const menu_count = catalog.Size();
    void * const preview_storage = storage;
    if (i < menu_count) {
        InnShopMenuEntry * destination = &offer;
        u32 const * menu_size;
        do {
            menu_size = &catalog.count;
            row.y = tile_row * 8;
            u32 const * slot = &catalog[i];
            *destination = gInnShopMenu[*slot];
            selected = &offer;
            u32 override_icon;
            // Keep the override load on the menu copy before resolving the icon.
            do {
                override_icon = destination->uses_description_override;
            } while (0);
            u32 icon_id;
            if (override_icon == 0) {
                new (InPlace, preview_storage) Food(offer.food_ui_id);
                Food const * preview = static_cast<Food *>(preview_storage);
                icon_id = preview->GetIconId();
            } else {
                icon_id = offer.food_ui_id;
            }

            // This identity folds away after keeping the group return slot inside the loop.
            if (menu_size == &catalog.count) {
                IndexedResourceHandle * handle = &icon.handle;
                ResolveIndexedResourceHandle(handle, icon_id);
                group = handle->GetGroupData();
                row.tiles = group.tiles.GetData();
                row.palette = group.palettes.GetData();
                rows.PushBack(row);
            }

            u16 * price_tile = &scroll.value->rows[tile_row][25];
#if defined(REGION_JP)
            DrawDecimalTo2x2Tilemap(selected->price, price_tile, PriceFirstTile, 0, 32);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
            DrawDecimalTo1x2Tilemap(selected->price, price_tile, PriceFirstTile, 0, 32);
#endif
            Fill2DGfxTilemapRect(&scroll.value->rows[tile_row][26], 32, 2, 2, 0, 32);
            tile_row += 2;
            // Retain the catalog cursor across the tilemap calls.
            do {
                ++i;
            } while (0);
        } while (i < *menu_size);
    }

    SetScrollPosition(scroll.value, scroll_y);
    SetScrollBottomLimit(scroll.value, static_cast<i16>((tile_row + 8) * 8));
    UpdateDescription(selected_row);
    {
        HardwareDisplayState * display = GetHardwareDisplayState(&state);
        HardwareDisplayRegisterValue * control = new (preview_storage) HardwareDisplayRegisterValue;
        display->SetBlendControl(*control = BLDCNT_TGT1_ALL);
    }
    HardwareBlendObject * fade = new HardwareBlendObject(GetHardwareDisplayState(&state));
    BlendPointer * owner = new (preview_storage) BlendPointer;
    *owner = fade;
    BeginHardwareBlend(&fade->blend, InnFadeStep, 1, 1);
    GetHardwareCommandList(&state)->Append(*owner);

    bool closing = false;
    // Keep the slot address live across frame updates, separate from the closing flag.
    BlendPointer * active_slot = owner;
    InnShopMenuEntry * entry;
    for (;;) {
        UpdateHardwareFrame(this);
        UpdateHardwareInput(&state);
        HardwareBlendObject * active = *active_slot;
        ShopScreenList<u32, 40> * menu = &catalog;
        if (!active->IsLinked()) {
            if (closing) {
                delete active;
                return;
            }

            switch (phase) {
            case BrowseMenu:
                if (previous_selected_row != static_cast<i32>(selected_row))
                    UpdateDescription(selected_row);
                if (confirm_ready) {
                    entry = &offer;
                    *entry = gInnShopMenu[(*menu)[selected_row]];
                    u32 const balance = save->money_account.GetBalance();
                    // Stage the comparison flag before the price load on Thumb.
                    bool affordable = false;
                    u32 const price = entry->price;
                    selected = entry;
                    if (balance >= price)
                        affordable = true;

                    if (affordable) {
                        phase = PayForOrder;
                        InnShopOrder * purchase = new InnShopOrder;
                        void ** slot = &order.value;
                        if (purchase != *slot)
                            delete static_cast<InnShopOrder *>(*slot);
                        *slot = purchase;

                        u32 icon_id;
                        if (selected->uses_description_override == 0) {
                            Food food(offer.food_ui_id);
                            icon_id = food.GetIconId();
                        } else {
                            icon_id = offer.food_ui_id;
                        }
                        purchase->icon_id = icon_id;
                        InnShopOrder * saved = static_cast<InnShopOrder *>(order.value);
                        saved->unk_04 = selected->unk_18;
                        SetHeldActorGraphicIndex(&save->farmer.held_item, static_cast<u16>(saved->icon_id));
                        AdjustFarmerStamina(save->farmer, selected->stamina_change);
                        AdjustFarmerFatigue(save->farmer, selected->fatigue_change);
                        saved = static_cast<InnShopOrder *>(order.value);
                        saved->stamina_change = selected->stamina_change;
                        saved->fatigue_change = selected->fatigue_change;
                    } else {
                        SetShopMessageText(this, gText_InnShop_InsufficientGold);
                        dialog.ShowPortrait(TALK_PORTRAIT_DOUG_ANGRY);
                        phase = ShowOrderNotice;
                    }
                } else if (static_cast<u16>(GetHardwarePressedKeys(&state)) & B_BUTTON) {
                    SetShopMessageText(this, gText_InnShop_NoOrder);
                    dialog.ShowPortrait(TALK_PORTRAIT_DOUG_NORMAL);
                    phase = LeaveInnShop;
                }
                previous_selected_row = selected_row;
                UpdateShopInputState(this, menu->Size());
                break;

            case ShowOrderNotice:
                if (dialog_state == InnNoticeComplete) {
                    if (has_ordered) {
                        phase = LeaveInnShop;
                    } else {
                        HideUiWindowPortrait(&dialog);
                        phase = BrowseMenu;
                        previous_selected_row = -1;
                    }
                }
                break;

            case PayForOrder: {
                entry = &offer;
                selected = entry;
                u32 index = (*menu)[selected_row];
                *entry = gInnShopMenu[index];
                if (index != InnWater)
                    save->npcs.AddPaidInnOrders(1);
                SubtractMoneyFromAccount(&save->money_account, selected->price);
                has_ordered = true;
                DrawShopMoney(this);
                SetShopMessageText(this, gText_InnShop_OrderComplete);
                dialog.ShowPortrait(TALK_PORTRAIT_DOUG_HAPPY);
                phase = ShowOrderNotice;
                break;
            }

            case LeaveInnShop:
                if (dialog_state == InnNoticeComplete) {
                    closing = true;
                    EndHardwareBlend(&active->blend, InnFadeStep, 1, 1);
                    GetHardwareCommandList(&state)->Append(*active_slot);
                }
                break;
            }
        }
        UpdateShopScreenDisplay(this);
    }
}

InnShopScene::InnShopScene(SceneTransitionOwner next, GameStateSaveImage * image)
    : core(new InnShopSceneCore(image)), continuation(next)
{
}

inline InnShopSceneCoreOwner::~InnShopSceneCoreOwner() { delete value; }

InnShopScene::~InnShopScene()
{
}

SceneTransitionOwner InnShopScene::Run()
{
    core.value->Run();
    return continuation;
}

InnShopOrderOwner InnShopScene::TakeOrder()
{
    return core.value->TakeOrder();
}

#include FOMT_TEXT_INCLUDE(scene_inn_shop_1.cc)

InnShopMenuEntry const gInnShopMenu[] = {
    { 0x1CD, 0  , gText_InnShop_WaterDescription   , 1, 1  , 0  , 1 },
    { 0x191, 500, gText_InnShop_BoxLunchDescription, 1, 100, -20, 0 },
    { 0x4C , 300, gText_InnShop_Empty              , 0, 20 , -30, 0 },
    { 0x73 , 300, gText_InnShop_Empty              , 0, 50 , -3 , 0 },
    { 0x71 , 250, gText_InnShop_Empty              , 0, 40 , -3 , 0 },
    { 0x8B , 200, gText_InnShop_Empty              , 0, 20 , -3 , 0 },
    { 0x4B , 500, gText_InnShop_Empty              , 0, 1  , -40, 0 },
    { 0x64 , 300, gText_InnShop_Empty              , 0, 3  , -30, 0 },
    { 0x122, 200, gText_InnShop_MilkDescription    , 1, 3  , -20, 1 },
};

#include FOMT_TEXT_INCLUDE(scene_inn_shop_2.cc)
