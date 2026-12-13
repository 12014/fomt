#include "decimal_text.hh"
#include "font_decimal.hh"
#include "game_state.hh"
#include "hardware_blend_owner.hh"
#include "hardware_dma_queue.hh"
#include "world_runtime.hh"
#include "thumb_register_scope.h"
#include "shop_ui.hh"
#include "money_account.hh"
#include "rucksack.hh"
#include "prelude.h"
#include "game_scene.hh"
#include "scene_carpenter_shop.hh"

CarpenterShopSceneCore::CarpenterShopSceneCore(GameStateSaveImage * image)
    : ShopScreenCore(image), quantity_description(), phase(0),
      has_purchased(false), remodel_catalog(),
      label_tiles(),
      remodel_description(gText_Carpenter_InitialPageBreak),
      lumber_bin_was_full(false)
{
}

CarpenterShopSceneCore::~CarpenterShopSceneCore()
{
}

enum CarpenterShopProduct {
    CARPENTER_BUY_LUMBER = 0,
    CARPENTER_BUY_GOLDEN_LUMBER = 1,
    CARPENTER_FIRST_HOUSE_EXTENSION = 2,
    CARPENTER_SECOND_HOUSE_EXTENSION = 3,
    CARPENTER_ADD_BATHTUB = 4,
    CARPENTER_EXPAND_COOP = 5,
    CARPENTER_EXPAND_BARN = 6,
    CARPENTER_BUILD_TOWN_COTTAGE = 7,
    CARPENTER_REMODEL_WINDOW = 8,
    CARPENTER_REMODEL_DOGHOUSE = 9,
    CARPENTER_REMODEL_MAILBOX = 10,
    CARPENTER_WINDOW_WITH_SHUTTERS = 11,
    CARPENTER_WINDOW_WITHOUT_SHUTTERS = 12,
    CARPENTER_ROUND_WINDOW = 13,
    CARPENTER_RED_DOGHOUSE = 14,
    CARPENTER_BLUE_DOGHOUSE = 15,
    CARPENTER_STRANGE_DOGHOUSE = 16,
    CARPENTER_RED_MAILBOX = 17,
    CARPENTER_BLUE_MAILBOX = 18,
    CARPENTER_STRANGE_MAILBOX = 19,
};

static inline IndexedResourceGroupResult ReadCarpenterIcon(IndexedResourceHandle const & handle, u16 const & index)
{
    return handle.resource->GetGroupData(handle.resolved_resource[index].group_index);
}

i32 CarpenterShopSceneCore::DrawCatalog()
{
    u32 * limit;
    // Preserve the count reload after computing the range to erase.
    u32 * catalog_begin = catalog.Begin();
    u32 * catalog_end = catalog.End();
    catalog.count = static_cast<u32 volatile &>(catalog.count) - (catalog_end - catalog_begin);
    ShopScreenList<u32, 40> * stock = &catalog;
    // Keep the insertion base independent of the count used by the capacity check.
    asm("" : "+l"(stock));
    if (catalog.count < 40) {
        u32 * destination = &stock->entries[catalog.count];
        if (destination)
            *destination = CARPENTER_BUY_LUMBER;
        ++catalog.count;
    }
    if (save->farm.GetStoredLumberCount() == Farm::MAX_STORED_LUMBER)
        catalog.PushBack(CARPENTER_BUY_GOLDEN_LUMBER);
    if (save->farm.farm_house.GetUpgradeLevel() == 0)
        catalog.PushBack(CARPENTER_FIRST_HOUSE_EXTENSION);
    else if (save->farm.farm_house.GetUpgradeLevel() == 1)
        catalog.PushBack(CARPENTER_SECOND_HOUSE_EXTENSION);
    else if (!save->farm.farm_house.HasBathroom())
        catalog.PushBack(CARPENTER_ADD_BATHTUB);
    if (save->farm.coop.GetUpgradeLevel() == 0)
        catalog.PushBack(CARPENTER_EXPAND_COOP);
    if (save->farm.barn.GetUpgradeLevel() == 0)
        catalog.PushBack(CARPENTER_EXPAND_BARN);
    if (!save->HasTownCottage())
        catalog.PushBack(CARPENTER_BUILD_TOWN_COTTAGE);
    if (save->farm.farm_house.GetUpgradeLevel() == 2) {
        catalog.PushBack(CARPENTER_REMODEL_WINDOW);
        catalog.PushBack(CARPENTER_REMODEL_DOGHOUSE);
        catalog.PushBack(CARPENTER_REMODEL_MAILBOX);
    }

    ShopScreenRow row;
    row.x = 16;
    IndexedResourceArchive archive(gCommonIndexedResourceArchive);
    ShopScreenSprite sprite(&archive);
    IndexedResourceGroupResult group;
    i32 tile_row = 4;

    // Clearing the rows uses separate low registers for the list, end, cursor and saved count.
    register ShopScreenList<ShopScreenRow, 40> * list asm("r5") = &rows;
    ShopScreenRow * first = rows.Begin();
    ShopScreenRow * last = list->entries + rows.count;
    register ShopScreenRow * stop asm("r4") = last;

    ShopScreenList<ShopScreenRow, 40> * output = list;
    ShopScreenRow * current = first;
    // The folded high half keeps the destruction cursor distinct from the first row.
    if (static_cast<u16>(rows.count) >> 16)
        current = list->entries;
    ShopScreenRow * it = current;
    u32 old_count = list->count;
    for (; it != stop; ++it)
        it->~ShopScreenRow();
    current = first;
    list->count = old_count - (last - current);

    CarpenterCatalogEntry entry;
    u32 i = 0;
    if (i < catalog.Size()) {
        CarpenterCatalogEntry * item = &entry;
        do {
            limit = &catalog.count;
            u32 index = catalog[i];
            *item = gCarpenterCatalog[index];
            if (index <= CARPENTER_BUY_GOLDEN_LUMBER) {
#if defined(REGION_JP)
                DrawDecimalTo2x2Tilemap(item->gold_cost, &scroll.value->rows[tile_row][25], 0xA0, 0, 32);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                DrawDecimalTo1x2Tilemap(item->gold_cost, &scroll.value->rows[tile_row][25], 0xA0, 0, 32);
#endif
                Fill2DGfxTilemapRect(&scroll.value->rows[tile_row][26], 32, 2, 2, 0, 32);
                u16 icon;
                if (catalog[i] == CARPENTER_BUY_LUMBER)
                    icon = Article(ITEM_ARTICLE_LUMBER).GetIconId();
                else
                    icon = Article(ITEM_ARTICLE_GOLDEN_LUMBER).GetIconId();
                IndexedResourceHandle * handle = &sprite.handle;
                // Keep the handle address and the catalog bound live across icon resolution.
                asm("" : "+l"(handle));
                if (limit == &catalog.count)
                    ResolveIndexedResourceHandle(handle, icon);
                group = ReadCarpenterIcon(sprite.handle, handle->current_entry_index);
                row.y = tile_row * 8;
                row.tiles = group.tiles.GetData();
                row.palette = group.palettes.GetData();
                if (rows.count < 40) {
                    ShopScreenRow * dst = &output->entries[rows.count];
                    if (dst)
                        *dst = row;
                    ++rows.count;
                }
            } else {
                u16 tile = index * 36;
                Fill2DGfxTilemapRect(&scroll.value->rows[tile_row][2], static_cast<u16>(tile + 0xD0),
                    18, 2, 0, 32);
            }
            tile_row += 2;
            ++i;
        } while (i < *limit);
    }
    return tile_row;
}

