#include "hardware_blend_owner.hh"
#include "thumb_register_scope.h"
#include "game_scene.hh"
#include "money_account.hh"
#include "hardware_dma_queue.hh"
#include "rucksack.hh"
#include "scene_menu_transitions.hh"
#include "prelude.h"
#include "name_entry.hh"
#include "scene_poultry_farm_shop.hh"
#include "item.hh"
#include "shop_ui.hh"
#include "shop_catalog_rows.hh"
#include "decimal_text.hh"
#include "font_decimal.hh"

extern "C" const u8 gCommonIndexedResourceArchive[];

#include "game_state.hh"
#include <algorithm>

enum PoultryShopPhase {
    POULTRY_BROWSE,
    POULTRY_SELL,
    POULTRY_QUANTITY,
    POULTRY_BUY_CHICKEN,
    POULTRY_NAMED_CHICKEN,
    POULTRY_PURCHASED,
    POULTRY_MESSAGE,
    POULTRY_SOLD,
    POULTRY_CONFIRM_SALE,
    POULTRY_CLOSE,
    POULTRY_START_NAMING,
};

enum PoultryProduct {
    POULTRY_PRODUCT_FEED,
    POULTRY_PRODUCT_MEDICINE,
    POULTRY_PRODUCT_BUY,
    POULTRY_PRODUCT_SELL,
    POULTRY_PRODUCT_SALE_ROW,
    POULTRY_PRODUCT_COUNT
};

enum { POULTRY_NOTICE_COMPLETE = 3 };

PoultryFarmShopSceneCore::PoultryFarmShopSceneCore(GameStateSaveImage * image, u32 input)
    : ShopScreenCore(image), phase(input == 0 ? POULTRY_BROWSE : POULTRY_NAMED_CHICKEN), has_purchased(0),
      description(gText_PoultryShop_PageBreak)
{
}

PoultryFarmShopSceneCore::~PoultryFarmShopSceneCore()
{
}

u32 PoultryFarmShopSceneCore::DrawCatalog()
{
    u32 tile_row = 4;
    ClearNativeShopCatalogRows(*this);

    u32 index = 0;
    if (index < catalog.Size()) {
        do {
            u32 item_index = catalog[index];
            PoultryShopCatalogEntry item = gPoultryShopCatalog[item_index];
            u32 tile_id = item_index * 24 + 208;
            if (item.mode <= 1) {
                ShopScreenRow row;
                row.x = 16;
                IndexedResourceArchive archive(gCommonIndexedResourceArchive);
                ShopScreenSprite icon(&archive);
                IndexedResourceGroupResult group;
                row.y = tile_row * 8;
                u16 icon_id;
                if (item.mode == 0) {
                    Article article(item.code);
                    icon_id = article.GetIconId();
                } else {
                    Tool tool(item.code);
                    icon_id = tool.GetIconId();
                }
                ResolveIndexedResourceHandle(&icon.handle, icon_id);
                group = icon.handle.GetGroupData();
                row.tiles = group.tiles.GetData();
                row.palette = group.palettes.GetData();
                rows.PushBack(row);
            }
            Fill2DGfxTilemapRect(&scroll.value->rows[tile_row][2], static_cast<u16>(tile_id), 12, 2, 0, 32);
            if (catalog[index] <= 2) {
#if defined(REGION_JP)
                DrawDecimalTo2x2Tilemap(item.price, &scroll.value->rows[tile_row][25], 160, 0, 32);
#else
                DrawDecimalTo1x2Tilemap(item.price, &scroll.value->rows[tile_row][25], 160, 0, 32);
#endif
                Fill2DGfxTilemapRect(&scroll.value->rows[tile_row][26], 32, 2, 2, 0, 32);
            }
            tile_row += 2;
        } while (++index < catalog.Size());
    }
    return tile_row;
}

extern u8 const gAdultChickenIconTiles[];
extern u16 const gAdultChickenIconPalette[];
extern u8 const gAnimalFestivalIcon01Tiles[];
extern u16 const gAnimalFestivalIcon01Palette[];
extern u8 const gAnimalAffectionHeartIconTiles[];
extern u16 const gAnimalAffectionHeartIconPalette[];

// These inlined identity calls emit no instructions. They keep agbcp from
// swapping the spill slots for the sale index and the DMA allocation size.
template<unsigned Depth>
static inline ShopScreenRow * SaleRowBegin(ShopScreenRow * first)
{
    return SaleRowBegin<Depth - 1>(SaleRowBegin<Depth - 1>(first));
}

