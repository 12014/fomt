#include "hardware_blend_owner.hh"
#include "decimal_text.hh"
#include "scene_menu_transitions.hh"
#include "rucksack.hh"
#include "prelude.h"
#include "scene_blacksmith_upgrade.hh"
#include "game_state.hh"
#include "game_menu_panels.hh"

BlacksmithShopResultSceneCore::BlacksmithShopResultSceneCore(
    SceneTransitionOwner next, GameStateSaveImage * image, u8 purchased)
    : GameSceneMenuSelectionCore(image)
    , held_tool(&save->farmer.held_tool)
    , held_item(&save->farmer.held_item)
    , rucksack(&save->farmer.rucksack)
    , phase(0)
    , continuation(next)
    , has_purchased(purchased)
{
}

BlacksmithShopResultSceneCore::~BlacksmithShopResultSceneCore()
{
}

void BlacksmithShopResultSceneCore::DrawTools(u32 count)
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
                u32 quantity = stack.GetAmount();
                left_panel->SetCellIcon(slot, archive, icon, quantity);
            }
        } while (++slot < count);
    }
    if (!held_tool->IsEmpty()) {
        Tool tool = held_tool->GetTool();
        icon = save->farmer.GetUpgradedTool(tool).GetIconId();
        GameMenuTilemapPanel * panel = left_panel.value;
        panel->SetHeaderIcon(archive, icon, held_tool->GetAmount());
    }
}

void BlacksmithShopResultSceneCore::DrawItems(u32 count)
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
            SetSpriteMenuCellIconFromArchive(right_panel.value, slot, gCommonIndexedResourceArchive, icon, 1);
        }
    }
    if (IsHeldItemEmpty(held_item))
        return;
    switch (held_item->GetKind()) {
    case HeldItem::KIND_FOOD: {
        u16 icon = GetHeldFood(held_item).GetIconId();
        if (MakeRucksackItemFromHeldItem(held_item).IsWrapped())
            icon = GAME_MENU_ICON_WRAPPED_ITEM;
        SetSpriteMenuHeaderIconFromArchive(right_panel.value, gCommonIndexedResourceArchive, icon, 1);
        break;
    }
    case HeldItem::KIND_ARTICLE: {
        u16 icon = held_item->GetArticle().GetIconId();
        if (MakeRucksackItemFromHeldItem(held_item).IsWrapped())
            icon = GAME_MENU_ICON_WRAPPED_ITEM;
        SetSpriteMenuHeaderIconFromArchive(right_panel.value, gCommonIndexedResourceArchive, icon, 1);
        break;
    }
    case HeldItem::KIND_DOG:
        if (save->dog.GetGrowthStage() == Dog::STAGE_0)
            SetSpriteMenuHeaderIconFromArchive(right_panel.value, gActorIndexedResourceArchive, ANIMATION_ID_0986, 1);
        else
            SetSpriteMenuHeaderIconFromArchive(right_panel.value, gActorIndexedResourceArchive, ANIMATION_ID_0884, 1);
        break;
    case HeldItem::KIND_CHICKEN: {
        u32 slot = GetHeldChickenSlot(held_item);
        Chicken * chicken = save->farm.coop.GetChicken(slot);
        if (chicken) {
            if (chicken->GetGrowthStage() == Chicken::STAGE_0)
                SetSpriteMenuHeaderIconFromArchive(right_panel.value, gActorIndexedResourceArchive, ANIMATION_ID_1853, 1);
            else
                SetSpriteMenuHeaderIconFromArchive(right_panel.value, gActorIndexedResourceArchive, ANIMATION_CHICKEN_HELD, 1);
        }
        break;
    }
    case HeldItem::KIND_BASKET:
        SetSpriteMenuHeaderIconFromArchive(right_panel.value, gCommonIndexedResourceArchive, GAME_MENU_ICON_BASKET, 1);
        break;
    case HeldItem::KIND_ACTOR_GRAPHIC:
        break;
    }
}


void BlacksmithShopResultSceneCore::UpdateDescription(i32 selection)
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
            gText_BlacksmithUpgrade_EmptyDescription, 0, nullptr);
}

