#include "game_menu_item_icon_ops.hh"
#include "rucksack.hh"
#include "prelude.h"
#include "scene_refrigerator.hh"
#include "hardware_blend_owner.hh"
#include "hardware_input.hh"

extern "C" u32 GetMenuHighlightSlot(GameSceneMenuSpriteData const *);
extern "C" u32 GetMenuHighlightPage(GameSceneMenuSpriteData const *);

RefrigeratorSceneCore::RefrigeratorSceneCore(GameStateSaveImage * image)
    : GameSceneMenuSelectionCore(image)
    , held_item(&save->farmer.held_item)
    , rucksack(&save->farmer.rucksack)
    , fridge(save->farm.farm_house.GetFridge())
    , phase(0)
{
}

RefrigeratorSceneCore::~RefrigeratorSceneCore()
{
}

void RefrigeratorSceneCore::DrawRucksackItems(u32 count)
{
    for (u32 slot = 0; slot < count; ++slot) {
        RucksackItem item = rucksack->GetItemAt(slot);
        if (!item.IsEmpty()) {
            u16 icon = 0;
            switch (item.GetKind()) {
            case RucksackItem::KIND_FOOD:
                icon = item.GetFood().GetIconId();
                break;
            case RucksackItem::KIND_ARTICLE:
                icon = item.GetArticle().GetIconId();
                break;
            }
            if (item.IsWrapped())
                icon = GAME_MENU_ICON_WRAPPED_ITEM;
            left_panel.value->SetCellIcon(slot, gCommonIndexedResourceArchive, icon, 1);
        }
    }
    if (IsHeldItemEmpty(held_item))
        return;
    u16 icon;
    switch (held_item->GetKind()) {
    case HeldItem::KIND_FOOD: {
        icon = GetHeldFood(held_item).GetIconId();
        if (MakeRucksackItemFromHeldItem(held_item).IsWrapped())
            icon = GAME_MENU_ICON_WRAPPED_ITEM;
        left_panel.value->SetHeaderIcon(gCommonIndexedResourceArchive, icon, 1);
        break;
    }
    case HeldItem::KIND_ARTICLE: {
        icon = held_item->GetArticle().GetIconId();
        if (MakeRucksackItemFromHeldItem(held_item).IsWrapped())
            icon = GAME_MENU_ICON_WRAPPED_ITEM;
        left_panel.value->SetHeaderIcon(gCommonIndexedResourceArchive, icon, 1);
        break;
    }
    case HeldItem::KIND_DOG:
        if (save->dog.GetGrowthStage() == Dog::STAGE_0)
            left_panel.value->SetHeaderIcon(gActorIndexedResourceArchive, ANIMATION_ID_0986, 1);
        else
            left_panel.value->SetHeaderIcon(gActorIndexedResourceArchive, ANIMATION_ID_0884, 1);
        break;
    case HeldItem::KIND_CHICKEN: {
        u32 slot = GetHeldChickenSlot(held_item);
        Chicken * chicken = save->farm.coop.GetChicken(slot);
        if (chicken) {
            if (chicken->GetGrowthStage() == Chicken::STAGE_0)
                left_panel.value->SetHeaderIcon(gActorIndexedResourceArchive, ANIMATION_ID_1853, 1);
            else
                left_panel.value->SetHeaderIcon(gActorIndexedResourceArchive, ANIMATION_CHICKEN_HELD, 1);
        }
        break;
    }
    case HeldItem::KIND_BASKET:
        left_panel.value->SetHeaderIcon(gCommonIndexedResourceArchive, GAME_MENU_ICON_BASKET, 1);
        break;
    case HeldItem::KIND_ACTOR_GRAPHIC:
        break;
    }
}

void RefrigeratorSceneCore::DrawFridgePage(u32 page)
{
    for (u32 slot = 0; slot < 8; ++slot) {
        FoodStack stack = *fridge->GetFoodStackAt(page * 8 + slot);
        if (!stack.IsEmpty()) {
            u16 icon = stack.GetFood().GetIconId();
            right_panel.value->SetCellIcon(slot, gCommonIndexedResourceArchive, icon, stack.GetAmount());
        } else {
            right_panel.value->ClearCellIcon(slot);
        }
    }
}

void RefrigeratorSceneCore::ShowNextPage()
{
    DrawFridgePage(AdvanceStorageMenuPage(tilemap.value));
}

void RefrigeratorSceneCore::ShowPreviousPage()
{
    DrawFridgePage(RetreatStorageMenuPage(tilemap.value));
}

void RefrigeratorSceneCore::UpdateDescription(i32 selection)
{
    char const * text = nullptr;
    item_description[0] = '\0';
    if (selection == 0) {
        if (!IsHeldItemEmpty(held_item))
            text = FormatMenuHeldItemDescription(this, item_description, held_item);
    } else if (selection <= 8) {
        RucksackItem item = rucksack->GetItemAt(GetItemIndex(selection, 0));
        if (!item.IsEmpty())
            text = FormatMenuRucksackItemDescription(this, item_description, item);
    } else {
        u32 page = tilemap.value->page_index;
        u32 index = page * 8 + GetItemIndex(selection, 0);
        if (!fridge->GetFoodStackAt(index)->IsEmpty()) {
            Food item = fridge->GetFoodStackAt(index)->GetFood();
            text = item.GetDesc();
        }
    }
    if (text)
        SetUiWindowTextAtSpeedWithVariables(&ui, text, 0, nullptr);
    else
        SetUiWindowTextAtSpeedWithVariables(&ui, gText_Fridge_EmptyDescription, 0, nullptr);
}

