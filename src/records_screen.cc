#include "records_screen.hh"
#include "scroll_menu_rows.hh"
#include "config.h"
#include "game_state.hh"
#include "scroll_state.hh"
#include "font_draw.hh"
#include "font_decimal.hh"
#include "item.hh"

#include <new>

extern "C" u8 const gCommonIndexedResourceArchive[];
extern "C" u8 const gActorIndexedResourceArchive[];
extern "C" u8 const gAnimalFestivalIcon09Tiles[];
extern "C" u16 const gAnimalFestivalIcon09Palette[];
extern "C" u8 const gAdultChickenIconTiles[];
extern "C" u16 const gAdultChickenIconPalette[];
extern "C" u8 const gAdultCowIconTiles[];
extern "C" u16 const gAdultCowIconPalette[];
extern "C" u8 const gAdultSheepIconTiles[];
extern "C" u16 const gAdultSheepIconPalette[];

EC void AppendRecordsScreenSpriteRow(RecordsScreenPage * page, i32 x, i32 y,
    u8 const * tiles, u16 const * palette);

inline void RecordsScreenPageList::Push(RecordsScreenPageEntry const & entry)
{
    if (count < CAPACITY) {
        new (End()) RecordsScreenPageEntry(entry);
        ++count;
    }
}

RecordsScreenCore::RecordsScreenCore(GameStateSaveImage * image)
    : ScrollMenu(0), save(image), pages()
{
    RecordsScreenPageEntry entry;
    entry.Clear();
    entry.page = PAGE_SHIPPING;
    pages.Push(entry);
    entry.page = PAGE_FISHING;
    pages.Push(entry);
    entry.page = PAGE_OTHER;
    pages.Push(entry);
    selected_page = 0;
    SelectPage(pages[0].page);
}


RecordsScreenPage::RecordsScreenPage(ScrollMenu * menu, GameStateSaveImage * image,
    u32 rows, char const * title)
    : ScrollMenuPage(menu, image, rows, title)
{
}

RecordsScreenPage::~RecordsScreenPage()
{
}

u32 RecordsScreenPage::Draw()
{
    u32 index = 0;
    while (text_rows[index].y >= 0 && text_rows[index].y + 48 < scroll_position) {
        text_rows[index].rendered = false;
        ++index;
    }
    for (; text_rows[index].y >= 0; ++index) {
        if (text_rows[index].y <= scroll_position + 160) {
            if (!text_rows[index].rendered) {
                u32 buffer = text_rows[index].buffer_index;
                text_buffers[buffer].Clear();
                text_buffers[buffer].DrawString(0, 0, text_rows[index].text);
                text_rows[index].rendered = true;
            }
        } else {
            text_rows[index].rendered = false;
        }
    }
    ScrollMenuPage::Draw();
    return 1;
}

ShippingRecordsPage::ShippingRecordsPage(ScrollMenu * menu, GameStateSaveImage * image)
    : RecordsScreenPage(menu, image, 416, gText_Records_NumberShipped)
{
    enum {
        SuffixTile = 56,
        NumberTile = 288,
        TextTile   = 384
    };

    shipped_count_suffix.DrawString(0, 0, gText_Records_ShippedCountSuffix);
    QueueReportTransfer(GetHardwareDmaQueue(&this->menu->state), shipped_count_suffix.TileData(),
        BG_VRAM_TILES[SuffixTile], shipped_count_suffix.TileBytes());

    IndexedResourceArchive archive(gCommonIndexedResourceArchive);
    ScrollState * state = scroll.value;
    i32 y = 4;
    u32 text_index = 0;
    for (i32 i = 0; i < NUM_PRODUCTS; ++i) {
        // Keep the product ID live across the icon lookup and row insertion.
        i32 const product_id = i;
        if (!save_image->farm.shipping_bin.IsDisplayEnabled(product_id))
            continue;

        ScrollMenuSpriteRow sprite;
        sprite.y = y * 8;
        sprite.x = 8;
        u16 const icon = Product(i).GetIconId();
        IndexedResourceGroupResult group = ResolveIndexedResourceGroup(&archive, icon);
        sprite.tiles = group.tiles.GetData()->bytes;
        sprite.palette = group.palettes.GetData()->colors;
        sprites.PushBack(sprite);

        RecordsScreenTextRow row;
        row.y = y * 8;
        row.text = Product(product_id).GetName();
        u32 const buffer_index = text_index & 7;
        row.buffer_index = buffer_index;
        text_rows[text_index] = row;

        ScrollMenuTransferRow transfer;
        transfer.y = y * 8;
        transfer.source = text_buffers[buffer_index].TileData();
        u32 const tile = TextTile + buffer_index * RecordsScreenTextTileBuffer::TileCount;
        Fill2DGfxTilemapRect(&state->rows[y][4],
            tile, RecordsScreenTextTileBuffer::TileWidth, 2, 0, 32);
        transfer.destination = BG_VRAM_TILES[tile];
        transfer.size = text_buffers[buffer_index].TileBytes();
        transfers.PushBack(transfer);

        u32 shipped = 0;
        if (save_image->farm.shipping_bin.IsDisplayEnabled(product_id))
            shipped = save_image->farm.shipping_bin.GetAmountShipped(product_id);
#if defined(REGION_JP)
        DrawDecimalTo2x2Tilemap(shipped, &state->rows[y + 2][25], NumberTile, 0, 32);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        DrawDecimalTo1x2Tilemap(shipped, &state->rows[y + 2][25], NumberTile, 0, 32);
#endif
        Fill2DGfxTilemapRect(&state->rows[y + 2][26],
            SuffixTile, shipped_count_suffix.TileWidth, 2, 0, 32);
        y += 4;
        ++text_index;
    }

    SetScrollBottomLimit(scroll.value, static_cast<i16>(y * 8));
}

