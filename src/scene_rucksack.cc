#include "game_menu_item_icon_ops.hh"
#include "rucksack.hh"
#include "prelude.h"
#include "game_scene.hh"
#include "game_state.hh"
#include "scene_rucksack.hh"
#include "game_menu.hh"
#include "held_item.hh"
#include "ui_state.hh"
#include "game_menu_panels.hh"
#include "hardware_blend_owner.hh"
#include "hardware_input.hh"

extern "C" u32 GetMenuHighlightSlot(GameSceneMenuSpriteData const *);

void * operator new(unsigned long);
void operator delete(void *);

RucksackMenuCore::RucksackMenuCore(GameStateSaveImage * image)
    : GameSceneMenuSelectionCore(image)
{
    held_tool = &save->farmer.held_tool;
    held_item = &save->farmer.held_item;
    rucksack = &save->farmer.rucksack;
    phase = 0;
}

RucksackMenuCore::~RucksackMenuCore() {}

bool RucksackMenuCore::ExchangeHeldSlot(i32 selection)
{
    bool success = true;
    if (selection != 9 && selection != 0) {
        if (selection <= 8) {
            if (held_tool->IsEmpty()) {
                GameMenuItemIcon icon = *left_panel->GetCellIcon(GetItemIndex(selection, 0));
                if (!IsMenuItemIconEmpty(&icon)) {
                    left_panel->SetHeaderIcon(icon.GetTiles(), icon.GetPalette(), GetMenuItemIconQuantity(&icon));
                    left_panel->ClearCellIcon(GetItemIndex(selection, 0));
                    ToolStack selected = rucksack->ExtractToolAt(GetItemIndex(selection, 0));
                    *held_tool = selected;
                }
            } else {
                GameMenuItemIcon held_icon = *left_panel.value->GetHeaderIcon();
                GameMenuItemIcon slot_icon = *left_panel->GetCellIcon(GetItemIndex(selection, 0));
                ToolStack previous = *held_tool;
                if (IsCursedTool(previous.GetTool())) {
                    SetUiWindowTextAtSpeedWithVariables(&ui, gItemDiscardCursedTextRef, 0, nullptr);
                    phase = 2;
                    success = false;
                } else if (!IsMenuItemIconEmpty(&slot_icon)) {
                    ToolStack selected = rucksack->GetToolAt(GetItemIndex(selection, 0));
                    if (previous.GetTool().GetId() == selected.GetTool().GetId()) {
                        u32 remaining = ToolStack::MAX_AMOUNT - previous.GetAmount();
                        if (remaining >= selected.GetAmount()) {
                            held_tool->AddAmount(selected.GetAmount());
                            rucksack->ExtractToolAt(GetItemIndex(selection, 0));
                            left_panel->SetHeaderQuantity(held_tool->GetAmount());
                            left_panel->ClearCellIcon(GetItemIndex(selection, 0));
                        } else {
                            held_tool->AddAmount(remaining);
                            rucksack->GetToolAt(GetItemIndex(selection, 0)).SubtractAmount(remaining);
                            left_panel->SetHeaderQuantity(held_tool->GetAmount());
                            left_panel->SetCellQuantity(GetItemIndex(selection, 0), rucksack->GetToolAt(GetItemIndex(selection, 0)).GetAmount());
                        }
                    } else {
                        left_panel->SetHeaderIcon(slot_icon.GetTiles(), slot_icon.GetPalette(), GetMenuItemIconQuantity(&slot_icon));
                        left_panel->SetCellIcon(GetItemIndex(selection, 0), held_icon.GetTiles(), held_icon.GetPalette(), GetMenuItemIconQuantity(&held_icon));
                        *held_tool = rucksack->ExtractToolAt(GetItemIndex(selection, 0));
                        rucksack->GetToolAt(GetItemIndex(selection, 0)) = previous;
                    }
                } else {
                    left_panel->ClearHeaderIcon();
                    left_panel->SetCellIcon(GetItemIndex(selection, 0), held_icon.GetTiles(), held_icon.GetPalette(), GetMenuItemIconQuantity(&held_icon));
                    rucksack->GetToolAt(GetItemIndex(selection, 0)) = *held_tool;
                    *held_tool = ToolStack();
                }
            }
        } else {
            if (IsHeldItemEmpty(held_item)) {
                GameMenuItemIcon icon = *right_panel->GetCellIcon(GetItemIndex(selection, 0));
                if (!IsMenuItemIconEmpty(&icon)) {
                    right_panel->SetHeaderIcon(icon.GetTiles(), icon.GetPalette(), 1);
                    right_panel->ClearCellIcon(GetItemIndex(selection, 0));
                    RucksackItem selected = rucksack->ExtractItemAt(GetItemIndex(selection, 0));
                    SetHeldItemFromRucksack(held_item, selected);
                }
            } else {
                switch (held_item->GetKind()) {
                case HeldItem::KIND_FOOD:
                case HeldItem::KIND_ARTICLE:
                {
                    GameMenuItemIcon icon = *right_panel->GetCellIcon(GetItemIndex(selection, 0));
                    GameMenuItemIcon held_icon = *right_panel.value->GetHeaderIcon();
                    if (!IsMenuItemIconEmpty(&icon)) {
                        right_panel->SetHeaderIcon(icon.GetTiles(), icon.GetPalette(), 1);
                        right_panel->SetCellIcon(GetItemIndex(selection, 0), held_icon.GetTiles(), held_icon.GetPalette(), 1);
                        RucksackItem previous = MakeRucksackItemFromHeldItem(held_item);
                        ClearHeldItem(held_item);
                        RucksackItem selected = rucksack->ExtractItemAt(GetItemIndex(selection, 0));
                        rucksack->GetItemAt(GetItemIndex(selection, 0)) = previous;
                        SetHeldItemFromRucksack(held_item, selected);
                    } else {
                        right_panel->ClearHeaderIcon();
                        right_panel->SetCellIcon(GetItemIndex(selection, 0), held_icon.GetTiles(), held_icon.GetPalette(), 1);
                        RucksackItem previous = MakeRucksackItemFromHeldItem(held_item);
                        ClearHeldItem(held_item);
                        rucksack->GetItemAt(GetItemIndex(selection, 0)) = previous;
                    }
                    break;
                }
                case HeldItem::KIND_DOG:
                case HeldItem::KIND_CHICKEN:
                case HeldItem::KIND_BASKET:
                    success = false;
                    break;
                case HeldItem::KIND_ACTOR_GRAPHIC:
                    break;
                }
            }
        }
    }
    return success;
}