bool RefrigeratorSceneCore::ExchangeHeldItem(i32 selection, u32 page)
{
    bool result = true;
    if (selection != 0) {
        if (selection <= 8) {
            if (IsHeldItemEmpty(held_item)) {
                GameMenuItemIcon icon = *left_panel->GetCellIcon(GetItemIndex(selection, 0));
                if (!IsMenuItemIconEmpty(&icon)) {
                    left_panel->SetHeaderIcon(icon.GetTiles(), icon.GetPalette(), 1);
                    left_panel->ClearCellIcon(GetItemIndex(selection, 0));
                    RucksackItem item = rucksack->ExtractItemAt(GetItemIndex(selection, 0));
                    SetHeldItemFromRucksack(held_item, item);
                }
            } else {
                switch (held_item->GetKind()) {
                case HeldItem::KIND_FOOD:
                case HeldItem::KIND_ARTICLE: {
                    GameMenuItemIcon icon = *left_panel->GetCellIcon(GetItemIndex(selection, 0));
                    GameMenuItemIcon header = *left_panel.value->GetHeaderIcon();
                    if (!IsMenuItemIconEmpty(&icon)) {
                        left_panel->SetHeaderIcon(icon.GetTiles(), icon.GetPalette(), 1);
                        left_panel->SetCellIcon(GetItemIndex(selection, 0), header.GetTiles(), header.GetPalette(), 1);
                        RucksackItem held = MakeRucksackItemFromHeldItem(held_item);
                        ClearHeldItem(held_item);
                        RucksackItem previous = rucksack->ExtractItemAt(GetItemIndex(selection, 0));
                        rucksack->GetItemAt(GetItemIndex(selection, 0)) = held;
                        SetHeldItemFromRucksack(held_item, previous);
                    } else {
                        left_panel->ClearHeaderIcon();
                        left_panel->SetCellIcon(GetItemIndex(selection, 0), header.GetTiles(), header.GetPalette(), 1);
                        RucksackItem held = MakeRucksackItemFromHeldItem(held_item);
                        ClearHeldItem(held_item);
                        rucksack->GetItemAt(GetItemIndex(selection, 0)) = held;
                    }
                    break;
                }
                case HeldItem::KIND_DOG:
                case HeldItem::KIND_CHICKEN:
                case HeldItem::KIND_BASKET:
                    result = false;
                    break;
                case HeldItem::KIND_ACTOR_GRAPHIC:
                    break;
                }
            }
        } else {
            u32 index = GetItemIndex(selection, page);
            FoodStack stack = *fridge->GetFoodStackAt(index);
            if (IsHeldItemEmpty(held_item)) {
                if (!stack.IsEmpty()) {
                    SetHeldFood(held_item, stack.GetFood());
                    fridge->GetFoodStackAt(index)->SubtractAmount(1);
                    left_panel->SetHeaderIcon(gCommonIndexedResourceArchive, stack.GetFood().GetIconId(), 1);
                    if (tilemap.value->page_index == page) {
                        if (fridge->GetFoodStackAt(index)->IsEmpty())
                            right_panel->ClearCellIcon(GetItemIndex(selection, 0));
                        else
                            right_panel->SetCellQuantity(GetItemIndex(selection, 0),
                                fridge->GetFoodStackAt(index)->GetAmount());
                    }
                }
            } else {
                switch (held_item->GetKind()) {
                case HeldItem::KIND_FOOD: {
                    Food held = GetHeldFood(held_item);
                    if (!stack.IsEmpty()) {
                        if (stack.GetAmount() > 1)
                            result = false;
                        else if (!IsHeldItemWrapped(held_item)) {
                            ClearHeldItem(held_item);
                            SetHeldFood(held_item, stack.GetFood());
                            *fridge->GetFoodStackAt(index) = FoodStack(held, 1);
                            left_panel->SetHeaderIcon(gCommonIndexedResourceArchive, stack.GetFood().GetIconId(), 1);
                            if (tilemap.value->page_index == page) {
                                right_panel->SetCellIcon(GetItemIndex(selection, 0),
                                    gCommonIndexedResourceArchive, held.GetIconId(), 1);
                            }
                        } else {
                            if (held.GetId() != stack.GetFood().GetId()) {
                                SetUiWindowTextAtSpeedWithVariables(&ui, gText_Fridge_WrappedGiftWarning, 0, nullptr);
                                phase = 1;
                            }
                            result = false;
                        }
                    } else {
                        if (!IsHeldItemWrapped(held_item)) {
                            ClearHeldItem(held_item);
                            *fridge->GetFoodStackAt(index) = FoodStack(held, 1);
                            left_panel->ClearHeaderIcon();
                            if (tilemap.value->page_index == page) {
                                right_panel->SetCellIcon(GetItemIndex(selection, 0),
                                    gCommonIndexedResourceArchive, held.GetIconId(), 1);
                            }
                        } else {
                            SetUiWindowTextAtSpeedWithVariables(&ui, gText_Fridge_WrappedGiftWarning, 0, nullptr);
                            phase = 1;
                            result = false;
                        }
                    }
                    break;
                }
                case HeldItem::KIND_ARTICLE:
                case HeldItem::KIND_DOG:
                case HeldItem::KIND_CHICKEN:
                case HeldItem::KIND_BASKET:
                    result = false;
                    break;
                case HeldItem::KIND_ACTOR_GRAPHIC:
                    break;
                }
            }
        }
    }
    return result;
}