u32 ShippingRecordsPage::Draw()
{
    RecordsScreenPage::Draw();
    return 1;
}

FishingRecordsPage::FishingRecordsPage(ScrollMenu * menu, GameStateSaveImage * image)
    : RecordsScreenPage(menu, image, 417, gText_Records_Fishing)
{
    enum {
        NameTile           = 56,
        MaximumSizeTile    = NameTile + name_heading.TileCount,
        ResultsTile        = MaximumSizeTile + maximum_size_heading.TileCount,
        FishUnitTile       = ResultsTile + results_heading.TileCount,
        MeterUnitTile      = FishUnitTile + fish_unit.TileCount,
        CentimeterUnitTile = MeterUnitTile + meter_unit.TileCount,
        CountSuffixTile    = CentimeterUnitTile + centimeter_unit.TileCount,
#if defined(REGION_DE)
        FishUnitColumn     = 25,
#elif defined(REGION_JP) || defined(REGION_US) || defined(REGION_EU)
        FishUnitColumn     = 26,
#endif
        NumberTile         = 288,
        FishNameTile       = 384,
        NameColumnWidth    = 17
    };

    name_heading.DrawString(0, 0, gText_Records_Name);
    QueueReportTransfer(GetHardwareDmaQueue(&this->menu->state), name_heading.TileData(),
        BG_VRAM_TILES[NameTile], name_heading.TileBytes());

    maximum_size_heading.DrawString(0, 0, gText_Records_MaximumSize);
    QueueReportTransfer(GetHardwareDmaQueue(&this->menu->state), maximum_size_heading.TileData(),
        BG_VRAM_TILES[MaximumSizeTile], maximum_size_heading.TileBytes());

    results_heading.DrawString(0, 0, gText_Records_Results);
    QueueReportTransfer(GetHardwareDmaQueue(&this->menu->state), results_heading.TileData(),
        BG_VRAM_TILES[ResultsTile], results_heading.TileBytes());

    fish_unit.DrawString(0, 0, gText_Records_FishUnit);
    QueueReportTransfer(GetHardwareDmaQueue(&this->menu->state), fish_unit.TileData(),
        BG_VRAM_TILES[FishUnitTile], fish_unit.TileBytes());

    meter_unit.DrawString(0, 0, gText_Records_MeterUnit);
    QueueReportTransfer(GetHardwareDmaQueue(&this->menu->state), meter_unit.TileData(),
        BG_VRAM_TILES[MeterUnitTile], meter_unit.TileBytes());

    centimeter_unit.DrawString(0, 0, gText_Records_CentimeterUnit);
    QueueReportTransfer(GetHardwareDmaQueue(&this->menu->state), centimeter_unit.TileData(),
        BG_VRAM_TILES[CentimeterUnitTile], centimeter_unit.TileBytes());

    count_suffix.DrawString(0, 0, gText_Records_ShippedCountSuffix);
    QueueReportTransfer(GetHardwareDmaQueue(&this->menu->state), count_suffix.TileData(),
        BG_VRAM_TILES[CountSuffixTile], count_suffix.TileBytes());

    IndexedResourceArchive archive(gCommonIndexedResourceArchive);
    i32 y = 4;
    u32 text_index = 0;
    for (i32 i = 0; i < FISHING_RECORD_COUNT; ++i) {
        ScrollState * state = scroll.value;
        // Keep the record ID live across the sprite and text queue updates.
        i32 const fish = i;
        if (save_image->fishing_records.GetCatchCount(fish) == 0)
            continue;

        if (i >= FISHING_RECORD_JAPANESE_HUCHEN) {
            ScrollMenuSpriteRow sprite;
            sprite.y = y * 8;
            sprite.x = 16;
            u16 const icon = save_image->fishing_records.GetKingFishIconId(fish);
            IndexedResourceGroupResult group = ResolveIndexedResourceGroup(&archive, icon);
            sprite.tiles = group.tiles.GetData()->bytes;
            sprite.palette = group.palettes.GetData()->colors;
            AppendReportRow(&sprites, sprite);
        } else {
            Fill2DGfxTilemapRect(&state->rows[y][2], NameTile, name_heading.TileWidth, 2, 0, 32);
        }

        RecordsScreenTextRow label;
        label.y = y * 8;
        FixedStr<20> const name(save_image->fishing_records.GetName(fish));
        // A separate pointer lets agbcp address the name directly in the padding loop.
        char const * text = name;
        for (u32 pad = 0; pad < NameColumnWidth - strlen(text); ++pad)
            label.text += gText_Records_Separator;
        label.text += name;
        u32 const buffer_index = text_index & 7;
        label.buffer_index = buffer_index;
        text_rows[text_index] = label;

        ScrollMenuTransferRow transfer;
        transfer.y = y * 8;
        transfer.source = text_buffers[buffer_index].TileData();
        u32 const tile = FishNameTile + buffer_index * RecordsScreenTextTileBuffer::TileCount;
        Fill2DGfxTilemapRect(&state->rows[y][11],
            tile, RecordsScreenTextTileBuffer::TileWidth, 2, 0, 32);
        transfer.destination = BG_VRAM_TILES[tile];
        transfer.size = text_buffers[buffer_index].TileBytes();
        AppendReportRow(&transfers, transfer);

        i32 const middle = y + 2;
        Fill2DGfxTilemapRect(&state->rows[middle][2],
            MaximumSizeTile, maximum_size_heading.TileWidth, 2, 0, 32);
        u32 length = save_image->fishing_records.GetMaximumSize(fish);
        if (length != 0) {
            i32 column = 24;
            u32 const centimeters = length % 100;
            if (centimeters != 0) {
#if defined(REGION_JP)
                DrawDecimalTo2x2Tilemap(centimeters, &state->rows[middle][column - 1], NumberTile, 0, 32);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                DrawDecimalTo1x2Tilemap(centimeters, &state->rows[middle][column - 1], NumberTile, 0, 32);
#endif
                Fill2DGfxTilemapRect(&state->rows[middle][column],
                    CentimeterUnitTile, centimeter_unit.TileWidth, 2, 0, 32);
                column = 18;
            }
            u32 const meters = length / 100;
            if (meters != 0) {
#if defined(REGION_JP)
                DrawDecimalTo2x2Tilemap(meters, &state->rows[middle][column - 1], NumberTile, 0, 32);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                DrawDecimalTo1x2Tilemap(meters, &state->rows[middle][column - 1], NumberTile, 0, 32);
#endif
                Fill2DGfxTilemapRect(&state->rows[middle][column],
                    MeterUnitTile, meter_unit.TileWidth, 2, 0, 32);
            }
        }

        i32 const bottom = y + 4;
        Fill2DGfxTilemapRect(&state->rows[bottom][2],
            ResultsTile, results_heading.TileWidth, 2, 0, 32);
        u32 const count = save_image->fishing_records.GetCatchCount(fish);
#if defined(REGION_JP)
        DrawDecimalTo2x2Tilemap(count, &state->rows[bottom][FishUnitColumn - 1], NumberTile, 0, 32);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        DrawDecimalTo1x2Tilemap(count, &state->rows[bottom][FishUnitColumn - 1], NumberTile, 0, 32);
#endif
        if (i < FISHING_RECORD_ROCK_TROUT)
            Fill2DGfxTilemapRect(&state->rows[bottom][26],
                CountSuffixTile, count_suffix.TileWidth, 2, 0, 32);
        else
            Fill2DGfxTilemapRect(&state->rows[bottom][FishUnitColumn],
                FishUnitTile, fish_unit.TileWidth, 2, 0, 32);

        y += 7;
        ++text_index;
    }

    SetScrollBottomLimit(scroll.value, static_cast<i16>(y * 8));
}