bool RucksackMenuCore::MoveSlot(i32 source, i32 destination)
{
    bool success = true;
    if (destination == 0 || destination == 9) {
        success = ExchangeHeldSlot(source);
    } else if (source == 0) {
        if (held_tool->IsEmpty()) {
            GameMenuItemIcon icon = *left_panel->GetCellIcon(GetItemIndex(destination, 0));
            if (!IsMenuItemIconEmpty(&icon)) {
                left_panel->SetHeaderIcon(icon.GetTiles(), icon.GetPalette(), GetMenuItemIconQuantity(&icon));
                left_panel->ClearCellIcon(GetItemIndex(destination, 0));
                ToolStack taken = rucksack->ExtractToolAt(GetItemIndex(destination, 0));
                *held_tool = taken;
            }
        } else {
            GameMenuItemIcon header = *left_panel.value->GetHeaderIcon();
            GameMenuItemIcon icon = *left_panel->GetCellIcon(GetItemIndex(destination, 0));
            ToolStack held = *held_tool;
            if (IsCursedTool(held.GetTool())) {
                SetUiWindowTextAtSpeedWithVariables(&ui, gItemDiscardCursedTextRef, 0, nullptr);
                phase = 2;
                success = false;
            } else if (!IsMenuItemIconEmpty(&icon)) {
                ToolStack target = rucksack->GetToolAt(GetItemIndex(destination, 0));
                if (held.GetTool().GetId() == target.GetTool().GetId()) {
                    u32 space = ToolStack::MAX_AMOUNT - target.GetAmount();
                    if (space >= held.GetAmount()) {
                        rucksack->GetToolAt(GetItemIndex(destination, 0)).AddAmount(held.GetAmount());
                        *held_tool = ToolStack();
                        left_panel->SetCellQuantity(GetItemIndex(destination, 0),
                            rucksack->GetToolAt(GetItemIndex(destination, 0)).GetAmount());
                        left_panel->ClearHeaderIcon();
                    } else {
                        rucksack->GetToolAt(GetItemIndex(destination, 0)).AddAmount(space);
                        held_tool->SubtractAmount(space);
                        left_panel->SetHeaderQuantity(held_tool->GetAmount());
                        left_panel->SetCellQuantity(GetItemIndex(destination, 0),
                            rucksack->GetToolAt(GetItemIndex(destination, 0)).GetAmount());
                    }
                } else {
                    left_panel->SetHeaderIcon(icon.GetTiles(), icon.GetPalette(), GetMenuItemIconQuantity(&icon));
                    left_panel->SetCellIcon(GetItemIndex(destination, 0), header.GetTiles(),
                        header.GetPalette(), GetMenuItemIconQuantity(&header));
                    *held_tool = rucksack->ExtractToolAt(GetItemIndex(destination, 0));
                    rucksack->GetToolAt(GetItemIndex(destination, 0)) = held;
                }
            } else {
                left_panel->ClearHeaderIcon();
                left_panel->SetCellIcon(GetItemIndex(destination, 0), header.GetTiles(),
                    header.GetPalette(), GetMenuItemIconQuantity(&header));
                rucksack->GetToolAt(GetItemIndex(destination, 0)) = *held_tool;
                *held_tool = ToolStack();
            }
        }
    } else if (source == 9) {
        success = ExchangeHeldSlot(destination);
    } else if (source <= 8) {
        ToolStack item = rucksack->GetToolAt(GetItemIndex(source, 0));
        ToolStack target = rucksack->GetToolAt(GetItemIndex(destination, 0));
        GameMenuItemIcon source_icon = *left_panel->GetCellIcon(GetItemIndex(source, 0));
        GameMenuItemIcon target_icon = *left_panel->GetCellIcon(GetItemIndex(destination, 0));
        if (item.IsEmpty() && target.IsEmpty()) {
        } else if (item.IsEmpty()) {
            rucksack->GetToolAt(GetItemIndex(source, 0)) = target;
            rucksack->ExtractToolAt(GetItemIndex(destination, 0));
            left_panel->ClearCellIcon(GetItemIndex(destination, 0));
            left_panel->SetCellIcon(GetItemIndex(source, 0), target_icon.GetTiles(),
                target_icon.GetPalette(), GetMenuItemIconQuantity(&target_icon));
        } else if (target.IsEmpty()) {
            rucksack->GetToolAt(GetItemIndex(destination, 0)) = item;
            rucksack->ExtractToolAt(GetItemIndex(source, 0));
            left_panel->ClearCellIcon(GetItemIndex(source, 0));
            left_panel->SetCellIcon(GetItemIndex(destination, 0), source_icon.GetTiles(),
                source_icon.GetPalette(), GetMenuItemIconQuantity(&source_icon));
        } else if (item.GetTool().GetId() == target.GetTool().GetId()) {
            u32 space = ToolStack::MAX_AMOUNT - target.GetAmount();
            if (space > item.GetAmount()) {
                rucksack->GetToolAt(GetItemIndex(destination, 0)).AddAmount(item.GetAmount());
                rucksack->GetToolAt(GetItemIndex(source, 0)) = ToolStack();
                left_panel->SetCellQuantity(GetItemIndex(destination, 0),
                    rucksack->GetToolAt(GetItemIndex(destination, 0)).GetAmount());
                left_panel->ClearCellIcon(GetItemIndex(source, 0));
            } else {
                rucksack->GetToolAt(GetItemIndex(destination, 0)).AddAmount(space);
                rucksack->GetToolAt(GetItemIndex(source, 0)).SubtractAmount(space);
                left_panel->SetCellQuantity(GetItemIndex(source, 0),
                    rucksack->GetToolAt(GetItemIndex(source, 0)).GetAmount());
                left_panel->SetCellQuantity(GetItemIndex(destination, 0),
                    rucksack->GetToolAt(GetItemIndex(destination, 0)).GetAmount());
            }
        } else {
            rucksack->GetToolAt(GetItemIndex(source, 0)) = target;
            rucksack->GetToolAt(GetItemIndex(destination, 0)) = item;
            left_panel->SetCellIcon(GetItemIndex(source, 0), target_icon.GetTiles(),
                target_icon.GetPalette(), GetMenuItemIconQuantity(&target_icon));
            left_panel->SetCellIcon(GetItemIndex(destination, 0), source_icon.GetTiles(),
                source_icon.GetPalette(), GetMenuItemIconQuantity(&source_icon));
        }
    } else if (source == 9) {
        // The original rechecks the item header at the column boundary.
        success = ExchangeHeldSlot(destination);
    } else {
        GameMenuItemIcon source_icon = *right_panel->GetCellIcon(GetItemIndex(source, 0));
        GameMenuItemIcon target_icon = *right_panel->GetCellIcon(GetItemIndex(destination, 0));
        RucksackItem item = rucksack->GetItemAt(GetItemIndex(source, 0));
        RucksackItem target = rucksack->GetItemAt(GetItemIndex(destination, 0));
        if (item.IsEmpty() && target.IsEmpty()) {
        } else if (item.IsEmpty()) {
            rucksack->GetItemAt(GetItemIndex(source, 0)) = target;
            rucksack->GetItemAt(GetItemIndex(destination, 0)) = RucksackItem();
            right_panel->SetCellIcon(GetItemIndex(source, 0), target_icon.GetTiles(), target_icon.GetPalette(), 1);
            right_panel->ClearCellIcon(GetItemIndex(destination, 0));
        } else if (target.IsEmpty()) {
            rucksack->GetItemAt(GetItemIndex(source, 0)) = RucksackItem();
            rucksack->GetItemAt(GetItemIndex(destination, 0)) = item;
            right_panel->ClearCellIcon(GetItemIndex(source, 0));
            right_panel->SetCellIcon(GetItemIndex(destination, 0), source_icon.GetTiles(), source_icon.GetPalette(), 1);
        } else {
            rucksack->GetItemAt(GetItemIndex(source, 0)) = target;
            rucksack->GetItemAt(GetItemIndex(destination, 0)) = item;
            right_panel->SetCellIcon(GetItemIndex(source, 0), target_icon.GetTiles(), target_icon.GetPalette(), 1);
            right_panel->SetCellIcon(GetItemIndex(destination, 0), source_icon.GetTiles(), source_icon.GetPalette(), 1);
        }
    }
    return success;
}