bool RefrigeratorSceneCore::MoveItem(i32 source_selection, i32 destination_selection)
{
    i32 const LAST_BAG_SLOT = 8;
    bool success = true;

    // Slot zero is the held item. Storage slots follow the rucksack.
    // Compare item kinds as integers to retain the direct Thumb branches.
    if (destination_selection == 0) {
        success = ExchangeHeldItem(source_selection, GetMenuHighlightPage(sprite.value));
    } else if (source_selection == 0) {
        if (destination_selection <= LAST_BAG_SLOT) {
            ExchangeHeldItem(destination_selection, 0);
        } else if (IsHeldItemEmpty(held_item)) {
            ExchangeHeldItem(destination_selection, tilemap.value->page_index);
        } else if (static_cast<i32>(held_item->GetKind()) != HeldItem::KIND_FOOD) {
            success = false;
        } else {
            RucksackItem held = MakeRucksackItemFromHeldItem(held_item);
            Food food = held.GetFood();
            i32 destination = GetItemIndex(destination_selection, tilemap.value->page_index);
            FoodStack stack = *fridge->GetFoodStackAt(destination);

            if (stack.IsEmpty()) {
                if (!held.IsWrapped()) {
                    ClearHeldItem(held_item);
                    *fridge->GetFoodStackAt(destination) = FoodStack(held.GetFood(), 1);
                    left_panel->ClearHeaderIcon();
                    right_panel->SetCellIcon(GetItemIndex(destination_selection, 0),
                        gCommonIndexedResourceArchive, food.GetIconId(), 1);
                } else {
                    SetUiWindowTextAtSpeedWithVariables(&ui, gText_Fridge_WrappedGiftWarning, 0, nullptr);
                    phase = 1;
                    success = false;
                }
            } else {
                if (food.GetId() != stack.GetFood().GetId()) {
                    if (stack.GetAmount() == 1) {
                        success = ExchangeHeldItem(destination_selection, tilemap.value->page_index);
                    } else {
                        success = false;
                    }
                } else if (stack.GetAmount() == FoodStack::MAX_AMOUNT) {
                    success = false;
                } else if (!held.IsWrapped()) {
                    ClearHeldItem(held_item);
                    fridge->GetFoodStackAt(destination)->AddAmount(1);
                    left_panel->ClearHeaderIcon();
                    right_panel->SetCellQuantity(GetItemIndex(destination_selection, 0),
                        fridge->GetFoodStackAt(destination)->GetAmount());
                } else {
                    SetUiWindowTextAtSpeedWithVariables(&ui, gText_Fridge_WrappedGiftWarning, 0, nullptr);
                    phase = 1;
                    success = false;
                }
            }
        }
    } else if (source_selection <= LAST_BAG_SLOT) {
        if (destination_selection <= LAST_BAG_SLOT) {
            GameMenuItemIcon source_icon = *left_panel->GetCellIcon(GetItemIndex(source_selection, 0));
            GameMenuItemIcon destination_icon = *left_panel->GetCellIcon(GetItemIndex(destination_selection, 0));
            RucksackItem first = rucksack->GetItemAt(GetItemIndex(source_selection, 0));
            RucksackItem second = rucksack->GetItemAt(GetItemIndex(destination_selection, 0));

            if (!first.IsEmpty() || !second.IsEmpty()) {
                if (first.IsEmpty()) {
                    rucksack->GetItemAt(GetItemIndex(source_selection, 0)) = second;
                    rucksack->GetItemAt(GetItemIndex(destination_selection, 0)) = RucksackItem();
                    left_panel->SetCellIcon(GetItemIndex(source_selection, 0),
                        destination_icon.GetTiles(), destination_icon.GetPalette(), 1);
                    left_panel->ClearCellIcon(GetItemIndex(destination_selection, 0));
                } else if (second.IsEmpty()) {
                    rucksack->GetItemAt(GetItemIndex(source_selection, 0)) = RucksackItem();
                    rucksack->GetItemAt(GetItemIndex(destination_selection, 0)) = first;
                    left_panel->ClearCellIcon(GetItemIndex(source_selection, 0));
                    left_panel->SetCellIcon(GetItemIndex(destination_selection, 0),
                        source_icon.GetTiles(), source_icon.GetPalette(), 1);
                } else {
                    rucksack->GetItemAt(GetItemIndex(source_selection, 0)) = second;
                    rucksack->GetItemAt(GetItemIndex(destination_selection, 0)) = first;
                    left_panel->SetCellIcon(GetItemIndex(source_selection, 0),
                        destination_icon.GetTiles(), destination_icon.GetPalette(), 1);
                    left_panel->SetCellIcon(GetItemIndex(destination_selection, 0),
                        source_icon.GetTiles(), source_icon.GetPalette(), 1);
                }
            }
        } else {
            RucksackItem item = rucksack->GetItemAt(GetItemIndex(source_selection, 0));
            i32 destination = GetItemIndex(destination_selection, tilemap.value->page_index);
            FoodStack stack = *fridge->GetFoodStackAt(destination);

            if (item.IsEmpty()) {
                if (!stack.IsEmpty()) {
                    Food food = stack.GetFood();
                    rucksack->GetItemAt(GetItemIndex(source_selection, 0)) = RucksackItem(food);
                    fridge->GetFoodStackAt(destination)->SubtractAmount(1);
                    left_panel->SetCellIcon(GetItemIndex(source_selection, 0),
                        gCommonIndexedResourceArchive, food.GetIconId(), 1);
                    if (fridge->GetFoodStackAt(destination)->IsEmpty()) {
                        right_panel->ClearCellIcon(GetItemIndex(destination_selection, 0));
                    } else {
                        right_panel->SetCellQuantity(GetItemIndex(destination_selection, 0),
                            fridge->GetFoodStackAt(destination)->GetAmount());
                    }
                }
            } else if (stack.IsEmpty()) {
                if (static_cast<i32>(item.GetKind()) != RucksackItem::KIND_FOOD) {
                    success = false;
                } else if (item.IsWrapped()) {
                    SetUiWindowTextAtSpeedWithVariables(&ui, gText_Fridge_WrappedGiftWarning, 0, nullptr);
                    phase = 1;
                    success = false;
                } else {
                    Food food = item.GetFood();
                    *fridge->GetFoodStackAt(destination) = FoodStack(food, 1);
                    rucksack->GetItemAt(GetItemIndex(source_selection, 0)) = RucksackItem();
                    left_panel->ClearCellIcon(GetItemIndex(source_selection, 0));
                    right_panel->SetCellIcon(GetItemIndex(destination_selection, 0),
                        gCommonIndexedResourceArchive, food.GetIconId(), 1);
                }
            } else if (static_cast<i32>(item.GetKind()) != RucksackItem::KIND_FOOD) {
                success = false;
            } else {
                Food food = item.GetFood();
                Food stored_food = stack.GetFood();

                if (food.GetId() != stored_food.GetId() && stack.GetAmount() != 1) {
                    success = false;
                } else if (food.GetId() != stored_food.GetId() && stack.GetAmount() == 1) {
                    if (item.IsWrapped()) {
                        SetUiWindowTextAtSpeedWithVariables(&ui, gText_Fridge_WrappedGiftWarning, 0, nullptr);
                        phase = 1;
                        success = false;
                    } else {
                        *fridge->GetFoodStackAt(destination) = FoodStack(food, 1);
                        rucksack->GetItemAt(GetItemIndex(source_selection, 0)) = RucksackItem(stored_food);
                        left_panel->SetCellIcon(GetItemIndex(source_selection, 0),
                            gCommonIndexedResourceArchive, stored_food.GetIconId(), 1);
                        right_panel->SetCellIcon(GetItemIndex(destination_selection, 0),
                            gCommonIndexedResourceArchive, food.GetIconId(), 1);
                    }
                } else if (stack.GetAmount() == FoodStack::MAX_AMOUNT) {
                    success = false;
                } else if (item.IsWrapped()) {
                    SetUiWindowTextAtSpeedWithVariables(&ui, gText_Fridge_WrappedGiftWarning, 0, nullptr);
                    phase = 1;
                    success = false;
                } else {
                    fridge->GetFoodStackAt(destination)->AddAmount(1);
                    rucksack->GetItemAt(GetItemIndex(source_selection, 0)) = RucksackItem();
                    left_panel->ClearCellIcon(GetItemIndex(source_selection, 0));
                    right_panel->SetCellQuantity(GetItemIndex(destination_selection, 0),
                        fridge->GetFoodStackAt(destination)->GetAmount());
                }
            }
        }
    } else {
        // The cursor may have changed pages since the source was selected.
        i32 source = GetItemIndex(source_selection, GetMenuHighlightPage(sprite.value));

        if (destination_selection <= LAST_BAG_SLOT) {
            FoodStack stack = *fridge->GetFoodStackAt(source);
            RucksackItem item = rucksack->GetItemAt(GetItemIndex(destination_selection, 0));

            if (!stack.IsEmpty() || !item.IsEmpty()) {
                if (item.IsEmpty()) {
                    rucksack->GetItemAt(GetItemIndex(destination_selection, 0)) = RucksackItem(stack.GetFood());
                    fridge->GetFoodStackAt(source)->SubtractAmount(1);
                    left_panel->SetCellIcon(GetItemIndex(destination_selection, 0),
                        gCommonIndexedResourceArchive, stack.GetFood().GetIconId(), 1);
                    if (GetMenuHighlightPage(sprite.value) == tilemap.value->page_index) {
                        if (fridge->GetFoodStackAt(source)->IsEmpty()) {
                            right_panel->ClearCellIcon(GetItemIndex(source_selection, 0));
                        } else {
                            right_panel->SetCellQuantity(GetItemIndex(source_selection, 0),
                                fridge->GetFoodStackAt(source)->GetAmount());
                        }
                    }
                } else if (stack.IsEmpty()) {
                    if (static_cast<i32>(item.GetKind()) == RucksackItem::KIND_FOOD) {
                        if (item.IsWrapped()) {
                            SetUiWindowTextAtSpeedWithVariables(&ui,
                                gText_Fridge_WrappedGiftWarning, 0, nullptr);
                            phase = 1;
                            success = false;
                        } else {
                            rucksack->GetItemAt(GetItemIndex(destination_selection, 0)) = RucksackItem();
                            *fridge->GetFoodStackAt(source) = FoodStack(item.GetFood(), 1);
                            left_panel->ClearCellIcon(GetItemIndex(destination_selection, 0));
                            if (GetMenuHighlightPage(sprite.value) == tilemap.value->page_index) {
                                right_panel->SetCellIcon(GetItemIndex(source_selection, 0),
                                    gCommonIndexedResourceArchive, item.GetFood().GetIconId(), 1);
                            }
                        }
                    } else {
                        success = false;
                    }
                } else if (static_cast<i32>(item.GetKind()) != RucksackItem::KIND_FOOD) {
                    success = false;
                } else {
                    Food food = item.GetFood();
                    Food stored_food = stack.GetFood();

                    if (stored_food.GetId() != food.GetId() && stack.GetAmount() != 1) {
                        success = false;
                    } else if (stored_food.GetId() != food.GetId() && stack.GetAmount() == 1) {
                        if (item.IsWrapped()) {
                            SetUiWindowTextAtSpeedWithVariables(&ui,
                                gText_Fridge_WrappedGiftWarning, 0, nullptr);
                            phase = 1;
                            success = false;
                        } else {
                            *fridge->GetFoodStackAt(source) = FoodStack(food, 1);
                            rucksack->GetItemAt(GetItemIndex(destination_selection, 0)) =
                                RucksackItem(stored_food);
                            left_panel->SetCellIcon(GetItemIndex(destination_selection, 0),
                                gCommonIndexedResourceArchive, stored_food.GetIconId(), 1);
                            if (GetMenuHighlightPage(sprite.value) == tilemap.value->page_index) {
                                right_panel->SetCellIcon(GetItemIndex(source_selection, 0),
                                    gCommonIndexedResourceArchive, food.GetIconId(), 1);
                            }
                        }
                    }
                }
            }
        } else {
            i32 destination = GetItemIndex(destination_selection, tilemap.value->page_index);
            FoodStack source_stack = *fridge->GetFoodStackAt(source);
            FoodStack destination_stack = *fridge->GetFoodStackAt(destination);

            if (!source_stack.IsEmpty() || !destination_stack.IsEmpty()) {
                if (source_stack.IsEmpty()) {
                    *fridge->GetFoodStackAt(source) = destination_stack;
                    *fridge->GetFoodStackAt(destination) = FoodStack();
                    right_panel->ClearCellIcon(GetItemIndex(destination_selection, 0));
                    if (GetMenuHighlightPage(sprite.value) == tilemap.value->page_index) {
                        right_panel->SetCellIcon(GetItemIndex(source_selection, 0),
                            gCommonIndexedResourceArchive,
                            destination_stack.GetFood().GetIconId(), destination_stack.GetAmount());
                    }
                } else if (destination_stack.IsEmpty()) {
                    *fridge->GetFoodStackAt(source) = FoodStack();
                    *fridge->GetFoodStackAt(destination) = source_stack;
                    right_panel->SetCellIcon(GetItemIndex(destination_selection, 0),
                        gCommonIndexedResourceArchive,
                        source_stack.GetFood().GetIconId(), source_stack.GetAmount());
                    if (GetMenuHighlightPage(sprite.value) == tilemap.value->page_index) {
                        right_panel->ClearCellIcon(GetItemIndex(source_selection, 0));
                    }
                } else {
                    if (source_stack.GetFood().GetId() == destination_stack.GetFood().GetId()) {
                        u32 room = FoodStack::MAX_AMOUNT - destination_stack.GetAmount();

                        if (room >= source_stack.GetAmount()) {
                            *fridge->GetFoodStackAt(source) = FoodStack();
                            fridge->GetFoodStackAt(destination)->AddAmount(source_stack.GetAmount());
                            right_panel->SetCellQuantity(GetItemIndex(destination_selection, 0),
                                fridge->GetFoodStackAt(destination)->GetAmount());
                            if (GetMenuHighlightPage(sprite.value) == tilemap.value->page_index) {
                                right_panel->ClearCellIcon(GetItemIndex(source_selection, 0));
                            }
                        } else {
                            fridge->GetFoodStackAt(source)->SubtractAmount(
                                FoodStack::MAX_AMOUNT - destination_stack.GetAmount());
                            fridge->GetFoodStackAt(destination)->AddAmount(
                                FoodStack::MAX_AMOUNT - destination_stack.GetAmount());
                            right_panel->SetCellQuantity(GetItemIndex(destination_selection, 0),
                                fridge->GetFoodStackAt(destination)->GetAmount());
                            if (GetMenuHighlightPage(sprite.value) == tilemap.value->page_index) {
                                right_panel->SetCellQuantity(GetItemIndex(source_selection, 0),
                                    fridge->GetFoodStackAt(source)->GetAmount());
                            }
                        }
                    } else {
                        *fridge->GetFoodStackAt(source) = destination_stack;
                        *fridge->GetFoodStackAt(destination) = source_stack;
                        right_panel->SetCellIcon(GetItemIndex(destination_selection, 0),
                            gCommonIndexedResourceArchive,
                            source_stack.GetFood().GetIconId(), source_stack.GetAmount());
                        if (GetMenuHighlightPage(sprite.value) == tilemap.value->page_index) {
                            right_panel->SetCellIcon(GetItemIndex(source_selection, 0),
                                gCommonIndexedResourceArchive,
                                destination_stack.GetFood().GetIconId(), destination_stack.GetAmount());
                        }
                    }
                }
            }
        }
    }

    return success;
}