u32 FishingRecordsPage::Draw()
{
    RecordsScreenPage::Draw();
    return 1;
}

#if defined(REGION_JP)
#define DRAW_RECORD_NUMBER DrawDecimalTo2x2Tilemap
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
#define DRAW_RECORD_NUMBER DrawDecimalTo1x2Tilemap
#endif

static inline void AddMoleIcon(RecordsScreenPage * page, i32 y, IndexedResourceGroupResult const & mole)
{
    AppendRecordsScreenSpriteRow(page, 16, y,
        mole.tiles.GetData()->bytes, mole.palettes.GetData()->colors);
}

static inline void WriteLabel(DmaTransferDescriptor & transfer, void const * src, void * dst, u32 size)
{
    transfer.SetCopy(src, dst, size);
}

static inline void AppendBestSprite(RecordsScreenPage * page, i32 y, u32 index)
{
    RecordsScreenTaskResourcePair const & pair = gRecordsScreenMinigameTaskResources[index];
    AppendRecordsScreenSpriteRow(page, 16, y, pair.tiles, pair.palette);
}

// Reuse one descriptor. Stage the queue pointer after the size calculation
// to preserve the order of the DMA arguments.
#define QUEUE_RECORD_LABEL(label, tile) \
    { \
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&this->menu->state); \
        u32 const size = (label).TileBytes(); \
        HardwareDmaQueue * target = queue; \
        WriteLabel(transfer, (label).TileData(), BG_VRAM_TILES[tile], size); \
        AppendReportTransfer(target, transfer); \
    }