void RucksackMenuCore::BeginDiscard(i32 selection)
{
    if (selection <= 8) {
        GameMenuItemIcon const * icon;
        if (selection == 0)
            icon = left_panel.value->GetHeaderIcon();
        else
            icon = left_panel.value->GetCellIcon(GetItemIndex(selection, 0));
        if (!IsMenuItemIconEmpty(icon)) {
            SetUiWindowTextAtSpeedWithVariables(&ui,
                gItemDiscardCannotDiscardTextRef, 0, nullptr);
            phase = 2;
            music.Start(0xC7);
        }
    } else if (selection == 9) {
        if (IsHeldItemEmpty(held_item))
            return;
        switch (held_item->GetKind()) {
        case HeldItem::KIND_FOOD:
            ShowUiTwoChoicePrompt(&ui, gItemDiscardConfirmTextRef,
                gText_HomeStorage_ConfirmationYes, gText_HomeStorage_ConfirmationNo, nullptr);
            phase = 1;
            break;
        case HeldItem::KIND_ARTICLE:
            if (!held_item->GetArticle().CanBeDiscarded()) {
                SetUiWindowTextAtSpeedWithVariables(&ui,
                    gItemDiscardCannotDiscardTextRef, 0, nullptr);
                phase = 2;
                music.Start(0xC7);
            } else {
                ShowUiTwoChoicePrompt(&ui, gItemDiscardConfirmTextRef,
                    gText_HomeStorage_ConfirmationYes, gText_HomeStorage_ConfirmationNo, nullptr);
                phase = 1;
            }
            break;
        default:
            SetUiWindowTextAtSpeedWithVariables(&ui,
                gItemDiscardCannotDiscardTextRef, 0, nullptr);
            phase = 2;
            music.Start(0xC7);
            break;
        }
    } else {
        GameMenuItemIcon const & icon = *right_panel.value->GetCellIcon(GetItemIndex(selection, 0));
        if (IsMenuItemIconEmpty(&icon))
            return;
        RucksackItem item = rucksack->GetItemAt(GetItemIndex(selection, 0));
        if (item.GetKind() == RucksackItem::KIND_ARTICLE) {
            if (!item.GetArticle().CanBeDiscarded()) {
                SetUiWindowTextAtSpeedWithVariables(&ui,
                    gItemDiscardCannotDiscardTextRef, 0, nullptr);
                phase = 2;
                music.Start(0xC7);
            } else {
                ShowUiTwoChoicePrompt(&ui, gItemDiscardConfirmTextRef,
                    gText_HomeStorage_ConfirmationYes, gText_HomeStorage_ConfirmationNo, nullptr);
                phase = 1;
            }
        } else {
            ShowUiTwoChoicePrompt(&ui, gItemDiscardConfirmTextRef,
                gText_HomeStorage_ConfirmationYes, gText_HomeStorage_ConfirmationNo, nullptr);
            phase = 1;
        }
    }
}