void RefrigeratorSceneCore::ConfirmWrappedItemMove(i32 source, i32 destination)
{
    if (source == 0) {
        Food item = GetHeldFood(held_item);
        u32 index = GetItemIndex(destination, tilemap.value->page_index);
        FoodStack stack = *fridge->GetFoodStackAt(index);
        if (!stack.IsEmpty()) {
            Food previous = stack.GetFood();
            if (item.GetId() == previous.GetId()) {
                fridge->GetFoodStackAt(index)->AddAmount(1);
                ClearHeldItem(held_item);
                left_panel->ClearHeaderIcon();
                right_panel->SetCellQuantity(GetItemIndex(destination, 0),
                    fridge->GetFoodStackAt(index)->GetAmount());
            } else {
                *fridge->GetFoodStackAt(index) = FoodStack(item, 1);
                ClearHeldItem(held_item);
                SetHeldFood(held_item, previous);

                left_panel->SetHeaderIcon(gCommonIndexedResourceArchive, previous.GetIconId(), 1);

                right_panel->SetCellIcon(GetItemIndex(destination, 0), gCommonIndexedResourceArchive, item.GetIconId(), 1);
            }
        } else {
            *fridge->GetFoodStackAt(index) = FoodStack(item, 1);
            ClearHeldItem(held_item);
            left_panel->ClearHeaderIcon();

            right_panel->SetCellIcon(GetItemIndex(destination, 0), gCommonIndexedResourceArchive, item.GetIconId(), 1);
        }
    } else if (source <= 8) {
        Food item = rucksack->GetItemAt(GetItemIndex(source, 0)).GetFood();
        u32 index = GetItemIndex(destination, tilemap.value->page_index);
        FoodStack stack = *fridge->GetFoodStackAt(index);
        if (!stack.IsEmpty()) {
            Food previous = stack.GetFood();
            if (item.GetId() == previous.GetId()) {
                fridge->GetFoodStackAt(index)->AddAmount(1);
                rucksack->GetItemAt(GetItemIndex(source, 0)) = RucksackItem();
                left_panel->ClearCellIcon(GetItemIndex(source, 0));
                right_panel->SetCellQuantity(GetItemIndex(destination, 0),
                    fridge->GetFoodStackAt(index)->GetAmount());
            } else {
                *fridge->GetFoodStackAt(index) = FoodStack(item, 1);
                rucksack->GetItemAt(GetItemIndex(source, 0)) = RucksackItem(previous);

                left_panel->SetCellIcon(GetItemIndex(source, 0), gCommonIndexedResourceArchive, previous.GetIconId(), 1);

                right_panel->SetCellIcon(GetItemIndex(destination, 0), gCommonIndexedResourceArchive, item.GetIconId(), 1);
            }
        } else {
            *fridge->GetFoodStackAt(index) = FoodStack(item, 1);
            rucksack->GetItemAt(GetItemIndex(source, 0)) = RucksackItem();
            left_panel->ClearCellIcon(GetItemIndex(source, 0));

            right_panel->SetCellIcon(GetItemIndex(destination, 0), gCommonIndexedResourceArchive, item.GetIconId(), 1);
        }
    } else {
        if (source == destination)
            destination = 0;
        u32 index = GetItemIndex(source, GetMenuHighlightPage(sprite.value));
        FoodStack stack = *fridge->GetFoodStackAt(index);
        if (destination == 0) {
            Food previous = GetHeldFood(held_item);
            if (!stack.IsEmpty()) {
                Food item = fridge->GetFoodStackAt(index)->GetFood();
                if (item.GetId() != previous.GetId()) {
                    ClearHeldItem(held_item);
                    SetHeldFood(held_item, item);
                    *fridge->GetFoodStackAt(index) = FoodStack(previous, 1);

                    left_panel->SetHeaderIcon(gCommonIndexedResourceArchive, item.GetIconId(), 1);
                    u32 visible_page = tilemap.value->page_index;
                    if (visible_page == GetMenuHighlightPage(sprite.value)) {

                        right_panel->SetCellIcon(GetItemIndex(source, 0), gCommonIndexedResourceArchive, previous.GetIconId(), 1);
                    }
                }
            } else {
                *fridge->GetFoodStackAt(index) = FoodStack(previous, 1);
                ClearHeldItem(held_item);
                left_panel->ClearHeaderIcon();
                u32 visible_page = tilemap.value->page_index;
                if (visible_page == GetMenuHighlightPage(sprite.value)) {

                    right_panel->SetCellIcon(GetItemIndex(source, 0), gCommonIndexedResourceArchive, previous.GetIconId(), 1);
                }
            }
        } else {
            Food previous = rucksack->GetItemAt(GetItemIndex(destination, 0)).GetFood();
            if (!stack.IsEmpty()) {
                Food item = fridge->GetFoodStackAt(index)->GetFood();
                if (item.GetId() != previous.GetId()) {
                    rucksack->GetItemAt(GetItemIndex(destination, 0)) = RucksackItem(item);
                    *fridge->GetFoodStackAt(index) = FoodStack(previous, 1);

                    left_panel->SetCellIcon(GetItemIndex(destination, 0), gCommonIndexedResourceArchive, item.GetIconId(), 1);
                    u32 visible_page = tilemap.value->page_index;
                    if (visible_page == GetMenuHighlightPage(sprite.value)) {

                        right_panel->SetCellIcon(GetItemIndex(source, 0), gCommonIndexedResourceArchive, previous.GetIconId(), 1);
                    }
                }
            } else {
                *fridge->GetFoodStackAt(index) = FoodStack(previous, 1);
                rucksack->GetItemAt(GetItemIndex(destination, 0)) = RucksackItem();
                left_panel->ClearCellIcon(GetItemIndex(destination, 0));
                u32 visible_page = tilemap.value->page_index;
                if (visible_page == GetMenuHighlightPage(sprite.value)) {

                    right_panel->SetCellIcon(GetItemIndex(source, 0), gCommonIndexedResourceArchive, previous.GetIconId(), 1);
                }
            }
        }
    }
    sprite.value->Hide();
}

