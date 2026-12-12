#include "thumb_register_scope.h"
#include "config.h"
#include "game_state.hh"
#include "money_account.hh"
#include "rucksack.hh"
#include "scene_menu_transitions.hh"
#include "prelude.h"
#include "name_entry.hh"
#include "game_scene.hh"
#include "scene_yodel_ranch_shop.hh"
#include "font_decimal.hh"
#include "font_draw.hh"
#include "world_runtime.hh"
#include "horse_race.hh"
#include "hardware_dma_queue.hh"
#include "decimal_text.hh"
#include "shop_ui.hh"
#include "shop_catalog_rows.hh"
#include "hardware_blend_owner.hh"
#include <algorithm>

YodelRanchShopSceneCore::YodelRanchShopSceneCore(GameStateSaveImage * image, u32 input)
    : ShopScreenCore(image), phase(input == 0 ? 0 : input != 1 ? 6 : 5),
      has_purchased(false), animal_menu(), description(gText_LivestockShop_PageBreak)
{
}

YodelRanchShopSceneCore::~YodelRanchShopSceneCore()
{
}

u32 YodelRanchShopSceneCore::DrawCatalog()
{
    u32 tile_row = 4;
    ClearNativeShopCatalogRows(*this);

    u32 index = 0;
    if (index < catalog.Size()) {
        do {
            u32 item_index = catalog[index];
            LivestockShopCatalogEntry item = gLivestockShopCatalog[item_index];
            u32 tile_id = item_index * 24 + 208;
            if (item.mode == 0 || item.mode == 2) {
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
            // Preserve the old compiler's catalogue-index lifetime across the price branch.
            __asm__ volatile ("" : : : "r7");
            if (catalog[index] <= 6) {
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

static inline DmaTransferDescriptor const & SetupSaleDma(DmaTransferDescriptor & dma, void const * source,
    void * destination, u32 size)
{
    dma.SetCopy(source, destination, size);
    return dma;
}

u32 YodelRanchShopSceneCore::DrawAnimalSaleList(u32 animal_icon)
{
    u32 row_index = 4;

    // Keep the original range for the count update and clear it with low-register iterators.
    u32 * count = &rows.count;
    ShopScreenRow * first = rows.Begin();
    ShopScreenRow * last = rows.End();
    register ShopScreenRow * stop asm("r2") = rows.End();
    register ShopScreenRow * current asm("r1") = rows.Begin();
    asm("" : "+l"(count) : "r"(current), "r"(stop));

    // The count and save pointer stay live across the destruction loop.
    u32 size;
    THUMB_REGISTER_SCOPE(1, size = *count);
    GameStateSaveImage * game;
    THUMB_REGISTER_SCOPE(1, game = save);

    std::destroy(current, stop);
    u32 removed = 0;
    std::distance(first, last, removed);
    *count = size - removed;

    // Keep the layout values local so agbcp spills the loop counters before the DMA size.
    u32 const COW_ICON = 30;
    u32 const FIRST_LABEL = 9;
    u32 const ROW_PIXELS = 8;
    u32 const LABEL_WIDTH = 12;
    u32 const LABEL_HEIGHT = 2;
    u32 const LABEL_TILES = LABEL_WIDTH * LABEL_HEIGHT;
    u32 const HEART_PALETTE = 1;
    u32 const TILE_BASE = 0xD0;
    u32 const HEART_TILE = 0x328;
    u32 const HEART_COLUMN = 19;
    u32 const NAME_COLUMN = 6;
    u32 const ICON_X = 16;
    u32 const TROPHY_X = 32;

    ShopScreenRow row;
    DmaTransferDescriptor upload;
    for (u32 index = 0; index < game->farm.barn.GetCapacity()
        && animals[index].animal_index != -1; ++index, game = save) {
        YodelRanchAnimalSaleEntry const * animal = animals;
        std::advance(animal, index);

        Cow * cow = nullptr;
        Sheep * sheep = nullptr;
        if (animal_icon == COW_ICON)
            cow = save->farm.barn.GetCow(animal->animal_index);
        else
            sheep = save->farm.barn.GetSheep(animal->animal_index);

        row.x = ICON_X;
        row.y = row_index * ROW_PIXELS;
        if (animal_icon == COW_ICON) {
            row.tiles = gAdultCowIconTiles;
            row.palette = reinterpret_cast<IndexedResourcePaletteBank const *>(gAdultCowIconPalette);
        } else {
            row.tiles = gAdultSheepIconTiles;
            row.palette = reinterpret_cast<IndexedResourcePaletteBank const *>(gAdultSheepIconPalette);
        }
        rows.PushBack(row);

        if (animal_icon == COW_ICON) {
            if (cow->IsFestivalWinner()) {
                row.x = TROPHY_X;
                row.tiles = gAnimalFestivalIcon01Tiles;
                row.palette = reinterpret_cast<IndexedResourcePaletteBank const *>(gAnimalFestivalIcon01Palette);
                rows.PushBack(row);
            }
        } else if (sheep->IsFestivalWinner()) {
            row.x = TROPHY_X;
            row.tiles = gAnimalFestivalIcon01Tiles;
            row.palette = reinterpret_cast<IndexedResourcePaletteBank const *>(gAnimalFestivalIcon01Palette);
            rows.PushBack(row);
        }

        name_tiles[index].Clear();
        if (animal_icon == COW_ICON)
            name_tiles[index].Draw(cow->GetName());
        else
            name_tiles[index].Draw(sheep->GetName());

        u32 first_tile = TILE_BASE + (index + FIRST_LABEL) * LABEL_TILES;
        // Resolve the name buffer before keeping the queue across growth.
        HardwareDmaQueue * dma = GetHardwareDmaQueue(&state);
        u32 const * data = name_tiles[index].tiles;
        HardwareDmaQueue * queue = dma;
        queue->Append<true>(SetupSaleDma(upload, data, BG_VRAM_TILES[first_tile],
            sizeof(name_tiles[index].tiles)));
        Fill2DGfxTilemapRect(&scroll.value->rows[row_index][NAME_COLUMN],
            static_cast<u16>(first_tile), LABEL_WIDTH, LABEL_HEIGHT, 0, 32);

        // Keep the same tile index live for the transfer and both heart loops.
        u32 heart_tile = HEART_TILE;
        queue = GetHardwareDmaQueue(&state);
        queue->PushBack(SetupSaleDma(upload, gAnimalAffectionHeartIconTiles,
            BG_VRAM_TILES[heart_tile], 4 * TILE_SIZE_4BPP));
        queue = GetHardwareDmaQueue(&state);
        queue->PushBack(SetupSaleDma(upload, gAnimalAffectionHeartIconPalette,
            BG_PLTT_BANKS[HEART_PALETTE], PLTT_SIZE_4BPP));

        if (animal_icon == COW_ICON) {
            for (u32 heart = 0; heart < GetAffectionHearts(cow->GetAffection()); ++heart) {
                Fill2DGfxTilemapRect(&scroll.value->rows[row_index + 1][HEART_COLUMN + heart],
                    static_cast<u16>(heart_tile), 1, 1, HEART_PALETTE, 32);
            }
        } else {
            for (u32 heart = 0; heart < GetAffectionHearts(sheep->GetAffection()); ++heart) {
                Fill2DGfxTilemapRect(&scroll.value->rows[row_index + 1][HEART_COLUMN + heart],
                    static_cast<u16>(heart_tile), 1, 1, HEART_PALETTE, 32);
            }
        }
        row_index += LABEL_HEIGHT;
    }

    return row_index;
}

u32 YodelRanchShopSceneCore::GetAffectionHearts(u32 affection) const
{
    return std::min(10u, affection / 25);
}

u32 YodelRanchShopSceneCore::GetAnimalChoice() const
{
    if (naming_animal_kind <= 1)
        return naming_animal_kind;
    return 999;
}

void YodelRanchShopSceneCore::UpdateDescription(u32 selection)
{
    LivestockShopCatalogEntry entry = gLivestockShopCatalog[selection];
    char number[20];
    switch (entry.mode) {
    case 0:
        SetShopDescriptionText(this, Article(entry.code).GetDesc());
        break;
    case 2:
        SetShopDescriptionText(this, Tool(entry.code).GetDesc());
        break;
    case 1:
    case 3:
        SetShopDescriptionText(this, entry.secondary_text);
        break;
    case 4: {
        u32 index = animals[selected_row].animal_index;
        if (!animal_descriptions[index].ready) {
            animal_descriptions[index].text = gText_LivestockShop_Empty;
            if (animal_menu[selected_row] == 9) {
                Cow * animal = save->farm.barn.GetCow(animals[selected_row].animal_index);
                if (animal->IsSick())
                    animal_descriptions[index].text += gText_LivestockShop_StatusSick;
                else if (animal->IsUnhappy())
                    animal_descriptions[index].text += gText_LivestockShop_StatusUnhappy;
                else
                    animal_descriptions[index].text += gText_LivestockShop_StatusHealthy;
                i32 value = animal->GetAge() / 120;
                if (value < 10)
                    animal_descriptions[index].text += gText_LivestockShop_StatusSpacer;
#if defined(REGION_JP)
                FormatFullWidthDecimal(value, number, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                FormatSignedDecimal(value, number, 0);
#endif
                (animal_descriptions[index].text += number) += gText_LivestockShop_Age;
                GameDate birthday = save->clock.calendar.date - animal->GetAge();
                switch (birthday.GetSeason()) {
                case SEASON_SPRING: animal_descriptions[index].text += gText_LivestockShop_Spring; break;
                case SEASON_SUMMER: animal_descriptions[index].text += gText_LivestockShop_Summer; break;
                case SEASON_FALL: animal_descriptions[index].text += gText_LivestockShop_Autumn; break;
                case SEASON_WINTER: animal_descriptions[index].text += gText_LivestockShop_Winter; break;
                }
                value = birthday.GetDay() + 1;
                if (value < 10)
                    animal_descriptions[index].text += gText_LivestockShop_StatusSpacer;
#if defined(REGION_JP)
                FormatFullWidthDecimal(birthday.GetDay() + 1, number, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                FormatSignedDecimal(birthday.GetDay() + 1, number, 0);
#endif
                ((animal_descriptions[index].text += gText_LivestockShop_StatusSpacer)
                    += number) += gText_LivestockShop_DailySellingPrice;
                value = animals[selected_row].price;
#if defined(REGION_JP)
                FormatFullWidthDecimal(value, number, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                FormatSignedDecimal(value, number, 0);
#endif
                (animal_descriptions[index].text += number) += gText_LivestockShop_Currency;
            }
            else {
                Sheep * animal = save->farm.barn.GetSheep(animals[selected_row].animal_index);
                if (animal->IsSick())
#if defined(REGION_JP)
                    animal_descriptions[index].text += gText_LivestockShop_StatusSick;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                    animal_descriptions[index].text += gText_LivestockShop_SecondaryStatusSick;
#endif
                else if (animal->IsUnhappy())
                    animal_descriptions[index].text += gText_LivestockShop_StatusUnhappy;
                else
                    animal_descriptions[index].text += gText_LivestockShop_StatusHealthy;
                i32 value = animal->GetAge() / 120;
                if (value < 10)
                    animal_descriptions[index].text += gText_LivestockShop_StatusSpacer;
#if defined(REGION_JP)
                FormatFullWidthDecimal(value, number, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                FormatSignedDecimal(value, number, 0);
#endif
#if defined(REGION_JP)
                (animal_descriptions[index].text += number) += gText_LivestockShop_Age;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                (animal_descriptions[index].text += number) += gText_LivestockShop_SecondaryAge;
#endif
                GameDate birthday = save->clock.calendar.date - animal->GetAge();
                switch (birthday.GetSeason()) {
                case SEASON_SPRING: animal_descriptions[index].text += gText_LivestockShop_Spring; break;
                case SEASON_SUMMER: animal_descriptions[index].text += gText_LivestockShop_Summer; break;
                case SEASON_FALL: animal_descriptions[index].text += gText_LivestockShop_Autumn; break;
                case SEASON_WINTER: animal_descriptions[index].text += gText_LivestockShop_Winter; break;
                }
                value = birthday.GetDay() + 1;
                if (value < 10)
                    animal_descriptions[index].text += gText_LivestockShop_StatusSpacer;
#if defined(REGION_JP)
                FormatFullWidthDecimal(birthday.GetDay() + 1, number, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                FormatSignedDecimal(birthday.GetDay() + 1, number, 0);
#endif
                ((animal_descriptions[index].text += gText_LivestockShop_StatusSpacer)
                    += number) += gText_LivestockShop_SecondaryDailySellingPrice;
                value = animals[selected_row].price;
#if defined(REGION_JP)
                FormatFullWidthDecimal(value, number, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                FormatSignedDecimal(value, number, 0);
#endif
                (animal_descriptions[index].text += number) += gText_LivestockShop_Currency;
            }
            animal_descriptions[index].ready = true;
        }
        SetShopDescriptionText(this, animal_descriptions[index].text);
        break;
    }
    }
}

u32 YodelRanchShopSceneCore::GetAnimalSalePrice(u32 index, u32 animal_kind) const
{
    u32 price = 3000;
    if (animal_kind == 0)
    {
        switch (save->farm.barn.GetCow(index)->GetProductRank())
        {
        case Livestock::PRODUCT_RANK_0: price = 3000; break;
        case Livestock::PRODUCT_RANK_1: price = 4000; break;
        case Livestock::PRODUCT_RANK_2: price = 5000; break;
#if defined(REGION_JP) && !defined(BUGFIX)
        // JP swaps the gold and platinum sale-price tiers.
        case Livestock::PRODUCT_RANK_4: price = 6000; break;
        case Livestock::PRODUCT_RANK_3: price = 7000; break;
#elif defined(BUGFIX) || defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        case Livestock::PRODUCT_RANK_3: price = 6000; break;
        case Livestock::PRODUCT_RANK_4: price = 7000; break;
#endif
        }
    }
    else if (animal_kind == 1)
    {
        switch (save->farm.barn.GetSheep(index)->GetProductRank())
        {
        case Livestock::PRODUCT_RANK_0: price = 2000; break;
        case Livestock::PRODUCT_RANK_1: price = 2500; break;
        case Livestock::PRODUCT_RANK_2: price = 3000; break;
#if defined(REGION_JP) && !defined(BUGFIX)
        case Livestock::PRODUCT_RANK_4: price = 4000; break;
        case Livestock::PRODUCT_RANK_3: price = 5000; break;
#elif defined(BUGFIX) || defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        case Livestock::PRODUCT_RANK_3: price = 4000; break;
        case Livestock::PRODUCT_RANK_4: price = 5000; break;
#endif
        }
    }
    return price;
}

u32 YodelRanchShopSceneCore::CountPregnantAnimals() const
{
    u32 count = 0;
    for (u32 slot = 0; slot < save->farm.barn.GetCapacity(); ++slot) {
        if (save->farm.barn.GetCow(slot) != nullptr) {
            if (save->farm.barn.GetCow(slot)->IsPregnant())
                ++count;
        } else if (save->farm.barn.GetSheep(slot) != nullptr) {
            if (save->farm.barn.GetSheep(slot)->IsPregnant())
                ++count;
        }
    }
    return count;
}

static inline void AppendLivestockStock(FixedStr<99> & buffer, char const * text, u32 terminator,
    char const * number)
{
    char * destination = &buffer[0];
    char const * source = text;
    // Keep the length operand separate from the name copied by memcpy.
    asm("" : "+l"(source));
    u32 used = strlen(destination);
    char * end = destination + used;
    u32 remaining = FixedStr<99>::MAX_LENGTH - used;
    if (remaining) {
        u32 length = strlen(source);
        if (length > remaining)
            length = remaining;
        memcpy(end, text, length);
        end[length] = terminator;
    }

    buffer.AppendClipped(gText_LivestockShop_BlankLinePair);
    buffer.AppendClipped(gShopCommonOwnedQuantityLabelTextRef);
    buffer.AppendClipped(number);
    buffer.AppendClipped(gShopCommonQuantitySuffixTextRef);
}

enum LivestockShopPhase {
    LIVESTOCK_BROWSE,
    LIVESTOCK_SELL,
    LIVESTOCK_QUANTITY,
    LIVESTOCK_BUY_BELL,
    LIVESTOCK_BUY_ANIMAL,
    LIVESTOCK_NAMED_COW,
    LIVESTOCK_NAMED_SHEEP,
    LIVESTOCK_PURCHASED,
    LIVESTOCK_MESSAGE,
    LIVESTOCK_SOLD,
    LIVESTOCK_CONFIRM_SALE,
    LIVESTOCK_CLOSE,
    LIVESTOCK_START_NAMING
};

struct LivestockShopSelection {
    HardwareBlendOwner fade;
    LivestockShopCatalogEntry entry;

    LivestockShopSelection(HardwareBlendObject * command) : fade(command) {}
};

i32 YodelRanchShopSceneCore::Run()
{
    EnableHardwareForcedBlank(this);
    InitializeShopScreenDisplay(this);
    catalog.PushBack(0);
    catalog.PushBack(1);
    catalog.PushBack(2);
    catalog.PushBack(3);
    catalog.PushBack(4);
    catalog.PushBack(5);

    bool owns_bell = save->farmer.rucksack.GetFirstSlotWithTool(ITEM_TOOL_BELL) != u32(-1);
    if (!save->farmer.held_tool.IsEmpty()) {
        Tool tool = save->farmer.held_tool.GetTool();
        if (tool.GetId() == ITEM_TOOL_BELL)
            owns_bell = true;
    }
    if (save->farm.farm_house.tool_chest.GetFirstSlotWith(ITEM_TOOL_BELL) != u32(-1))
        owns_bell = true;
    if (!owns_bell)
        catalog.PushBack(6);
    catalog.PushBack(7);
    catalog.PushBack(8);

    for (u32 i = 0; i < 9; ++i) {
        LivestockShopCatalogEntry item = gLivestockShopCatalog[i];
        name_tiles[i].Clear();
        if (item.mode != 0 && item.mode != 2)
            name_tiles[i].Draw(item.primary_text);
        u32 tile = i * 24 + 0xD0;
        HardwareDmaQueue * dma = GetHardwareDmaQueue(&state);
        u32 const * tiles = name_tiles[i].tiles;
        // Bind the queue after taking the address of the source tiles.
        HardwareDmaQueue * queue = dma;
        DmaTransferDescriptor transfer;
        queue->PushBack(SetupSaleDma(transfer, tiles, BG_VRAM_TILES[tile], sizeof(name_tiles[i].tiles)));
    }

    // Share one cleared flag across all sixteen cached descriptions.
    bool ready = false;
    for (i32 i = 15; i >= 0; --i)
        animal_descriptions[i].ready = ready;
    i32 row = DrawCatalog();
    SetScrollPosition(scroll.value, scroll_y);
    SetScrollBottomLimit(scroll.value, (row + 8) * 8);
    UpdateDescription(catalog[selected_row]);

    {
        HardwareDisplayRegisterValue control;
        GetHardwareDisplayState(&state)->SetBlendControl(control = BLDCNT_TGT1_ALL);
    }
    LivestockShopSelection selection(new HardwareBlendObject(GetHardwareDisplayState(&state)));
    const i16 fade_step = 0x889;
    selection.fade.Begin(fade_step, 1, 1);
    GetHardwareCommandList(&state)->Append(selection.fade.object);

    bool leaving = false;
    for (;;) {
        UpdateHardwareFrame(this);
        UpdateHardwareInput(&state);
        if (!selection.fade.IsQueued()) {
            if (leaving)
                return -1;

            switch (phase) {
            case LIVESTOCK_BROWSE: {
                if (previous_selected_row != static_cast<i32>(selected_row))
                    UpdateDescription(catalog[selected_row]);
                previous_selected_row = selected_row;
                UpdateShopInputState(this, catalog.Size());
                if (confirm_ready) {
                    LivestockShopCatalogEntry & item = selection.entry;
                    u32 product = catalog[selected_row];
                    item = gLivestockShopCatalog[product];
                    u32 available;
                    switch (item.mode) {
                    case 0: {
                        GameStateSaveImage * game = save;
                        // Keep the balance in r2 and the save pointer live for the barn check.
                        register u32 balance asm("r2") = game->money_account.GetBalance();
                        asm("" : "+r"(game) : "r"(balance));
                        u32 insufficient = (balance < selection.entry.price);
                        // The successful purchase path reuses the zero comparison result as the terminator.
                        u8 terminator = insufficient;

                        if (insufficient) {
                            SetShopMessageText(this, gText_LivestockShop_InsufficientGold);
                            dialog.ShowPortrait(TALK_PORTRAIT_BARLEY_NORMAL);
                            phase = LIVESTOCK_MESSAGE;
                        } else if (game->farm.barn.GetStoredBushelCount() >= 999) {
                            SetShopMessageText(this, gText_LivestockShop_FeedBinFull);
                            phase = LIVESTOCK_MESSAGE;
                        } else {
                            available = 999 - save->farm.barn.GetStoredBushelCount();
                            char number[16];
#if defined(REGION_JP)
                            FormatFullWidthDecimal(save->farm.barn.GetStoredBushelCount(), number, 7);
#else
                            FormatSignedDecimal(save->farm.barn.GetStoredBushelCount(), number, 7);
#endif
                            Article fodder(selection.entry.code);
                            // Hold the buffer in r4 across the name lookup.
                            register FixedStr<99> * target asm("r4") = &purchase_description;
                            asm("" : "+l"(target));
                            FixedStr<99> & buffer = *target;
                            buffer[0] = terminator;
                            AppendLivestockStock(buffer, fodder.GetName(), terminator, number);
                            SetShopDescriptionText(this, purchase_description);
                            quantity_selector.Configure(selection.entry.price, available, 5);
                            phase = LIVESTOCK_QUANTITY;
                        }
                        break;
                    }
                    case 2: {
                        GameStateSaveImage * game = save;
                        u32 balance = game->money_account.GetBalance();
                        u32 insufficient = (balance < selection.entry.price);
                        if (insufficient) {
                            SetShopMessageText(this, gText_LivestockShop_InsufficientGold);
                            dialog.ShowPortrait(TALK_PORTRAIT_BARLEY_NORMAL);
                            phase = LIVESTOCK_MESSAGE;
                        } else {
                            switch (product) {
                            case 3:
                            case 4:
                            case 5: {
                                u32 hand_space = 0;
                                u32 bag_space = save->farmer.rucksack.GetAvailableSpaceForTool(ITEM_TOOL_ANIMAL_MEDICINE);
                                if (save->farmer.held_tool.IsEmpty()) {
                                    hand_space = 99;
                                } else {
                                    Tool held = save->farmer.held_tool.GetTool();
                                    bool matches = (held.GetId() == selection.entry.code);
                                    if (matches && save->farmer.held_tool.GetAmount() != 99)
                                        hand_space = 99 - save->farmer.held_tool.GetAmount();
                                }
                                available = bag_space + hand_space
                                    + save->farm.farm_house.tool_chest.GetAvailableSpaceFor(selection.entry.code);
                                if (available == 0) {
                                    SetShopMessageText(this, gText_LivestockShop_InventoryFull);
                                    dialog.ShowPortrait(TALK_PORTRAIT_BARLEY_NORMAL);
                                    phase = LIVESTOCK_MESSAGE;
                                } else {
                                    u32 packed = save->farmer.rucksack.GetAmountOfTool(selection.entry.code);
                                    u32 in_hand = 0;
                                    u32 stored = save->farm.farm_house.tool_chest.GetAmountOf(selection.entry.code);
                                    if (!save->farmer.held_tool.IsEmpty()) {
                                        Tool held = save->farmer.held_tool.GetTool();
                                        bool matches = (held.GetId() == selection.entry.code);
                                        if (matches)
                                            in_hand = save->farmer.held_tool.GetAmount();
                                    }
                                    char number[12];
#if defined(REGION_JP)
                                    FormatFullWidthDecimal(packed + in_hand + stored, number, 7);
#else
                                    FormatSignedDecimal(packed + in_hand + stored, number, 7);
#endif
                                    Tool tool(selection.entry.code);
                                    // Hold the buffer in r4 across the name lookup.
                                    register FixedStr<99> * target asm("r4") = &purchase_description;
                                    asm("" : "+l"(target));
                                    FixedStr<99> & buffer = *target;
                                    buffer.Clear();
                                    AppendLivestockStock(buffer, tool.GetName(), 0, number);
                                    SetShopDescriptionText(this, purchase_description);
                                    quantity_selector.Configure(selection.entry.price, available, 5);
                                    phase = LIVESTOCK_QUANTITY;
                                }
                                break;
                            }
                            case 6:
                                phase = LIVESTOCK_BUY_BELL;
                                break;
                            }
                        }
                        break;
                    }
                    case 1: {
                        GameStateSaveImage * game = save;
                        // Keep the balance in r2 and the save pointer live for the barn check.
                        register u32 balance asm("r2") = game->money_account.GetBalance();
                        asm("" : "+r"(game) : "r"(balance));
                        u32 insufficient = (balance < selection.entry.price);
                        if (insufficient) {
                            SetShopMessageText(this, gText_LivestockShop_InsufficientGold);
                            dialog.ShowPortrait(TALK_PORTRAIT_BARLEY_NORMAL);
                            phase = LIVESTOCK_MESSAGE;
                        } else {
                            u32 capacity = game->farm.barn.GetCapacity();
                            u32 occupied = save->farm.barn.CountBarnAnimals();
                            u32 pregnant = CountPregnantAnimals();
                            if (capacity - occupied == pregnant) {
                                SetShopMessageText(this, gText_LivestockShop_BarnFull);
                                phase = LIVESTOCK_MESSAGE;
                            } else {
                                SetShopMessageText(this, gText_LivestockShop_NameAnimalPrompt);
                                dialog.ShowPortrait(TALK_PORTRAIT_BARLEY_HAPPY);
                                phase = LIVESTOCK_BUY_ANIMAL;
                            }
                        }
                        break;
                    }
                    case 3: {
                        i32 animal_kind = selection.entry.code;
                        i32 empty = -1;
                        u32 i;
                        i32 contest;
                        // Keep the sale row in r9 across the animal and price lookups.
                        register u32 slot asm("r9");
                        for (i32 j = 15; j >= 0; --j)
                            animals[j].animal_index = empty;
                        if (animal_kind == 7) {
                            contest = save->farm.barn.GetContestAnimalIndex();
                            for (i = 0; i < save->farm.barn.GetCapacity(); ++i) {
                                if (contest == -1 || i != contest) {
                                    Cow * cow = save->farm.barn.GetCow(i);
                                    if (cow && !cow->IsPregnant() && cow->GetGrowthStage() == Cow::STAGE_2)
                                        break;
                                }
                            }
                            if (i == save->farm.barn.GetCapacity()) {
                                SetShopMessageText(this, gText_LivestockShop_NoCowsToSell);
                                phase = LIVESTOCK_MESSAGE;
                            } else {
                                u32 * first = animal_menu.Begin();
                                // Take the iterator range before reloading the list size.
                                u32 * last = animal_menu.End();
                                asm("" : : : "memory");
                                animal_menu.count -= last - first;
                                slot = 0;
                                for (i = 0; i < save->farm.barn.GetCapacity(); ++i) {
                                    if (contest == -1 || i != contest) {
                                        Cow * cow = save->farm.barn.GetCow(i);
                                        if (!cow || cow->IsPregnant())
                                            continue;
                                        // Leave r4 available for the sale entry offset after the growth check.
                                        asm("" : : : "r4");
                                        if (cow->GetGrowthStage() == Cow::STAGE_2) {
                                            animal_menu.PushBack(9);
                                            // Keep the unscaled row in r5 through the index store.
                                            register u32 cursor_index asm("r5") = slot;
                                            u32 index = cursor_index;
                                            animals[index].animal_index = i;
                                            asm("" : : "r"(cursor_index));
                                            animals[index].price = GetAnimalSalePrice(i, 0);
                                            ++slot;
                                        }
                                    }
                                }
                                ClearScrollBuffer(scroll.value);
                                row = DrawAnimalSaleList(30);
                                scroll_y = 0;
                                cursor.y = 40;
                                ResetScrollPosition(scroll.value, scroll_y);
                                SetScrollBottomLimit(scroll.value, (row + 8) * 8);
                                selected_row = 0;
                                previous_selected_row = -1;
                                phase = LIVESTOCK_SELL;
                            }
                        } else {
                            contest = save->farm.barn.GetContestAnimalIndex();
                            for (i = 0; i < save->farm.barn.GetCapacity(); ++i) {
                                if (contest == -1 || i != contest) {
                                    Sheep * sheep = save->farm.barn.GetSheep(i);
                                    if (sheep && !sheep->IsPregnant() && sheep->GetGrowthStage() == Sheep::STAGE_1)
                                        break;
                                }
                            }
                            if (i == save->farm.barn.GetCapacity()) {
                                SetShopMessageText(this, gText_LivestockShop_NoSheepToSell);
                                phase = LIVESTOCK_MESSAGE;
                            } else {
                                u32 * first = animal_menu.Begin();
                                // Take the iterator range before reloading the list size.
                                u32 * last = animal_menu.End();
                                asm("" : : : "memory");
                                animal_menu.count -= last - first;
                                slot = 0;
                                for (i = 0; i < save->farm.barn.GetCapacity(); ++i) {
                                    if (save->farm.barn.GetContestAnimalIndex() == -1
                                        || i != save->farm.barn.GetContestAnimalIndex()) {
                                        Sheep * sheep = save->farm.barn.GetSheep(i);
                                        if (!sheep || sheep->IsPregnant())
                                            continue;
                                        // Leave r4 available for the sale entry offset after the growth check.
                                        asm("" : : : "r4");
                                        if (sheep->GetGrowthStage() == Sheep::STAGE_1) {
                                            animal_menu.PushBack(10);
                                            // Keep the unscaled row in r5 through the index store.
                                            register u32 cursor_index asm("r5") = slot;
                                            u32 index = cursor_index;
                                            animals[index].animal_index = i;
                                            asm("" : : "r"(cursor_index));
                                            animals[index].price = GetAnimalSalePrice(i, 1);
                                            ++slot;
                                        }
                                    }
                                }
                                ClearScrollBuffer(scroll.value);
                                row = DrawAnimalSaleList(31);
                                scroll_y = 0;
                                cursor.y = 40;
                                ResetScrollPosition(scroll.value, scroll_y);
                                SetScrollBottomLimit(scroll.value, (row + 8) * 8);
                                selected_row = 0;
                                previous_selected_row = -1;
                                phase = LIVESTOCK_SELL;
                            }
                        }
                        break;
                    }
                    }
                } else if (static_cast<u16>(GetHardwarePressedKeys(&state) & B_BUTTON)) {
                    if (has_purchased)
                        SetShopMessageText(this, gText_LivestockShop_ComeAgain);
                    else
                        SetShopMessageText(this, gText_LivestockShop_PurchaseConfirmation);
                    dialog.ShowPortrait(TALK_PORTRAIT_BARLEY_NORMAL);
                    phase = LIVESTOCK_CLOSE;
                }
                break;
            }
            case LIVESTOCK_SELL:
                if (previous_selected_row != static_cast<i32>(selected_row))
                    UpdateDescription(animal_menu[selected_row]);
                previous_selected_row = selected_row;
                UpdateShopInputState(this, animal_menu.Size());
                if (confirm_ready) {
                    char price[12];
                    description.Clear();
#if defined(REGION_JP)
                    FormatFullWidthDecimal(animals[selected_row].price, price, 0);
                    FixedStr<127> & prompt = description;
                    prompt += price;
                    prompt += gText_LivestockShop_PricePrompt;
#else
                    FormatSignedDecimal(animals[selected_row].price, price, 0);
                    FixedStr<127> & prompt = description;
                    prompt += gText_LivestockShop_PricePrompt;
                    prompt += price;
                    prompt += gText_LivestockShop_PricePrompt_2;
#endif
                    SetUiWindowPromptChoices(&dialog, description, gText_LivestockShop_Yes,
                        gText_LivestockShop_No, 0, 0, nullptr);
                    dialog.ShowPortrait(TALK_PORTRAIT_BARLEY_NORMAL);
                    phase = LIVESTOCK_CONFIRM_SALE;
                } else if (cancel_ready) {
                    ClearScrollBuffer(scroll.value);
                    row = DrawCatalog();
                    scroll_y = 0;
                    cursor.y = 40;
                    ResetScrollPosition(scroll.value, scroll_y);
                    SetScrollBottomLimit(scroll.value, (row + 8) * 8);
                    phase = LIVESTOCK_BROWSE;
                    selected_row = 0;
                    previous_selected_row = -1;
                }
                break;
            case LIVESTOCK_QUANTITY:
                if (GetHardwarePressedKeys(&state) & A_BUTTON) {
                    u32 amount = quantity_selector.GetQuantity();
                    quantity_selector.Hide();
                    LivestockShopCatalogEntry & item = selection.entry;
                    item = gLivestockShopCatalog[catalog[selected_row]];
                    SubtractMoneyFromAccount(&save->money_account, amount * item.price);
                    DrawShopMoney(this);
                    phase = LIVESTOCK_PURCHASED;

                    u32 product = catalog[selected_row];
                    if (product == 0) {
                        save->farm.barn.AddStoredBushels(amount);
                        SetShopMessageText(this, gText_LivestockShop_FeedPurchaseComplete);
                    } else {
                        switch (product) {
                        case 3:
                        case 4:
                        case 5: {
                            bool received = false;
                            if (save->farmer.held_tool.IsEmpty()) {
                                if (amount > 99)
                                    amount = 99;
                                save->farmer.held_tool = ToolStack(Tool(selection.entry.code), amount);
                                amount = 0;
                                received = true;
                            } else {
                                Tool held = save->farmer.held_tool.GetTool();
                                bool matches = (held.GetId() == selection.entry.code);
                                if (matches && save->farmer.held_tool.GetAmount() != 99) {
                                    u32 count = 99 - save->farmer.held_tool.GetAmount();
                                    if (amount < count)
                                        count = amount;
                                    save->farmer.held_tool.AddAmount(count);
                                    amount -= count;
                                    received = true;
                                }
                            }
                            if (amount) {
                                u32 rest = save->farmer.rucksack.AddAmountOfTool(selection.entry.code, amount);
                                if (amount != rest)
                                    received = true;
                                amount = rest;
                            }
                            if (amount) {
                                save->farm.farm_house.tool_chest.AddAmountOf(selection.entry.code, amount);
                                if (received)
                                    SetShopMessageText(this, gText_LivestockShop_PurchaseDeliveryPartial);
                                else
                                    SetShopMessageText(this, gText_LivestockShop_PurchaseDeliveryAll);
                            } else {
                                SetShopMessageText(this, gText_LivestockShop_PurchaseComplete);
                            }
                            break;
                        }
                        }
                    }
                    has_purchased = true;
                    dialog.ShowPortrait(TALK_PORTRAIT_BARLEY_NORMAL);
                } else if (static_cast<u16>(GetHardwarePressedKeys(&state) & B_BUTTON)) {
                    quantity_selector.Hide();
                    phase = LIVESTOCK_BROWSE;
                    previous_selected_row = -1;
                } else if (quantity_selector.IsActive()) {
                    quantity_selector.Update();
                }
                break;
            case LIVESTOCK_BUY_BELL: {
                LivestockShopCatalogEntry * bell = &selection.entry;
                *bell = gLivestockShopCatalog[catalog[selected_row]];
                if (save->farmer.held_tool.IsEmpty()) {
                    save->farmer.held_tool = ToolStack(Tool(ITEM_TOOL_BELL), 1);
                    SetShopMessageText(this, gText_LivestockShop_PurchaseComplete);
                } else {
                    // Keep the catalog entry address live through the held-tool test.
                    asm("" : : "r"(bell));
                    if (save->farmer.rucksack.GetAvailableSpaceForTool(ITEM_TOOL_BELL)) {
                        save->farmer.rucksack.AddAmountOfTool(ITEM_TOOL_BELL, 1);
                        SetShopMessageText(this, gText_LivestockShop_PurchaseComplete);
                    } else if (!save->farm.farm_house.tool_chest.GetAvailableSpaceFor(ITEM_TOOL_BELL)) {
                        SetShopMessageText(this, gText_LivestockShop_InventoryFull);
                        dialog.ShowPortrait(TALK_PORTRAIT_BARLEY_NORMAL);
                        phase = LIVESTOCK_MESSAGE;
                        break;
                    } else {
                        save->farm.farm_house.tool_chest.AddAmountOf(ITEM_TOOL_BELL, 1);
                        SetShopMessageText(this, gText_LivestockShop_PurchaseDeliveryAll);
                    }
                }
                SubtractMoneyFromAccount(&save->money_account, selection.entry.price);
                DrawShopMoney(this);
                has_purchased = true;
                dialog.ShowPortrait(TALK_PORTRAIT_BARLEY_NORMAL);
                // Remove the two sale rows and the bell, reloading the list size after each pop.
                if (catalog.count)
                    --catalog.count;
                asm("" : : : "memory");
                if (catalog.count)
                    --catalog.count;
                asm("" : : : "memory");
                if (catalog.count)
                    --catalog.count;
                catalog.PushBack(7);
                catalog.PushBack(8);
                ClearScrollBuffer(scroll.value);
                row = DrawCatalog();
                scroll_y = 0;
                cursor.y = 40;
                ResetScrollPosition(scroll.value, scroll_y);
                SetScrollBottomLimit(scroll.value, (row + 8) * 8);
                // Take the phase address before clearing the selection.
                i32 * next = &phase;
                selected_row = 0;
                previous_selected_row = -1;
                *next = LIVESTOCK_PURCHASED;
                break;
            }
            case LIVESTOCK_BUY_ANIMAL:
                if (dialog_state == 3) {
                    LivestockShopCatalogEntry & item = selection.entry;
                    item = gLivestockShopCatalog[catalog[selected_row]];
                    SubtractMoneyFromAccount(&save->money_account, item.price);
                    DrawShopMoney(this);
                    i32 slot;
                    if (item.code == 1) {
                        ActorLocation location(Location(MAP_BARN, 110, 110), 0);
                        Cow cow(gText_LivestockShop_Empty, location, 14, 14);
                        slot = save->farm.barn.InsertCow(cow);
                        if (slot == -1) {
                            phase = LIVESTOCK_PURCHASED;
                            break;
                        }
                        naming_animal_kind = 0;
                        HardwareBlendObject * fade = selection.fade.object;
                        // Load the blend object before the fade step.
                        u32 step = 0x889;
                        fade->blend.End(step, 1, 1);
                        GetHardwareCommandList(&state)->Append(selection.fade.object);
                        phase = LIVESTOCK_START_NAMING;
                        naming_animal_index = slot;
                    } else if (item.code == 2) {
                        Sheep sheep(gText_LivestockShop_Empty, ActorLocation(Location(MAP_BARN, 130, 130), 0), 14, 14);
                        slot = save->farm.barn.InsertSheep(sheep);
                        if (slot == -1) {
                            phase = LIVESTOCK_PURCHASED;
                            break;
                        }
                        naming_animal_kind = 1;
                        HardwareBlendObject * fade = selection.fade.object;
                        // Load the blend object before the fade step.
                        u32 step = 0x889;
                        fade->blend.End(step, 1, 1);
                        GetHardwareCommandList(&state)->Append(selection.fade.object);
                        phase = LIVESTOCK_START_NAMING;
                        naming_animal_index = slot;
                    }
                }
                break;
            case LIVESTOCK_NAMED_COW:
            case LIVESTOCK_NAMED_SHEEP:
                SetShopMessageText(this, gText_LivestockShop_AnimalPurchaseComplete);
                dialog.ShowPortrait(TALK_PORTRAIT_BARLEY_NORMAL);
                has_purchased = true;
                phase = LIVESTOCK_PURCHASED;
                break;
            case LIVESTOCK_PURCHASED:
                if (dialog_state == 3) {
                    SetShopMessageText(this, gText_LivestockShop_PurchaseMorePrompt);
                    dialog.ShowPortrait(TALK_PORTRAIT_BARLEY_NORMAL);
                    phase = LIVESTOCK_MESSAGE;
                }
                break;
            case LIVESTOCK_MESSAGE:
                if (dialog_state == 3) {
                    previous_selected_row = -1;
                    HideUiWindowPortrait(&dialog);
                    phase = LIVESTOCK_BROWSE;
                }
                break;
            case LIVESTOCK_SOLD:
                if (dialog_state == 3) {
                    ClearScrollBuffer(scroll.value);
                    row = DrawCatalog();
                    scroll_y = 0;
                    cursor.y = 40;
                    ResetScrollPosition(scroll.value, scroll_y);
                    SetScrollBottomLimit(scroll.value, (row + 8) * 8);
                    selected_row = 0;
                    previous_selected_row = -1;
                    SetShopMessageText(this, gText_LivestockShop_PurchaseMorePrompt);
                    dialog.ShowPortrait(TALK_PORTRAIT_BARLEY_NORMAL);
                    phase = LIVESTOCK_MESSAGE;
                }
                break;
            case LIVESTOCK_CONFIRM_SALE:
                if (dialog_state == 3) {
                    switch (dialog.GetChoiceResult()) {
                    case 1: {
                        // Take a copy before crediting the account and removing the animal.
                        YodelRanchAnimalSaleEntry sale;
                        sale = animals[selected_row];
                        AddMoneyToAccount(&save->money_account, sale.price);
                        DrawShopMoney(this);
                        save->farm.barn.Remove(sale.animal_index);
                        description = gText_LivestockShop_Empty;
                        description += gText_LivestockShop_PurchaseDeclinedPrefix;
                        char const * name = save->farm.GetName();
                        FixedStr<127> & line = description;
#if defined(REGION_DE)
                        char const * length_source = name;
                        // Reserve r8 for the destination while appending the German line break.
                        asm("" : : : "r8");
#else
                        // Keep the length pointer in r8 across the destination length check.
                        register char const * length_source asm("r8") = name;
#endif
                        asm("" : "+r"(length_source) : "r"(&line));
                        char * start = &line[0];
                        u32 used = strlen(start);
                        char * end = start + used;
                        u32 space = FixedStr<127>::MAX_LENGTH - used;
                        if (space) {
                            u32 length = strlen(length_source);
                            if (length > space)
                                length = space;
                            memcpy(end, name, length);
                            end[length] = 0;
                        }
#if defined(REGION_DE)
                        line += gText_LivestockShop_AnimalDeliveryLineBreak;
#endif
                        description += gText_LivestockShop_AnimalDelivery;
                        SetShopMessageText(this, description);
                        dialog.ShowPortrait(TALK_PORTRAIT_BARLEY_HAPPY);
                        phase = LIVESTOCK_SOLD;
                        has_purchased = true;
                        break;
                    }
                    case 2:
                        HideUiWindowPortrait(&dialog);
                        phase = LIVESTOCK_SELL;
                        previous_selected_row = -1;
                        break;
                    }
                }
                break;
            case LIVESTOCK_CLOSE:
                if (dialog_state == 3 && !selection.fade.IsQueued()) {
                    leaving = true;
                    selection.fade.End(fade_step, 1, 1);
                    GetHardwareCommandList(&state)->Append(selection.fade.object);
                }
                break;
            case LIVESTOCK_START_NAMING:
                if (!selection.fade.IsQueued())
                    return naming_animal_index;
                break;
            }
        }
        UpdateShopScreenDisplay(this);
    }
}

YodelRanchShopScene::YodelRanchShopScene(SceneTransitionOwner next, GameStateSaveImage * image, u32 input)
    : core(new YodelRanchShopSceneCore(image, input)), continuation(next), unk_0C(input), save(image)
{
}

YodelRanchShopScene::~YodelRanchShopScene()
{
}

SceneTransitionOwner YodelRanchShopScene::Run()
{
    i32 result = core.value->Run();
    if (result != -1) {
        u32 selection = core.value->GetAnimalChoice();
        MaryNameEntryKind kind = selection != 0 ? NAME_ENTRY_SHEEP : NAME_ENTRY_COW;
        SceneTransitionOwner next(new YodelRanchShopTransition(continuation, save,
            selection != 0 ? 2 : 1));
        return SceneTransitionOwner(new SavedNameEntryTransition(next, save, kind, result));
    }
    return continuation;
}

/*
 * The source order is the ROM order: menu text, catalog, status text, then
 * dialogue text.  Regional prose lives in text; these includes deliberately
 * make one physical source object so the catalog stays between its text groups.
 */
#include FOMT_TEXT_INCLUDE(scene_yodel_ranch_shop_1.cc)

LivestockShopCatalogEntry const gLivestockShopCatalog[] = {
    { 0x5B, gText_LivestockShop_Empty    , 20  , gText_LivestockShop_Empty    , 0 },
#if defined(REGION_DE)
    { 0x01, gText_LivestockShop_BuyCow   , 5000, gText_LivestockShop_BuyCow_2 , 1 },
#elif defined(REGION_JP) || defined(REGION_US) || defined(REGION_EU)
    { 0x01, gText_LivestockShop_BuyCow   , 5000, gText_LivestockShop_BuyCow   , 1 },
#endif
    { 0x02, gText_LivestockShop_BuySheep , 4000, gText_LivestockShop_BuySheep , 1 },
    { 0x30, gText_LivestockShop_Empty    , 3000, gText_LivestockShop_Empty    , 2 },
    { 0x31, gText_LivestockShop_Empty    , 3000, gText_LivestockShop_Empty    , 2 },
    { 0x4A, gText_LivestockShop_Empty    , 1000, gText_LivestockShop_Empty    , 2 },
    { 0x49, gText_LivestockShop_Empty    , 500 , gText_LivestockShop_Empty    , 2 },
    { 0x07, gText_LivestockShop_SellCow  , 0   , gText_LivestockShop_SellCow  , 3 },
    { 0x08, gText_LivestockShop_SellSheep, 0   , gText_LivestockShop_SellSheep, 3 },
    { 0x09, gText_LivestockShop_Empty    , 0   , gText_LivestockShop_Empty    , 4 },
    { 0x0A, gText_LivestockShop_Empty    , 0   , gText_LivestockShop_Empty    , 4 },
};

#include FOMT_TEXT_INCLUDE(scene_yodel_ranch_shop_2.cc)