OtherRecordsPage::OtherRecordsPage(ScrollMenu * menu, GameStateSaveImage * image)
    : RecordsScreenPage(menu, image, 120, gText_Records_Other)
{
    enum {
        CountSuffixTile        = 56,
        MeterUnitTile          = CountSuffixTile + count_suffix.TileCount,
        CentimeterUnitTile     = MeterUnitTile + meter_unit.TileCount,
        SecondsUnitTile        = CentimeterUnitTile + centimeter_unit.TileCount,
        GoldUnitTile           = SecondsUnitTile + seconds_unit.TileCount,
        ChickenTile            = GoldUnitTile + gold_unit.TileCount,
        CowTile                = ChickenTile + chicken_label.TileCount,
        SheepTile              = CowTile + cow_label.TileCount,
        YearUnitTile           = SheepTile + sheep_label.TileCount,
        MonthUnitTile          = YearUnitTile + year_unit.TileCount,
        DayUnitTile            = MonthUnitTile + month_unit.TileCount,
#if defined(REGION_JP)
        BelowGroundTile        = DayUnitTile + day_unit.TileCount,
        FloorUnitTile          = BelowGroundTile + below_ground_label.TileCount,
        MoleCountSuffixTile    = FloorUnitTile + floor_unit.TileCount,
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        MineDepthPaddingTile   = DayUnitTile + day_unit.TileCount,
        BelowGroundTile        = MineDepthPaddingTile + mine_depth_padding.TileCount,
        MoleCountSuffixTile    = BelowGroundTile + below_ground_label.TileCount,
#endif
        NumberTile             = 288,
        MiniGameTile           = 384,
        HarvestTile            = MiniGameTile + mini_game_heading.TileCount + 24,
        AnimalCareTile         = HarvestTile + harvest_label.TileCount,
        WateringTile           = AnimalCareTile + animal_care_label.TileCount,
        FrisbeeTile            = WateringTile + watering_label.TileCount,
#if defined(REGION_JP)
        IncomeExpensesTile     = FrisbeeTile + frisbee_label.TileCount + 20,
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        IncomeExpensesTile     = FrisbeeTile + frisbee_label.TileCount,
#endif
        HighestAmountTile      = IncomeExpensesTile + income_expenses_heading.TileCount,
        IncomeTile             = HighestAmountTile + highest_amount_label.TileCount,
        ExpenseTile            = IncomeTile + income_label.TileCount,
        LongestLivedAnimalTile = ExpenseTile + expense_label.TileCount,
        MineDepthTile          = LongestLivedAnimalTile + longest_lived_animal_heading.TileCount,
        MolesTile              = MineDepthTile + mine_depth_heading.TileCount,
        ChickenNameTile        = MolesTile + moles_heading.TileCount,
        CowNameTile            = ChickenNameTile + chicken_name.TileCount,
        SheepNameTile          = CowNameTile + cow_name.TileCount,
#if defined(REGION_JP)
        ChickenNameColumn      = 8,
        CowNameColumn          = 8,
        SheepNameColumn        = 8,
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        ChickenNameColumn      = 4 + chicken_label.TileWidth,
        CowNameColumn          = 4 + cow_label.TileWidth,
        SheepNameColumn        = 4 + sheep_label.TileWidth,
#endif
        DailyLabelColumn       = 4 + day_unit.TileWidth,
        DailyAmountColumn      = DailyLabelColumn + expense_label.TileWidth,
        SeasonalLabelColumn    = 4 + month_unit.TileWidth,
        SeasonalAmountColumn   = SeasonalLabelColumn + expense_label.TileWidth,
        MoleIcon               = 0x86B
    };

    ScrollState * state = scroll.value;
    i32 row = 4;
    DmaTransferDescriptor transfer;

    mini_game_heading.DrawString(0, 0, gText_Records_MiniGameRecords);
    QUEUE_RECORD_LABEL(mini_game_heading, MiniGameTile);

    harvest_label.DrawString(0, 0, gText_Records_Harvest);
    QUEUE_RECORD_LABEL(harvest_label, HarvestTile);

    animal_care_label.DrawString(0, 0, gText_Records_AnimalHusbandry);
    QUEUE_RECORD_LABEL(animal_care_label, AnimalCareTile);

    watering_label.DrawString(0, 0, gText_Records_Watering);
    QUEUE_RECORD_LABEL(watering_label, WateringTile);

    frisbee_label.DrawString(0, 0, gText_Records_Frisbee);
    QUEUE_RECORD_LABEL(frisbee_label, FrisbeeTile);

    count_suffix.DrawString(0, 0, gText_Records_ShippedCountSuffix);
    QUEUE_RECORD_LABEL(count_suffix, CountSuffixTile);

    meter_unit.DrawString(0, 0, gText_Records_MeterUnit);
    QUEUE_RECORD_LABEL(meter_unit, MeterUnitTile);

    centimeter_unit.DrawString(0, 0, gText_Records_CentimeterUnit);
    QUEUE_RECORD_LABEL(centimeter_unit, CentimeterUnitTile);

    seconds_unit.DrawString(0, 0, gText_Records_SecondsUnit);
    QUEUE_RECORD_LABEL(seconds_unit, SecondsUnitTile);

    IndexedResourceArchive actors(gActorIndexedResourceArchive);
    IndexedResourceArchive common(gCommonIndexedResourceArchive);

    Fill2DGfxTilemapRect(&state->rows[row][2], MiniGameTile, mini_game_heading.TileWidth, 2, 0, 32);
    row += 2;

    AppendBestSprite(this, row * 8, GetBestMinigameSprite(HarvestSprite::TASK_HARVEST));
    Fill2DGfxTilemapRect(&state->rows[row][4], HarvestTile, harvest_label.TileWidth, 2, 0, 32);
    DRAW_RECORD_NUMBER(save_image->GetHarvestingMinigameRecord(),
        &state->rows[row][25], NumberTile, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][26], CountSuffixTile, count_suffix.TileWidth, 2, 0, 32);
    row += 2;

    AppendBestSprite(this, row * 8, GetBestMinigameSprite(HarvestSprite::TASK_ANIMALS));
    Fill2DGfxTilemapRect(&state->rows[row][4], AnimalCareTile, animal_care_label.TileWidth, 2, 0, 32);
    // The original overseas releases read the harvesting score twice.
