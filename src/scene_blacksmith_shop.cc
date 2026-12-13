#include "font_decimal.hh"
#include "gbaio.h"
#include "hardware_blend_owner.hh"
#include "thumb_register_scope.h"
#include "money_account.hh"
#include "rucksack.hh"
#include "prelude.h"
#include <new>
#include "scene_blacksmith_shop.hh"
#include "game_state_types.hh"
#include "farm.hh"
#include "shop_ui.hh"
#include "item.hh"
#include "game_menu_panels.hh"
#include "hardware_dma_queue.hh"
#include "font_draw.hh"

inline BlacksmithShopResultTransition::BlacksmithShopResultTransition(
    SceneTransitionOwner next, GameStateSaveImage * image, u8 has_purchased)
    : continuation(next), save(image), has_purchased(has_purchased)
{
}

static inline bool ComputeBlacksmithHasPurchased(u8 input, u32 order_price)
{
    bool has = true;
    if (input == 0)
        has = (order_price != 0);
    return has;
}

BlacksmithShopSceneCore::BlacksmithShopSceneCore(
    GameStateSaveImage * image, u8 input,
    u32 tool_id, u32 ore_id, u32 order_price, u32 work_days)
    : ShopScreenCore(image), phase(order_price ? 9 : 0),
      has_purchased(ComputeBlacksmithHasPurchased(input, order_price)),
      label_tiles(), tool_id(tool_id), ore_id(ore_id),
      order_price(order_price), work_days(work_days)
{
}

BlacksmithShopSceneCore::~BlacksmithShopSceneCore()
{
}

void BlacksmithShopSceneCore::AppendResourceRow(u32 resource_id, i32 x, i32 y, u8 const * data)
{
    ShopScreenRow row;
    row.x = x;
    row.y = y;
    IndexedResourceArchive archive(data);
    ShopScreenSprite sprite(&archive);
    IndexedResourceGroupResult group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0);
    ResolveIndexedResourceHandle(&sprite.handle, resource_id);
    group = sprite.handle.GetGroupData();
    row.tiles = group.tiles.GetData();
    row.palette = group.palettes.GetData();
    rows.PushBack(row);
}

void BlacksmithShopSceneCore::DrawToolIcon(u32 tool_id, u32 tile_x, u32 tile_y)
{
    IndexedResourceArchive archive(gCommonIndexedResourceArchive);
    ShopScreenSprite sprite(&archive);
    IndexedResourceGroupResult group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0);
    IndexedResourceHandle & handle = sprite.handle;
    Tool tool(tool_id);
    ResolveIndexedResourceHandle(&handle, tool.GetIconId());
    group = handle.GetGroupData();
    u32 first_tile = 0x30C + tile_x * 2;
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&this->state),
        group.tiles.GetData(), BG_VRAM_TILES[first_tile],
        4 * TILE_SIZE_4BPP);
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&this->state),
        group.palettes.GetData(), BG_PLTT_BANKS[1 + (tile_x >> 1)], PLTT_SIZE_4BPP);
    Fill2DGfxTilemapRect(&scroll.value->rows[tile_y][tile_x],
        static_cast<u16>(first_tile), 2, 2, static_cast<u16>((tile_x >> 1) + 1), 32);
}

extern "C" u8 const gBlacksmithMayonnaiseMakerArchive[];
extern "C" u8 const gBlacksmithCheeseMakerArchive[];
extern "C" u8 const gBlacksmithYarnMakerArchive[];

// Add the slot stride before the member offset, as in the Thumb label loads.
static inline BlacksmithShopLabelTiles * GetCatalogLabel(BlacksmithShopSceneCore * shop, u32 slot, u32 offset)
{
    uptr address = slot * sizeof(BlacksmithShopLabelTiles) + reinterpret_cast<uptr>(shop);
    return reinterpret_cast<BlacksmithShopLabelTiles *>(address + offset);
}