bool BlacksmithShopResultSceneCore::IsCursedTool(Tool tool) const
{
    if (tool.GetId() > 0x2F)
        return false;
    if ((tool.GetId() & 7) != 5)
        return false;
    return true;
}

bool BlacksmithShopResultSceneCore::IsUpgradeOre(Article ore) const
{
    if (ore.GetId() == 0x12)
        return true;
    if (ore.GetId() == 0x13)
        return true;
    if (ore.GetId() == 0x14)
        return true;
    if (ore.GetId() == 0x15)
        return true;
    if (ore.GetId() != 0x1C)
        return false;
    return true;
}

u32 BlacksmithShopResultSceneCore::CompareUpgradeLevel(u32 tool_id, u32 ore_id) const
{
    u32 current_level = tool_id & 7;
    u32 target_level = 0;
    u32 result = 0;
    switch (ore_id) {
    case ITEM_ARTICLE_COPPER:
        target_level = 1;
        break;
    case ITEM_ARTICLE_SILVER:
        target_level = 2;
        break;
    case ITEM_ARTICLE_GOLD:
        target_level = 3;
        break;
    case ITEM_ARTICLE_MYSTRILE:
        target_level = 4;
        break;
    case ITEM_ARTICLE_MYTHIC_STONE:
        target_level = 7;
        break;
    }
    if (current_level == target_level)
        result = 1;
    else if (current_level > target_level)
        result = 2;
    else if (current_level < target_level)
        result = 3;
    return result;
}

u32 BlacksmithShopResultSceneCore::GetUpgradeWorkDays(u32 tool_id, u32 ore_id) const
{
    u32 current_level = tool_id & 7;
    u32 target_level = 0;
    u32 result = 0;
    switch (ore_id) {
    case ITEM_ARTICLE_COPPER:
        target_level = 1;
        break;
    case ITEM_ARTICLE_SILVER:
        target_level = 2;
        break;
    case ITEM_ARTICLE_GOLD:
        target_level = 3;
        break;
    case ITEM_ARTICLE_MYSTRILE:
        target_level = 4;
        break;
    case ITEM_ARTICLE_MYTHIC_STONE:
        target_level = 7;
        break;
    }
    if (current_level == target_level) {
        result = 0;
    } else if (current_level > target_level) {
        result = 1;
    } else if (current_level < target_level) {
        result = target_level - current_level;
        if (current_level == 6 && target_level == 7)
            result = 2;
    }
    return result;
}

extern "C" u32 GetMenuHighlightSlot(GameSceneMenuSpriteData const *);