i32 CarpenterShopSceneCore::DrawRemodelChoices(i32 category)
{
    i32 label = 11;
    i32 tile_row = 4;
    u32 count_pos = (u32)this;
    count_pos += offsetof(ShopScreenCore, rows.count);
    u8 * begin = reinterpret_cast<u8 *>(rows.Begin());
    u8 * last = reinterpret_cast<u8 *>(count_pos)
        + ((static_cast<i32>(rows.Size()) << 4) + sizeof(rows.count));
    register u8 * stop __asm__("r3") = last;
    u8 * cur = begin;
    i32 size;
    do {
        size = *reinterpret_cast<i32 *>(count_pos);
    } while (0);
    // Keep separate end and iterator registers while clearing the native row range.
    __asm__ volatile ("" : : "r"(stop), "r"(cur));
    if (cur != stop) {
        do {
            cur += sizeof(ShopScreenRow);
        } while (cur != stop);
    }
    cur = begin;
    *reinterpret_cast<u32 *>(count_pos) = size - ((last - cur) >> 4);
    switch (category) {
    case 8:
        label = 11;
        break;
    case 9:
        label = 14;
        break;
    case 10:
        label = 17;
        break;
    }
    count_pos = label * (18 * 2) + 208;
    i32 rows_left = 2;
    do {
        Fill2DGfxTilemapRect(&scroll.value->rows[tile_row][2], static_cast<u16>(count_pos), 18, 2, 0, 32);
        tile_row += 2;
        count_pos += 36;
    } while (--rows_left >= 0);
    return tile_row;
}

void CarpenterShopSceneCore::UpdateDescription(u32 selection)
{
    remodel_description = gText_Carpenter_RebuildRequirements;
    CarpenterCatalogEntry entry = gCarpenterCatalog[selection];
    char const * detail = entry.detail_text;
    switch (selection) {
    case 0: {
        Article lumber(ITEM_ARTICLE_LUMBER);
        detail = lumber.GetDesc();
        SetShopDescriptionText(this, detail);
        break;
    }
    case 1: {
        Article golden_lumber(ITEM_ARTICLE_GOLDEN_LUMBER);
        detail = golden_lumber.GetDesc();
        SetShopDescriptionText(this, detail);
        break;
    }
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        SetShopDescriptionText(this, detail);
        break;
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19: {
        char * const prefix = &remodel_description[0];
        // The byte-sized quotient is zero and keeps the length and copy operands separate in agbcp.
        char const * detail_for_length = detail
            + (static_cast<u8>(reinterpret_cast<unsigned long>(detail)) / 256u);
        u32 const used = strlen(prefix);
        char * const destination = prefix + used;
        u32 const remaining = FixedStr<127>::MAX_LENGTH - used;
        if (remaining != 0) {
            u32 const length = min_inl<u32>(strlen(detail_for_length), remaining);
            memcpy(destination, detail, length);
            destination[length] = '\0';
        }
        SetShopDescriptionText(this, remodel_description);
        break;
    }
    }
}