void BlacksmithShopSceneCore::DrawCatalog()
{
    u32 row = 4;
    u32 const label_column = 4;
    u32 const upgrade_column = 2;
    u32 const label_width = 24;
    u32 const label_height = 2;
    u32 const map_stride = 32;
    u32 const price_column = 25;
    u32 const icon_column = 26;
    u32 const price_tile = 0xA0;
    u32 const icon_tile = 0x20;
    u32 const label_base = 0xD0;
    u32 offset = offsetof(BlacksmithShopSceneCore, label_tiles);

    ClearScrollBuffer(scroll.value);

    // Keep the list base and traversal cursors separate from the range used to update the count.
    ShopScreenList<ShopScreenRow, 40> * list = &rows;
    asm("" : "+l"(list));
    ShopScreenRow * first = rows.Begin();
    ShopScreenRow * last = list->entries + rows.count;
    ShopScreenRow * end = last;
    asm("" : "+l"(end));
    ShopScreenRow * it = first;
    asm("" : "+l"(it));
    u32 const count = list->count;
    for (; it != end; ++it)
        it->~ShopScreenRow();
    list->count = count - (last - first);

    for (u32 index = 0; index < catalog.Size(); row += label_height, ++index) {
        u32 & selected = catalog[index];
        BlacksmithCatalogEntry entry = gBlacksmithCatalog[selected];
        u32 first_tile = label_base + selected * (label_width * label_height);
        if (entry.entry_kind == 1) {
#if defined(REGION_JP)
            DrawDecimalTo2x2Tilemap(entry.price, &scroll.value->rows[row][price_column],
                price_tile, 0, map_stride);
#else
            DrawDecimalTo1x2Tilemap(entry.price, &scroll.value->rows[row][price_column],
                price_tile, 0, map_stride);
#endif
            Fill2DGfxTilemapRect(&scroll.value->rows[row][icon_column], icon_tile, 2, 2, 0, map_stride);
        } else {
            BlacksmithShopLabelTiles * clear_label = GetCatalogLabel(this, selected, offset);
            UiTextTileDimensions clear_size(label_width, label_height);
            // The clear call reads the two halfwords in place as a single word.
            Clear2DGfxBuffer(reinterpret_cast<u32 const &>(clear_size), clear_label->tiles, 0);

            i32 x = 0;
            i32 y = 0;
            i32 background = 0;
            BlacksmithShopLabelTiles * label = GetCatalogLabel(this, selected, offset);
            char const * text = entry.menu_text;
            u32 foreground = 1;
            UiTextTileDimensions text_size(label_width, label_height);
            DrawStringTo2DGfxBufferExt(text_size.Pack(), label->tiles, x, y,
                text, background, foreground);

            HardwareDmaQueue * dma = GetHardwareDmaQueue(&state);
            u32 const * data = GetCatalogLabel(this, selected, offset)->tiles;
            HardwareDmaQueue * queue = dma;
            DmaTransferDescriptor upload;
            // Keep the source live through setup and pass the stack descriptor to both queue paths.
            THUMB_REGISTER_SCOPE(1, upload.SetCopy(data, BG_VRAM_TILES[first_tile],
                sizeof(label_tiles[0].tiles)));
            DmaTransferDescriptor const * descriptor = &upload;
            queue->PushBack(*descriptor);

            if (entry.entry_kind == 0)
                Fill2DGfxTilemapRect(&scroll.value->rows[row][upgrade_column],
                    static_cast<u16>(first_tile), label_width, label_height, 0, map_stride);
            else
                Fill2DGfxTilemapRect(&scroll.value->rows[row][label_column],
                    static_cast<u16>(first_tile), label_width, label_height, 0, map_stride);
        }

        switch (entry.entry_kind) {
        case 1: {
            Tool tool(entry.selection_id);
            AppendResourceRow(tool.GetIconId(), 16, row * 8, gCommonIndexedResourceArchive);
            break;
        }
        case 2: {
            Article article(entry.selection_id);
            AppendResourceRow(article.GetIconId(), 16, row * 8, gCommonIndexedResourceArchive);
            break;
        }
        case 3:
            if (entry.selection_id == 4)
                AppendResourceRow(0, 16, row * 8, gBlacksmithMayonnaiseMakerArchive);
            if (entry.selection_id == 5)
                AppendResourceRow(0, 16, row * 8, gBlacksmithCheeseMakerArchive);
            if (entry.selection_id == 6)
                AppendResourceRow(0, 16, row * 8, gBlacksmithYarnMakerArchive);
            break;
        case 0:
            DrawToolIcon(ITEM_TOOL_SICKLE_IRON, 2, row);
            DrawToolIcon(ITEM_TOOL_HOE_IRON, 4, row);
            DrawToolIcon(ITEM_TOOL_AXE_IRON, 6, row);
            DrawToolIcon(ITEM_TOOL_HAMMER_IRON, 8, row);
            DrawToolIcon(ITEM_TOOL_WATERING_CAN_IRON, 10, row);
            DrawToolIcon(ITEM_TOOL_FISHING_ROD_IRON, 12, row);
            break;
        }
    }
    scroll_y = 0;
    cursor.y = 40;
    ResetScrollPosition(scroll.value, static_cast<i16>(scroll_y));
    SetScrollBottomLimit(scroll.value, static_cast<i16>((row + 8) * 8));
}

