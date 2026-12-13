#include <new>

#include "new.hh"
#include "hardware_blend.hh"
#include "font_decimal.hh"
#include "game_state.hh"
#include "game_menu_panels.hh"
#include "money_account.hh"
#include "prelude.h"
#include "scene_beach_cafe_shop.hh"
#include "shop_ui.hh"
#include "thumb_register_scope.h"
#include "item.hh"

BeachCafeShopSceneCore::BeachCafeShopSceneCore(GameStateSaveImage * image)
    : ShopScreenCore(image), phase(0), has_ordered(false), order()
{
}

BeachCafeShopSceneCore::~BeachCafeShopSceneCore()
{
}

BeachCafeShopOrderOwner BeachCafeShopSceneCore::TakeOrder()
{
    return order;
}

void BeachCafeShopSceneCore::UpdateDescription(u32 selection)
{
    if (gBeachCafeShopMenu[this->catalog[this->selected_row]]
            .uses_description_override == 0)
    {
        Food food(gBeachCafeShopMenu[this->catalog[selection]].food_ui_id);

        SetShopDescriptionText(this, food.GetDesc());
    }
    else
    {
        SetShopDescriptionText(this,
            gBeachCafeShopMenu[this->catalog[selection]].description_override);
    }
}

namespace {

enum BeachCafePhase {
    BEACH_CAFE_SELECTING,
    BEACH_CAFE_DIALOGUE,
    BEACH_CAFE_CHARGE_ORDER,
    BEACH_CAFE_CLOSING
};

typedef ShopScreenList<u32, 40> ShopCatalog;

}