void RucksackMenuCore::DiscardItem(i32 selection)
{
    if (selection == 9)
    {
        if (this->held_item->GetKind() == 1)
        {
            Article article = this->held_item->GetArticle();

            if (article.GetId() == ITEM_ARTICLE_BALL)
                this->save->farmer.ClearDogBallOwnership();
        }

        ClearHeldItem(this->held_item);
        this->right_panel.value->ClearHeaderIcon();
    }
    else
    {
        RucksackItem item =
            this->rucksack->ExtractItemAt(this->GetItemIndex(selection, 0));

        if (item.GetKind() == 1)
        {
            Article article = item.GetArticle();

            if (article.GetId() == ITEM_ARTICLE_BALL)
                this->save->farmer.ClearDogBallOwnership();
        }

        this->right_panel.value->ClearCellIcon(
            this->GetItemIndex(selection, 0));
    }
}

void RucksackMenuCore::DrawTools(u32 count)
{
    u8 const * const archive = gCommonIndexedResourceArchive;
    u16 icon;
    u32 slot = 0;
    if (count != 0) {
        do {
            ToolStack stack = rucksack->GetToolAt(slot);
            if (!stack.IsEmpty()) {
                Tool tool = stack.GetTool();
                icon = save->farmer.GetUpgradedTool(tool).GetIconId();
                left_panel->SetCellIcon(slot, archive, icon, stack.GetAmount());
            }
        } while (++slot < count);
    }
    if (!held_tool->IsEmpty()) {
        Tool tool = held_tool->GetTool();
        icon = save->farmer.GetUpgradedTool(tool).GetIconId();
        left_panel->SetHeaderIcon(archive, icon, held_tool->GetAmount());
    }
}