void BlacksmithShopSceneCore::PrepareCraftOrder(u32 ore, u32 price)
{
    // The missing-ore branch skips the balance check.
    bool insufficient_funds;
    bool held_ore = false;
    if (save->farmer.rucksack.GetFirstSlotWithArticle(ore) == u32(-1)) {
        if (!IsHeldItemEmpty(&save->farmer.held_item)
            && save->farmer.held_item.GetKind() == HeldItem::KIND_ARTICLE
            && save->farmer.held_item.GetArticle().GetId() == ore)
            held_ore = true;
        if (!held_ore)
            goto missing_ore;
    }
    insufficient_funds = (price > save->money_account.GetBalance());
    if (insufficient_funds) {
        if (ore == ITEM_ARTICLE_ADAMANTITE)
            SetShopMessageText(this, gText_Blacksmith_InsufficientGoldAdamantite);
        else
            SetShopMessageText(this, gText_Blacksmith_InsufficientGoldOrichalc);
        dialog.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
        phase = 3;
    } else {
        ore_id = ore;
        if (ore == ITEM_ARTICLE_ADAMANTITE) {
            work_days = 5;
            order_price = price;
            SetShopMessageText(this, gText_Blacksmith_MakerFiveDays);
        } else {
            work_days = 1;
            order_price = price;
            SetShopMessageText(this, gText_Blacksmith_MakerOneDay);
        }
        dialog.ShowPortrait(TALK_PORTRAIT_SAIBARA_HAPPY);
        phase = 5;
    }
    return;
missing_ore:
    if (ore == ITEM_ARTICLE_ADAMANTITE)
        SetShopMessageText(this, gText_Blacksmith_InsufficientOreAdamantite);
    else
        SetShopMessageText(this, gText_Blacksmith_InsufficientOreOrichalc);
    dialog.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
    phase = 2;
}

void BlacksmithShopSceneCore::UpdateDescription(u32 selection)
{
    BlacksmithCatalogEntry entry = gBlacksmithCatalog[selection];
    switch (entry.entry_kind)
    {
    case 1:
    {
        Tool tool(gBlacksmithCatalog[selection].selection_id);
        SetShopDescriptionText(this, tool.GetDesc());
        break;
    }
    case 0:
    case 2:
    case 3:
        SetShopDescriptionText(this, entry.detail_text);
        break;
    }
}

