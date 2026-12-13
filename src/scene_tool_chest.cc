#include "game_menu_item_icon_ops.hh"
#include "rucksack.hh"
#include "prelude.h"
#include "scene_tool_chest.hh"
#include "hardware_blend_owner.hh"
#include "hardware_input.hh"

extern "C" u32 GetMenuHighlightSlot(GameSceneMenuSpriteData const *);
extern "C" u32 GetMenuHighlightPage(GameSceneMenuSpriteData const *);

ToolChestSceneCore::ToolChestSceneCore(GameStateSaveImage * image)
    : GameSceneMenuSelectionCore(image)
{
    held_tool = &save->farmer.held_tool;
    rucksack = &save->farmer.rucksack;
    tool_chest = &save->farm.farm_house.tool_chest;
    phase = 0;
}

ToolChestSceneCore::~ToolChestSceneCore()
{
}

void ToolChestSceneCore::DrawRucksackTools(u32 count)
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

void ToolChestSceneCore::DrawToolChestPage(u32 page)
{
    for (u32 slot = 0; slot < 8; ++slot) {
        ToolStack stack = *tool_chest->GetToolStackAt(page * 8 + slot);
        if (!stack.IsEmpty()) {
            Tool tool = stack.GetTool();
            u16 icon = save->farmer.GetUpgradedTool(tool).GetIconId();
            GameMenuSpritePanel * panel = right_panel.value;
            SetSpriteMenuCellIconFromArchive(panel, slot, gCommonIndexedResourceArchive, icon, stack.GetAmount());
        } else {
            ClearSpriteMenuCellIcon(right_panel.value, slot);
        }
    }
}

void ToolChestSceneCore::ShowNextPage()
{
    DrawToolChestPage(AdvanceStorageMenuPage(tilemap.value));
}

void ToolChestSceneCore::ShowPreviousPage()
{
    DrawToolChestPage(RetreatStorageMenuPage(tilemap.value));
}

void ToolChestSceneCore::UpdateDescription(i32 selection)
{
    char const * text = nullptr;
    if (selection == 0) {
        if (!held_tool->IsEmpty())
            text = FormatMenuToolDescription(this, item_description, held_tool->GetTool(), 1);
    } else if (selection != 9) {
        if (selection <= 8) {
            if (!rucksack->GetToolAt(GetItemIndex(selection, 0)).IsEmpty())
                text = FormatMenuToolDescription(this, item_description,
                    rucksack->GetToolAt(GetItemIndex(selection, 0)).GetTool(), 0);
        } else {
            ToolStack * stack = tool_chest->GetToolStackAt(GetItemIndex(selection, tilemap.value->page_index));
            if (!stack->IsEmpty())
                text = FormatMenuToolDescription(this, item_description, stack->GetTool(), 0);
        }
    }
    if (text)
        SetUiWindowTextAtSpeedWithVariables(&ui, text, 0, nullptr);
    else
        SetUiWindowTextAtSpeedWithVariables(&ui,
            gText_ToolChest_EmptyDescription, 0, nullptr);
}