static inline void ShowOwnedQuantity(CarpenterShopSceneCore * shop, FixedStr<99> * description,
    char const * quantity_text)
{
    description->AppendClipped(gShopCommonOwnedQuantityLabelTextRef);
    description->AppendClipped(quantity_text);
    description->AppendClipped(gShopCommonQuantitySuffixTextRef);
    SetShopDescriptionText(shop, shop->quantity_description);
}

// The constructor takes the stack address directly. The queue reuses the returned pointer.
static inline DmaTransferDescriptor * PrepareCarpenterLabelTransfer(DmaTransferDescriptor * upload,
    void const * data, void * destination, u32 size)
{
    upload->SetCopy(data, destination, size);
    return upload;
}

struct CarpenterShopSelection {
    HardwareBlendOwner fade;
    CarpenterCatalogEntry entry;

    CarpenterShopSelection(HardwareBlendObject * command) : fade(command) {}
};

static inline void AppendCarpenterQuantity(FixedStr<99> & buffer, char const * text, u32 terminator)
{
    char * destination = &buffer[0];
    u32 used = strlen(destination);
    char * end = destination + used;
    u32 remaining = FixedStr<99>::MAX_LENGTH - used;
    if (remaining) {
        u32 length = strlen(text);
        if (length > remaining)
            length = remaining;
        memcpy(end, text, length);
        end[length] = terminator;
    }
}

static inline CarpenterShopLabelTiles * GetCarpenterLabel(CarpenterShopSceneCore * shop, u32 index, u32 offset)
{
    uptr address = index * sizeof(CarpenterShopLabelTiles) + reinterpret_cast<uptr>(shop);
    // Each label operation adds the member offset after computing the slot stride.
    asm("" : "+l"(address));
    return reinterpret_cast<CarpenterShopLabelTiles *>(address + offset);
}

static inline void RepositionCarpenterCatalog(CarpenterShopSceneCore * shop, i32 row_count)
{
    shop->scroll_y = 0;
    shop->cursor.y = 40;
    ResetScrollPosition(shop->scroll.value, shop->scroll_y);
    SetScrollBottomLimit(shop->scroll.value, (row_count + 8) * 8);
}

static inline void AddRemodelChoice(u32 choice, ShopScreenList<u32, 3> * list)
{
    if (list->count < 3) {
        u32 * position = list->End();
        if (position)
            *position = choice;
        ++list->count;
    }
}

static inline void ResetRemodelRange(ShopScreenList<u32, 3> * list, u32 * first, u32 * last)
{
    u32 * end = list->End();
    if (last != end)
        copy_ptrs_inl(last, end, first, __true_type());
    // Reload the count after the range calculation, even when the entire menu is cleared.
    list->count = static_cast<u32 volatile &>(list->count) - (last - first);
}