bool BlacksmithShopSceneCore::IsToolUnowned(u32 tool_id) const
{
    bool unowned = true;

    if (save->farm.farm_house.tool_chest.GetFirstSlotWith(tool_id) != (u32)-1)
        unowned = false;
    else if (save->farmer.rucksack.GetFirstSlotWithTool(tool_id) != (u32)-1)
        unowned = false;

    if (!save->farmer.held_tool.IsEmpty())
    {
        if (save->farmer.held_tool.GetTool().GetId() == tool_id)
            unowned = false;
    }

    return unowned;
}

enum BlacksmithShopPhase {
    BLACKSMITH_BROWSE,
    BLACKSMITH_BUY_TOOL,
    BLACKSMITH_AFTER_TOOL_PURCHASE,
    BLACKSMITH_AFTER_DECLINING_ORDER,
    BLACKSMITH_RETURN_TO_CATALOG,
    BLACKSMITH_OFFER_CRAFT_ORDER,
    BLACKSMITH_READ_CRAFT_CHOICE,
    BLACKSMITH_UNUSED_PHASE,
    BLACKSMITH_CHECK_UPGRADE_ITEMS,
    BLACKSMITH_PLACE_UPGRADE_ORDER,
    BLACKSMITH_FINISH_ORDER,
    BLACKSMITH_CLOSE_SHOP,
    BLACKSMITH_OPEN_UPGRADE_MENU,
};