void RucksackMenuCore::DrawItems(u32 count)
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
            right_panel.value->SetCellIcon(slot, gCommonIndexedResourceArchive, icon, 1);
        }
    }
    if (IsHeldItemEmpty(held_item))
        return;
    switch (held_item->GetKind()) {
    case HeldItem::KIND_FOOD: {
        u16 icon = GetHeldFood(held_item).GetIconId();
        if (MakeRucksackItemFromHeldItem(held_item).IsWrapped())
            icon = GAME_MENU_ICON_WRAPPED_ITEM;
        right_panel.value->SetHeaderIcon(gCommonIndexedResourceArchive, icon, 1);
        break;
    }
    case HeldItem::KIND_ARTICLE: {
        u16 icon = held_item->GetArticle().GetIconId();
        if (MakeRucksackItemFromHeldItem(held_item).IsWrapped())
            icon = GAME_MENU_ICON_WRAPPED_ITEM;
        right_panel.value->SetHeaderIcon(gCommonIndexedResourceArchive, icon, 1);
        break;
    }
    case HeldItem::KIND_DOG:
        if (save->dog.GetGrowthStage() == Dog::STAGE_0)
            right_panel.value->SetHeaderIcon(gActorIndexedResourceArchive, ANIMATION_ID_0986, 1);
        else
            right_panel.value->SetHeaderIcon(gActorIndexedResourceArchive, ANIMATION_ID_0884, 1);
        break;
    case HeldItem::KIND_CHICKEN: {
        u32 slot = GetHeldChickenSlot(held_item);
        Chicken * chicken = save->farm.coop.GetChicken(slot);
        if (chicken) {
            if (chicken->GetGrowthStage() == Chicken::STAGE_0)
                right_panel.value->SetHeaderIcon(gActorIndexedResourceArchive, ANIMATION_ID_1853, 1);
            else
                right_panel.value->SetHeaderIcon(gActorIndexedResourceArchive, ANIMATION_CHICKEN_HELD, 1);
        }
        break;
    }
    case HeldItem::KIND_BASKET:
        right_panel.value->SetHeaderIcon(gCommonIndexedResourceArchive, GAME_MENU_ICON_BASKET, 1);
        break;
    case HeldItem::KIND_ACTOR_GRAPHIC:
        break;
    }
}