void RefrigeratorSceneCore::BeginDiscard(i32 selection)
{
    if (selection == 0) {
        if (IsHeldItemEmpty(held_item))
            return;
        switch (held_item->GetKind()) {
        case HeldItem::KIND_FOOD:
            ShowUiTwoChoicePrompt(&ui, gItemDiscardConfirmTextRef,
                gText_Fridge_Yes, gText_Fridge_No, nullptr);
            phase = 3;
            break;
        case HeldItem::KIND_ARTICLE:
            if (!held_item->GetArticle().CanBeDiscarded()) {
                SetUiWindowTextAtSpeedWithVariables(&ui,
                    gItemDiscardCannotDiscardTextRef, 0, nullptr);
                phase = 4;
                music.Start(0xC7);
            } else {
                ShowUiTwoChoicePrompt(&ui, gItemDiscardConfirmTextRef,
                    gText_Fridge_Yes, gText_Fridge_No, nullptr);
                phase = 3;
            }
            break;
        default:
            SetUiWindowTextAtSpeedWithVariables(&ui,
                gItemDiscardCannotDiscardTextRef, 0, nullptr);
            phase = 4;
            music.Start(0xC7);
            break;
        }
    } else if (selection <= 8) {
        GameMenuItemIcon const & icon = *left_panel.value->GetCellIcon(GetItemIndex(selection, 0));
        if (IsMenuItemIconEmpty(&icon))
            return;
        RucksackItem item = rucksack->GetItemAt(GetItemIndex(selection, 0));
        if (item.GetKind() == RucksackItem::KIND_ARTICLE) {
            if (!item.GetArticle().CanBeDiscarded()) {
                SetUiWindowTextAtSpeedWithVariables(&ui,
                    gItemDiscardCannotDiscardTextRef, 0, nullptr);
                phase = 4;
                music.Start(0xC7);
            } else {
                ShowUiTwoChoicePrompt(&ui, gItemDiscardConfirmTextRef,
                    gText_Fridge_Yes, gText_Fridge_No, nullptr);
                phase = 3;
            }
        } else {
            ShowUiTwoChoicePrompt(&ui, gItemDiscardConfirmTextRef,
                gText_Fridge_Yes, gText_Fridge_No, nullptr);
            phase = 3;
        }
    } else {
        GameMenuItemIcon const & icon = *right_panel.value->GetCellIcon(GetItemIndex(selection, 0));
        if (IsMenuItemIconEmpty(&icon))
            return;
        ShowUiTwoChoicePrompt(&ui, gItemDiscardConfirmTextRef,
            gText_Fridge_Yes, gText_Fridge_No, nullptr);
        phase = 3;
    }
}