template<>
inline ShopScreenRow * SaleRowBegin<0>(ShopScreenRow * first)
{
    return first;
}

static inline DmaTransferDescriptor const & SetupSaleDma(DmaTransferDescriptor & dma, void const * source,
    void * destination, u32 size)
{
    dma.SetCopy(source, destination, size);
    return dma;
}

u32 PoultryFarmShopSceneCore::DrawChickenSaleList()
{
    enum {
        FIRST_SALE_TILE_ROW = 4,
        FIRST_CHICKEN_LABEL = 4,
        LABEL_TILE_BASE = 208,
        AFFECTION_HEART_TILE = 0x1F0,
        AFFECTION_HEART_PALETTE_BANK = 1
    };

    i32 tile_row = FIRST_SALE_TILE_ROW;
    // Keep the save pointer live across the row traversal.
    register GameStateSaveImage * image asm("r3");
    {
        u32 * count_address = &rows.count;
        ShopScreenRow * first = SaleRowBegin<5>(rows.Begin());
        ShopScreenRow * last = rows.End();
        register ShopScreenRow * stop asm("r2") = last;
        register ShopScreenRow * current asm("r1") = first;
        // Read the count independently of the end iterator.
        asm("" : "+r"(count_address));
        u32 count = *count_address;
        image = save;
        // Materialize the three registers before advancing the cursor.
        asm("" : : "r"(image), "r"(current), "r"(stop));
        while (current != stop)
            ++current;
        *count_address = count - (last - first);
    }

    ShopScreenRow row;
    DmaTransferDescriptor transfer;
    // Keep the chicken pointer in its own spill slot before the sale index.
    Chicken * chicken;
    for (u32 index = 0; index < image->farm.coop.GetCapacity()
        && chickens[index].chicken_index != -1; ++index, image = save) {
        chicken = save->farm.coop.GetChicken(chickens[index].chicken_index);
        row.x = 16;
        row.y = tile_row * 8;
        row.tiles = gAdultChickenIconTiles;
        row.palette = reinterpret_cast<IndexedResourcePaletteBank const *>(gAdultChickenIconPalette);
        rows.PushBack(row);
        if (chicken->IsFestivalWinner()) {
            row.x = 32;
            row.tiles = gAnimalFestivalIcon01Tiles;
            row.palette = reinterpret_cast<IndexedResourcePaletteBank const *>(gAnimalFestivalIcon01Palette);
            rows.PushBack(row);
        }

        name_tiles[index].Clear();
        name_tiles[index].DrawStringExt(0, 0, chicken->GetName(), 0, 1);
        u32 label_tile = (index + FIRST_CHICKEN_LABEL) * PoultryShopNameTiles::TileCount + LABEL_TILE_BASE;
        // Take the queue address before resolving the name tiles.
        HardwareDmaQueue * available = GetHardwareDmaQueue(&state);
        u32 const * tiles = name_tiles[index].TileData();
        HardwareDmaQueue * queue = available;
        // The name transfer retains the old queue base across descriptor destruction.
        queue->Append<true>(SetupSaleDma(transfer, tiles, BG_VRAM_TILES[label_tile],
            sizeof(name_tiles[index].tiles)));

        Fill2DGfxTilemapRect(&scroll.value->rows.first[tile_row].tiles[6],
            static_cast<u16>(label_tile), 12, 2, 0, 32);

        u32 icon = AFFECTION_HEART_TILE;
        queue = GetHardwareDmaQueue(&state);
        queue->PushBack(SetupSaleDma(transfer, gAnimalAffectionHeartIconTiles,
            BG_VRAM_TILES[icon], 4 * TILE_SIZE_4BPP));

        queue = GetHardwareDmaQueue(&state);
        queue->PushBack(SetupSaleDma(transfer, gAnimalAffectionHeartIconPalette,
            BG_PLTT_BANKS[AFFECTION_HEART_PALETTE_BANK], sizeof(BG_PLTT_BANKS[AFFECTION_HEART_PALETTE_BANK])));

        for (u32 heart = 0; heart < GetChickenAffectionHearts(chicken); ++heart) {
            i32 heart_row = tile_row + 1;
            Fill2DGfxTilemapRect(&scroll.value->rows.first[heart_row].tiles[19 + heart],
                static_cast<u16>(icon), 1, 1, AFFECTION_HEART_PALETTE_BANK, 32);
        }
        tile_row += 2;
    }
    return tile_row;
}