bool ToolChestSceneCore::ExchangeHeldTool(i32 selection, u32 page)
{
    bool success = true;
    if (selection != 0) {
        if (selection <= 8) {
            if (held_tool->IsEmpty()) {
                GameMenuItemIcon icon = *left_panel->GetCellIcon(GetItemIndex(selection, 0));
                if (!IsMenuItemIconEmpty(&icon)) {
                    left_panel->SetHeaderIcon(icon.GetTiles(), icon.GetPalette(),
                        GetMenuItemIconQuantity(&icon));
                    left_panel->ClearCellIcon(GetItemIndex(selection, 0));
                    ToolStack taken = rucksack->ExtractToolAt(GetItemIndex(selection, 0));
                    *held_tool = taken;
                }
            } else {
                GameMenuItemIcon header = *GetMenuPanelHeaderIcon(left_panel.value);
                GameMenuItemIcon icon = *left_panel->GetCellIcon(GetItemIndex(selection, 0));
                ToolStack held = *held_tool;
                if (IsCursedTool(held.GetTool())) {
                    SetUiWindowTextAtSpeedWithVariables(&ui,
                        gItemDiscardCursedTextRef, 0, nullptr);
                    phase = 1;
                    success = false;
                } else if (!IsMenuItemIconEmpty(&icon)) {
                    ToolStack target = rucksack->GetToolAt(GetItemIndex(selection, 0));
                    if (held.GetTool().GetId() == target.GetTool().GetId()) {
                        u32 space = ToolStack::MAX_AMOUNT - held.GetAmount();
                        if (space >= target.GetAmount()) {
                            held_tool->AddAmount(target.GetAmount());
                            rucksack->ExtractToolAt(GetItemIndex(selection, 0));
                            left_panel->SetHeaderQuantity(held_tool->GetAmount());
                            left_panel->ClearCellIcon(GetItemIndex(selection, 0));
                        } else {
                            held_tool->AddAmount(space);
                            rucksack->GetToolAt(GetItemIndex(selection, 0)).SubtractAmount(space);
                            left_panel->SetHeaderQuantity(held_tool->GetAmount());
                            left_panel->SetCellQuantity(GetItemIndex(selection, 0),
                                rucksack->GetToolAt(GetItemIndex(selection, 0)).GetAmount());
                        }
                    } else {
                        left_panel->SetHeaderIcon(icon.GetTiles(), icon.GetPalette(),
                            GetMenuItemIconQuantity(&icon));
                        left_panel->SetCellIcon(GetItemIndex(selection, 0),
                            header.GetTiles(), header.GetPalette(), GetMenuItemIconQuantity(&header));
                        *held_tool = rucksack->ExtractToolAt(GetItemIndex(selection, 0));
                        rucksack->GetToolAt(GetItemIndex(selection, 0)) = held;
                    }
                } else {
                    left_panel->ClearHeaderIcon();
                    left_panel->SetCellIcon(GetItemIndex(selection, 0),
                        header.GetTiles(), header.GetPalette(), GetMenuItemIconQuantity(&header));
                    rucksack->GetToolAt(GetItemIndex(selection, 0)) = *held_tool;
                    *held_tool = ToolStack();
                }
            }
        } else {
            u32 index = GetItemIndex(selection, page);
            ToolStack target = *tool_chest->GetToolStackAt(index);
            if (held_tool->IsEmpty()) {
                if (!target.IsEmpty()) {
                    Tool tool = target.GetTool();
                    *held_tool = target;
                    *tool_chest->GetToolStackAt(index) = ToolStack();
                    u16 icon = save->farmer.GetUpgradedTool(tool).GetIconId();
                    left_panel->SetHeaderIcon(gCommonIndexedResourceArchive, icon, target.GetAmount());
                    if (tilemap.value->page_index == page)
                        right_panel->ClearCellIcon(GetItemIndex(selection, 0));
                }
            } else if (IsCursedTool(held_tool->GetTool())) {
                SetUiWindowTextAtSpeedWithVariables(&ui,
                    gItemDiscardCursedTextRef, 0, nullptr);
                phase = 1;
                success = false;
            } else if (!target.IsEmpty()) {
                if (target.GetTool().GetId() == held_tool->GetTool().GetId()) {
                    u32 space = ToolStack::MAX_AMOUNT - held_tool->GetAmount();
                    if (space >= target.GetAmount()) {
                        held_tool->AddAmount(target.GetAmount());
                        *tool_chest->GetToolStackAt(index) = ToolStack();
                        left_panel->SetHeaderQuantity(held_tool->GetAmount());
                        u32 visible_page = tilemap.value->page_index;
                        if (visible_page == GetMenuHighlightPage(sprite.value))
                            right_panel->ClearCellIcon(GetItemIndex(selection, 0));
                    } else {
                        held_tool->AddAmount(space);
                        tool_chest->GetToolStackAt(index)->SubtractAmount(space);
                        left_panel->SetHeaderQuantity(held_tool->GetAmount());
                        u32 visible_page = tilemap.value->page_index;
                        if (visible_page == GetMenuHighlightPage(sprite.value))
                            right_panel->SetCellQuantity(GetItemIndex(selection, 0),
                                tool_chest->GetToolStackAt(index)->GetAmount());
                    }
                } else {
                    Tool new_tool = target.GetTool();
                    Tool old_tool = held_tool->GetTool();
                    u16 icon = save->farmer.GetUpgradedTool(new_tool).GetIconId();
                    left_panel->SetHeaderIcon(gCommonIndexedResourceArchive, icon, target.GetAmount());
                    u32 visible_page = tilemap.value->page_index;
                    if (visible_page == GetMenuHighlightPage(sprite.value)) {
                        u16 old_icon = save->farmer.GetUpgradedTool(old_tool).GetIconId();
                        right_panel->SetCellIcon(GetItemIndex(selection, 0), gCommonIndexedResourceArchive, old_icon, held_tool->GetAmount());
                    }
                    *tool_chest->GetToolStackAt(index) = *held_tool;
                    *held_tool = target;
                }
            } else {
                Tool tool = held_tool->GetTool();
                left_panel->ClearHeaderIcon();
                u32 visible_page = tilemap.value->page_index;
                if (visible_page == GetMenuHighlightPage(sprite.value)) {
                    u16 icon = save->farmer.GetUpgradedTool(tool).GetIconId();
                    right_panel->SetCellIcon(GetItemIndex(selection, 0), gCommonIndexedResourceArchive, icon, held_tool->GetAmount());
                }
                *tool_chest->GetToolStackAt(index) = *held_tool;
                *held_tool = ToolStack();
            }
        }
    }
    return success;
}