void RefrigeratorSceneCore::DiscardItem(i32 selection)
{
    if (selection == 0)
    {
        ClearHeldItem(held_item);
        left_panel.value->ClearHeaderIcon();
    }
    else if (selection <= 8)
    {
        RucksackItem item =
            rucksack->ExtractItemAt(GetItemIndex(selection, 0));
        left_panel.value->ClearCellIcon(GetItemIndex(selection, 0));
    }
    else
    {
        i32 index = GetItemIndex(selection, tilemap.value->page_index);
        FoodStack * slot = fridge->GetFoodStackAt(index);
        FoodStack empty;
        *slot = empty;
        right_panel.value->ClearCellIcon(GetItemIndex(selection, 0));
    }
}

void RefrigeratorSceneCore::Run()
{
    EnableHardwareForcedBlank(this);
    InitializeItemSelectionMenuDisplay(this);
    u32 count = rucksack->GetSize();
    left_panel = new GameMenuTilemapPanel(
        GetHardwareDmaQueue(&this->state),
        GetHardwareCommandList(&this->state),
        count, gText_Fridge_Items, true);
    left_panel.value->DrawFrame();
    DrawRucksackItems(count);
    right_panel = new GameMenuSpritePanel(
        GetHardwareDmaQueue(&this->state),
        GetHardwareCommandList(&this->state),
        8, gText_Fridge_Title, false);
    right_panel.value->DrawFrame();
    tilemap = new GameSceneMenuTilemapData(this);
    DrawFridgePage(tilemap.value->page_index);
    InitializeStorageMenuPageDisplay(tilemap.value);
    cursor = new GameSceneMenuCursorData(this, 1);
    sprite = new GameSceneMenuSpriteData(this);
    UpdateDescription(cursor.value->selection);
    HardwareDisplayRegisterValue display_value;
    GetHardwareDisplayState(&this->state)->SetBlendControl(display_value = BLDCNT_TGT1_ALL);
    HardwareBlendOwner blend(new HardwareBlendObject(GetHardwareDisplayState(&this->state)));
    blend.Begin(0x889, 1, 1);
    GetHardwareCommandList(&this->state)->Append(blend.object);
    bool finished = false;
    for (;;)
    {
        UpdateHardwareFrame(this);
        UpdateHardwareInput(&this->state);
        Update();
        if (blend.IsQueued())
            continue;
        if (finished)
            return;
        i32 previous = cursor.value->selection;
        switch (phase)
        {
        case 0:
            if (static_cast<u8>(GetHardwareRepeatedKeys(&this->state) & DPAD_UP))
            {
                if (cursor.value->selection > 9)
                {
                    if (cursor.value->selection <= 13)
                        ShowPreviousPage();
                }
                cursor.value->MoveUp();
                music.Start(0xCB);
            }
            else if (static_cast<u8>(GetHardwareRepeatedKeys(&this->state) & DPAD_DOWN))
            {
                if (cursor.value->selection > 13)
                    ShowNextPage();
                cursor.value->MoveDown();
                music.Start(0xCB);
            }
            else if (static_cast<u8>(GetHardwareRepeatedKeys(&this->state) & DPAD_RIGHT))
            {
                cursor.value->MoveRight();
                music.Start(0xCB);
            }
            else if (static_cast<u8>(GetHardwareRepeatedKeys(&this->state) & DPAD_LEFT))
            {
                cursor.value->MoveLeft();
                music.Start(0xCB);
            }
            else
            {
                bool switch_panel = false;
                if (HardwareKeySnapshot::ShoulderBits(GetHardwareRepeatedKeys(&this->state), R_BUTTON)
                    || HardwareKeySnapshot::ShoulderBits(GetHardwareRepeatedKeys(&this->state), L_BUTTON))
                    switch_panel = true;
                if (switch_panel)
                {
                    cursor.value->SwitchPanel();
                    music.Start(0xCB);
                }
                else if (static_cast<u8>(GetHardwarePressedKeys(&this->state) & A_BUTTON))
                {
                    if (!sprite.value->highlight_visible)
                    {
                        if (cursor.value->selection <= 8)
                            sprite.value->Show(cursor.value->selection, 0);
                        else
                            sprite.value->Show(cursor.value->selection, tilemap.value->page_index);
                    }
                    else
                    {
                        i32 selection = cursor.value->selection;
                        if (selection == static_cast<i32>(GetMenuHighlightSlot(sprite.value)))
                        {
                            if (static_cast<i32>(GetMenuHighlightSlot(sprite.value)) > 9)
                            {
                                u32 page = tilemap.value->page_index;
                                if (page != GetMenuHighlightPage(sprite.value))
                                {
                                    if (MoveItem(static_cast<i32>(GetMenuHighlightSlot(sprite.value)), cursor.value->selection))
                                    {
                                        UpdateDescription(cursor.value->selection);
                                        music.Start(0xC5);
                                        sprite.value->Hide();
                                    }
                                    else if (phase != 1)
                                        music.Start(0xC7);
                                    goto update_selection;
                                }
                            }
                            i32 source = static_cast<i32>(GetMenuHighlightSlot(sprite.value));
                            if (ExchangeHeldItem(source, GetMenuHighlightPage(sprite.value)))
                            {
                                UpdateDescription(cursor.value->selection);
                                music.Start(0xC5);
                                sprite.value->Hide();
                            }
                            else if (phase != 1)
                                music.Start(0xC7);
                        }
                        else if (MoveItem(static_cast<i32>(GetMenuHighlightSlot(sprite.value)), cursor.value->selection))
                        {
                            UpdateDescription(cursor.value->selection);
                            music.Start(0xC5);
                            sprite.value->Hide();
                        }
                        else if (phase != 1)
                            music.Start(0xC7);
                    }
                }
                else if (static_cast<u8>(GetHardwarePressedKeys(&this->state) & B_BUTTON))
                {
                    if (sprite.value->highlight_visible)
                        sprite.value->Hide();
                    else if (!blend.IsQueued())
                    {
                        finished = true;
                        blend.End(0x889, 1, 1);
                        GetHardwareCommandList(&this->state)->Append(blend.object);
                    }
                }
                else if (static_cast<u8>(GetHardwarePressedKeys(&this->state) & START_BUTTON))
                    BeginDiscard(cursor.value->selection);
            }
        update_selection:
            if (previous != cursor.value->selection)
                UpdateDescription(cursor.value->selection);
            break;
        case 1:
            if (ui_update_state == 3)
            {
                SetUiWindowChoices(&ui, gText_Fridge_Yes, gText_Fridge_No, nullptr, nullptr, nullptr, nullptr, nullptr);
                phase = 2;
            }
            break;
        case 2:
            if (ui_update_state == 3)
            {
                switch (ui.GetChoiceResult())
                {
                case 1:
                    ConfirmWrappedItemMove(static_cast<i32>(GetMenuHighlightSlot(sprite.value)), cursor.value->selection);
                    break;
                case 2:
                    sprite.value->Hide();
                    break;
                }
                UpdateDescription(cursor.value->selection);
                phase = 0;
            }
            break;
        case 3:
            if (ui_update_state == 3)
            {
                if (ui.GetChoiceResult() == 1)
                    DiscardItem(cursor.value->selection);
                UpdateDescription(cursor.value->selection);
                phase = 0;
            }
            break;
        case 4:
            if (ui_update_state == 3)
            {
                UpdateDescription(cursor.value->selection);
                phase = 0;
            }
            break;
        }
    }
}

RefrigeratorScene::RefrigeratorScene(SceneTransitionOwner next, GameStateSaveImage * image)
    : core(new RefrigeratorSceneCore(image)), continuation(next)
{
}

inline RefrigeratorSceneCoreOwner::~RefrigeratorSceneCoreOwner() { delete value; }

RefrigeratorScene::~RefrigeratorScene()
{
}

SceneTransitionOwner RefrigeratorScene::Run()
{
    core.value->Run();
    return continuation;
}

// The leading library literal is emitted through the existing <new> dependency.
#include FOMT_TEXT_INCLUDE(scene_refrigerator.cc)