#if defined(BUGFIX) || defined(REGION_JP)
    DRAW_RECORD_NUMBER(save_image->GetAnimalCareMinigameRecord(),
        &state->rows[row][25], NumberTile, 0, 32);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    DRAW_RECORD_NUMBER(save_image->GetHarvestingMinigameRecord(),
        &state->rows[row][25], NumberTile, 0, 32);
#endif
    Fill2DGfxTilemapRect(&state->rows[row][26], CountSuffixTile, count_suffix.TileWidth, 2, 0, 32);
    row += 2;

    AppendBestSprite(this, row * 8, GetBestMinigameSprite(HarvestSprite::TASK_WATER));
    Fill2DGfxTilemapRect(&state->rows[row][4], WateringTile, watering_label.TileWidth, 2, 0, 32);
    DRAW_RECORD_NUMBER(save_image->GetWateringMinigameRecord(),
        &state->rows[row][25], NumberTile, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][26], CountSuffixTile, count_suffix.TileWidth, 2, 0, 32);
    row += 2;

    AppendRecordsScreenSpriteRow(this, 16, row * 8,
        gAnimalFestivalIcon09Tiles, gAnimalFestivalIcon09Palette);
    Fill2DGfxTilemapRect(&state->rows[row][4], FrisbeeTile, frisbee_label.TileWidth, 2, 0, 32);
    // The page draws the full distance first, then overlays the split units.
    u32 distance = save_image->dog.frisbee_record * 10;
    Fill2DGfxTilemapRect(&state->rows[row][25],
        CentimeterUnitTile, centimeter_unit.TileWidth, 2, 0, 32);
    DRAW_RECORD_NUMBER(distance, &state->rows[row][24], NumberTile, 0, 32);
    i32 column = 25;
    u32 const centimeters = distance % 100;
    if (centimeters != 0) {
        Fill2DGfxTilemapRect(&state->rows[row][25],
            CentimeterUnitTile, centimeter_unit.TileWidth, 2, 0, 32);
        DRAW_RECORD_NUMBER(centimeters, &state->rows[row][24], NumberTile, 0, 32);
        column = 19;
    }
    u32 const meters = distance / 100;
    if (meters != 0) {
        Fill2DGfxTilemapRect(&state->rows[row][column], MeterUnitTile, meter_unit.TileWidth, 2, 0, 32);
        DRAW_RECORD_NUMBER(meters, &state->rows[row][column - 1], NumberTile, 0, 32);
    }
    row += 3;

    income_expenses_heading.DrawString(0, 0, gText_Records_IncomeExpenses);
    QUEUE_RECORD_LABEL(income_expenses_heading, IncomeExpensesTile);

    highest_amount_label.DrawString(0, 0, gText_Records_HighestAmount);
    QUEUE_RECORD_LABEL(highest_amount_label, HighestAmountTile);

    income_label.DrawString(0, 0, gText_Records_Earned);
    QUEUE_RECORD_LABEL(income_label, IncomeTile);

    expense_label.DrawString(0, 0, gText_Records_Used);
    QUEUE_RECORD_LABEL(expense_label, ExpenseTile);

    gold_unit.DrawString(0, 0, gText_Records_GoldUnit);
    QUEUE_RECORD_LABEL(gold_unit, GoldUnitTile);

    Fill2DGfxTilemapRect(&state->rows[row][2],
        IncomeExpensesTile, income_expenses_heading.TileWidth, 2, 0, 32);
    row += 2;

    DRAW_RECORD_NUMBER(1, &state->rows[row][3], NumberTile, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][4], DayUnitTile, day_unit.TileWidth, 2, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][DailyLabelColumn],
        IncomeTile, income_label.TileWidth, 2, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][DailyAmountColumn],
        HighestAmountTile, highest_amount_label.TileWidth, 2, 0, 32);
    row += 2;
    DRAW_RECORD_NUMBER(GetMoneyAccountMaximumDailyIncome(&save_image->money_account),
        &state->rows[row][25], NumberTile, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][26], GoldUnitTile, gold_unit.TileWidth, 2, 0, 32);
    row += 2;

    DRAW_RECORD_NUMBER(1, &state->rows[row][3], NumberTile, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][4], DayUnitTile, day_unit.TileWidth, 2, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][DailyLabelColumn],
        ExpenseTile, expense_label.TileWidth, 2, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][DailyAmountColumn],
        HighestAmountTile, highest_amount_label.TileWidth, 2, 0, 32);
    row += 2;
    DRAW_RECORD_NUMBER(GetMoneyAccountMaximumDailyExpense(&save_image->money_account),
        &state->rows[row][25], NumberTile, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][26], GoldUnitTile, gold_unit.TileWidth, 2, 0, 32);
    row += 2;

    DRAW_RECORD_NUMBER(1, &state->rows[row][3], NumberTile, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][4], MonthUnitTile, month_unit.TileWidth, 2, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][SeasonalLabelColumn],
        IncomeTile, income_label.TileWidth, 2, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][SeasonalAmountColumn],
        HighestAmountTile, highest_amount_label.TileWidth, 2, 0, 32);
    row += 2;
    DRAW_RECORD_NUMBER(GetMoneyAccountMaximumSeasonalIncome(&save_image->money_account),
        &state->rows[row][25], NumberTile, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][26], GoldUnitTile, gold_unit.TileWidth, 2, 0, 32);
    row += 2;

    DRAW_RECORD_NUMBER(1, &state->rows[row][3], NumberTile, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][4], MonthUnitTile, month_unit.TileWidth, 2, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][SeasonalLabelColumn],
        ExpenseTile, expense_label.TileWidth, 2, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][SeasonalAmountColumn],
        HighestAmountTile, highest_amount_label.TileWidth, 2, 0, 32);
    row += 2;
    DRAW_RECORD_NUMBER(GetMoneyAccountMaximumSeasonalExpense(&save_image->money_account),
        &state->rows[row][25], NumberTile, 0, 32);
    Fill2DGfxTilemapRect(&state->rows[row][26], GoldUnitTile, gold_unit.TileWidth, 2, 0, 32);
    row += 3;

    longest_lived_animal_heading.DrawString(0, 0, gText_Records_LongestLivingAnimal);
    QUEUE_RECORD_LABEL(longest_lived_animal_heading, LongestLivedAnimalTile);

    chicken_label.DrawString(0, 0, gText_Records_Chicken);
    QUEUE_RECORD_LABEL(chicken_label, ChickenTile);

    cow_label.DrawString(0, 0, gText_Records_Cow);
    QUEUE_RECORD_LABEL(cow_label, CowTile);

    sheep_label.DrawString(0, 0, gText_Records_Sheep);
    QUEUE_RECORD_LABEL(sheep_label, SheepTile);

    year_unit.DrawString(0, 0, gText_Records_YearsUnit);
    QUEUE_RECORD_LABEL(year_unit, YearUnitTile);

    month_unit.DrawString(0, 0, gText_Records_MonthsUnit);
    QUEUE_RECORD_LABEL(month_unit, MonthUnitTile);

    day_unit.DrawString(0, 0, gText_Records_DaysUnit);
    QUEUE_RECORD_LABEL(day_unit, DayUnitTile);

    if (save_image->farm.coop.GetLongestLivedChickenAge() != 0
        || save_image->farm.barn.GetLongestLivedCowAge() != 0
        || save_image->farm.barn.GetLongestLivedSheepAge() != 0) {
        Fill2DGfxTilemapRect(&state->rows[row][2],
            LongestLivedAnimalTile, longest_lived_animal_heading.TileWidth, 2, 0, 32);
        row += 2;
    }

    if (save_image->farm.coop.GetLongestLivedChickenAge() != 0) {
        Fill2DGfxTilemapRect(&state->rows[row][4], ChickenTile, chicken_label.TileWidth, 2, 0, 32);
        AppendRecordsScreenSpriteRow(this, 16, row * 8,
            gAdultChickenIconTiles, gAdultChickenIconPalette);
        chicken_name.Clear();
        chicken_name.DrawString(0, 0, save_image->farm.coop.GetLongestLivedChickenName());
        QUEUE_RECORD_LABEL(chicken_name, ChickenNameTile);

        Fill2DGfxTilemapRect(&state->rows[row][ChickenNameColumn],
            ChickenNameTile, chicken_name.TileWidth, 2, 0, 32);
        row += 2;
        DrawAnimalLifetime(save_image->farm.coop.GetLongestLivedChickenAge(), row);
        row += 2;
    }

    if (save_image->farm.barn.GetLongestLivedCowAge() != 0) {
        Fill2DGfxTilemapRect(&state->rows[row][4], CowTile, cow_label.TileWidth, 2, 0, 32);
        AppendRecordsScreenSpriteRow(this, 16, row * 8, gAdultCowIconTiles, gAdultCowIconPalette);
        cow_name.Clear();
        cow_name.DrawString(0, 0, save_image->farm.barn.GetLongestLivedCowName());
        QUEUE_RECORD_LABEL(cow_name, CowNameTile);

        Fill2DGfxTilemapRect(&state->rows[row][CowNameColumn],
            CowNameTile, cow_name.TileWidth, 2, 0, 32);
        row += 2;
        DrawAnimalLifetime(save_image->farm.barn.GetLongestLivedCowAge(), row);
        row += 2;
    }

    if (save_image->farm.barn.GetLongestLivedSheepAge() != 0) {
        Fill2DGfxTilemapRect(&state->rows[row][4], SheepTile, sheep_label.TileWidth, 2, 0, 32);
        AppendRecordsScreenSpriteRow(this, 16, row * 8, gAdultSheepIconTiles, gAdultSheepIconPalette);
        sheep_name.Clear();
        sheep_name.DrawString(0, 0, save_image->farm.barn.GetLongestLivedSheepName());
        QUEUE_RECORD_LABEL(sheep_name, SheepNameTile);

        Fill2DGfxTilemapRect(&state->rows[row][SheepNameColumn],
            SheepNameTile, sheep_name.TileWidth, 2, 0, 32);
        row += 2;
        DrawAnimalLifetime(save_image->farm.barn.GetLongestLivedSheepAge(), row);
        row += 3;
    }

    mine_depth_heading.DrawString(0, 0, gText_Records_MineDepth);
    QUEUE_RECORD_LABEL(mine_depth_heading, MineDepthTile);