u32 PoultryFarmShopSceneCore::GetChickenAffectionHearts(Animal const * chicken) const
{
    return std::min(10u, chicken->GetAffection() / 25);
}

void PoultryFarmShopSceneCore::UpdateDescription(u32 selection)
{
    PoultryShopCatalogEntry entry = gPoultryShopCatalog[selection];
    char number[20];
    description = gText_PoultryShop_Empty;
    switch (entry.mode) {
    case 0:
        SetShopDescriptionText(this, Article(entry.code).GetDesc());
        break;
    case 1:
        SetShopDescriptionText(this, Tool(entry.code).GetDesc());
        break;
    case 2:
    case 3:
        SetShopDescriptionText(this, entry.secondary_text);
        break;
    case 4: {
        Chicken * chicken = save->farm.coop.GetChicken(chickens[selected_row].chicken_index);
        if (chicken->IsSick())
            description += gText_PoultryShop_StatusSick;
        else if (chicken->IsUnhappy())
            description += gText_PoultryShop_StatusUnhappy;
        else
            description += gText_PoultryShop_StatusHealthy;
        i32 value = chicken->GetAge() / 120;
        if (value < 10)
            description += gText_PoultryShop_StatusSpacer;
#if defined(REGION_JP)
        FormatFullWidthDecimal(value, number, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        FormatSignedDecimal(value, number, 0);
#endif
        (description += number) += gText_PoultryShop_Age;
        GameDate birthday = save->clock.calendar.date - chicken->GetAge();
        switch (birthday.GetSeason()) {
        case SEASON_SPRING: description += gText_PoultryShop_Spring; break;
        case SEASON_SUMMER: description += gText_PoultryShop_Summer; break;
        case SEASON_FALL: description += gText_PoultryShop_Autumn; break;
        case SEASON_WINTER: description += gText_PoultryShop_Winter; break;
        }
        value = birthday.GetDay() + 1;
        if (value < 10)
            description += gText_PoultryShop_StatusSpacer;
#if defined(REGION_JP)
        FormatFullWidthDecimal(birthday.GetDay() + 1, number, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        FormatSignedDecimal(birthday.GetDay() + 1, number, 0);
#endif
        ((description += gText_PoultryShop_StatusSpacer) += number)
            += gText_PoultryShop_DailySellingPrice;
        value = chickens[selected_row].price;
        if (value < 1000)
            description += gText_PoultryShop_StatusSpacer;
#if defined(REGION_JP)
        FormatFullWidthDecimal(value, number, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        FormatSignedDecimal(value, number, 0);
#endif
        (description += number) += gText_PoultryShop_Currency;
        SetShopDescriptionText(this, description);
        break;
    }
    }
}

u32 PoultryFarmShopSceneCore::GetChickenSalePrice(u32 chicken_index) const
{
    Chicken * chicken = save->farm.coop.GetChicken(chicken_index);
    u32 price = 500;
    switch (chicken->GetProductRank()) {
    case Livestock::PRODUCT_RANK_0:
        price = 500;
        break;
    case Livestock::PRODUCT_RANK_1:
        price = 500;
        break;
    case Livestock::PRODUCT_RANK_2:
        price = 500;
        break;
    case Livestock::PRODUCT_RANK_3:
        price = 1000;
        break;
    case Livestock::PRODUCT_RANK_4:
        price = 2000;
        break;
    }
    return price;
}

struct PoultryShopOrder {
    HardwareBlendOwner blend;
    PoultryShopCatalogEntry entry;
    PoultryShopOrder(HardwareBlendObject * command) : blend(command) {}
};

static inline bool CannotAffordPoultryItem(u32 money, PoultryShopCatalogEntry const * item)
{
    return money < item->price;
}

static inline void AppendPoultryStock(FixedStr<99> & buffer, char const * name, char const * number)
{
    char const * length_source = name;
    // Keep the length operand separate from the name pointer used by memcpy.
    asm("" : "+l"(length_source));
    buffer.AppendClipped(name, length_source);
    buffer += gText_PoultryShop_BlankLinePair;
    buffer += gShopCommonOwnedQuantityLabelTextRef;
    buffer += number;
    buffer += gShopCommonQuantitySuffixTextRef;
}

i32 PoultryFarmShopSceneCore::Run()
{
#if defined(REGION_JP)
    // Keep the tile dimensions ahead of the DMA descriptor in the JP spill order.
    KeepThumbStackOrder<51>();
#endif
    EnableHardwareForcedBlank(this);
    InitializeShopScreenDisplay(this);
    catalog.PushBack(POULTRY_PRODUCT_FEED);
    catalog.PushBack(POULTRY_PRODUCT_MEDICINE);
    catalog.PushBack(POULTRY_PRODUCT_BUY);
    catalog.PushBack(POULTRY_PRODUCT_SELL);

    for (u32 i = 0; i < POULTRY_PRODUCT_COUNT; ++i) {
        PoultryShopCatalogEntry entry = gPoultryShopCatalog[i];
        name_tiles[i].Clear();
        if (i > POULTRY_PRODUCT_MEDICINE)
            name_tiles[i].DrawStringExt(0, 0, entry.primary_text, 0, 1);
        u32 tile = 208 + i * PoultryShopNameTiles::TileCount;
        HardwareDmaQueue * dma = GetHardwareDmaQueue(&state);
        u32 const * tiles = name_tiles[i].TileData();
        // Bind the queue after the tile source so the descriptor uses the original argument order.
        HardwareDmaQueue * queue = dma;
        QueueHardwareDmaTransfer(queue, tiles, BG_VRAM_TILES[tile], sizeof(name_tiles[i].tiles));
    }

    u32 row_count = DrawCatalog();
    SetScrollPosition(scroll.value, scroll_y);
    SetScrollBottomLimit(scroll.value, (row_count + 8) * 8);
    UpdateDescription(catalog[selected_row]);
    {
        HardwareDisplayRegisterValue display_value;
        GetHardwareDisplayState(&state)->SetBlendControl(display_value = BLDCNT_TGT1_ALL);
    }
    PoultryShopOrder order(new HardwareBlendObject(GetHardwareDisplayState(&state)));

    order.blend.Begin(0x889, 1, 1);
    GetHardwareCommandList(&state)->Append(order.blend.object);
    bool closing = false;
    u32 available;

    for (;;) {
        UpdateHardwareFrame(this);
        UpdateHardwareInput(&state);
        if (!order.blend.IsQueued()) {
            if (closing)
                return -1;

            switch (phase) {
            case POULTRY_BROWSE:
                if (previous_selected_row != static_cast<i32>(selected_row))
                    UpdateDescription(catalog[selected_row]);
                previous_selected_row = selected_row;
                UpdateShopInputState(this, catalog.Size());
                if (confirm_ready) {
                    PoultryShopCatalogEntry * product = &order.entry;
                    u32 selection = catalog[selected_row];
                    *product = gPoultryShopCatalog[selection];
                    switch (selection) {

            case POULTRY_PRODUCT_FEED: {
                        bool insufficient = CannotAffordPoultryItem(save->money_account.GetBalance(), product);
                        if (insufficient) {
                            SetShopMessageText(this, gText_PoultryShop_InsufficientGold);
                            dialog.ShowPortrait(TALK_PORTRAIT_LILLIA_NORMAL);
                            phase = POULTRY_MESSAGE;
                            break;
                        }
                        if (save->farm.coop.GetStoredBushelCount() >= Coop::MAX_STORED_BUSHELS) {
                            SetShopMessageText(this, gText_PoultryShop_FeedBinFull);
                            phase = POULTRY_MESSAGE;
                            break;
                        }
                        available = Coop::MAX_STORED_BUSHELS - save->farm.coop.GetStoredBushelCount();
                        quantity_selector.Configure(product->price, available, 5);
                        char number[16];
#if defined(REGION_JP)
                        FormatFullWidthDecimal(save->farm.coop.GetStoredBushelCount(), number, 7);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                        FormatSignedDecimal(save->farm.coop.GetStoredBushelCount(), number, 7);
#endif
                        Article article(order.entry.code);
                        purchase_description.Clear();
                        char const * name = article.GetName();
                        AppendPoultryStock(purchase_description, name, number);
                        SetShopDescriptionText(this, purchase_description);
                        phase = POULTRY_QUANTITY;
                        break;
                    }

            case POULTRY_PRODUCT_MEDICINE: {
                        bool insufficient = CannotAffordPoultryItem(save->money_account.GetBalance(), product);
                        if (insufficient) {
                            SetShopMessageText(this, gText_PoultryShop_InsufficientGold);
                            dialog.ShowPortrait(TALK_PORTRAIT_LILLIA_NORMAL);
                            phase = POULTRY_MESSAGE;
                            break;
                        }
                        u32 held_space = 0;
                        u32 rucksack_space = save->farmer.rucksack.GetAvailableSpaceForTool(ITEM_TOOL_ANIMAL_MEDICINE);
                        if (save->farmer.held_tool.IsEmpty()) {
                            held_space = ToolStack::MAX_AMOUNT;
                        } else {
                            Tool held = save->farmer.held_tool.GetTool();
                            if (held.GetId() == ITEM_TOOL_ANIMAL_MEDICINE
                                && save->farmer.held_tool.GetAmount() != ToolStack::MAX_AMOUNT) {
                                held_space = ToolStack::MAX_AMOUNT - save->farmer.held_tool.GetAmount();
                            }
                        }
                        available = rucksack_space + held_space
                            + save->farm.farm_house.tool_chest.GetAvailableSpaceFor(ITEM_TOOL_ANIMAL_MEDICINE);
                        if (available == 0) {
                            SetShopMessageText(this, gText_PoultryShop_InventoryFull);
                            dialog.ShowPortrait(TALK_PORTRAIT_LILLIA_NORMAL);
                            phase = POULTRY_MESSAGE;
                            break;
                        }
                        u32 rucksack_amount = save->farmer.rucksack.GetAmountOfTool(order.entry.code);
                        u32 held_amount = 0;
                        u32 chest_amount = save->farm.farm_house.tool_chest.GetAmountOf(order.entry.code);
                        if (!save->farmer.held_tool.IsEmpty()) {
                            Tool held = save->farmer.held_tool.GetTool();
                            bool same_tool = (held.GetId() == order.entry.code);
                            if (same_tool)
                                held_amount = save->farmer.held_tool.GetAmount();
                        }
                        char number[12];
#if defined(REGION_JP)
                        FormatFullWidthDecimal(rucksack_amount + held_amount + chest_amount, number, 7);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                        FormatSignedDecimal(rucksack_amount + held_amount + chest_amount, number, 7);
#endif
                        Tool tool(order.entry.code);
                        purchase_description.Clear();
                        char const * name = tool.GetName();
                        AppendPoultryStock(purchase_description, name, number);
                        SetShopDescriptionText(this, purchase_description);
                        quantity_selector.Configure(order.entry.price, available, 5);
                        phase = POULTRY_QUANTITY;
                        break;
                    }

            case POULTRY_PRODUCT_BUY: {
                        bool insufficient = CannotAffordPoultryItem(save->money_account.GetBalance(), product);
                        if (insufficient) {
                            SetShopMessageText(this, gText_PoultryShop_InsufficientGold);
                            dialog.ShowPortrait(TALK_PORTRAIT_LILLIA_NORMAL);
                            phase = POULTRY_MESSAGE;
                            break;
                        }
                        u32 capacity = save->farm.coop.GetCapacity();
                        u32 count = save->farm.coop.CountChickens();
                        u32 eggs = 0;
                        for (u32 i = 0; i < save->farm.coop.GetIncubatorCapacity(); ++i) {
                            if (save->farm.coop.IsIncubatorOccupied(i))
                                ++eggs;
                        }
                        if (capacity - count == eggs) {
                            SetShopMessageText(this, gText_PoultryShop_CoopFull);
                            phase = POULTRY_MESSAGE;
                        } else {
                            SetShopMessageText(this, gText_PoultryShop_NameChickenPrompt);
                            dialog.ShowPortrait(TALK_PORTRAIT_LILLIA_HAPPY);
                            phase = POULTRY_BUY_CHICKEN;
                        }
                        break;
                    }

            case POULTRY_PRODUCT_SELL: {
                        i32 reserved = save->farm.coop.GetContestAnimalIndex();
                        i32 empty = -1;
                        for (i32 i = Coop::MAX_CAPACITY - 1; i >= 0; --i)
                            chickens[i].chicken_index = empty;
                        u32 i = 0;
                        for (; i < save->farm.coop.GetCapacity(); ++i) {
                            if (reserved != -1 && i == static_cast<u32>(reserved))
                                continue;
                            Chicken * chicken = save->farm.coop.GetChicken(i);
                            if (chicken != nullptr && chicken->GetGrowthStage() == Chicken::STAGE_1)
                                break;
                        }
                        if (i == save->farm.coop.GetCapacity()) {
                            SetShopMessageText(this, gText_PoultryShop_NoChickensToSell);
                            phase = POULTRY_MESSAGE;
                            break;
                        }
                        u32 * first = chicken_menu.Begin();
                        u32 * last = chicken_menu.End();
                        // Reload the count after computing the original iterator range.
                        asm("" : : : "memory");
                        chicken_menu.count -= last - first;
                        u32 count = 0;
                        for (i = 0; i < save->farm.coop.GetCapacity(); ++i) {
                            if (reserved != -1 && i == static_cast<u32>(reserved))
                                continue;
                            Chicken * chicken = save->farm.coop.GetChicken(i);
                            if (chicken != nullptr && chicken->GetGrowthStage() == Chicken::STAGE_1) {
                                chicken_menu.PushBack(POULTRY_PRODUCT_SALE_ROW);
                                chickens[count].chicken_index = i;
                                chickens[count].price = GetChickenSalePrice(i);
                                ++count;
                            }
                        }
                        ClearScrollBuffer(scroll.value);
                        row_count = DrawChickenSaleList();
                        scroll_y = 0;
                        cursor.y = 40;
                        ResetScrollPosition(scroll.value, scroll_y);
                        SetScrollBottomLimit(scroll.value, (row_count + 8) * 8);
                        selected_row = 0;
                        previous_selected_row = -1;
                        phase = POULTRY_SELL;
                        break;
                    }
                    }
                } else if (static_cast<u16>(GetHardwarePressedKeys(&state) & B_BUTTON)) {
                    if (has_purchased) {
                        SetShopMessageText(this, gText_PoultryShop_NotInterested);
                        dialog.ShowPortrait(TALK_PORTRAIT_LILLIA_NORMAL);
                    } else {
                        SetShopMessageText(this, gText_PoultryShop_PurchaseDeclined);
                        dialog.ShowPortrait(TALK_PORTRAIT_LILLIA_AFRAID);
                    }
                    phase = POULTRY_CLOSE;
                }
                break;

            case POULTRY_SELL:
                if (previous_selected_row != static_cast<i32>(selected_row))
                    UpdateDescription(chicken_menu[selected_row]);
                previous_selected_row = selected_row;
                UpdateShopInputState(this, chicken_menu.Size());
                if (confirm_ready) {
                    description.Clear();
                    char number[12];
#if defined(REGION_JP)
                    FormatFullWidthDecimal(chickens[selected_row].price, number, 0);
                    FixedStr<127> & prompt = description;
                    prompt += number;
                    prompt += gText_PoultryShop_PricePrompt;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                    FormatSignedDecimal(chickens[selected_row].price, number, 0);
                    FixedStr<127> & prompt = description;
                    prompt += gText_PoultryShop_PricePrompt;
                    prompt += number;
#if defined(REGION_DE)
                    prompt += gText_PoultryShop_PricePrompt_2;
#elif defined(REGION_US) || defined(REGION_EU)
                    prompt += gText_PoultryShop_Currency;
#endif
#endif
                    SetUiWindowPromptChoices(&dialog, description, gText_PoultryShop_Yes, gText_PoultryShop_No, 0, 0, 0);
                    dialog.ShowPortrait(TALK_PORTRAIT_LILLIA_HAPPY);
                    phase = POULTRY_CONFIRM_SALE;
                } else if (cancel_ready) {
                    ClearScrollBuffer(scroll.value);
                    row_count = DrawCatalog();
                    scroll_y = 0;
                    cursor.y = 40;
                    ResetScrollPosition(scroll.value, scroll_y);
                    SetScrollBottomLimit(scroll.value, (row_count + 8) * 8);
                    phase = POULTRY_BROWSE;
                    selected_row = 0;
                    previous_selected_row = -1;
                }
                break;

            case POULTRY_QUANTITY:
                if (static_cast<u16>(GetHardwarePressedKeys(&state) & A_BUTTON)) {
                    u32 amount = quantity_selector.GetQuantity();
                    quantity_selector.Hide();
                    PoultryShopCatalogEntry & entry = order.entry;
                    entry = gPoultryShopCatalog[catalog[selected_row]];
                    SubtractMoneyFromAccount(&save->money_account, entry.price * amount);
                    DrawShopMoney(this);
                    switch (catalog[selected_row]) {

            case POULTRY_PRODUCT_FEED:
                        save->farm.coop.AddStoredBushels(amount);
                        SetShopMessageText(this, gText_PoultryShop_FeedPurchaseComplete);
                        dialog.ShowPortrait(TALK_PORTRAIT_LILLIA_NORMAL);
                        break;

            case POULTRY_PRODUCT_MEDICINE: {
                        bool carried = false;
                        if (save->farmer.held_tool.IsEmpty()) {
                            save->farmer.held_tool = ToolStack(Tool(ITEM_TOOL_ANIMAL_MEDICINE), amount);
                            amount = 0;
                            carried = true;
                        } else {
                            Tool held = save->farmer.held_tool.GetTool();
                            if (held.GetId() == ITEM_TOOL_ANIMAL_MEDICINE
                                && save->farmer.held_tool.GetAmount() != ToolStack::MAX_AMOUNT) {
                                u32 added = ToolStack::MAX_AMOUNT - save->farmer.held_tool.GetAmount();
                                if (amount < added)
                                    added = amount;
                                save->farmer.held_tool.AddAmount(added);
                                amount -= added;
                                carried = true;
                            }
                        }
                        if (amount != 0) {
                            u32 remaining = save->farmer.rucksack.AddAmountOfTool(ITEM_TOOL_ANIMAL_MEDICINE, amount);
                            if (amount != remaining)
                                carried = true;
                            if (remaining != 0) {
                                save->farm.farm_house.tool_chest.AddAmountOf(ITEM_TOOL_ANIMAL_MEDICINE, remaining);
                                if (carried)
                                    SetShopMessageText(this, gText_PoultryShop_PurchaseDeliveryPartial);
                                else
                                    SetShopMessageText(this, gText_PoultryShop_MedicinePurchaseComplete);
                            } else {
                                // Both carried-only paths share one completion call before the portrait.
                                goto carried_all;
                            }
                        } else {
                    carried_all:
                            SetShopMessageText(this, gText_PoultryShop_PurchaseComplete);
                        }
                        dialog.ShowPortrait(TALK_PORTRAIT_LILLIA_HAPPY);
                        break;
                    }
                    }
                    has_purchased = 1;
                    phase = POULTRY_MESSAGE;
                } else if (static_cast<u16>(GetHardwarePressedKeys(&state) & B_BUTTON)) {
                    quantity_selector.Hide();
                    phase = POULTRY_BROWSE;
                    previous_selected_row = -1;
                } else if (quantity_selector.IsActive()) {
                    quantity_selector.Update();
                }
                break;

            case POULTRY_BUY_CHICKEN:
                if (dialog_state == POULTRY_NOTICE_COMPLETE) {
                    PoultryShopCatalogEntry & entry = order.entry;
                    entry = gPoultryShopCatalog[catalog[selected_row]];
                    SubtractMoneyFromAccount(&save->money_account, entry.price);
                    DrawShopMoney(this);
                    ActorLocation location(Location(MAP_CHICKEN_COOP, 100, 100), FACING_DOWN);
                    Chicken chicken(gText_PoultryShop_Empty, location, 7, 7);
                    i32 result = save->farm.coop.InsertChicken(chicken);
                    HardwareBlendObject * fade = order.blend.object;
                    // Keep the fade receiver ahead of the step literal in the naming path.
                    u32 step = 0x889;
                    fade->blend.End(step, 1, 1);
                    GetHardwareCommandList(&state)->Append(order.blend.object);
                    phase = POULTRY_START_NAMING;
                    naming_chicken_index = result;
                }
                break;

            case POULTRY_NAMED_CHICKEN:
                SetShopMessageText(this, gText_PoultryShop_ChickenPurchaseComplete);
                dialog.ShowPortrait(TALK_PORTRAIT_LILLIA_HAPPY);
                has_purchased = 1;
                phase = POULTRY_PURCHASED;
                break;

            case POULTRY_PURCHASED:
                if (dialog_state == POULTRY_NOTICE_COMPLETE) {
                    SetShopMessageText(this, gText_PoultryShop_PurchaseMorePrompt);
                    dialog.ShowPortrait(TALK_PORTRAIT_LILLIA_NORMAL);
                    phase = POULTRY_MESSAGE;
                }
                break;

            case POULTRY_MESSAGE:
                if (dialog_state == POULTRY_NOTICE_COMPLETE) {
                    previous_selected_row = -1;
                    HideUiWindowPortrait(&dialog);
                    phase = POULTRY_BROWSE;
                }
                break;

            case POULTRY_SOLD:
                if (dialog_state == POULTRY_NOTICE_COMPLETE) {
                    ClearScrollBuffer(scroll.value);
                    row_count = DrawCatalog();
                    scroll_y = 0;
                    cursor.y = 40;
                    ResetScrollPosition(scroll.value, scroll_y);
                    SetScrollBottomLimit(scroll.value, (row_count + 8) * 8);
                    selected_row = 0;
                    previous_selected_row = -1;
                    SetShopMessageText(this, gText_PoultryShop_PurchaseMorePrompt);
                    dialog.ShowPortrait(TALK_PORTRAIT_LILLIA_NORMAL);
                    phase = POULTRY_MESSAGE;
                }
                break;

            case POULTRY_CONFIRM_SALE:
                if (dialog_state == POULTRY_NOTICE_COMPLETE) {
                    u32 choice = dialog.GetChoiceResult();
                    switch (choice) {
                    case 1: {
                        // Snapshot both sale fields before the money and coop updates.
                        PoultryShopChickenSaleEntry entry;
                        PoultryShopChickenSaleEntry * sale = &entry;
                        *sale = chickens[selected_row];
                        AddMoneyToAccount(&save->money_account, sale->price);
                        DrawShopMoney(this);
                        save->farm.coop.Remove(sale->chicken_index);
                        SetShopMessageText(this, gText_PoultryShop_ChickenSold);
                        dialog.ShowPortrait(TALK_PORTRAIT_LILLIA_HAPPY);
                        phase = POULTRY_SOLD;
                        has_purchased = choice;
                        break;
                    }
                    case 2:
                        HideUiWindowPortrait(&dialog);
                        phase = POULTRY_SELL;
                        previous_selected_row = -1;
                        break;
                    }
                }
                break;

            case POULTRY_CLOSE:
                if (dialog_state == POULTRY_NOTICE_COMPLETE && !order.blend.IsQueued()) {
                    closing = true;
                    order.blend.End(0x889, 1, 1);
                    GetHardwareCommandList(&state)->Append(order.blend.object);
                }
                break;

            case POULTRY_START_NAMING:
                if (!order.blend.IsQueued())
                    return naming_chicken_index;
                break;
            }
        }
        UpdateShopScreenDisplay(this);
    }
}

PoultryFarmShopScene::PoultryFarmShopScene(SceneTransitionOwner next, GameStateSaveImage * image, u32 input)
    : core(new PoultryFarmShopSceneCore(image, input)), continuation(next), unk_0C(input), save(image)
{
}

inline PoultryFarmShopSceneCoreOwner::~PoultryFarmShopSceneCoreOwner() { delete value; }

PoultryFarmShopScene::~PoultryFarmShopScene()
{
}

SceneTransitionOwner PoultryFarmShopScene::Run()
{
    i32 result = core.value->Run();
    if (result != -1) {
        SceneTransitionOwner next(new PoultryFarmShopTransition(continuation, save, 1));
        return SceneTransitionOwner(new SavedNameEntryTransition(next, save, NAME_ENTRY_CHICKEN, result));
    }
    return continuation;
}

#include FOMT_TEXT_INCLUDE(scene_poultry_farm_shop_1.cc)

PoultryShopCatalogEntry const gPoultryShopCatalog[] = {
    { ITEM_ARTICLE_CHICKEN_FEED, gText_PoultryShop_Empty      , 10  , gText_PoultryShop_Empty      , 0 },
    { ITEM_TOOL_ANIMAL_MEDICINE, gText_PoultryShop_Empty      , 1000, gText_PoultryShop_Empty      , 1 },
    { 2                        , gText_PoultryShop_BuyChicken , 1500, gText_PoultryShop_BuyChicken , 2 },
    { 3                        , gText_PoultryShop_SellChicken, 0   , gText_PoultryShop_SellChicken, 3 },
    { 4                        , gText_PoultryShop_Empty      , 0   , gText_PoultryShop_Empty      , 4 },
};

#include FOMT_TEXT_INCLUDE(scene_poultry_farm_shop_2.cc)