void BeachCafeShopSceneCore::Run()
{
    struct CatalogRowWork {
        ShopScreenRow row;
        BeachCafeShopMenuEntry menu_entry;
    } work;

    EnableHardwareForcedBlank(this);
    InitializeShopScreenDisplay(this);
    this->catalog.PushBack(0);
    this->catalog.PushBack(1);
    this->catalog.PushBack(2);
    this->catalog.PushBack(3);
    this->catalog.PushBack(4);

    work.row.x = 16;
    i32 row_index = 4;
    IndexedResourceArchive archive(gCommonIndexedResourceArchive);
    ShopScreenSprite sprite(&archive);
    IndexedResourceGroupResult group;

    // The food used to look up each icon and the later blend state share a stack slot.
    struct BlendStorage {
        u8 bytes[sizeof(HardwareBlendObject *)];
    } ALIGN(4) storage;

    BeachCafeShopMenuEntry * selected_entry;
    ShopCatalog * catalog_entries;
    void * shared_slot;
    IndexedResourceHandle * icon_handle;
    u32 catalog_index = 0;
    {
        u32 count = this->catalog.count;
        shared_slot = storage.bytes;
        if (catalog_index < count)
        {
            do
            {
                u32 icon;
                // Keep the row entry address live through the icon lookup.
                BeachCafeShopMenuEntry * entry;
                do {
                    entry = &work.menu_entry;
                } while (0);
                catalog_entries = &this->catalog;
                work.row.y = row_index * 8;
                *entry = gBeachCafeShopMenu[(*catalog_entries)[catalog_index]];
                selected_entry = &work.menu_entry;
                if (entry->uses_description_override == 0)
                {
                    new (InPlace, shared_slot) Food(work.menu_entry.food_ui_id);
                    icon = static_cast<Food *>(shared_slot)->GetIconId();
                }
                else
                {
                    icon = work.menu_entry.food_ui_id;
                }

                // Borrow the handle after choosing the icon so it does not compete with the catalog cursor.
                icon_handle = &sprite.handle;
                ResolveIndexedResourceHandle(icon_handle, icon);
                group = icon_handle->GetGroupData();
                work.row.tiles = group.tiles.GetData();
                work.row.palette = group.palettes.GetData();
                this->rows.PushBack(work.row);
                {
                    ScrollBufferRow * rows = this->scroll.value->rows.first;
                    u16 * destination = &rows[row_index].tiles[25];
#if defined(REGION_JP)
                    ::DrawDecimalTo2x2Tilemap(selected_entry->price, destination, 160, 0, 32);
#else
                    ::DrawDecimalTo1x2Tilemap(selected_entry->price, destination, 160, 0, 32);
#endif
                }
                Fill2DGfxTilemapRect(&this->scroll.value->rows[row_index].tiles[26],
                    32, 2, 2, 0, 32);
                row_index += 2;
                ++catalog_index;
            } while (catalog_index < catalog_entries->count);
        }
    }

    SetScrollPosition(this->scroll.value, this->scroll_y);
    SetScrollBottomLimit(this->scroll.value, (row_index + 8) * 8);
    this->UpdateDescription(this->selected_row);
    {
        HardwareDisplayState * display = ::GetHardwareDisplayState(&this->state);
        HardwareDisplayRegisterValue * control = new (shared_slot) HardwareDisplayRegisterValue;
        display->SetBlendControl(*control = BLDCNT_TGT1_ALL);
    }
    HardwareBlendObject * blend = new HardwareBlendObject(::GetHardwareDisplayState(&this->state));
    typedef HardwareBlendObject * BlendPointer;
    BlendPointer * blend_slot = new (shared_slot) BlendPointer;
    // Form the pointer slot before assigning the blend object to it.
    *blend_slot = blend;
    BeginHardwareBlend(&blend->blend, 0x889, 1, 1);
    GetHardwareCommandList(&this->state)->Append(*blend_slot);
    bool closing = false;
    {
        BlendPointer * active_slot = blend_slot;
        ShopCatalog & selection_catalog = this->catalog;

        BeachCafeShopOrder ** order_slot;
        // agbcp weights register references by loop depth, even for these one-pass loops.
        // Keep the order pointer in a register without changing the catalog loop's stack layout.
        THUMB_REGISTER_SCOPE(11, order_slot = &this->order.value);

        for (;;)
        {
            ::UpdateHardwareFrame(this);
            UpdateHardwareInput(&this->state);
            HardwareBlendObject * active_blend = *active_slot;
            // Test the pending link with the original Thumb sign-bit calculation.
            uptr pending_link = reinterpret_cast<uptr>(active_blend->previous_slot);
            if (static_cast<i32>((0u - pending_link) | pending_link) < 0)
            {
                UpdateShopScreenDisplay(this);
                continue;
            }
            if (closing)
            {
                delete active_blend;
                return;
            }

            switch (this->phase)
            {
            case BEACH_CAFE_SELECTING:
                if (this->previous_selected_row != this->selected_row)
                    this->UpdateDescription(this->selected_row);

                if (this->confirm_ready)
                {
                    // The zero offset keeps the menu slot live across the balance check.
                    BeachCafeShopMenuEntry * entry = &work.menu_entry
                        + (reinterpret_cast<uptr>(&selection_catalog) >> 16 >> 16);
                    {
                        u32 index = selection_catalog[this->selected_row];
                        *entry = gBeachCafeShopMenu[index];
                        // Keep the copied menu entry in its stack slot across the balance lookup.
                        asm ("" : "+m"(*entry));
                    }
                    bool can_afford_order;
                    {
                        u32 balance = this->save->money_account.GetBalance();
                        can_afford_order = false;
                        {
                            u32 price;
                            // Keep the price load at the register weight used for the balance check.
                            THUMB_REGISTER_SCOPE(2, price = entry->price);
                            selected_entry = entry;
                            if (balance >= price)
                                can_afford_order = true;
                        }
                    }

                    if (can_afford_order)
                    {
                        this->phase = BEACH_CAFE_CHARGE_ORDER;
                        BeachCafeShopOrder * new_order = new BeachCafeShopOrder;
                        {
                            BeachCafeShopOrder ** previous_order = &this->order.value;
                            if (new_order != *previous_order)
                                delete *previous_order;
                            *previous_order = new_order;
                        }
                        if (selected_entry->uses_description_override == 0)
                        {
                            Food food(work.menu_entry.food_ui_id);
                            new_order->icon_id = food.GetIconId();
                        }
                        else
                        {
                            new_order->icon_id = work.menu_entry.food_ui_id;
                        }

                        (*order_slot)->unk_04 = selected_entry->unk_18;
                        SetHeldActorGraphicIndex(&this->save->farmer.held_item,
                            static_cast<u16>((*order_slot)->icon_id));
                        AdjustFarmerStamina(this->save->farmer, selected_entry->stamina_change);
                        AdjustFarmerFatigue(this->save->farmer, selected_entry->fatigue_change);
                        (*order_slot)->stamina_change = selected_entry->stamina_change;
                        (*order_slot)->fatigue_change = selected_entry->fatigue_change;
                    }
                    else
                    {
                        SetShopMessageText(this, gText_BeachCafeShop_InsufficientGold);
                        this->dialog.ShowPortrait(0x9d);
                        this->phase = BEACH_CAFE_DIALOGUE;
                    }
                }
                else if (static_cast<u16>(GetHardwarePressedKeys(&this->state)) & B_BUTTON)
                {
                    SetShopMessageText(this, gText_BeachCafeShop_NoOrder);
                    this->dialog.ShowPortrait(0x99);
                    this->phase = BEACH_CAFE_CLOSING;
                }
                this->previous_selected_row = this->selected_row;
                // Keep the catalog count and scene base in their original registers at the input update.
                THUMB_REGISTER_SCOPE(10, ::UpdateShopInputState(this, selection_catalog.count));
                break;

            case BEACH_CAFE_DIALOGUE:
                if (this->dialog_state == 3)
                {
                    if (this->has_ordered)
                    {
                        this->phase = BEACH_CAFE_CLOSING;
                    }
                    else
                    {
                        HideUiWindowPortrait(&this->dialog);
                        this->phase = BEACH_CAFE_SELECTING;
                        this->previous_selected_row = -1;
                    }
                }
                break;

            case BEACH_CAFE_CHARGE_ORDER:
            {
                BeachCafeShopMenuEntry * entry = &work.menu_entry;
                *entry = gBeachCafeShopMenu[selection_catalog[this->selected_row]];
                // Preserve register allocation at the debit call.
                THUMB_REGISTER_SCOPE(11, ::SubtractMoneyFromAccount(
                    &this->save->money_account, entry->price));
                this->has_ordered = true;
                ::DrawShopMoney(this);
                SetShopMessageText(this, gText_BeachCafeShop_OrderComplete);
                this->dialog.ShowPortrait(0x9a);
                this->phase = BEACH_CAFE_DIALOGUE;
                break;
            }

            case BEACH_CAFE_CLOSING:
                if (this->dialog_state == 3)
                {
                    closing = true;
                    EndHardwareBlend(&active_blend->blend, 0x889, 1, 1);
                    GetHardwareCommandList(&this->state)->Append(*active_slot);
                }
                break;
            }
            UpdateShopScreenDisplay(this);
        }
    }
}