#if defined(REGION_JP)
    below_ground_label.DrawString(0, 0, gText_Records_BelowGround);
    QUEUE_RECORD_LABEL(below_ground_label, BelowGroundTile);

    floor_unit.DrawString(0, 0, gText_Records_FloorUnit);
    QUEUE_RECORD_LABEL(floor_unit, FloorUnitTile);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    mine_depth_padding.DrawString(0, 0, gText_Records_MineDepthPadding);
    QUEUE_RECORD_LABEL(mine_depth_padding, MineDepthPaddingTile);

    below_ground_label.DrawString(0, 0, gText_Records_BelowGround);
    QUEUE_RECORD_LABEL(below_ground_label, BelowGroundTile);
#endif
    if (GetDeepestMineFloor(save_image->farmer) != 0) {
        Fill2DGfxTilemapRect(&state->rows[row][2],
            MineDepthTile, mine_depth_heading.TileWidth, 2, 0, 32);
        row += 2;
#if defined(REGION_JP)
        Fill2DGfxTilemapRect(&state->rows[row][16],
            BelowGroundTile, below_ground_label.TileWidth, 2, 0, 32);
        DRAW_RECORD_NUMBER(GetDeepestMineFloor(save_image->farmer),
            &state->rows[row][25], NumberTile, 0, 32);
        Fill2DGfxTilemapRect(&state->rows[row][26], FloorUnitTile, floor_unit.TileWidth, 2, 0, 32);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        DRAW_RECORD_NUMBER(GetDeepestMineFloor(save_image->farmer),
            &state->rows[row][4], NumberTile, 0, 32);
        Fill2DGfxTilemapRect(&state->rows[row][5],
            BelowGroundTile, below_ground_label.TileWidth, 2, 0, 32);
#endif
        row += 3;
    }

    moles_heading.DrawString(0, 0, gText_Records_MolesWhacked);
    QUEUE_RECORD_LABEL(moles_heading, MolesTile);

