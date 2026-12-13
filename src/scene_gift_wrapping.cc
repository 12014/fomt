#include "config.h"
#include "hardware_blend_owner.hh"
#include "hardware_input.hh"
#include "game_state.hh"
#include "world_runtime.hh"
#include "money_account.hh"
#include "rucksack.hh"
#include "prelude.h"
#include "scene_gift_wrapping.hh"

GiftWrappingSceneCore::GiftWrappingSceneCore(GameStateSaveImage * image)
    : GameSceneMenuSelectionCore(image), item_description(),
      held_tool(&save->farmer.held_tool), held_item(&save->farmer.held_item),
      rucksack(&save->farmer.rucksack), phase(0)
{
}

GiftWrappingSceneCore::~GiftWrappingSceneCore()
{
}

void GiftWrappingSceneCore::DrawTools(u32 count)
{
    for (u32 index = 0; index < count; ++index)
    {
        ToolStack stack = rucksack->GetToolAt(index);
        if (!stack.IsEmpty())
        {
#if defined(REGION_EU) || defined(REGION_DE) || defined(BUGFIX)
            // Upgrade levels are stored by Farmer, not by the inventory slot.
            Tool base_tool = stack.GetTool();
            Tool tool = save->farmer.GetUpgradedTool(base_tool);
#elif defined(REGION_JP) || defined(REGION_US)
            Tool tool = stack.GetTool();
#endif
            u16 icon = tool.GetIconId();
            left_panel.value->SetCellIcon(index, gCommonIndexedResourceArchive, icon, stack.GetAmount());
        }
    }
    if (!held_tool->IsEmpty())
    {
#if defined(REGION_EU) || defined(REGION_DE) || defined(BUGFIX)
        Tool base_tool = held_tool->GetTool();
        Tool tool = save->farmer.GetUpgradedTool(base_tool);
#elif defined(REGION_JP) || defined(REGION_US)
        Tool tool = held_tool->GetTool();
#endif
        u16 icon = tool.GetIconId();
        left_panel.value->SetHeaderIcon(gCommonIndexedResourceArchive, icon, held_tool->GetAmount());
    }
}

void GiftWrappingSceneCore::DrawItems(u32 count)
{
    for (u32 index = 0; index < count; ++index)
    {
        RucksackItem item = rucksack->GetItemAt(index);
        if (!item.IsEmpty())
        {
            u16 icon = 0;
            switch (item.GetKind())
            {
            case RucksackItem::KIND_FOOD:
                icon = item.GetFood().GetIconId();
                break;
            case RucksackItem::KIND_ARTICLE:
                icon = item.GetArticle().GetIconId();
                break;
            }
            if (item.IsWrapped())
                icon = 0x160;
            right_panel.value->SetCellIcon(index, gCommonIndexedResourceArchive, icon, 1);
        }
    }
    if (!IsHeldItemEmpty(held_item))
    {
        switch (held_item->GetKind())
        {
        case HeldItem::KIND_FOOD:
        {
            u16 icon = GetHeldFood(held_item).GetIconId();
            if (MakeRucksackItemFromHeldItem(held_item).IsWrapped())
                icon = 0x160;
            right_panel.value->SetHeaderIcon(gCommonIndexedResourceArchive, icon, 1);
            break;
        }
        case HeldItem::KIND_ARTICLE:
        {
            u16 icon = held_item->GetArticle().GetIconId();
            if (MakeRucksackItemFromHeldItem(held_item).IsWrapped())
                icon = 0x160;
            right_panel.value->SetHeaderIcon(gCommonIndexedResourceArchive, icon, 1);
            break;
        }
        case HeldItem::KIND_DOG:
            if (save->dog.GetGrowthStage() == 0)
                right_panel.value->SetHeaderIcon(gActorIndexedResourceArchive, 0x3DA, 1);
            else
                right_panel.value->SetHeaderIcon(gActorIndexedResourceArchive, 0x374, 1);
            break;
        case HeldItem::KIND_CHICKEN:
        {
            int slot = GetHeldChickenSlot(held_item);
            Chicken * chicken = save->farm.coop.GetChicken(slot);
            if (chicken != nullptr)
            {
                if (chicken->GetGrowthStage() == 0)
                    right_panel.value->SetHeaderIcon(gActorIndexedResourceArchive, 0x73D, 1);
                else
                    right_panel.value->SetHeaderIcon(gActorIndexedResourceArchive, 0x734, 1);
            }
            break;
        }
        case HeldItem::KIND_BASKET:
            right_panel.value->SetHeaderIcon(gCommonIndexedResourceArchive, 0x35, 1);
            break;
        case HeldItem::KIND_ACTOR_GRAPHIC:
            break;
        }
    }
}