void CarpenterShopSceneCore::Run()
{
    EnableHardwareForcedBlank(this);
    InitializeShopScreenDisplay(this);

    u32 offset = offsetof(CarpenterShopSceneCore, label_tiles);
    for (u32 index = 0; index < sizeof(label_tiles) / sizeof(label_tiles[0]); ++index) {
        CarpenterCatalogEntry entry = gCarpenterCatalog[index];
        DmaTransferDescriptor upload;
        CarpenterShopLabelTiles * clear_label = GetCarpenterLabel(this, index, offset);
        UiTextTileDimensions clear_size(18, 2);
        Clear2DGfxBuffer(clear_size.Pack(), clear_label->tiles, 0);

        CarpenterShopLabelTiles * label = GetCarpenterLabel(this, index, offset);
        char const * text = entry.menu_text;
        UiTextTileDimensions text_size(18, 2);
        DrawStringTo2DGfxBufferExt(text_size.Pack(), label->tiles,
            0, 0, text, 0, 1);

        u32 tile = 0xD0 + index * (18 * 2);
        HardwareDmaQueue * dma = GetHardwareDmaQueue(&state);
        u32 const * data = GetCarpenterLabel(this, index, offset)->tiles;
        HardwareDmaQueue * queue = dma;
        DmaTransferDescriptor const * descriptor = PrepareCarpenterLabelTransfer(&upload,
            data, BG_VRAM_TILES[tile], sizeof(label_tiles[0].tiles));
        queue->PushBack(*descriptor);
    }

    i32 row_count = DrawCatalog();
    SetScrollPosition(scroll.value, scroll_y);
    SetScrollBottomLimit(scroll.value, (row_count + 8) * 8);
    UpdateDescription(catalog[selected_row]);

    {
        HardwareDisplayRegisterValue blend_control;
        GetHardwareDisplayState(&state)->SetBlendControl(blend_control = BLDCNT_TGT1_ALL);
    }

    CarpenterShopSelection selection(new HardwareBlendObject(GetHardwareDisplayState(&state)));
    i16 const fade_step = 0x889;
    selection.fade.Begin(fade_step, 1, 1);
    GetHardwareCommandList(&state)->Append(selection.fade.object);

    enum {
        SELECT_PRODUCT,
        SELECT_REMODEL,
        CHOOSE_QUANTITY,
        CLOSE_MAIN_MESSAGE,
        CLOSE_REMODEL_MESSAGE,
        REBUILD_MAIN_CATALOG,
        OFFER_CONSTRUCTION,
        CONFIRM_CONSTRUCTION,
        OFFER_REMODEL,
        CONFIRM_REMODEL,
        OFFER_MORE,
        LEAVE_SHOP
    };

    // Reuse the balance across the purchase and construction checks.
    u32 balance;
    bool finished = false;
    if (save->farm.GetStoredLumberCount() == Farm::MAX_STORED_LUMBER)
        lumber_bin_was_full = true;

    for (;;) {
        UpdateHardwareFrame(this);
        UpdateHardwareInput(&state);
        if (selection.fade.IsQueued()) {
            UpdateShopScreenDisplay(this);
            continue;
        }
        if (finished)
            return;

        switch (phase) {
        case SELECT_PRODUCT:
            if (previous_selected_row != static_cast<i32>(selected_row))
                UpdateDescription(catalog[selected_row]);
            previous_selected_row = selected_row;
            UpdateShopInputState(this, catalog.Size());
            if (confirm_ready) {
                CarpenterCatalogEntry * current = &selection.entry;
                u32 index = catalog[selected_row];
                *current = gCarpenterCatalog[index];
                CarpenterCatalogEntry * entry = current;
                char quantity_text[16];
                u32 space;
                FixedStr<99> * description;

                switch (index) {
                case CARPENTER_BUY_LUMBER: {
                    GameStateSaveImage * game;
                    // Weight the save pointer load to keep it live through the price check.
                    THUMB_REGISTER_SCOPE(4, game = save);
                    balance = game->money_account.GetBalance();
                    bool insufficient = balance < entry->gold_cost;
                    u32 terminator = insufficient;
                    // On success the comparison yields zero. Keep that byte live for both terminators.
                    asm("" : "+r"(terminator));
                    if (insufficient) {
                        SetShopMessageText(this, gText_Carpenter_InsufficientGold);
                        dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                        phase = CLOSE_MAIN_MESSAGE;
                    } else if (game->farm.GetStoredLumberCount() >= Farm::MAX_STORED_LUMBER) {
                        SetShopMessageText(this, gText_Carpenter_LumberBinFull);
                        phase = CLOSE_MAIN_MESSAGE;
                    } else {
                        space = Farm::MAX_STORED_LUMBER - save->farm.GetStoredLumberCount();
                        quantity_selector.Configure(entry->gold_cost, space, 5);
                        phase = CHOOSE_QUANTITY;
#if defined(REGION_JP)
                        FormatFullWidthDecimal(save->farm.GetStoredLumberCount(), quantity_text, 7);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                        FormatSignedDecimal(save->farm.GetStoredLumberCount(), quantity_text, 7);
#endif

                        quantity_description[0] = terminator;
                        description = &quantity_description;
                        AppendCarpenterQuantity(*description, gText_Carpenter_LumberHeader, terminator);
                        ShowOwnedQuantity(this, description, quantity_text);
                    }
                    break;
                }

                case CARPENTER_BUY_GOLDEN_LUMBER: {
                    GameStateSaveImage * game;
                    // Weight the save pointer load to keep it live through the price check.
                    THUMB_REGISTER_SCOPE(4, game = save);
                    balance = game->money_account.GetBalance();
                    bool insufficient = balance < entry->gold_cost;
                    if (insufficient) {
                        SetShopMessageText(this, gText_Carpenter_InsufficientGold);
                        dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                        phase = CLOSE_MAIN_MESSAGE;
                    } else {
                        u32 shelf_space = 0;
                        u32 empty_slots = game->farmer.rucksack.GetEmptyItemSlotCount();
                        u32 held_empty = static_cast<u8>(IsHeldItemEmpty(&save->farmer.held_item)) != 0;
                        if (save->farm.farm_house.GetShelf() != nullptr)
                            shelf_space = save->farm.farm_house.GetShelf()->GetAvailableSpaceFor(
                                ITEM_ARTICLE_GOLDEN_LUMBER);
                        space = empty_slots + held_empty + shelf_space;
                        if (space == 0) {
                            SetShopMessageText(this, gText_Carpenter_EquipmentFull);
                            dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                            phase = CLOSE_MAIN_MESSAGE;
                        } else {
                            quantity_selector.Configure(entry->gold_cost, space, 5);
                            phase = CHOOSE_QUANTITY;
                            u32 held_one = 0;
                            u32 owned_shelf = 0;

                            u32 owned_pack = save->farmer.rucksack.GetAmountOfArticles(ITEM_ARTICLE_GOLDEN_LUMBER);
                            if (!IsHeldItemEmpty(&save->farmer.held_item)
                                && save->farmer.held_item.GetKind() == HeldItem::KIND_ARTICLE
                                && save->farmer.held_item.GetArticle().GetId() == ITEM_ARTICLE_GOLDEN_LUMBER)
                                held_one = 1;
                            if (save->farm.farm_house.GetShelf() != nullptr)
                                owned_shelf = save->farm.farm_house.GetShelf()->GetAmountOf(ITEM_ARTICLE_GOLDEN_LUMBER);
#if defined(REGION_JP)
                            FormatFullWidthDecimal(owned_pack + held_one + owned_shelf, quantity_text, 7);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                            FormatSignedDecimal(owned_pack + held_one + owned_shelf, quantity_text, 7);
#endif

                            char * buffer = &quantity_description[0];
                            u32 terminator = 0;
                            *buffer = terminator;
                            description = &quantity_description;
                            AppendCarpenterQuantity(*description, gText_Carpenter_GoldenLumberHeader, terminator);
                            ShowOwnedQuantity(this, description, quantity_text);
                        }
                    }
                    break;
                }

                case CARPENTER_FIRST_HOUSE_EXTENSION:
                case CARPENTER_SECOND_HOUSE_EXTENSION:
                case CARPENTER_ADD_BATHTUB:
                case CARPENTER_EXPAND_COOP:
                case CARPENTER_EXPAND_BARN:
                case CARPENTER_BUILD_TOWN_COTTAGE:
                    if (save->npcs.gotz.GetConstruction() != Gotz::CONSTRUCTION_NONE) {
                        SetShopMessageText(this, gText_Carpenter_CannotAcceptAnotherJob);
                        dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                        phase = CLOSE_MAIN_MESSAGE;
                    } else {
                        GameStateSaveImage * game;
                        // Weight the save pointer load to keep it live through the price check.
                        THUMB_REGISTER_SCOPE(4, game = save);
                        balance = game->money_account.GetBalance();
                        bool insufficient = balance < entry->gold_cost;
                        if (insufficient) {
                            SetShopMessageText(this, gText_Carpenter_InsufficientGold);
                            dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                            phase = CLOSE_MAIN_MESSAGE;
                        } else if (game->farm.GetStoredLumberCount() < entry->lumber_cost) {
                            SetShopMessageText(this, gText_Carpenter_InsufficientLumber);
                            dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                            phase = CLOSE_MAIN_MESSAGE;
                        } else {
                            SetShopMessageText(this, gText_Carpenter_ThreeDayConfirmation);
                            dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                            phase = OFFER_CONSTRUCTION;
                        }
                    }
                    break;

                case CARPENTER_REMODEL_WINDOW:
                    if (save->npcs.gotz.GetConstruction() != Gotz::CONSTRUCTION_NONE) {
                        SetShopMessageText(this, gText_Carpenter_CannotAcceptAnotherJob);
                        dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                        phase = CLOSE_MAIN_MESSAGE;
                    } else {
                        ClearScrollBuffer(scroll.value);
                        row_count = DrawRemodelChoices(CARPENTER_REMODEL_WINDOW);
                        RepositionCarpenterCatalog(this, row_count);
                        ResetRemodelRange(&remodel_catalog,
                            remodel_catalog.Begin(), remodel_catalog.End());
                        AddRemodelChoice(CARPENTER_WINDOW_WITH_SHUTTERS, &remodel_catalog);
                        AddRemodelChoice(CARPENTER_WINDOW_WITHOUT_SHUTTERS, &remodel_catalog);
                        AddRemodelChoice(CARPENTER_ROUND_WINDOW, &remodel_catalog);
                        selected_row = 0;
                        previous_selected_row = -1;
                        phase = SELECT_REMODEL;
                    }
                    break;

                case CARPENTER_REMODEL_DOGHOUSE:
                    if (save->npcs.gotz.GetConstruction() != Gotz::CONSTRUCTION_NONE) {
                        SetShopMessageText(this, gText_Carpenter_CannotAcceptAnotherJob);
                        dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                        phase = CLOSE_MAIN_MESSAGE;
                    } else {
                        ClearScrollBuffer(scroll.value);
                        row_count = DrawRemodelChoices(CARPENTER_REMODEL_DOGHOUSE);
                        RepositionCarpenterCatalog(this, row_count);
                        ResetRemodelRange(&remodel_catalog,
                            remodel_catalog.Begin(), remodel_catalog.End());
                        AddRemodelChoice(CARPENTER_RED_DOGHOUSE, &remodel_catalog);
                        AddRemodelChoice(CARPENTER_BLUE_DOGHOUSE, &remodel_catalog);
                        AddRemodelChoice(CARPENTER_STRANGE_DOGHOUSE, &remodel_catalog);
                        selected_row = 0;
                        previous_selected_row = -1;
                        phase = SELECT_REMODEL;
                    }
                    break;

                case CARPENTER_REMODEL_MAILBOX:
                    if (save->npcs.gotz.GetConstruction() != Gotz::CONSTRUCTION_NONE) {
                        SetShopMessageText(this, gText_Carpenter_CannotAcceptAnotherJob);
                        dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                        phase = CLOSE_MAIN_MESSAGE;
                    } else {
                        ClearScrollBuffer(scroll.value);
                        row_count = DrawRemodelChoices(CARPENTER_REMODEL_MAILBOX);
                        RepositionCarpenterCatalog(this, row_count);
                        ResetRemodelRange(&remodel_catalog,
                            remodel_catalog.Begin(), remodel_catalog.End());
                        AddRemodelChoice(CARPENTER_RED_MAILBOX, &remodel_catalog);
                        AddRemodelChoice(CARPENTER_BLUE_MAILBOX, &remodel_catalog);
                        AddRemodelChoice(CARPENTER_STRANGE_MAILBOX, &remodel_catalog);
                        selected_row = 0;
                        previous_selected_row = -1;
                        phase = SELECT_REMODEL;
                    }
                    break;
                }
            } else if (static_cast<u16>(GetHardwarePressedKeys(&state) & B_BUTTON)) {
                if (has_purchased)
                    SetShopMessageText(this, gText_Carpenter_NeedAnythingElse);
                else
                    SetShopMessageText(this, gText_Carpenter_AreYouSureNow);
                dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                phase = LEAVE_SHOP;
            }
            break;

        case SELECT_REMODEL:
            if (previous_selected_row != static_cast<i32>(selected_row))
                UpdateDescription(remodel_catalog[selected_row]);
            previous_selected_row = selected_row;
            UpdateShopInputState(this, remodel_catalog.Size());
            if (confirm_ready) {
                bool same_style = false;

                switch (remodel_catalog[selected_row]) {
                case CARPENTER_WINDOW_WITH_SHUTTERS:
                    if (save->farm.farm_house.GetWindowStyle() == 0)
                        same_style = true;
                    break;

                case CARPENTER_WINDOW_WITHOUT_SHUTTERS:
                    if (save->farm.farm_house.GetWindowStyle() == 1)
                        same_style = true;
                    break;

                case CARPENTER_ROUND_WINDOW:
                    if (save->farm.farm_house.GetWindowStyle() == 2)
                        same_style = true;
                    break;

                case CARPENTER_RED_DOGHOUSE:
                    if (save->farm.farm_house.GetDoghouseStyle() == 0)
                        same_style = true;
                    break;

                case CARPENTER_BLUE_DOGHOUSE:
                    if (save->farm.farm_house.GetDoghouseStyle() == 1)
                        same_style = true;
                    break;

                case CARPENTER_STRANGE_DOGHOUSE:
                    if (save->farm.farm_house.GetDoghouseStyle() == 2)
                        same_style = true;
                    break;

                case CARPENTER_RED_MAILBOX:
                    if (save->farm.farm_house.GetMailboxStyle() == 0)
                        same_style = true;
                    break;

                case CARPENTER_BLUE_MAILBOX:
                    if (save->farm.farm_house.GetMailboxStyle() == 1)
                        same_style = true;
                    break;

                case CARPENTER_STRANGE_MAILBOX:
                    if (save->farm.farm_house.GetMailboxStyle() == 2)
                        same_style = true;
                    break;
                }
                if (same_style) {
                    SetShopMessageText(this, gText_Carpenter_SameCurrentShape);
                    dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                    phase = CLOSE_REMODEL_MESSAGE;
                } else {
                    CarpenterCatalogEntry * entry = &selection.entry;
                    *entry = gCarpenterCatalog[remodel_catalog[selected_row]];
                    GameStateSaveImage * game;
                    // Weight the save pointer load to keep it live through the price check.
                    THUMB_REGISTER_SCOPE(11, game = save);
                    balance = game->money_account.GetBalance();
                    bool insufficient = balance < entry->gold_cost;
                    if (insufficient) {
                        SetShopMessageText(this, gText_Carpenter_InsufficientGold);
                        dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                        phase = CLOSE_REMODEL_MESSAGE;
                    } else if (game->farm.GetStoredLumberCount() < entry->lumber_cost) {
                        SetShopMessageText(this, gText_Carpenter_InsufficientLumber);
                        dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                        phase = CLOSE_REMODEL_MESSAGE;
                    } else {
                        SetShopMessageText(this, gText_Carpenter_ThreeDayConfirmation);
                        dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                        phase = OFFER_REMODEL;
                    }
                }
            } else if (static_cast<u16>(GetHardwarePressedKeys(&state) & B_BUTTON)) {
                ClearScrollBuffer(scroll.value);
                row_count = DrawCatalog();
                RepositionCarpenterCatalog(this, row_count);
                phase = SELECT_PRODUCT;
                selected_row = 0;
                previous_selected_row = -1;
            }
            break;

        case CHOOSE_QUANTITY:
            if (GetHardwarePressedKeys(&state) & A_BUTTON) {
                u32 quantity = quantity_selector.GetQuantity();
                bool all_to_shelf = true;
                quantity_selector.Hide();
                CarpenterCatalogEntry * entry = &selection.entry;
                *entry = gCarpenterCatalog[catalog[selected_row]];
                SubtractMoneyFromAccount(&save->money_account, quantity * entry->gold_cost);
                DrawShopMoney(this);

                switch (catalog[selected_row]) {
                case CARPENTER_BUY_LUMBER: {
                    save->farm.AddStoredLumber(quantity);
                    SetShopMessageText(this, gText_Carpenter_StoreLumber);
                    break;
                }

                case CARPENTER_BUY_GOLDEN_LUMBER: {
                    if (IsHeldItemEmpty(&save->farmer.held_item)) {
                        SetHeldArticle(&save->farmer.held_item, Article(ITEM_ARTICLE_GOLDEN_LUMBER));
                        --quantity;
                        all_to_shelf = false;
                    }
                    u32 remaining;
                    if (quantity != 0) {
                        remaining = save->farmer.rucksack.AddAmountOfArticle(ITEM_ARTICLE_GOLDEN_LUMBER, quantity);
                        if (quantity > remaining)
                            all_to_shelf = false;
                        if (remaining != 0) {
                            save->farm.farm_house.GetShelf()->AddAmountOf(ITEM_ARTICLE_GOLDEN_LUMBER, remaining);
                            if (all_to_shelf)
                                SetShopMessageText(this, gText_Carpenter_DeliveryAll);
                            else
                                SetShopMessageText(this, gText_Carpenter_DeliverySome);
                            break;
                        }
                    }
                    SetShopMessageText(this, gText_Carpenter_PurchaseComplete);
                    break;
                }
                }
                has_purchased = true;
                dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                phase = OFFER_MORE;
                if (save->farm.GetStoredLumberCount() == Farm::MAX_STORED_LUMBER && !lumber_bin_was_full) {
                    lumber_bin_was_full = true;
                    phase = REBUILD_MAIN_CATALOG;
                }
            } else if (static_cast<u16>(GetHardwarePressedKeys(&state) & B_BUTTON)) {
                quantity_selector.Hide();
                phase = SELECT_PRODUCT;
                UpdateDescription(catalog[selected_row]);
            } else if (quantity_selector.IsActive()) {
                quantity_selector.Update();
            }
            break;

        case CLOSE_REMODEL_MESSAGE:
            if (dialog_state == 3) {
                HideUiWindowPortrait(&dialog);
                phase = SELECT_REMODEL;
                previous_selected_row = -1;
            }
            break;

        case CLOSE_MAIN_MESSAGE:
            if (dialog_state == 3) {
                HideUiWindowPortrait(&dialog);
                phase = SELECT_PRODUCT;
                previous_selected_row = -1;
            }
            break;

        case REBUILD_MAIN_CATALOG:
            if (dialog_state == 3) {
                HideUiWindowPortrait(&dialog);
                phase = SELECT_PRODUCT;

                ClearScrollBuffer(scroll.value);
                row_count = DrawCatalog();
                RepositionCarpenterCatalog(this, row_count);
                selected_row = 0;
                previous_selected_row = -1;
            }
            break;

        case OFFER_CONSTRUCTION:
            if (dialog_state == 3) {
                HideUiWindowPortrait(&dialog);
                if (catalog[selected_row] == CARPENTER_BUILD_TOWN_COTTAGE)
                    SetUiWindowChoices(&dialog, gText_Carpenter_Build, gText_Carpenter_DontBuild,
                    nullptr, nullptr, nullptr, nullptr, nullptr);
                else
                    SetUiWindowChoices(&dialog, gText_Carpenter_Upgrade, gText_Carpenter_DontUpgrade,
                    nullptr, nullptr, nullptr, nullptr, nullptr);
                phase = CONFIRM_CONSTRUCTION;
            }
            break;

        case CONFIRM_CONSTRUCTION:
            if (dialog_state == 3) {
                switch (dialog.GetChoiceResult()) {
                case 1: {
                    CarpenterCatalogEntry * entry = &selection.entry;
                    *entry = gCarpenterCatalog[catalog[selected_row]];
                    save->npcs.gotz.OrderConstruction(entry->construction);
                    SubtractMoneyFromAccount(&save->money_account, entry->gold_cost);
                    DrawShopMoney(this);
                    save->farm.SubtractStoredLumber(entry->lumber_cost);
                    if (lumber_bin_was_full) {
                        ClearScrollBuffer(scroll.value);
                        row_count = DrawCatalog();
                        RepositionCarpenterCatalog(this, row_count);
                        selected_row = 0;
                        previous_selected_row = -1;
                        lumber_bin_was_full = false;
                    }
                    SetShopMessageText(this, gText_Carpenter_StartUpgradeTomorrow);
                    dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_HAPPY);
                    phase = OFFER_MORE;
                    has_purchased = true;
                    break;
                }

                case 2:
#if defined(REGION_US) || defined(REGION_EU)
                    SetShopMessageText(this, gText_Carpenter_AreYouSureNow_2);
#elif defined(REGION_JP) || defined(REGION_DE)
                    SetShopMessageText(this, gText_Carpenter_AreYouSureNow);
#endif
                    dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                    phase = OFFER_MORE;
                    break;
                }
            }
            break;

        case OFFER_REMODEL:
            if (dialog_state == 3) {
                HideUiWindowPortrait(&dialog);
                SetUiWindowChoices(&dialog, gText_Carpenter_Upgrade, gText_Carpenter_DontUpgrade,
                    nullptr, nullptr, nullptr, nullptr, nullptr);
                phase = CONFIRM_REMODEL;
            }
            break;

        case CONFIRM_REMODEL:
            if (dialog_state == 3) {
                switch (dialog.GetChoiceResult()) {
                case 1: {
                    CarpenterCatalogEntry * entry = &selection.entry;
                    *entry = gCarpenterCatalog[remodel_catalog[selected_row]];
                    save->npcs.gotz.OrderConstruction(entry->construction);
                    SubtractMoneyFromAccount(&save->money_account, entry->gold_cost);
                    DrawShopMoney(this);
                    save->farm.SubtractStoredLumber(entry->lumber_cost);
                    if (lumber_bin_was_full)
                        lumber_bin_was_full = false;
                    SetShopMessageText(this, gText_Carpenter_StartUpgradeTomorrow);
                    dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_HAPPY);
                    phase = REBUILD_MAIN_CATALOG;
                    has_purchased = true;
                    break;
                }

                case 2:
#if defined(REGION_US) || defined(REGION_EU)
                    SetShopMessageText(this, gText_Carpenter_AreYouSureNow_2);
#elif defined(REGION_JP) || defined(REGION_DE)
                    SetShopMessageText(this, gText_Carpenter_AreYouSureNow);
#endif
                    dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                    phase = REBUILD_MAIN_CATALOG;
                    break;
                }
            }
            break;

        case OFFER_MORE:
            if (dialog_state == 3) {
                SetShopMessageText(this, gText_Carpenter_NeedAnythingMore);
                dialog.ShowPortrait(TALK_PORTRAIT_GOTZ_NORMAL);
                phase = CLOSE_MAIN_MESSAGE;
            }
            break;

        case LEAVE_SHOP:
            if (dialog_state == 3 && !selection.fade.IsQueued()) {
                phase = SELECT_PRODUCT;
                finished = true;
                selection.fade.End(fade_step, 1, 1);
                GetHardwareCommandList(&state)->Append(selection.fade.object);
            }
            break;
        }
        UpdateShopScreenDisplay(this);
    }
}