u32 BlacksmithShopSceneCore::Run()
{
    EnableHardwareForcedBlank(this);
    InitializeShopScreenDisplay(this);

    catalog.PushBack(0);
    if (IsToolUnowned(ITEM_TOOL_BRUSH))
        catalog.PushBack(1);
    if (IsToolUnowned(ITEM_TOOL_MILKER))
        catalog.PushBack(2);
    if (IsToolUnowned(ITEM_TOOL_CLIPPER_OR_CLIPPERS))
        catalog.PushBack(3);
    if (save->farm.coop.GetUpgradeLevel() != 0 && !save->farm.coop.method_0800C5C4())
        catalog.PushBack(4);
    if (save->farm.barn.GetUpgradeLevel() != 0) {
        if (!save->farm.barn.method_0800CF00())
            catalog.PushBack(5);
        if (!save->farm.barn.method_0800CF08())
            catalog.PushBack(6);
    }
    catalog.PushBack(7);
    catalog.PushBack(8);
    catalog.PushBack(9);
    catalog.PushBack(10);
    DrawCatalog();
    UpdateDescription(catalog[selected_row]);

    BlacksmithCatalogEntry entry;
    HardwareDisplayRegisterValue control;
    GetHardwareDisplayState(&state)->SetBlendControl(control = BLDCNT_TGT1_ALL);
    HardwareBlendOwner fade(new HardwareBlendObject(GetHardwareDisplayState(&state)));
    const i16 fade_step = 0x889;
    fade.Begin(fade_step, 1, 1);
    GetHardwareCommandList(&state)->Append(fade.object);

    bool leaving = false;
    for (;;) {
        UpdateHardwareFrame(this);
        UpdateHardwareInput(&state);
        if (!fade.object->IsLinked()) {
            if (leaving)
                return 0;
            switch (phase) {
            case BLACKSMITH_BROWSE:
                if (previous_selected_row != static_cast<i32>(selected_row))
                    UpdateDescription(catalog[selected_row]);
                if (confirm_ready) {
                    u32 selection = catalog[selected_row];
                    entry = gBlacksmithCatalog[selection];
                    switch (selection) {
                    case 0:
                        SetShopMessageText(this, gText_Blacksmith_SelectToolAndOre);
                        dialog.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                        phase = BLACKSMITH_CHECK_UPGRADE_ITEMS;
                        break;
                    case 1:
                    case 2:
                    case 3: {
                        bool const insufficient_funds = (entry.price > save->money_account.GetBalance());
                        if (insufficient_funds) {
                            SetShopMessageText(this, gText_Blacksmith_InsufficientGold);
                            dialog.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                            phase = BLACKSMITH_RETURN_TO_CATALOG;
                        } else {
                            u32 bag_space = save->farmer.rucksack.GetAvailableSpaceForTool(entry.selection_id);
                            u32 hand_space = save->farmer.held_tool.IsEmpty() != 0;
                            u32 chest_space = save->farm.farm_house.tool_chest.GetAvailableSpaceFor(entry.selection_id);
                            if (bag_space + hand_space + chest_space == 0) {
                                dialog.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                                SetShopMessageText(this, gText_Blacksmith_EquipmentFull);
                                phase = BLACKSMITH_RETURN_TO_CATALOG;
                            } else {
                                phase = BLACKSMITH_BUY_TOOL;
                            }
                        }
                        break;
                    }
                    case 4:
                    case 5:
                    case 6:
                        PrepareCraftOrder(ITEM_ARTICLE_ADAMANTITE, entry.price);
                        break;
                    case 7:
                    case 8:
                    case 9:
                    case 10:
                        PrepareCraftOrder(ITEM_ARTICLE_ORICHALC, entry.price);
                        break;
                    }
                } else if (static_cast<u16>(GetHardwarePressedKeys(&state) & B_BUTTON)) {
                    if (has_purchased)
                        SetShopMessageText(this, gText_Blacksmith_NeedAnythingElse);
                    else
                        SetShopMessageText(this, gText_Blacksmith_NothingElse);
                    dialog.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                    phase = BLACKSMITH_CLOSE_SHOP;
                }
                previous_selected_row = selected_row;
                UpdateShopInputState(this, catalog.Size());
                break;
            case BLACKSMITH_BUY_TOOL: {
                entry = gBlacksmithCatalog[catalog[selected_row]];
                SubtractMoneyFromAccount(&save->money_account, entry.price);
                DrawShopMoney(this);
                if (save->farmer.held_tool.IsEmpty()) {
                    // The blend write is complete. Its halfword slot now holds the purchased tool.
                    ToolStack & hand = save->farmer.held_tool;
                    ToolStack * purchase = reinterpret_cast<ToolStack *>(&control);
                    new (purchase) ToolStack(Tool(entry.selection_id), 1);
                    hand = *purchase;
                    SetShopMessageText(this, gText_Blacksmith_PurchaseComplete);
                } else if (save->farmer.rucksack.GetAvailableSpaceForTool(entry.selection_id) != 0) {
                    save->farmer.rucksack.AddAmountOfTool(entry.selection_id, 1);
                    SetShopMessageText(this, gText_Blacksmith_PurchaseComplete);
                } else {
                    save->farm.farm_house.tool_chest.AddAmountOf(entry.selection_id, 1);
                    SetShopMessageText(this, gText_Blacksmith_Delivery);
                }
                dialog.ShowPortrait(TALK_PORTRAIT_SAIBARA_HAPPY);
                catalog.Erase(&catalog[selected_row]);
                DrawCatalog();
                has_purchased = true;
                selected_row = 0;
                previous_selected_row = -1;
                phase = BLACKSMITH_AFTER_TOOL_PURCHASE;
                break;
            }
            case BLACKSMITH_AFTER_TOOL_PURCHASE:
                if (dialog_state == 3) {
                    SetShopMessageText(this, gText_Blacksmith_PurchaseMore);
                    dialog.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                    phase = BLACKSMITH_RETURN_TO_CATALOG;
                }
                break;
            case BLACKSMITH_AFTER_DECLINING_ORDER:
                if (dialog_state == 3) {
                    SetShopMessageText(this, gText_Blacksmith_PurchaseMore);
                    phase = BLACKSMITH_RETURN_TO_CATALOG;
                }
                break;
            case BLACKSMITH_RETURN_TO_CATALOG:
                if (dialog_state == 3) {
                    HideUiWindowPortrait(&dialog);
                    phase = BLACKSMITH_BROWSE;
                    previous_selected_row = -1;
                }
                break;
            case BLACKSMITH_OFFER_CRAFT_ORDER:
                if (dialog_state == 3) {
                    SetUiWindowChoices(&dialog, gText_Blacksmith_MakeIt,
                        gText_Blacksmith_DontMakeIt, nullptr, nullptr, nullptr, nullptr, nullptr);
                    HideUiWindowPortrait(&dialog);
                    phase = BLACKSMITH_READ_CRAFT_CHOICE;
                }
                break;
            case BLACKSMITH_READ_CRAFT_CHOICE:
                if (dialog_state == 3) {
                    switch (dialog.GetChoiceResult()) {
                    case 1:
                        SetShopMessageText(this, gText_Blacksmith_StartWork);
                        dialog.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                        switch (catalog[selected_row]) {
                        case 4:
                            save->npcs.saibara.PlaceOrder(BLACKSMITH_ORDER_MAYONNAISE_MAKER, work_days);
                            break;
                        case 5:
                            save->npcs.saibara.PlaceOrder(BLACKSMITH_ORDER_CHEESE_MAKER, work_days);
                            break;
                        case 6:
                            save->npcs.saibara.PlaceOrder(BLACKSMITH_ORDER_YARN_MAKER, work_days);
                            break;
                        case 7:
                            save->npcs.saibara.PlaceOrder(BLACKSMITH_ORDER_NECKLACE, work_days);
                            break;
                        case 8:
                            save->npcs.saibara.PlaceOrder(BLACKSMITH_ORDER_EARRINGS, work_days);
                            break;
                        case 9:
                            save->npcs.saibara.PlaceOrder(BLACKSMITH_ORDER_BRACELET, work_days);
                            break;
                        case 10:
                            save->npcs.saibara.PlaceOrder(BLACKSMITH_ORDER_BROOCH, work_days);
                            break;
                        }
                        phase = BLACKSMITH_FINISH_ORDER;
                        has_purchased = true;
                        break;
                    case 2:
                        SetShopMessageText(this, gText_Blacksmith_CannotChangeMind);
                        dialog.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                        phase = BLACKSMITH_AFTER_DECLINING_ORDER;
                        break;
                    }
                }
                break;
            case BLACKSMITH_UNUSED_PHASE:
                break;
            case BLACKSMITH_CHECK_UPGRADE_ITEMS: {
                if (dialog_state != 3)
                    break;
                if (save->farmer.held_tool.IsEmpty()
                    || save->farmer.held_tool.GetTool().GetId() > ITEM_TOOL_FISHING_ROD_MYTHIC) {
                    u32 slot = 0;
                    for (; slot < save->farmer.rucksack.GetSize(); ++slot) {
                        if (!save->farmer.rucksack.GetToolAt(slot).IsEmpty()
                            && save->farmer.rucksack.GetToolAt(slot).GetTool().GetId() <= ITEM_TOOL_FISHING_ROD_MYTHIC)
                            break;
                    }
                    if (slot == save->farmer.rucksack.GetSize()) {
                        SetShopMessageText(this, gText_Blacksmith_NoToolToUpgrade);
                        dialog.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                        phase = BLACKSMITH_RETURN_TO_CATALOG;
                        break;
                    }
                }
                if (!IsHeldItemEmpty(&save->farmer.held_item)
                    && save->farmer.held_item.GetKind() == HeldItem::KIND_ARTICLE) {
                    bool const needs_ore = save->farmer.held_item.GetArticle().GetId() != ITEM_ARTICLE_COPPER
                        && save->farmer.held_item.GetArticle().GetId() != ITEM_ARTICLE_SILVER
                        && save->farmer.held_item.GetArticle().GetId() != ITEM_ARTICLE_GOLD
                        && save->farmer.held_item.GetArticle().GetId() != ITEM_ARTICLE_MYSTRILE
                        && save->farmer.held_item.GetArticle().GetId() != ITEM_ARTICLE_MYTHIC_STONE;
                    // Jump directly to the fade so the held-ore test needs no extra search flag.
                    if (!needs_ore)
                        goto open_upgrade_menu;
                }
                {
                    u32 slot = 0;
                    for (; slot < save->farmer.rucksack.GetSize(); ++slot) {
                        if (save->farmer.rucksack.GetItemAt(slot).GetArticle().GetId() == ITEM_ARTICLE_COPPER
                            || save->farmer.rucksack.GetItemAt(slot).GetArticle().GetId() == ITEM_ARTICLE_SILVER
                            || save->farmer.rucksack.GetItemAt(slot).GetArticle().GetId() == ITEM_ARTICLE_GOLD
                            || save->farmer.rucksack.GetItemAt(slot).GetArticle().GetId() == ITEM_ARTICLE_MYSTRILE
                            || save->farmer.rucksack.GetItemAt(slot).GetArticle().GetId() == ITEM_ARTICLE_MYTHIC_STONE)
                            break;
                    }
                    if (slot == save->farmer.rucksack.GetSize()) {
                        SetShopMessageText(this, gText_Blacksmith_NoOreToUpgrade);
                        dialog.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                        phase = BLACKSMITH_RETURN_TO_CATALOG;
                        break;
                    }
                }

            open_upgrade_menu:
                HardwareBlendObject * blend = fade.object;
                i32 step = fade_step;
                blend->blend.End(step, 1, 1);
                GetHardwareCommandList(&state)->Append(fade.object);
                phase = BLACKSMITH_OPEN_UPGRADE_MENU;
                break;
            }
            case BLACKSMITH_PLACE_UPGRADE_ORDER: {
                u32 kind = tool_id >> 3;
                u32 tier;
                switch (ore_id) {
                case ITEM_ARTICLE_COPPER:
                    tier = 0;
                    break;
                case ITEM_ARTICLE_SILVER:
                    tier = 1;
                    break;
                case ITEM_ARTICLE_GOLD:
                    tier = 2;
                    break;
                case ITEM_ARTICLE_MYSTRILE:
                    tier = 3;
                    break;
                case ITEM_ARTICLE_MYTHIC_STONE:
                    tier = 4;
                    break;
                default:
                    tier = 0;
                    break;
                }
                u32 order = kind * 5 + tier + 1;
                save->npcs.saibara.PlaceOrder(order, work_days);
                u32 farmer_tool = 1;
                // Re-read the tool kind after placing the order.
                switch (tool_id >> 3) {
                case ITEM_TOOL_KIND_SICKLE:
                    farmer_tool = 1;
                    break;
                case ITEM_TOOL_KIND_HOE:
                    farmer_tool = 0;
                    break;
                case ITEM_TOOL_KIND_AXE:
                    farmer_tool = 2;
                    break;
                case ITEM_TOOL_KIND_HAMMER:
                    farmer_tool = 3;
                    break;
                case ITEM_TOOL_KIND_WATERING_CAN:
                    farmer_tool = 4;
                    break;
                case ITEM_TOOL_KIND_FISHING_ROD:
                    farmer_tool = 5;
                    break;
                }
                if ((tool_id & 7) == 0)
                    SetPendingToolUpgradeLevel(GetMutableFarmerToolLevel(save->farmer, farmer_tool), tier + 1);
                phase = BLACKSMITH_FINISH_ORDER;
                break;
            }
            case BLACKSMITH_FINISH_ORDER: {
                bool use_held = false;
                if (!IsHeldItemEmpty(&save->farmer.held_item)
                    && save->farmer.held_item.GetKind() == HeldItem::KIND_ARTICLE) {
                    if (save->farmer.held_item.GetArticle().GetId() == static_cast<i32>(ore_id))
                        use_held = true;
                }
                if (use_held) {
                    ClearHeldItem(&save->farmer.held_item);
                } else {
                    u32 slot = save->farmer.rucksack.GetFirstSlotWithArticle(ore_id);
                    save->farmer.rucksack.GetItemAt(slot) = RucksackItem();
                }
                SubtractMoneyFromAccount(&save->money_account, order_price);
                DrawShopMoney(this);
                SetFarmerLocation(save->farmer,
                    ActorLocation(Location(MAP_SOUTH_SIDE_TOWN, 296, 120), FACING_DOWN));
                SetShopMessageText(this, gText_Blacksmith_StartWork);
                dialog.ShowPortrait(TALK_PORTRAIT_SAIBARA_NORMAL);
                phase = BLACKSMITH_CLOSE_SHOP;
                break;
            }
            case BLACKSMITH_CLOSE_SHOP:
                if (dialog_state == 3 && !fade.object->IsLinked()) {
                    leaving = true;
                    fade.End(fade_step, 1, 1);
                    GetHardwareCommandList(&state)->Append(fade.object);
                }
                break;
            case BLACKSMITH_OPEN_UPGRADE_MENU:
                if (!fade.object->IsLinked()) {
                    if (has_purchased)
                        return 2;
                    return 1;
                }
                break;
            }
        }
        UpdateShopScreenDisplay(this);
    }
}