bool ToolChestSceneCore::MoveTool(i32 source, i32 destination)
{
    bool success = true;
    if (destination == 0) {
        success = ExchangeHeldTool(source, GetMenuHighlightPage(sprite.value));
    } else if (source == 0) {
        if (destination <= 8) {
            success = ExchangeHeldTool(destination, 0);
        } else {
            GameMenuItemIcon header = *GetMenuPanelHeaderIcon(left_panel.value);
            GameMenuItemIcon icon = *right_panel->GetCellIcon(GetItemIndex(destination, 0));
            ToolStack held = *held_tool;
            u32 index = GetItemIndex(destination, tilemap.value->page_index);
            ToolStack target = *tool_chest->GetToolStackAt(index);
            if (held_tool->IsEmpty()) {
                ExchangeHeldTool(destination, tilemap.value->page_index);
            } else if (IsCursedTool(held.GetTool())) {
                SetUiWindowTextAtSpeedWithVariables(&ui,
                    gItemDiscardCursedTextRef, 0, nullptr);
                phase = 1;
                success = false;
            } else if (!IsMenuItemIconEmpty(&icon)) {
                if (held.GetTool().GetId() == target.GetTool().GetId()) {
                    u32 space = ToolStack::MAX_AMOUNT - target.GetAmount();
                    if (space >= held.GetAmount()) {
                        tool_chest->GetToolStackAt(index)->AddAmount(held.GetAmount());
                        *held_tool = ToolStack();
                        right_panel->SetCellQuantity(GetItemIndex(destination, 0),
                            tool_chest->GetToolStackAt(index)->GetAmount());
                        left_panel->ClearHeaderIcon();
                    } else {
                        tool_chest->GetToolStackAt(index)->AddAmount(space);
                        held_tool->SubtractAmount(space);
                        left_panel->SetHeaderQuantity(held_tool->GetAmount());
                        right_panel->SetCellQuantity(GetItemIndex(destination, 0),
                            tool_chest->GetToolStackAt(index)->GetAmount());
                    }
                } else {
                    *held_tool = target;
                    *tool_chest->GetToolStackAt(index) = held;
                    left_panel->SetHeaderIcon(icon.GetTiles(), icon.GetPalette(), GetMenuItemIconQuantity(&icon));
                    right_panel->SetCellIcon(GetItemIndex(destination, 0),
                        header.GetTiles(), header.GetPalette(), GetMenuItemIconQuantity(&header));
                }
            } else {
                *held_tool = ToolStack();
                *tool_chest->GetToolStackAt(index) = held;
                left_panel->ClearHeaderIcon();
                right_panel->SetCellIcon(GetItemIndex(destination, 0),
                    header.GetTiles(), header.GetPalette(), GetMenuItemIconQuantity(&header));
            }
        }
    } else if (source <= 8) {
        if (destination <= 8) {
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
        } else {
            u32 index = GetItemIndex(destination, tilemap.value->page_index);
            ToolStack item = rucksack->GetToolAt(GetItemIndex(source, 0));
            ToolStack target = *tool_chest->GetToolStackAt(index);
            GameMenuItemIcon source_icon = *left_panel->GetCellIcon(GetItemIndex(source, 0));
            GameMenuItemIcon target_icon = *right_panel->GetCellIcon(GetItemIndex(destination, 0));
            if (item.IsEmpty() && target.IsEmpty()) {
            } else if (item.IsEmpty()) {
                rucksack->GetToolAt(GetItemIndex(source, 0)) = target;
                *tool_chest->GetToolStackAt(index) = ToolStack();
                right_panel->ClearCellIcon(GetItemIndex(destination, 0));
                left_panel->SetCellIcon(GetItemIndex(source, 0), target_icon.GetTiles(),
                    target_icon.GetPalette(), GetMenuItemIconQuantity(&target_icon));
            } else if (target.IsEmpty()) {
                *tool_chest->GetToolStackAt(index) = item;
                rucksack->ExtractToolAt(GetItemIndex(source, 0));
                left_panel->ClearCellIcon(GetItemIndex(source, 0));
                right_panel->SetCellIcon(GetItemIndex(destination, 0),
                    source_icon.GetTiles(), source_icon.GetPalette(), GetMenuItemIconQuantity(&source_icon));
            } else if (item.GetTool().GetId() == target.GetTool().GetId()) {
                u32 space = ToolStack::MAX_AMOUNT - target.GetAmount();
                if (space > item.GetAmount()) {
                    tool_chest->GetToolStackAt(index)->AddAmount(item.GetAmount());
                    rucksack->GetToolAt(GetItemIndex(source, 0)) = ToolStack();
                    right_panel->SetCellQuantity(GetItemIndex(destination, 0),
                        tool_chest->GetToolStackAt(index)->GetAmount());
                    left_panel->ClearCellIcon(GetItemIndex(source, 0));
                } else {
                    rucksack->GetToolAt(GetItemIndex(source, 0)).SubtractAmount(space);
                    tool_chest->GetToolStackAt(index)->AddAmount(space);
                    left_panel->SetCellQuantity(GetItemIndex(source, 0),
                        rucksack->GetToolAt(GetItemIndex(source, 0)).GetAmount());
                    right_panel->SetCellQuantity(GetItemIndex(destination, 0),
                        tool_chest->GetToolStackAt(index)->GetAmount());
                }
            } else {
                rucksack->GetToolAt(GetItemIndex(source, 0)) = target;
                *tool_chest->GetToolStackAt(index) = item;
                left_panel->SetCellIcon(GetItemIndex(source, 0), target_icon.GetTiles(),
                    target_icon.GetPalette(), GetMenuItemIconQuantity(&target_icon));
                right_panel->SetCellIcon(GetItemIndex(destination, 0),
                    source_icon.GetTiles(), source_icon.GetPalette(), GetMenuItemIconQuantity(&source_icon));
            }
        }
    } else {
        u32 index = GetItemIndex(source, GetMenuHighlightPage(sprite.value));
        if (destination <= 8) {
            ToolStack item = *tool_chest->GetToolStackAt(index);
            ToolStack target = rucksack->GetToolAt(GetItemIndex(destination, 0));
            if (item.IsEmpty() && target.IsEmpty()) {
            } else if (item.IsEmpty()) {
                *tool_chest->GetToolStackAt(index) = target;
                rucksack->GetToolAt(GetItemIndex(destination, 0)) = ToolStack();
                Tool tool = target.GetTool();
                left_panel->ClearCellIcon(GetItemIndex(destination, 0));
                u32 visible_page = tilemap.value->page_index;
                if (visible_page == GetMenuHighlightPage(sprite.value)) {
                    u16 icon = save->farmer.GetUpgradedTool(tool).GetIconId();
                    right_panel->SetCellIcon(GetItemIndex(source, 0), gCommonIndexedResourceArchive, icon, target.GetAmount());
                }
            } else if (target.IsEmpty()) {
                *tool_chest->GetToolStackAt(index) = ToolStack();
                rucksack->GetToolAt(GetItemIndex(destination, 0)) = item;
                Tool tool = item.GetTool();
                u16 icon = save->farmer.GetUpgradedTool(tool).GetIconId();
                left_panel->SetCellIcon(GetItemIndex(destination, 0), gCommonIndexedResourceArchive, icon, item.GetAmount());
                u32 visible_page = tilemap.value->page_index;
                if (visible_page == GetMenuHighlightPage(sprite.value))
                    right_panel->ClearCellIcon(GetItemIndex(source, 0));
            } else if (item.GetTool().GetId() == target.GetTool().GetId()) {
                u32 space = ToolStack::MAX_AMOUNT - target.GetAmount();
                if (space > item.GetAmount()) {
                    rucksack->GetToolAt(GetItemIndex(destination, 0)).AddAmount(item.GetAmount());
                    *tool_chest->GetToolStackAt(index) = ToolStack();
                    left_panel->SetCellQuantity(GetItemIndex(destination, 0),
                        rucksack->GetToolAt(GetItemIndex(destination, 0)).GetAmount());
                    u32 visible_page = tilemap.value->page_index;
                    if (visible_page == GetMenuHighlightPage(sprite.value))
                        right_panel->ClearCellIcon(GetItemIndex(source, 0));
                } else {
                    rucksack->GetToolAt(GetItemIndex(destination, 0)).AddAmount(space);
                    tool_chest->GetToolStackAt(index)->SubtractAmount(space);
                    left_panel->SetCellQuantity(GetItemIndex(destination, 0),
                        rucksack->GetToolAt(GetItemIndex(destination, 0)).GetAmount());
                    u32 visible_page = tilemap.value->page_index;
                    if (visible_page == GetMenuHighlightPage(sprite.value))
                        right_panel->SetCellQuantity(GetItemIndex(source, 0),
                            tool_chest->GetToolStackAt(index)->GetAmount());
                }
            } else {
                rucksack->GetToolAt(GetItemIndex(destination, 0)) = item;
                *tool_chest->GetToolStackAt(index) = target;
                Tool new_tool = item.GetTool();
                Tool old_tool = target.GetTool();
                u16 icon = save->farmer.GetUpgradedTool(new_tool).GetIconId();
                left_panel->SetCellIcon(GetItemIndex(destination, 0), gCommonIndexedResourceArchive, icon, item.GetAmount());
                u32 visible_page = tilemap.value->page_index;
                if (visible_page == GetMenuHighlightPage(sprite.value)) {
                    u16 old_icon = save->farmer.GetUpgradedTool(old_tool).GetIconId();
                    right_panel->SetCellIcon(GetItemIndex(source, 0), gCommonIndexedResourceArchive, old_icon, target.GetAmount());
                }
            }
        } else {
            u32 destination_index = GetItemIndex(destination, tilemap.value->page_index);
            ToolStack item = *tool_chest->GetToolStackAt(index);
            ToolStack target = *tool_chest->GetToolStackAt(destination_index);
            if (item.IsEmpty() && target.IsEmpty()) {
            } else if (item.IsEmpty()) {
                *tool_chest->GetToolStackAt(index) = target;
                *tool_chest->GetToolStackAt(destination_index) = ToolStack();
                Tool tool = target.GetTool();
                right_panel->ClearCellIcon(GetItemIndex(destination, 0));
                u32 visible_page = tilemap.value->page_index;
                if (visible_page == GetMenuHighlightPage(sprite.value)) {
                    u16 icon = save->farmer.GetUpgradedTool(tool).GetIconId();
                    right_panel->SetCellIcon(GetItemIndex(source, 0), gCommonIndexedResourceArchive, icon, target.GetAmount());
                }
            } else if (target.IsEmpty()) {
                *tool_chest->GetToolStackAt(destination_index) = item;
                *tool_chest->GetToolStackAt(index) = ToolStack();
                Tool tool = item.GetTool();
                u16 icon = save->farmer.GetUpgradedTool(tool).GetIconId();
                right_panel->SetCellIcon(GetItemIndex(destination, 0), gCommonIndexedResourceArchive, icon, item.GetAmount());
                u32 visible_page = tilemap.value->page_index;
                if (visible_page == GetMenuHighlightPage(sprite.value))
                    right_panel->ClearCellIcon(GetItemIndex(source, 0));
            } else if (item.GetTool().GetId() == target.GetTool().GetId()) {
                u32 space = ToolStack::MAX_AMOUNT - target.GetAmount();
                if (space > item.GetAmount()) {
                    tool_chest->GetToolStackAt(destination_index)->AddAmount(item.GetAmount());
                    *tool_chest->GetToolStackAt(index) = ToolStack();
                    right_panel->SetCellQuantity(GetItemIndex(destination, 0),
                        tool_chest->GetToolStackAt(destination_index)->GetAmount());
                    u32 visible_page = tilemap.value->page_index;
                    if (visible_page == GetMenuHighlightPage(sprite.value))
                        right_panel->ClearCellIcon(GetItemIndex(source, 0));
                } else {
                    tool_chest->GetToolStackAt(destination_index)->AddAmount(space);
                    tool_chest->GetToolStackAt(index)->SubtractAmount(space);
                    right_panel->SetCellQuantity(GetItemIndex(destination, 0),
                        tool_chest->GetToolStackAt(destination_index)->GetAmount());
                    u32 visible_page = tilemap.value->page_index;
                    if (visible_page == GetMenuHighlightPage(sprite.value))
                        right_panel->SetCellQuantity(GetItemIndex(source, 0),
                            tool_chest->GetToolStackAt(index)->GetAmount());
                }
            } else {
                *tool_chest->GetToolStackAt(index) = target;
                *tool_chest->GetToolStackAt(destination_index) = item;
                Tool new_tool = item.GetTool();
                Tool old_tool = target.GetTool();
                u16 icon = save->farmer.GetUpgradedTool(new_tool).GetIconId();
                right_panel->SetCellIcon(GetItemIndex(destination, 0), gCommonIndexedResourceArchive, icon, item.GetAmount());
                u32 visible_page = tilemap.value->page_index;
                if (visible_page == GetMenuHighlightPage(sprite.value)) {
                    u16 old_icon = save->farmer.GetUpgradedTool(old_tool).GetIconId();
                    right_panel->SetCellIcon(GetItemIndex(source, 0), gCommonIndexedResourceArchive, old_icon, target.GetAmount());
                }
            }
        }
    }
    return success;
}