#if defined(REGION_JP)
    mole_count_suffix.DrawString(0, 0, gText_Records_FishUnit);
    QUEUE_RECORD_LABEL(mole_count_suffix, MoleCountSuffixTile);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    mole_count_suffix.DrawString(0, 0, gText_Records_ShippedCountSuffix);
    QUEUE_RECORD_LABEL(mole_count_suffix, MoleCountSuffixTile);
#endif

    if (func_0800E988(save_image->farmer) != 0) {
        Fill2DGfxTilemapRect(&state->rows[row][4], MolesTile, moles_heading.TileWidth, 2, 0, 32);
        AddMoleIcon(this, row * 8, ResolveIndexedResourceGroup(&actors, MoleIcon));
        row += 2;
        DRAW_RECORD_NUMBER(func_0800E988(save_image->farmer), &state->rows[row][25], NumberTile, 0, 32);
        Fill2DGfxTilemapRect(&state->rows[row][26],
            MoleCountSuffixTile, mole_count_suffix.TileWidth, 2, 0, 32);
        row += 3;
    }

    SetScrollBottomLimit(scroll.value, static_cast<i16>(row * 8));
    // Keep the page live across archive cleanup. Fewer inputs change
    // the stack offsets of the label buffers.
    asm ("" : : "r"(this));
    asm ("" : : "r"(this));
    asm ("" : : "r"(this));
    asm ("" : : "r"(this));
    asm ("" : : "r"(this));
    asm ("" : : "r"(this));
    asm ("" : : "r"(this));
    asm ("" : : "r"(this));
}

#undef QUEUE_RECORD_LABEL
#undef DRAW_RECORD_NUMBER

#if defined(REGION_JP)
void OtherRecordsPage::DrawAnimalLifetime(u32 days, u32 row)
{
    u32 column = 26;
    ScrollState * state = scroll.value;
    if (days != 0) {
        u32 days_part = days % 30;
        if (days_part != 0) {
            Fill2DGfxTilemapRect(&state->rows[row][26], 104, 2, 2, 0, 32);
            DrawDecimalTo2x2Tilemap(days_part, &state->rows[row][25], 0x120, 0, 32);
            column = 22;
        }
        u32 seasons = (days / 30) & 3;
        if (seasons != 0) {
            column -= 4;
            Fill2DGfxTilemapRect(&state->rows[row][column], 96, 4, 2, 0, 32);
            DrawDecimalTo2x2Tilemap(seasons, &state->rows[row][column - 1], 0x120, 0, 32);
            column -= 2;
        }
        u32 years = days / 120;
        if (years != 0) {
            column -= 2;
            Fill2DGfxTilemapRect(&state->rows[row][column], 92, 2, 2, 0, 32);
            DrawDecimalTo2x2Tilemap(years, &state->rows[row][column - 1], 0x120, 0, 32);
        }
    }
}
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
void OtherRecordsPage::DrawAnimalLifetime(u32 days, u32 row)
{
    u32 column = 26;
    ScrollState * state = scroll.value;
    if (days != 0) {
        u32 days_part = days % 30;
        if (days_part != 0) {
            Fill2DGfxTilemapRect(&state->rows[row][26], 136, 2, 2, 0, 32);
            DrawDecimalTo1x2Tilemap(days_part, &state->rows[row][25], 0x120, 0, 32);
            column = 22;
        }
        u32 seasons = (days / 30) & 3;
        if (seasons != 0) {
            column -= 4;
            Fill2DGfxTilemapRect(&state->rows[row][column], 132, 2, 2, 0, 32);
            DrawDecimalTo1x2Tilemap(seasons, &state->rows[row][column - 1], 0x120, 0, 32);
            column -= 6;
        }
        // The retail overseas year field reuses the preceding season seasons.
        u32 years = days / 120;
        if (years != 0) {
            column -= 6;
            Fill2DGfxTilemapRect(&state->rows[row][column], 120, 6, 2, 0, 32);
            DrawDecimalTo1x2Tilemap(seasons, &state->rows[row][column - 1], 0x120, 0, 32);
        }
    }
}
#endif