void RucksackMenuCore::UpdateDescription(i32 selection)
{
    char const * text = nullptr;
    item_description[0] = '\0';
    switch (selection) {
    case 0:
        if (!held_tool->IsEmpty())
            text = FormatMenuToolDescription(this, item_description, held_tool->GetTool(), 1);
        break;
    case 9:
        if (!IsHeldItemEmpty(held_item))
            text = FormatMenuHeldItemDescription(this, item_description, held_item);
        break;
    default:
        if (selection <= 8) {
            if (!rucksack->GetToolAt(GetItemIndex(selection, 0)).IsEmpty())
                text = FormatMenuToolDescription(this, item_description,
                    rucksack->GetToolAt(GetItemIndex(selection, 0)).GetTool(), 0);
        } else {
            RucksackItem item = rucksack->GetItemAt(GetItemIndex(selection, 0));
            if (!item.IsEmpty())
                text = FormatMenuRucksackItemDescription(this, item_description, item);
        }
        break;
    }
    if (text)
        SetUiWindowTextAtSpeedWithVariables(&ui, text, 0, nullptr);
    else
        SetUiWindowTextAtSpeedWithVariables(&ui,
            gText_HomeStorage_EmptyDescription, 0, nullptr);
}

void RucksackMenuCore::Run()
{
    EnableHardwareForcedBlank(this);
    InitializeItemSelectionMenuDisplay(this);
    u32 count = rucksack->GetSize();
    left_panel = new GameMenuTilemapPanel(
        GetHardwareDmaQueue(&this->state),
        GetHardwareCommandList(&this->state),
        count, gText_HomeStorage_CategoryTools, true);
    left_panel.value->DrawFrame();
    DrawTools(count);
    right_panel = new GameMenuSpritePanel(
        GetHardwareDmaQueue(&this->state),
        GetHardwareCommandList(&this->state),
        count, gText_HomeStorage_CategoryItems, true);
    right_panel.value->DrawFrame();
    DrawItems(count);
    cursor = new GameSceneMenuCursorData(this, 1);
    sprite = new GameSceneMenuSpriteData(this);
    UpdateDescription(cursor.value->selection);
    HardwareDisplayRegisterValue display_value;
    GetHardwareDisplayState(&this->state)->SetBlendControl(display_value = BLDCNT_TGT1_ALL);
    HardwareBlendOwner blend(new HardwareBlendObject(GetHardwareDisplayState(&this->state)));
    blend.object->blend.Begin(0x889, 1, 1);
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
        switch (static_cast<i32>(phase))
        {
        case 0:
            if (static_cast<u8>(GetHardwareRepeatedKeys(&this->state) & DPAD_UP))
            {
                cursor.value->MoveUp();
                music.Start(0xCB);
            }
            else if (static_cast<u8>(GetHardwareRepeatedKeys(&this->state) & DPAD_DOWN))
            {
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
                        sprite.value->Show(cursor.value->selection, 0);
                    else
                    {
                        i32 selection = cursor.value->selection;
                        if (selection == static_cast<i32>(GetMenuHighlightSlot(sprite.value)))
                        {
                            if (ExchangeHeldSlot(cursor.value->selection))
                            {
                                UpdateDescription(cursor.value->selection);
                                music.Start(0xC5);
                                sprite.value->Hide();
                            }
                            else
                                music.Start(0xC7);
                        }
                        else if ((cursor.value->selection <= 8 && static_cast<i32>(GetMenuHighlightSlot(sprite.value)) > 8)
                            || (cursor.value->selection > 8 && static_cast<i32>(GetMenuHighlightSlot(sprite.value)) <= 8))
                            music.Start(0xC7);
                        else
                        {
                            if (MoveSlot(static_cast<i32>(GetMenuHighlightSlot(sprite.value)), cursor.value->selection))
                            {
                                music.Start(0xC5);
                                UpdateDescription(cursor.value->selection);
                                sprite.value->Hide();
                            }
                            else
                                music.Start(0xC7);
                        }
                    }
                }
                else if (static_cast<u8>(GetHardwarePressedKeys(&this->state) & B_BUTTON))
                {
                    if (sprite.value->highlight_visible)
                        sprite.value->Hide();
                    else if (!blend.IsQueued())
                    {
                        finished = true;
                        blend.object->blend.End(0x889, 1, 1);
                        GetHardwareCommandList(&this->state)->Append(blend.object);
                    }
                }
                else if (static_cast<u8>(GetHardwarePressedKeys(&this->state) & START_BUTTON))
                    BeginDiscard(cursor.value->selection);
            }
            if (previous != cursor.value->selection)
                UpdateDescription(cursor.value->selection);
            break;
        case 1:
            if (ui_update_state == 3)
            {
                if (ui.GetChoiceResult() == 1)
                    DiscardItem(cursor.value->selection);
                UpdateDescription(cursor.value->selection);
                phase = 0;
            }
            break;
        case 2:
            if (ui_update_state == 3)
            {
                UpdateDescription(previous);
                phase = 0;
            }
            break;
        }
    }
}



RucksackMenuScene::RucksackMenuScene(SceneTransitionOwner next, GameStateSaveImage * image)
    : core(new RucksackMenuCore(image)), continuation(next) {}

inline RucksackMenuCoreOwner::~RucksackMenuCoreOwner() { delete value; }

RucksackMenuScene::~RucksackMenuScene() {}

SceneTransitionOwner RucksackMenuScene::Run()
{
    core.value->Run();
    return continuation;
}

// Preserve independent runtime literals until their original emission is recovered.
#include FOMT_TEXT_INCLUDE(scene_rucksack.cc)