void ToolChestSceneCore::ShowCannotDiscard(i32 selection)
{
    InitializedGameMenuItemIcon icon;
    if (selection == 0)
        icon.GameMenuItemIcon::operator=(*GetMenuPanelHeaderIcon(left_panel.value));
    else if (selection <= 8)
        icon.GameMenuItemIcon::operator=(*GetMenuPanelItemIcon(left_panel.value, GetItemIndex(selection, 0)));
    else
        icon.GameMenuItemIcon::operator=(*GetSpriteMenuCellIcon(right_panel.value, GetItemIndex(selection, 0)));

    bool empty = icon.tiles == nullptr || icon.palette == nullptr;
    if (!empty) {
        SetUiWindowTextAtSpeedWithVariables(&ui,
            gItemDiscardCannotDiscardTextRef, 0, nullptr);
        phase = 1;
        music.Start(0xC7);
    }
}

void ToolChestSceneCore::Run()
{
    EnableHardwareForcedBlank(this);
    InitializeItemSelectionMenuDisplay(this);
    u32 count = rucksack->GetSize();
    left_panel = new GameMenuTilemapPanel(
        GetHardwareDmaQueue(&this->state),
        GetHardwareCommandList(&this->state),
        count, gText_ToolChest_HeaderTools, true);
    left_panel.value->DrawFrame();
    DrawRucksackTools(count);
    right_panel = new GameMenuSpritePanel(
        GetHardwareDmaQueue(&this->state),
        GetHardwareCommandList(&this->state),
        8, gText_ToolChest_Title, false);
    right_panel.value->DrawFrame();
    tilemap = new GameSceneMenuTilemapData(this);
    DrawToolChestPage(tilemap.value->page_index);
    InitializeStorageMenuPageDisplay(tilemap.value);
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
                                    if (MoveTool(static_cast<i32>(GetMenuHighlightSlot(sprite.value)), cursor.value->selection))
                                    {
                                        UpdateDescription(cursor.value->selection);
                                        music.Start(0xC5);
                                        sprite.value->Hide();
                                    }
                                    else
                                        music.Start(0xC7);
                                    goto update_selection;
                                }
                            }
                            i32 source = static_cast<i32>(GetMenuHighlightSlot(sprite.value));
                            if (ExchangeHeldTool(source, GetMenuHighlightPage(sprite.value)))
                            {
                                UpdateDescription(cursor.value->selection);
                                music.Start(0xC5);
                                sprite.value->Hide();
                            }
                            else
                                music.Start(0xC7);
                        }
                        else if (MoveTool(static_cast<i32>(GetMenuHighlightSlot(sprite.value)), cursor.value->selection))
                        {
                            UpdateDescription(cursor.value->selection);
                            music.Start(0xC5);
                            sprite.value->Hide();
                        }
                        else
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
                        blend.object->blend.End(0x889, 1, 1);
                        GetHardwareCommandList(&this->state)->Append(blend.object);
                    }
                }
                else if (static_cast<u8>(GetHardwarePressedKeys(&this->state) & START_BUTTON))
                    ShowCannotDiscard(cursor.value->selection);
            }
        update_selection:
            if (previous != cursor.value->selection)
                UpdateDescription(cursor.value->selection);
            break;
        case 1:
            if (ui_update_state == 3)
            {
                UpdateDescription(previous);
                phase = 0;
            }
            break;
        }
    }
}

ToolChestScene::ToolChestScene(SceneTransitionOwner next, GameStateSaveImage * image)
    : core(new ToolChestSceneCore(image)), continuation(next)
{
}

inline ToolChestSceneCoreOwner::~ToolChestSceneCoreOwner() { delete value; }

ToolChestScene::~ToolChestScene()
{
}

SceneTransitionOwner ToolChestScene::Run()
{
    core.value->Run();
    return continuation;
}

// Preserve independent runtime literals until their original emission is recovered.
#include FOMT_TEXT_INCLUDE(scene_tool_chest.cc)