BeachCafeShopScene::BeachCafeShopScene(SceneTransitionOwner next, GameStateSaveImage * image)
    : core(new BeachCafeShopSceneCore(image)), continuation(next)
{
}

inline BeachCafeShopSceneCoreOwner::~BeachCafeShopSceneCoreOwner() { delete value; }

BeachCafeShopScene::~BeachCafeShopScene()
{
}

SceneTransitionOwner BeachCafeShopScene::Run()
{
    core.value->Run();
    return continuation;
}

BeachCafeShopOrderOwner BeachCafeShopScene::TakeOrder()
{
    return core.value->TakeOrder();
}

#include FOMT_TEXT_INCLUDE(scene_beach_cafe_shop_1.cc)

BeachCafeShopMenuEntry const gBeachCafeShopMenu[] = {
    { 0x1CD, 0  , gText_BeachCafeShop_WaterDescription    , 1, 1 , 0  , 1 },
    { 0x63 , 250, gText_BeachCafeShop_EmptyDescription    , 0, 20, -3 , 0 },
    { 0x1A6, 300, gText_BeachCafeShop_SpaghettiDescription, 1, 40, -5 , 0 },
    { 0x82 , 200, gText_BeachCafeShop_EmptyDescription    , 0, 30, -3 , 0 },
    { 0xF7 , 300, gText_BeachCafeShop_SnowConeDescription , 1, 1 , -20, 0 },
};

#include FOMT_TEXT_INCLUDE(scene_beach_cafe_shop_2.cc)