u32 OtherRecordsPage::Draw()
{
    RecordsScreenPage::Draw();
    return 1;
}

EC void AppendRecordsScreenSpriteRow(RecordsScreenPage * page, i32 x, i32 y,
    u8 const * tiles, u16 const * palette)
{
    ScrollMenuSpriteRow row;
    row.x = x;
    row.y = y;
    row.tiles = tiles;
    row.palette = palette;
    page->sprites.PushBack(row);
}

u32 RecordsScreenPage::GetBestMinigameSprite(HarvestSprite::Task task) const
{
    u32 experience = 0;
    u32 best = 0;
    for (i32 i = 0; i < 7; ++i) {
        HarvestSprite const * sprite = save_image->npcs.GetHarvestSpriteByIndex(i);
        if (sprite != nullptr) {
            u32 current = sprite->GetMinigameExp(task);
            if (experience < current) {
                best = i;
                experience = current;
            }
        }
    }
    return best;
}

void RecordsScreenCore::SelectPage(u32 page)
{
    ScrollMenuPageOwner selected;

    switch (static_cast<i32>(page))
    {
    case PAGE_SHIPPING:
        selected = new ShippingRecordsPage(this, this->save);
        break;

    case PAGE_FISHING:
        selected = new FishingRecordsPage(this, this->save);
        break;

    case PAGE_OTHER:
        selected = new OtherRecordsPage(this, this->save);
        break;
    }

    SetScrollMenuPage(this, selected);
}


void RecordsScreenCore::ChangePage(i32 direction)
{
    pages[selected_page].scroll_position = GetScrollMenuPosition(this);
    ClearScrollMenuPage(this);
    switch (direction) {
    case 0:
        ++selected_page;
        if (selected_page == pages.count)
            selected_page = 0;
        break;
    case 1:
    {
        u32 previous = selected_page;
        if (previous == 0)
            previous = pages.count;
        selected_page = previous - 1;
        break;
    }
    }
    SelectPage(pages[selected_page].page);
    SetScrollMenuPosition(this, pages[selected_page].scroll_position);
}

RecordsScreenScene::RecordsScreenScene(SceneTransitionOwner next, GameStateSaveImage * image)
    : core(new RecordsScreenCore(image)), continuation(next)
{
}

RecordsScreenScene::~RecordsScreenScene()
{
}

SceneTransitionOwner RecordsScreenScene::Run()
{
    RunScrollMenu(core.Get());
    return continuation;
}

extern "C" void AppendRecordsScreenGroupSpriteRow(RecordsScreenPage * page, i32 x, i32 y, IndexedResourceGroupResult const * group)
{
    IndexedResourceTileUnit const * tiles = group->tiles.GetData();
    IndexedResourcePaletteBank const * palette = group->palettes.GetData();
    AppendRecordsScreenSpriteRow(page, x, y,
        tiles ? tiles->bytes : nullptr, palette ? palette->colors : nullptr);
}

extern "C" void AppendRecordsScreenMinigameSpriteRow(RecordsScreenPage * page, i32 x, i32 y, u32 index, u32 extra)
{
    RecordsScreenTaskResourcePair const * pair =
        &gRecordsScreenMinigameTaskResources[index];
    AppendRecordsScreenSpriteRow(page, x, y, pair->tiles, pair->palette);
}


#include FOMT_TEXT_INCLUDE(records_screen.cc)

// Records-screen callers select entries from this two-word resource table.
// Every row points to a raw 16x16 4bpp icon and its immediately associated
// sixteen-colour BGR555 palette.  The physical resource order remains in ROM
// order; this table is the runtime presentation order.
RecordsScreenTaskResourcePair const gRecordsScreenMinigameTaskResources[] = {
    { gRecordsMinigameTask00Tiles, gRecordsMinigameTask00Palette },
    { gRecordsMinigameTask02Tiles, gRecordsMinigameTask02Palette },
    { gRecordsMinigameTask03Tiles, gRecordsMinigameTask03Palette },
    { gRecordsMinigameTask04Tiles, gRecordsMinigameTask04Palette },
    { gRecordsMinigameTask05Tiles, gRecordsMinigameTask05Palette },
    { gRecordsMinigameTask06Tiles, gRecordsMinigameTask06Palette },
    { gRecordsMinigameTask01Tiles, gRecordsMinigameTask01Palette },
};