void GiftWrappingSceneCore::UpdateDescription(i32 selection)
{
    char const * text = nullptr;
    item_description[0] = '\0';
    switch (selection)
    {
    case 0:
        if (!held_tool->IsEmpty())
            text = FormatMenuToolDescription(this, item_description, held_tool->GetTool(), 1);
        break;
    case 9:
        if (!IsHeldItemEmpty(held_item))
            text = FormatMenuHeldItemDescription(this, item_description, held_item);
        break;
    default:
        if (selection <= 8)
        {
            if (!rucksack->GetToolAt(GetItemIndex(selection, 0)).IsEmpty())
                text = FormatMenuToolDescription(this, item_description,
                    rucksack->GetToolAt(GetItemIndex(selection, 0)).GetTool(), 0);
        }
        else
        {
            RucksackItem item = rucksack->GetItemAt(GetItemIndex(selection, 0));
            if (!item.IsEmpty())
                text = FormatMenuRucksackItemDescription(this, item_description, item);
        }
        break;
    }
    if (text != nullptr)
        SetUiWindowTextAtSpeedWithVariables(&ui, text, 0, nullptr);
    else
        SetUiWindowTextAtSpeedWithVariables(&ui, gText_GiftWrap_EmptyDescription, 0, nullptr);
}

void GiftWrappingSceneCore::BeginWrap(i32 selection)
{
    if (selection == 0)
    {
        if (held_tool->IsEmpty())
            music.Start(0xC7);
        else
        {
            SetUiWindowTextAtSpeedWithVariables(&ui, gText_GiftWrap_CannotWrap, 0, nullptr);
            ui.ShowPortrait(0x43);
            phase = 2;
            music.Start(0xC7);
        }
    }
    else if (selection <= 8)
    {
        ToolStack tool = rucksack->GetToolAt(GetItemIndex(selection, 0));
        if (tool.IsEmpty())
            music.Start(0xC7);
        else
        {
            SetUiWindowTextAtSpeedWithVariables(&ui, gText_GiftWrap_CannotWrap, 0, nullptr);
            ui.ShowPortrait(0x43);
            phase = 2;
            music.Start(0xC7);
        }
    }
    else if (selection == 9)
    {
        if (IsHeldItemEmpty(held_item))
        {
            music.Start(0xC7);
            return;
        }
        switch (held_item->GetKind())
        {
        case HeldItem::KIND_FOOD:
            if (IsHeldItemWrapped(held_item))
            {
                SetUiWindowTextAtSpeedWithVariables(&ui, gText_GiftWrap_CannotWrap, 0, nullptr);
                ui.ShowPortrait(0x43);
                phase = 2;
                music.Start(0xC7);
            }
            else
            {
                SetUiWindowPromptChoices(&ui, gText_GiftWrap_Confirm, gText_GiftWrap_Yes, gText_GiftWrap_No, nullptr, nullptr, nullptr);
                ui.ShowPortrait(0x43);
                phase = 1;
            }
            break;
        case HeldItem::KIND_ARTICLE:
            if (IsHeldItemWrapped(held_item))
            {
                SetUiWindowTextAtSpeedWithVariables(&ui, gText_GiftWrap_CannotWrap, 0, nullptr);
                ui.ShowPortrait(0x43);
                phase = 2;
                music.Start(0xC7);
            }
            else if (!held_item->GetArticle().CanBeDiscarded())
            {
                SetUiWindowTextAtSpeedWithVariables(&ui, gText_GiftWrap_CannotWrap, 0, nullptr);
                ui.ShowPortrait(0x43);
                phase = 2;
                music.Start(0xC7);
            }
            else
            {
                SetUiWindowPromptChoices(&ui, gText_GiftWrap_Confirm, gText_GiftWrap_Yes, gText_GiftWrap_No, nullptr, nullptr, nullptr);
                ui.ShowPortrait(0x43);
                phase = 1;
            }
            break;
        case HeldItem::KIND_DOG:
            SetUiWindowTextAtSpeedWithVariables(&ui, gText_GiftWrap_DogWarning, 0, nullptr);
            ui.ShowPortrait(0x45);
            phase = 2;
            music.Start(0xC7);
            break;
        default:
            SetUiWindowTextAtSpeedWithVariables(&ui, gText_GiftWrap_CannotWrap, 0, nullptr);
            ui.ShowPortrait(0x43);
            phase = 2;
            music.Start(0xC7);
            break;
        }
    }
    else
    {
        RucksackItem item = rucksack->GetItemAt(GetItemIndex(selection, 0));
        if (item.IsEmpty())
            music.Start(0xC7);
        else if (item.IsWrapped())
        {
            SetUiWindowTextAtSpeedWithVariables(&ui, gText_GiftWrap_CannotWrap, 0, nullptr);
            ui.ShowPortrait(0x43);
            phase = 2;
            music.Start(0xC7);
        }
        else if (item.GetKind() == RucksackItem::KIND_FOOD)
        {
            SetUiWindowPromptChoices(&ui, gText_GiftWrap_Confirm, gText_GiftWrap_Yes, gText_GiftWrap_No, nullptr, nullptr, nullptr);
            ui.ShowPortrait(0x43);
            phase = 1;
        }
        else if (!item.GetArticle().CanBeDiscarded())
        {
            SetUiWindowTextAtSpeedWithVariables(&ui, gText_GiftWrap_CannotWrap, 0, nullptr);
            ui.ShowPortrait(0x43);
            phase = 2;
            music.Start(0xC7);
        }
        else
        {
            SetUiWindowPromptChoices(&ui, gText_GiftWrap_Confirm, gText_GiftWrap_Yes, gText_GiftWrap_No, nullptr, nullptr, nullptr);
            ui.ShowPortrait(0x43);
            phase = 1;
        }
    }
}