CarpenterShopScene::CarpenterShopScene(SceneTransitionOwner next, GameStateSaveImage * image)
    : core(new CarpenterShopSceneCore(image)), continuation(next)
{
}

CarpenterShopScene::~CarpenterShopScene()
{
}

SceneTransitionOwner CarpenterShopScene::Run()
{
    core.value->Run();
    return continuation;
}

#include FOMT_TEXT_INCLUDE(scene_carpenter_shop_1.cc)

CarpenterCatalogEntry const gCarpenterCatalog[] = {
    { gText_Carpenter_Lumber                     , 50       , 0  , Gotz::CONSTRUCTION_NONE                   , nullptr },
    { gText_Carpenter_GoldenLumber               , 100000   , 0  , Gotz::CONSTRUCTION_NONE                   , nullptr },
    { gText_Carpenter_HouseExtension             , 3000     , 200, Gotz::CONSTRUCTION_UPGRADE_FARMHOUSE      , gText_Carpenter_HouseExtensionFirstCost },
    { gText_Carpenter_HouseExtension             , 10000    , 700, Gotz::CONSTRUCTION_UPGRADE_FARMHOUSE      , gText_Carpenter_HouseExtensionSecondCost },
    { gText_Carpenter_AddBathtub                 , 30000    , 580, Gotz::CONSTRUCTION_UPGRADE_FARMHOUSE      , gText_Carpenter_BathtubCost },
    { gText_Carpenter_ExpandChickenCoop          , 5000     , 420, Gotz::CONSTRUCTION_UPGRADE_COOP           , gText_Carpenter_ChickenCoopCost },
    { gText_Carpenter_ExpandBarn                 , 6800     , 500, Gotz::CONSTRUCTION_UPGRADE_BARN           , gText_Carpenter_BarnCost },
    { gText_Carpenter_BuildVacationHouse         , 100000000, 999, Gotz::CONSTRUCTION_BUILD_TOWN_COTTAGE     , gText_Carpenter_VacationHouseCost },
    { gText_Carpenter_RemodelWindow              , 0        , 0  , Gotz::CONSTRUCTION_NONE                   , gText_Carpenter_Rebuild },
    { gText_Carpenter_RemodelDoghouse            , 0        , 0  , Gotz::CONSTRUCTION_NONE                   , gText_Carpenter_Rebuild },
    { gText_Carpenter_RemodelMailbox             , 0        , 0  , Gotz::CONSTRUCTION_NONE                   , gText_Carpenter_Rebuild },
    { gText_Carpenter_SquareWindowWithShutters   , 25000    , 300, Gotz::CONSTRUCTION_WINDOW_WITH_SHUTTERS   , gText_Carpenter_WindowCost },
    { gText_Carpenter_SquareWindowWithoutShutters, 25000    , 300, Gotz::CONSTRUCTION_WINDOW_WITHOUT_SHUTTERS, gText_Carpenter_WindowCost },
    { gText_Carpenter_RoundWindow                , 25000    , 300, Gotz::CONSTRUCTION_ROUND_WINDOW           , gText_Carpenter_WindowCost },
    { gText_Carpenter_RedDoghouse                , 20000    , 500, Gotz::CONSTRUCTION_RED_DOGHOUSE           , gText_Carpenter_DoghouseCost },
#if defined(REGION_DE)
    { gText_Carpenter_BlueDoghouse               , 20000    , 500, Gotz::CONSTRUCTION_BLUE_DOGHOUSE          , gText_Carpenter_BlueDoghouseCost },
#elif defined(REGION_JP) || defined(REGION_US) || defined(REGION_EU)
    { gText_Carpenter_BlueDoghouse               , 20000    , 500, Gotz::CONSTRUCTION_BLUE_DOGHOUSE          , gText_Carpenter_DoghouseCost },
#endif
    { gText_Carpenter_StrangeDoghouse            , 20000    , 500, Gotz::CONSTRUCTION_STRANGE_DOGHOUSE       , gText_Carpenter_DoghouseCost },
    { gText_Carpenter_RedMailbox                 , 10000    , 200, Gotz::CONSTRUCTION_RED_MAILBOX            , gText_Carpenter_MailboxCost },
    { gText_Carpenter_BlueMailbox                , 10000    , 200, Gotz::CONSTRUCTION_BLUE_MAILBOX           , gText_Carpenter_MailboxCost },
    { gText_Carpenter_StrangeMailbox             , 10000    , 200, Gotz::CONSTRUCTION_STRANGE_MAILBOX        , gText_Carpenter_MailboxCost },
};

#include FOMT_TEXT_INCLUDE(scene_carpenter_shop_2.cc)
