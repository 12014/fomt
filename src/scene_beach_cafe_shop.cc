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

// Keep the index scale and the catalog member offset in one address calculation.
static inline u32 ReadCatalogEntry(ShopCatalog const * catalog, i32 index)
{
    u32 offset = index * sizeof(catalog->entries[0]) + offsetof(ShopCatalog, entries);
    return *reinterpret_cast<u32 const *>(reinterpret_cast<u8 const *>(catalog) + offset);
}

}

void BeachCafeShopSceneCore::Run()
{
    // Keep a common base for the field and call addresses in this frame.
    u8 *scene = reinterpret_cast<u8 *>(this);
    struct CatalogRowWork {
        ShopScreenRow row;
        BeachCafeShopMenuEntry menu_entry;
    } work;

    i32 row_index;
    u32 catalog_index;
    BeachCafeShopMenuEntry *selected_entry;
    ShopCatalog *catalog_entries;
    void * shared_slot;
    HardwareBlendObject *blend;
    BeachCafeShopOrder *new_order;
    void **order_slot;
    IndexedResourceHandle *icon_handle;
    i32 closing;
    i32 *current_phase;
    u32 can_afford_order;
    HardwareBlendObject *active_blend;

    EnableHardwareForcedBlank(this);
    InitializeShopScreenDisplay(this);
    reinterpret_cast<BeachCafeShopSceneCore *>(scene)->catalog.PushBack(0);
    reinterpret_cast<BeachCafeShopSceneCore *>(scene)->catalog.PushBack(1);
    reinterpret_cast<BeachCafeShopSceneCore *>(scene)->catalog.PushBack(2);
    reinterpret_cast<BeachCafeShopSceneCore *>(scene)->catalog.PushBack(3);
    reinterpret_cast<BeachCafeShopSceneCore *>(scene)->catalog.PushBack(4);

    work.row.x = 16;
    row_index = 4;
    IndexedResourceArchive archive(gCommonIndexedResourceArchive);
    ShopScreenSprite sprite(&archive);
    IndexedResourceGroupResult group;

    // The food used to look up each icon and the later blend state share a stack slot.
    struct BlendStorage {
        u8 bytes[sizeof(HardwareBlendObject *)];
    } ALIGN(4) storage;

    catalog_index = 0;
    {
        u32 count = (&reinterpret_cast<BeachCafeShopSceneCore *>(scene)->catalog)->count;
        shared_slot = storage.bytes;
        if (catalog_index < count)
        {
            do
            {
                u32 icon;
                // Keep the row entry address live through the icon lookup.
                BeachCafeShopMenuEntry *entry;
                THUMB_REGISTER_SCOPE(1, entry = &work.menu_entry);
                catalog_entries = &reinterpret_cast<BeachCafeShopSceneCore *>(scene)->catalog;
                work.row.y = row_index * 8;
                // Scale the catalog index by the entry size in words before taking its address.
                *entry = *reinterpret_cast<BeachCafeShopMenuEntry const *>(
                    reinterpret_cast<u8 const *>(&gBeachCafeShopMenu)
                    + (ReadCatalogEntry(catalog_entries, catalog_index)
                       * (sizeof(BeachCafeShopMenuEntry) / sizeof(u32))) * sizeof(u32));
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
                reinterpret_cast<BeachCafeShopSceneCore *>(scene)->rows.PushBack(work.row);
                {
                    ScrollBufferRow *rows = reinterpret_cast<BeachCafeShopSceneCore *>(scene)->scroll.value->rows.first;
                    u16 *destination = &rows[row_index].tiles[25];
#if defined(REGION_JP)
                    ::DrawDecimalTo2x2Tilemap(selected_entry->price, destination, 160, 0, 32);
#else
                    ::DrawDecimalTo1x2Tilemap(selected_entry->price, destination, 160, 0, 32);
#endif
                }
                Fill2DGfxTilemapRect(&reinterpret_cast<BeachCafeShopSceneCore *>(scene)->scroll.value->rows[row_index].tiles[26],
                    32, 2, 2, 0, 32);
                row_index += 2;
                ++catalog_index;
            } while (catalog_index < catalog_entries->count);
        }
    }

    SetScrollPosition(reinterpret_cast<BeachCafeShopSceneCore *>(scene)->scroll.value, reinterpret_cast<BeachCafeShopSceneCore *>(scene)->scroll_y);
    SetScrollBottomLimit(reinterpret_cast<BeachCafeShopSceneCore *>(scene)->scroll.value, (row_index + 8) * 8);
    reinterpret_cast<BeachCafeShopSceneCore *>(scene)->UpdateDescription(reinterpret_cast<BeachCafeShopSceneCore *>(scene)->selected_row);
    {
        HardwareDisplayState *display = ::GetHardwareDisplayState(&reinterpret_cast<BeachCafeShopSceneCore *>(scene)->state);
        HardwareDisplayRegisterValue *control = new (shared_slot) HardwareDisplayRegisterValue;
        display->SetBlendControl(*control = BLDCNT_TGT1_ALL);
    }
    blend = new HardwareBlendObject(::GetHardwareDisplayState(&reinterpret_cast<BeachCafeShopSceneCore *>(scene)->state));
    typedef HardwareBlendObject *BlendPointer;
    BlendPointer *blend_slot = new (shared_slot) BlendPointer;
    // Form the pointer slot before assigning the blend object to it.
    *blend_slot = blend;
    BeginHardwareBlend(&blend->blend, 0x889, 1, 1);
    GetHardwareCommandList(&reinterpret_cast<BeachCafeShopSceneCore *>(scene)->state)->Append(*blend_slot);
    closing = 0;
    {
        u32 dialogue_phase = BEACH_CAFE_DIALOGUE;
        BlendPointer *active_slot = blend_slot;
        ShopCatalog *selection_catalog;
        {
            selection_catalog = &reinterpret_cast<BeachCafeShopSceneCore *>(scene)->catalog;
        }

        // agbcp weights register references by loop depth, even for these one-pass loops.
        // Keep the order pointer in a register without changing the catalog loop's stack layout.
        THUMB_REGISTER_SCOPE(11, order_slot = &reinterpret_cast<BeachCafeShopSceneCore *>(scene)->order.value);

        for (;;)
        {
            ::UpdateHardwareFrame(reinterpret_cast<BeachCafeShopSceneCore *>(scene));
            UpdateHardwareInput(&reinterpret_cast<BeachCafeShopSceneCore *>(scene)->state);
            active_blend = *active_slot;
            // Test the pending link with the original Thumb sign-bit calculation.
            if (static_cast<i32>((0u - reinterpret_cast<u32>(active_blend->previous_slot))
                    | reinterpret_cast<u32>(active_blend->previous_slot)) < 0)
            {
                UpdateShopScreenDisplay(reinterpret_cast<BeachCafeShopSceneCore *>(scene));
                continue;
            }
            if (closing)
            {
                delete active_blend;
                return;
            }
            {
                current_phase = &reinterpret_cast<BeachCafeShopSceneCore *>(scene)->phase;
            }

            switch (*current_phase)
            {
            case BEACH_CAFE_SELECTING:
                if (reinterpret_cast<BeachCafeShopSceneCore *>(scene)->previous_selected_row != reinterpret_cast<BeachCafeShopSceneCore *>(scene)->selected_row)
                    reinterpret_cast<BeachCafeShopSceneCore *>(scene)->UpdateDescription(reinterpret_cast<BeachCafeShopSceneCore *>(scene)->selected_row);

                if (reinterpret_cast<BeachCafeShopSceneCore *>(scene)->confirm_ready)
                {
                    // The narrowed index term folds to zero and keeps the menu entry address in the native form.
                    BeachCafeShopMenuEntry *entry =
                        reinterpret_cast<BeachCafeShopMenuEntry *>(reinterpret_cast<u8 *>(&work)
                            + (offsetof(CatalogRowWork, menu_entry)
                               + (static_cast<u32>(static_cast<u16>(
                                      reinterpret_cast<u32>(selection_catalog))) >> 16)));
                    {
                        u32 index = ReadCatalogEntry(selection_catalog, reinterpret_cast<BeachCafeShopSceneCore *>(scene)->selected_row);
                        *entry = *reinterpret_cast<BeachCafeShopMenuEntry const *>(
                            reinterpret_cast<u8 const *>(&gBeachCafeShopMenu)
                            + (index * (sizeof(BeachCafeShopMenuEntry) / sizeof(u32))) * sizeof(u32));
                        // Keep the copied menu entry in its stack slot across the balance lookup.
                        asm ("" : "+m"(*entry));
                    }
                    {
                        u32 balance = reinterpret_cast<BeachCafeShopSceneCore *>(scene)->save->money_account.GetBalance();
                        can_afford_order = 0;
                        {
                            u32 price;
                            // Keep the price load at the register weight used for the balance check.
                            THUMB_REGISTER_SCOPE(2, price = entry->price);
                            selected_entry = entry;
                            if (balance >= price)
                                can_afford_order = 1;
                        }
                    }

                    if (can_afford_order)
                    {
                        *current_phase = BEACH_CAFE_CHARGE_ORDER;
                        new_order = new BeachCafeShopOrder;
                        {
                            void **previous_order = &reinterpret_cast<BeachCafeShopSceneCore *>(scene)->order.value;
                            if (new_order != *previous_order)
                                delete static_cast<BeachCafeShopOrder *>(*previous_order);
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

                        static_cast<BeachCafeShopOrder *>(*order_slot)->unk_04 = selected_entry->unk_18;
                        SetHeldActorGraphicIndex(&reinterpret_cast<BeachCafeShopSceneCore *>(scene)->save->farmer.held_item,
                            static_cast<u16>(static_cast<BeachCafeShopOrder *>(*order_slot)->icon_id));
                        AdjustFarmerStamina(reinterpret_cast<BeachCafeShopSceneCore *>(scene)->save->farmer, selected_entry->stamina_change);
                        AdjustFarmerFatigue(reinterpret_cast<BeachCafeShopSceneCore *>(scene)->save->farmer, selected_entry->fatigue_change);
                        static_cast<BeachCafeShopOrder *>(*order_slot)->stamina_change = selected_entry->stamina_change;
                        static_cast<BeachCafeShopOrder *>(*order_slot)->fatigue_change = selected_entry->fatigue_change;
                    }
                    else
                    {
                        SetShopMessageText(reinterpret_cast<BeachCafeShopSceneCore *>(scene), gText_BeachCafeShop_InsufficientGold);
                        reinterpret_cast<BeachCafeShopSceneCore *>(scene)->dialog.ShowPortrait(0x9d);
                        *current_phase = dialogue_phase;
                    }
                }
                else if (static_cast<u16>(GetHardwarePressedKeys(&reinterpret_cast<BeachCafeShopSceneCore *>(scene)->state)) & B_BUTTON)
                {
                    SetShopMessageText(reinterpret_cast<BeachCafeShopSceneCore *>(scene), gText_BeachCafeShop_NoOrder);
                    reinterpret_cast<BeachCafeShopSceneCore *>(scene)->dialog.ShowPortrait(0x99);
                    *current_phase = BEACH_CAFE_CLOSING;
                }
                reinterpret_cast<BeachCafeShopSceneCore *>(scene)->previous_selected_row = reinterpret_cast<BeachCafeShopSceneCore *>(scene)->selected_row;
                // Keep the catalog count and scene base in their original registers at the input update.
                THUMB_REGISTER_SCOPE(10, ::UpdateShopInputState(
                    reinterpret_cast<BeachCafeShopSceneCore *>(scene), selection_catalog->count));
                break;

            case BEACH_CAFE_DIALOGUE:
                if (reinterpret_cast<BeachCafeShopSceneCore *>(scene)->dialog_state == 3)
                {
                    if (reinterpret_cast<BeachCafeShopSceneCore *>(scene)->has_ordered)
                    {
                        *current_phase = BEACH_CAFE_CLOSING;
                    }
                    else
                    {
                        HideUiWindowPortrait(&reinterpret_cast<BeachCafeShopSceneCore *>(scene)->dialog);
                        *current_phase = closing;
                        reinterpret_cast<BeachCafeShopSceneCore *>(scene)->previous_selected_row = -1;
                    }
                }
                break;

            case BEACH_CAFE_CHARGE_ORDER:
            {
                BeachCafeShopMenuEntry *entry = &work.menu_entry;
                // Use the same word-scaled menu lookup when charging the selected order.
                *entry = *reinterpret_cast<BeachCafeShopMenuEntry const *>(
                    reinterpret_cast<u8 const *>(&gBeachCafeShopMenu)
                    + (ReadCatalogEntry(selection_catalog, static_cast<i32>(reinterpret_cast<BeachCafeShopSceneCore *>(scene)->selected_row))
                       * (sizeof(BeachCafeShopMenuEntry) / sizeof(u32))) * sizeof(u32));
                // Preserve register allocation at the debit call.
                THUMB_REGISTER_SCOPE(11, ::SubtractMoneyFromAccount(
                    &reinterpret_cast<BeachCafeShopSceneCore *>(scene)->save->money_account, entry->price));
                reinterpret_cast<BeachCafeShopSceneCore *>(scene)->has_ordered = dialogue_phase;
                ::DrawShopMoney(reinterpret_cast<BeachCafeShopSceneCore *>(scene));
                SetShopMessageText(reinterpret_cast<BeachCafeShopSceneCore *>(scene), gText_BeachCafeShop_OrderComplete);
                reinterpret_cast<BeachCafeShopSceneCore *>(scene)->dialog.ShowPortrait(0x9a);
                *current_phase = dialogue_phase;
                break;
            }

            case BEACH_CAFE_CLOSING:
                if (reinterpret_cast<BeachCafeShopSceneCore *>(scene)->dialog_state == 3)
                {
                    closing = dialogue_phase;
                    EndHardwareBlend(&active_blend->blend, 0x889, dialogue_phase, 1);
                    GetHardwareCommandList(&reinterpret_cast<BeachCafeShopSceneCore *>(scene)->state)->Append(*active_slot);
                }
                break;
            }
            UpdateShopScreenDisplay(reinterpret_cast<BeachCafeShopSceneCore *>(scene));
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