void GiftWrappingSceneCore::WrapItem(i32 selection)
{
    if (selection == 9)
    {
        TryWrapHeldItem(held_item);
        right_panel.value->SetHeaderIcon(gCommonIndexedResourceArchive, 0x160, 1);
    }
    else
    {
        rucksack->GetItemAt(GetItemIndex(selection, 0)).TryWrap();
        GameMenuSpritePanel * panel = right_panel.value;
        panel->SetCellIcon(GetItemIndex(selection, 0), gCommonIndexedResourceArchive, 0x160, 1);
    }
    SubtractMoneyFromAccount(&save->money_account, 100);
    save->npcs.AddUnk00_6(1);
}

void GiftWrappingSceneCore::Run()
{
    EnableHardwareForcedBlank(this);
    InitializeItemSelectionMenuDisplay(this);
    u32 count = rucksack->GetSize();
    left_panel = new GameMenuTilemapPanel(
            GetHardwareDmaQueue(&this->state),
            GetHardwareCommandList(&this->state), count, gText_GiftWrap_Tools, true);
    left_panel.value->DrawFrame();
    DrawTools(count);
    right_panel = new GameMenuSpritePanel(
            GetHardwareDmaQueue(&this->state),
            GetHardwareCommandList(&this->state), count, gText_GiftWrap_Items, true);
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
    bool leave = false;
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
                    BeginWrap(cursor.value->selection);
                else if (static_cast<u8>(GetHardwarePressedKeys(&this->state) & B_BUTTON))
                {
                    SetUiWindowTextAtSpeedWithVariables(&ui, gText_GiftWrap_Recommendation, 0, nullptr);
                    ui.ShowPortrait(0x43);
                    leave = true;
                    phase = 2;
                }
            }
            if (previous != cursor.value->selection)
                UpdateDescription(cursor.value->selection);
            break;
        case 1:
            if (ui_update_state == 3)
            {
                switch (ui.GetChoiceResult())
                {
                case 1:
                    SetUiWindowTextAtSpeedWithVariables(&ui, gText_GiftWrap_Complete, 0, nullptr);
                    ui.ShowPortrait(0x43);
                    WrapItem(cursor.value->selection);
                    leave = true;
                    phase = 2;
                    break;
                case 2:
                    SetUiWindowTextAtSpeedWithVariables(&ui, gText_GiftWrap_SelectItem, 0, nullptr);
                    ui.ShowPortrait(0x43);
                    phase = 2;
                    break;
                }
            }
            break;
        case 2:
            if (ui_update_state == 3)
            {
                HideUiWindowPortrait(&ui);
                if (leave)
                {
                    if (!blend.IsQueued())
                    {
                        finished = true;
                        blend.object->blend.End(0x889, 1, 1);
                        GetHardwareCommandList(&this->state)->Append(blend.object);
                    }
                    phase = 0;
                }
                else
                    UpdateDescription(cursor.value->selection);
                phase = 0;
            }
            break;
        }
    }
}


GiftWrappingScene::GiftWrappingScene(SceneTransitionOwner next, GameStateSaveImage * image)
    : core(new GiftWrappingSceneCore(image)), continuation(next)
{
}

inline GiftWrappingSceneCoreOwner::~GiftWrappingSceneCoreOwner() { delete value; }

GiftWrappingScene::~GiftWrappingScene()
{
}

SceneTransitionOwner GiftWrappingScene::Run()
{
    core.value->Run();
    return continuation;
}

// The leading library literal is emitted through the existing <new> dependency.
#include FOMT_TEXT_INCLUDE(scene_gift_wrapping.cc)