SceneTransitionOwner BlacksmithShopResultSceneCore::Run()
{
    EnableHardwareForcedBlank(this);
    InitializeItemSelectionMenuDisplay(this);
    u32 count = rucksack->GetSize();
    left_panel = new GameMenuTilemapPanel(
        GetHardwareDmaQueue(&state),
        GetHardwareCommandList(&state),
        count, gText_BlacksmithUpgrade_Tools, true);
    left_panel.value->DrawFrame();
    DrawTools(count);
    right_panel = new GameMenuSpritePanel(
        GetHardwareDmaQueue(&state),
        GetHardwareCommandList(&state),
        count, gText_BlacksmithUpgrade_Items, true);
    right_panel.value->DrawFrame();
    DrawItems(count);
    cursor = new GameSceneMenuCursorData(this, 1);
    sprite = new GameSceneMenuSpriteData(this);
    ore_sprite = new GameSceneMenuSpriteData(this);
    UpdateDescription(cursor.value->selection);

    HardwareDisplayRegisterValue display_value;
    GetHardwareDisplayState(&state)->SetBlendControl(display_value = BLDCNT_TGT1_ALL);
    HardwareBlendOwner blend(new HardwareBlendObject(GetHardwareDisplayState(&state)));
    blend.Begin(0x889, 1, 1);
    GetHardwareCommandList(&state)->Append(blend.object);
    enum Phase {
        SELECT_ITEMS,
        CHECK_EXPERIENCE,
        DISPLAY_WORK_ORDER,
        DISPLAY_CONFIRMATION,
        WAIT_FOR_ANSWER,
        CLOSE_MESSAGE,
        LEAVE_WITH_ORDER,
        LEAVE_WITHOUT_ORDER
    };

    i32 price = 0;
    u32 days = 0;
    u32 tool_id = ITEM_TOOL_NONE;
    u32 ore_id = ITEM_ARTICLE_NONE;
    bool confirm_downgrade = false;
    bool used_base_tool = false;
    bool finished = false;
    for (;;) {
        UpdateHardwareFrame(this);
        UpdateHardwareInput(&state);
        Update();
        if (blend.IsQueued())
            continue;
        if (finished) {
            SceneTransitionOwner result(new BlacksmithShopTransition(continuation, save,
                has_purchased));
            return result;
        }
        i32 previous = cursor.value->selection;
        if (sprite.value != nullptr)
            UpdateMenuSpriteRendering(ore_sprite.value);

        switch (phase) {
        case SELECT_ITEMS: {
            if (static_cast<u8>(GetHardwareRepeatedKeys(&state) & DPAD_UP)) {
                cursor.value->MoveUp();
                music.Start(0xCB);
            } else if (static_cast<u8>(GetHardwareRepeatedKeys(&state) & DPAD_DOWN)) {
                cursor.value->MoveDown();
                music.Start(0xCB);
            } else if (static_cast<u8>(GetHardwareRepeatedKeys(&state) & DPAD_RIGHT)) {
                cursor.value->MoveRight();
                music.Start(0xCB);
            } else if (static_cast<u8>(GetHardwareRepeatedKeys(&state) & DPAD_LEFT)) {
                cursor.value->MoveLeft();
                music.Start(0xCB);
            } else {
                bool switch_panel = false;
                if (HardwareKeySnapshot::ShoulderBits(GetHardwareRepeatedKeys(&state), R_BUTTON)
                        || HardwareKeySnapshot::ShoulderBits(GetHardwareRepeatedKeys(&state), L_BUTTON))
                    switch_panel = true;
                if (switch_panel) {
                    cursor.value->SwitchPanel();
                    music.Start(0xCB);
                } else if (static_cast<u8>(GetHardwarePressedKeys(&state) & A_BUTTON)) {
                    if (!sprite.value->highlight_visible) {
                        i32 selection = cursor.value->selection;
                        if (selection > 8) {
                            bool empty = true;
                            if (selection == 9)
                                empty = IsHeldItemEmpty(held_item) != 0;
                            else if (!rucksack->GetItemAt(GetItemIndex(selection, 0)).IsEmpty())
                                empty = false;
                            if (!empty) {
                                SetUiWindowText(&ui, gText_BlacksmithUpgrade_SelectTool);
                                ui.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                                music.Start(0xC7);
                                phase = CLOSE_MESSAGE;
                            }
                        } else if (selection == 0) {
                            if (!held_tool->IsEmpty()) {
                                if (held_tool->GetTool().GetId() <= ITEM_TOOL_FISHING_ROD_MYTHIC) {
                                    if (IsCursedTool(held_tool->GetTool())) {
                                        SetUiWindowText(&ui, gText_BlacksmithUpgrade_CursedTool);
                                        ui.ShowPortrait(TALK_PORTRAIT_SAIBARA_ANGRY);
                                        music.Start(0xC7);
                                        phase = CLOSE_MESSAGE;
                                    } else {
                                        sprite.value->Show(cursor.value->selection, 0);
                                        if ((held_tool->GetTool().GetId() & 7) == 0) {
                                            tool_id = save->farmer.GetUpgradedTool(
                                                held_tool->GetTool()).GetId();
                                            used_base_tool = true;
                                        } else {
                                            tool_id = held_tool->GetTool().GetId();
                                        }
                                        SetUiWindowText(&ui, gText_BlacksmithUpgrade_SelectOre);
                                        ui.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                                        music.Start(0xC5);
                                        phase = CLOSE_MESSAGE;
                                    }
                                } else {
                                    SetUiWindowText(&ui, gText_BlacksmithUpgrade_CannotUpgradeTool);
                                    ui.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                                    music.Start(0xC7);
                                    phase = CLOSE_MESSAGE;
                                }
                            }
                        } else if (!rucksack->GetToolAt(GetItemIndex(selection, 0)).IsEmpty()) {
                            i32 slot = cursor.value->selection;
                            Tool tool = rucksack->GetToolAt(GetItemIndex(slot, 0)).GetTool();
                            if (tool.GetId() <= ITEM_TOOL_FISHING_ROD_MYTHIC) {
                                if (IsCursedTool(rucksack->GetToolAt(GetItemIndex(slot, 0)).GetTool())) {
                                    SetUiWindowText(&ui, gText_BlacksmithUpgrade_CursedTool);
                                    ui.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                                    music.Start(0xC7);
                                    phase = CLOSE_MESSAGE;
                                } else {
                                    sprite.value->Show(cursor.value->selection, 0);
                                    if ((rucksack->GetToolAt(GetItemIndex(slot, 0)).GetTool().GetId() & 7) == 0) {
                                        tool_id = save->farmer.GetUpgradedTool(
                                            rucksack->GetToolAt(GetItemIndex(slot, 0)).GetTool()).GetId();
                                        used_base_tool = true;
                                    } else {
                                        tool_id = rucksack->GetToolAt(GetItemIndex(slot, 0)).GetTool().GetId();
                                    }
                                    SetUiWindowText(&ui, gText_BlacksmithUpgrade_SelectOre);
                                    ui.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                                    music.Start(0xC5);
                                    phase = CLOSE_MESSAGE;
                                }
                            } else {
                                SetUiWindowText(&ui, gText_BlacksmithUpgrade_CannotUpgradeTool);
                                ui.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                                music.Start(0xC7);
                                phase = CLOSE_MESSAGE;
                            }
                        }
                    } else {
                        i32 const current_selection = cursor.value->selection;
                        if (current_selection != static_cast<i32>(GetMenuHighlightSlot(sprite.value))) {
                            i32 selection = cursor.value->selection;
                            if (selection <= 8) {
                                bool occupied = false;
                                if (selection == 0) {
                                    if (!held_tool->IsEmpty())
                                        occupied = true;
                                } else if (!rucksack->GetToolAt(GetItemIndex(selection, 0)).IsEmpty()) {
                                    occupied = true;
                                }
                                if (occupied) {
                                    SetUiWindowText(&ui, gText_BlacksmithUpgrade_InvalidUpgradeOre);
                                    ui.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                                    music.Start(0xC7);
                                    phase = CLOSE_MESSAGE;
                                }
                            } else if (selection == 9) {
                                if (!IsHeldItemEmpty(held_item)) {
                                    if (held_item->GetKind() == HeldItem::KIND_ARTICLE
                                        && IsUpgradeOre(held_item->GetArticle())) {
                                        ore_sprite.value->Hide();
                                        ore_sprite.value->Show(cursor.value->selection, 0);
                                        ore_id = held_item->GetArticle().GetId();
                                        music.Start(0xC5);
                                        phase = CHECK_EXPERIENCE;
                                    } else {
                                        SetUiWindowText(&ui, gText_BlacksmithUpgrade_InvalidUpgradeOre);
                                        ui.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                                        music.Start(0xC7);
                                        phase = CLOSE_MESSAGE;
                                    }
                                }
                            } else if (!rucksack->GetItemAt(GetItemIndex(selection, 0)).IsEmpty()) {
                                i32 slot = cursor.value->selection;
                                if (rucksack->GetItemAt(GetItemIndex(slot, 0)).GetKind()
                                        == RucksackItem::KIND_ARTICLE
                                    && IsUpgradeOre(rucksack->GetItemAt(GetItemIndex(slot, 0)).GetArticle())) {
                                    ore_sprite.value->Hide();
                                    ore_sprite.value->Show(cursor.value->selection, 0);
                                    ore_id = rucksack->GetItemAt(
                                        GetItemIndex(GetMenuHighlightSlot(ore_sprite.value), 0))
                                        .GetArticle().GetId();
                                    music.Start(0xC5);
                                    phase = CHECK_EXPERIENCE;
                                } else {
                                    SetUiWindowText(&ui, gText_BlacksmithUpgrade_InvalidUpgradeOre);
                                    ui.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                                    music.Start(0xC7);
                                    phase = CLOSE_MESSAGE;
                                }
                            }
                        }
                    }
                } else if (static_cast<u8>(GetHardwarePressedKeys(&state) & B_BUTTON)) {
                    if (ore_sprite.value->highlight_visible) {
                        ore_sprite.value->Hide();
                    } else if (sprite.value->highlight_visible) {
                        sprite.value->Hide();
                        used_base_tool = false;
                    } else {
                        ui.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                        SetUiWindowText(&ui, gText_BlacksmithUpgrade_CannotChangeMind);
                        phase = LEAVE_WITHOUT_ORDER;
                    }
                }
            }
            if (previous != cursor.value->selection)
                UpdateDescription(cursor.value->selection);
            break;
        }
        case CHECK_EXPERIENCE: {
            u32 needed = 0;
            i32 experience_slot = 1;
            switch (tool_id >> 3) {
            case ITEM_TOOL_SICKLE_IRON >> 3:
                experience_slot = 1;
                break;
            case ITEM_TOOL_HOE_IRON >> 3:
                experience_slot = 0;
                break;
            case ITEM_TOOL_AXE_IRON >> 3:
                experience_slot = 2;
                break;
            case ITEM_TOOL_HAMMER_IRON >> 3:
                experience_slot = 3;
                break;
            case ITEM_TOOL_WATERING_CAN_IRON >> 3:
                experience_slot = 4;
                break;
            case ITEM_TOOL_FISHING_ROD_IRON >> 3:
                experience_slot = 5;
                break;
            }
            switch (ore_id) {
            case ITEM_ARTICLE_COPPER:
                needed = 6000;
                break;
            case ITEM_ARTICLE_SILVER:
                needed = 18000;
                break;
            case ITEM_ARTICLE_GOLD:
                needed = 36000;
                break;
            case ITEM_ARTICLE_MYSTRILE:
            case ITEM_ARTICLE_MYTHIC_STONE:
                needed = 65535;
                break;
            }
            if (needed > GetToolUpgradeExperience(GetMutableFarmerToolLevel(save->farmer, experience_slot))) {
                SetUiWindowText(&ui, gText_BlacksmithUpgrade_InsufficientExperience);
                ui.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                ore_sprite.value->Hide();
                phase = CLOSE_MESSAGE;
            } else {
                switch (CompareUpgradeLevel(tool_id, ore_id)) {
                case 1:
                    SetUiWindowText(&ui, gText_BlacksmithUpgrade_AlreadyUpgradedWithOre);
                    ui.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                    ore_sprite.value->Hide();
                    phase = CLOSE_MESSAGE;
                    break;
                case 2:
                    SetUiWindowText(&ui, gText_BlacksmithUpgrade_DowngradeConfirmation);
                    ui.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                    confirm_downgrade = true;
                    phase = DISPLAY_CONFIRMATION;
                    break;
                case 3:
                    phase = DISPLAY_WORK_ORDER;
                    break;
                }
            }
            break;
        }
        case DISPLAY_WORK_ORDER: {
            switch (ore_id) {
            case ITEM_ARTICLE_COPPER:
                price = 1000;
                break;
            case ITEM_ARTICLE_SILVER:
                price = 2000;
                break;
            case ITEM_ARTICLE_GOLD:
                price = 3000;
                break;
            case ITEM_ARTICLE_MYSTRILE:
                price = 5000;
                break;
            case ITEM_ARTICLE_MYTHIC_STONE:
                price = 50000;
                break;
            }

            char number[20];
            char * start = &work_order_description[0];
            u8 terminator = 0;
            *start = terminator;
            work_order_description += gText_BlacksmithUpgrade_WorkOrderPrefix;
#if defined(REGION_JP)
            FormatFullWidthDecimal(price, number, 0);
            (work_order_description += number) += gText_BlacksmithUpgrade_WorkOrderGoldSuffix;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
            FormatSignedDecimal(price, number, 0);
            ((work_order_description += number) += gText_BlacksmithUpgrade_WorkOrderGoldSuffix)
                += gText_BlacksmithUpgrade_WorkOrderDaysPrefix;
#endif
            days = GetUpgradeWorkDays(tool_id, ore_id);
#if defined(REGION_JP)
            FormatFullWidthDecimal(days, number, 0);
            (work_order_description += number) += gText_BlacksmithUpgrade_WorkOrderDaysSuffix;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
            FormatSignedDecimal(days, number, 0);
            ((work_order_description += number) += gText_BlacksmithUpgrade_WorkOrderDaysSuffix)
                += gText_BlacksmithUpgrade_WorkOrderDaysSuffix_2;
#endif
            u32 const balance = save->money_account.GetBalance();
            // Materialize the comparison before choosing the warning page.
            bool insufficient = false;
            if (balance < static_cast<u32>(price))
                insufficient = true;
            if (insufficient) {
                FixedStr<159> & warning =
                    (work_order_description += gText_BlacksmithUpgrade_InsufficientGoldPageBreak);
                char const * text = gText_BlacksmithUpgrade_InsufficientGold;
                char const * length_source = text;
                // Keep the strlen argument in a low register and preserve the source for memcpy.
                asm("" : "+l"(length_source));
                warning.AppendClipped(text, length_source);
                ore_sprite.value->Hide();
                phase = CLOSE_MESSAGE;
            } else {
                phase = DISPLAY_CONFIRMATION;
            }
            SetUiWindowText(&ui, work_order_description);
            ui.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
            break;
        }
        case DISPLAY_CONFIRMATION:
            if (ui_update_state == 3) {
                HideUiWindowPortrait(&ui);
                SetUiWindowChoices(&ui, gText_BlacksmithUpgrade_ResultYes,
                    gText_BlacksmithUpgrade_ResultNo, nullptr, nullptr, nullptr, nullptr, nullptr);
                phase = WAIT_FOR_ANSWER;
            }
            break;
        case WAIT_FOR_ANSWER:
            if (ui_update_state == 3) {
                switch (ui.GetChoiceResult()) {
                case 1:
                    if (confirm_downgrade) {
                        confirm_downgrade = false;
                        phase = DISPLAY_WORK_ORDER;
                    } else {
                        if (GetMenuHighlightSlot(sprite.value) == 0)
                            held_tool->SubtractAmount(1);
                        else
                            rucksack->GetToolAt(GetItemIndex(GetMenuHighlightSlot(sprite.value), 0))
                                .SubtractAmount(1);
                        if (used_base_tool)
                            tool_id = (tool_id >> 3) * 8;
                        // Fetch the fade object before loading the step on the order path.
                        HardwareBlendObject * fade = blend.object;
                        i16 step = 0x889;
                        fade->blend.End(step, 1, 1);
                        GetHardwareCommandList(&state)->Append(blend.object);
                        phase = LEAVE_WITH_ORDER;
                    }
                    break;
                case 2:
                    SetUiWindowText(&ui, gText_BlacksmithUpgrade_CannotChangeMind);
                    ui.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                    ore_sprite.value->Hide();
                    phase = CLOSE_MESSAGE;
                    break;
                }
            }
            break;
        case CLOSE_MESSAGE:
            if (ui_update_state == 3) {
                HideUiWindowPortrait(&ui);
                UpdateDescription(cursor.value->selection);
                phase = SELECT_ITEMS;
            }
            break;
        case LEAVE_WITH_ORDER: {
            if (!blend.IsQueued()) {
                SceneTransitionOwner result(new BlacksmithShopTransition(continuation, save,
                    has_purchased, tool_id, ore_id, price, days));
                return result;
            }
            // Fall through while the blend is still queued.
        }
        case LEAVE_WITHOUT_ORDER:
            if (ui_update_state == 3 && !blend.IsQueued()) {
                finished = true;
                i16 step = 0x889;
                blend.End(step, 1, 1);
                GetHardwareCommandList(&state)->Append(blend.object);
            }
            break;
        }
    }
}

BlacksmithShopResultScene::BlacksmithShopResultScene(SceneTransitionOwner next,
    GameStateSaveImage * image, u8 has_purchased)
    : core(new BlacksmithShopResultSceneCore(next, image, has_purchased)),
      continuation(next)
{
}

inline BlacksmithShopResultSceneCoreOwner::~BlacksmithShopResultSceneCoreOwner() { delete value; }

BlacksmithShopResultScene::~BlacksmithShopResultScene()
{
}

SceneTransitionOwner BlacksmithShopResultScene::Run()
{
    return core.value->Run();
}

// The upgrade UI is a distinct later rodata block in every regional ROM.
#include FOMT_TEXT_INCLUDE(scene_blacksmith_upgrade.cc)