BlacksmithShopScene::BlacksmithShopScene(SceneTransitionOwner next,
    GameStateSaveImage * image, u8 input, u32 tool_id, u32 ore_id, u32 order_price, u32 work_days)
    : core(new BlacksmithShopSceneCore(image, input, tool_id, ore_id, order_price, work_days)),
      continuation(next), tool_id(tool_id), ore_id(ore_id),
      order_price(order_price), work_days(work_days), save(image)
{
}

inline BlacksmithShopSceneCoreOwner::~BlacksmithShopSceneCoreOwner() { delete value; }

BlacksmithShopScene::~BlacksmithShopScene()
{
}

SceneTransitionOwner BlacksmithShopScene::Run()
{
    u32 result = core.value->Run();
    if (result == 0)
        return continuation;
    if (result == 1)
        return SceneTransitionOwner(new BlacksmithShopResultTransition(continuation, save, 0));
    return SceneTransitionOwner(new BlacksmithShopResultTransition(continuation, save, 1));
}

// Menu labels precede the catalog in the original ROM.
#include FOMT_TEXT_INCLUDE(scene_blacksmith_shop_1.cc)

BlacksmithCatalogEntry const gBlacksmithCatalog[] = {
    { 0                            , gText_Blacksmith_ToolUpgradeMenuLabel, 0    , 0, gText_Blacksmith_ToolUpgradeTitle },
    { ITEM_TOOL_BRUSH              , gText_Blacksmith_Empty               , 800  , 1, gText_Blacksmith_Empty },
    { ITEM_TOOL_MILKER             , gText_Blacksmith_Empty               , 2000 , 1, gText_Blacksmith_Empty },
    { ITEM_TOOL_CLIPPER_OR_CLIPPERS, gText_Blacksmith_Empty               , 1800 , 1, gText_Blacksmith_Empty },
    { 4                            , gText_Blacksmith_MakeMayonnaiseMaker , 20000, 3, gText_Blacksmith_CostAdamantite },
    { 5                            , gText_Blacksmith_MakeCheeseMaker     , 20000, 3, gText_Blacksmith_CostAdamantite },
    { 6                            , gText_Blacksmith_MakeYarnMaker       , 20000, 3, gText_Blacksmith_CostAdamantite },
    { ITEM_ARTICLE_NECKLACE        , gText_Blacksmith_MakeNecklace        , 1000 , 2, gText_Blacksmith_CostOrichalc },
    { ITEM_ARTICLE_EARRINGS        , gText_Blacksmith_MakeEarrings        , 1000 , 2, gText_Blacksmith_CostOrichalc },
    { ITEM_ARTICLE_BRACELET        , gText_Blacksmith_MakeBracelet        , 1000 , 2, gText_Blacksmith_CostOrichalc },
    { ITEM_ARTICLE_BROOCH          , gText_Blacksmith_MakeBroach          , 1000 , 2, gText_Blacksmith_CostOrichalc },
};

#include FOMT_TEXT_INCLUDE(scene_blacksmith_shop_2.cc)
