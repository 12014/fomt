#include "prelude.h"
#include FOMT_TEXT_INCLUDE(game_state.cc)
#include "game_state.hh"
#include "game_scene_state.hh"
#include "unknown_types.hh"
#include "sram_access.hh"
#include "sram_image.hh"
#include <stdlib.h>

u32 GenerateGameCubeLinkSaveId()
{
    u32 value;
    do {
        value = rand();
    } while (value == 0);
    return value;
}

static inline u32 const & BoundDayIndex(u32 const & limit, u32 const & index)
{
    return index < limit ? index : limit;
}

// Startup placement requires all plots to be unoccupied and empty, unlike
// the weather-update placement path. Try at most 100 random coordinates.
static inline bool FindInitialSpot(Field<43, 25> const & field, u8 footprint_width, i32 (&pos)[2]) {
    bool big = footprint_width == 2;
    for (u32 attempt = 0; attempt < 100; ++attempt) {
        int x, y;
        if (big) {
            x = static_cast<u32>(rand()) % 42;
            y = static_cast<u32>(rand()) % 24;
        } else {
            x = static_cast<u32>(rand()) % 43;
            y = static_cast<u32>(rand()) % 25;
        }
        if (field.PlotAt(x, y).HasLargeObstacle()) continue;
        if (big) {
            if (field.PlotAt(x + 1, y).HasLargeObstacle()) continue;
            if (field.PlotAt(x, y + 1).HasLargeObstacle()) continue;
            if (field.PlotAt(x + 1, y + 1).HasLargeObstacle()) continue;
        }
        if (field.PlotAt(x, y).GetContentsStage() != 0) continue;
        if (big) {
            if (field.PlotAt(x + 1, y).GetContentsStage() != 0) continue;
            if (field.PlotAt(x, y + 1).GetContentsStage() != 0) continue;
            if (field.PlotAt(x + 1, y + 1).GetContentsStage() != 0) continue;
        }
        pos[0] = x;
        pos[1] = y;
        return true;
    }
    return false;
}
static inline void PutInitialItem(Field<43, 25> & field, int id) {
    i32 pos[2];
    bool found = FindInitialSpot(field, id > 0x1A ? 2 : 1, pos);
    if (found) {
        field.PlotAt(pos[0], pos[1]).SetContents(id, 8);
        if (id > 0x1A) {
            field.PlotAt(pos[0] + 1, pos[1]).SetContents(id + 1, 8);
            field.PlotAt(pos[0], pos[1] + 1).SetContents(id + 2, 8);
            field.PlotAt(pos[0] + 1, pos[1] + 1).SetContents(id + 3, 8);
        }
    }
}
GameStateSaveImage::GameStateSaveImage(char const * farm_name, char const * player_name,
    GameDate birthday, char const * dog_name)
    : owns_mountain_cottage(false), owns_town_cottage(false), owns_seaside_cottage(false), obtained_mythic_tool(false), offered_small_fish_at_beach(false),
      sprite_harvesting_record(0), sprite_animal_care_record(0), sprite_watering_record(0),
      mountain_cottage_fireplace_lit(false), town_cottage_fireplace_lit(false),
      clock(GameCalendar(1, GameDate(SEASON_SPRING, BoundDayIndex(DAY_30 - 1, DAY_01 - 1) + 1), GameTime(6, 0))),
      farm(farm_name), farmer(player_name, birthday), dog(dog_name), ball_location(MAP_NONE, 0, 0),
      link_record(GenerateGameCubeLinkSaveId()), scripted_npc_control(0), shooting_star_shipping_bonus(0)
{
    dog.AddAffection(50);
    for (u32 i = 0; i < 10; ++i) PutInitialItem(farm.field, 0x1F);
    for (u32 i = 0; i < 5; ++i) PutInitialItem(farm.field, 0x23);
    for (u32 i = 0; i < 10; ++i) PutInitialItem(farm.field, 0x1B);
    for (u32 i = 0; i < 300; ++i) PutInitialItem(farm.field, 0x15);
    for (u32 i = 0; i < 50; ++i) PutInitialItem(farm.field, 0x16);
    for (u32 i = 0; i < 50; ++i) PutInitialItem(farm.field, 0x17);
}

bool GameStateSaveImage::HasMountainCottage() const { return owns_mountain_cottage; }
bool GameStateSaveImage::HasTownCottage() const { return owns_town_cottage; }
bool GameStateSaveImage::HasSeasideCottage() const { return owns_seaside_cottage; }
bool GameStateSaveImage::HasObtainedMythicTool() const { return obtained_mythic_tool; }

// Every present animal must have affection >= 200. Missing horse, chicken,
// cow or sheep slots are ignored; the dog is always checked. Do not return
// early: the native routine visits every slot even after a failed check.
bool GameStateSaveImage::AllAnimalsHaveHighAffection() const
{
    bool result = true;
    if (dog.GetAffection() < 200)
        result = false;

    Horse const * horse = farm.GetHorse();
    if (horse != nullptr && horse->GetAffection() < 200)
        result = false;

    for (u32 i = 0; i < farm.coop.GetCapacity(); ++i) {
        Chicken const * chicken = farm.coop.GetChicken(i);
        if (chicken != nullptr && chicken->GetAffection() < 200)
            result = false;
    }

    for (u32 i = 0; i < farm.barn.GetCapacity(); ++i) {
        Animal const * animal = farm.barn.GetCow(i);
        if (animal == nullptr)
            animal = farm.barn.GetSheep(i);
        if (animal != nullptr && animal->GetAffection() < 200)
            result = false;
    }
    return result;
}

bool GameStateSaveImage::HasOfferedSmallFishAtBeach() const { return offered_small_fish_at_beach; }
u32 GameStateSaveImage::GetHarvestingMinigameRecord() const { return sprite_harvesting_record; }
u32 GameStateSaveImage::GetAnimalCareMinigameRecord() const { return sprite_animal_care_record; }
u32 GameStateSaveImage::GetWateringMinigameRecord() const { return sprite_watering_record; }
void GameStateSaveImage::MarkMountainCottageOwned() { owns_mountain_cottage = true; }
void GameStateSaveImage::MarkTownCottageOwned() { owns_town_cottage = true; }
void GameStateSaveImage::MarkSeasideCottageOwned() { owns_seaside_cottage = true; }
void GameStateSaveImage::MarkMythicToolObtained() { obtained_mythic_tool = true; }

void GameStateSaveImage::DayUpdate()
{
    offered_small_fish_at_beach = false;
    clock.weather_today = clock.weather_tomorrow;
    GameDate forecast;
    forecast.season = clock.calendar.date.GetSeason();
    u32 today = clock.calendar.date.GetDay() + 1;
    // Compare the forecast as a one-based day without narrowing it into a date.
    i32 forecast_day = today + 1;
    if (today == DAY_30) {
        forecast.season = static_cast<Season>(forecast.season + 1);
        forecast_day = 1;
    }
    i32 mandatory_sunny = 0;
    for (i32 index = 0; index < 25; ++index) {
        // The table stores one-based days in the same format as birthdays.
        Season const season = forecast.GetSeason();
        u8 const packed_date = gMandatorySunnyCalendarDates[index];
        CharacterBirthdayDate const date = { packed_date };

        if (season == date.fields.season
            && forecast_day == date.fields.day)
            mandatory_sunny = 1;
    }
    if (npcs.GetPartnerCharacterId() == 0) {
        WeddingDate const & wedding = npcs.GetWeddingDate();
        // The original clamps the calendar and wedding years separately.
        u32 current_year_limit = 200;
        u32 unbounded_current_year = clock.calendar.GetYear();
        u32 current_year = BoundDayIndex(current_year_limit, unbounded_current_year);
        u32 wedding_year_limit = 200;
        u32 unbounded_wedding_year = wedding.GetYear();
        u32 wedding_year = BoundDayIndex(wedding_year_limit, unbounded_wedding_year);
        if (current_year == wedding_year && forecast.season == wedding.date.GetSeason()
            && forecast_day == static_cast<i32>(wedding.date.GetDay() + 1))
            mandatory_sunny = 1;
    }
    if (npcs.popuri.GetRivalEventCount() == 4 && npcs.popuri.GetDaysSinceRivalEvent() == 5)
        mandatory_sunny = 1;
    if (npcs.mary.GetRivalEventCount() == 4 && npcs.mary.GetDaysSinceRivalEvent() == 5)
        mandatory_sunny = 1;
    if (npcs.karen.GetRivalEventCount() == 4 && npcs.karen.GetDaysSinceRivalEvent() == 5)
        mandatory_sunny = 1;
    if (npcs.elli.GetRivalEventCount() == 4 && npcs.elli.GetDaysSinceRivalEvent() == 5)
        mandatory_sunny = 1;
    if (npcs.ann.GetRivalEventCount() == 4 && npcs.ann.GetDaysSinceRivalEvent() == 5)
        mandatory_sunny = 1;
    if (mandatory_sunny == 1) {
        clock.weather_tomorrow = WEATHER_SUNNY;
    } else {
        u32 random = (rand() >> 2) & 255;
        // This test folds to false. Its branch preserves agbcp's register allocation
        // for the forecast and the mandatory-sunshine flag.
        if ((static_cast<u32>(static_cast<u16>(random)) >> 16) != 0)
            random = (random + 1) * (random + 2);
        switch (forecast.season) {
        case SEASON_SPRING:
            if (random <= 179)
                clock.weather_tomorrow = WEATHER_SUNNY;
            else
                clock.weather_tomorrow = WEATHER_RAIN;
            break;
        case SEASON_SUMMER:
            if (random <= 229)
                clock.weather_tomorrow = WEATHER_SUNNY;
            else if ((random -= 230) <= 12)
                clock.weather_tomorrow = WEATHER_RAIN;
            else
                clock.weather_tomorrow = WEATHER_TYPHOON;
            break;
        case SEASON_FALL:
            if (random <= 205)
                clock.weather_tomorrow = WEATHER_SUNNY;
            else
                clock.weather_tomorrow = WEATHER_RAIN;
            break;
        case SEASON_WINTER:
            if (random <= 127)
                clock.weather_tomorrow = WEATHER_SUNNY;
            else if ((random -= 128) <= 101)
                clock.weather_tomorrow = WEATHER_SNOW;
            else {
                // The shifted status folds to zero and keeps the original
                // register allocation across the rival-wedding checks.
                clock.weather_tomorrow = WEATHER_SNOWSTORM
                    + (static_cast<u32>(static_cast<u8>(mandatory_sunny)) >> 8);
            }
            break;
        }
    }
    farm.DayUpdate(clock.weather_today, clock.calendar.date);
    if (clock.calendar.date.GetDay() == 0) {
        Season season = clock.calendar.date.GetSeason();
        FieldPlot * plot = farm.field.plots;
        while (plot < farm.field.plots + ARRAY_COUNT(farm.field.plots)) {
            plot->OnSeasonChange(season);
            ++plot;
        }
    }
    UpdateFarmerDailyCounters(farmer);
    dog.DayUpdate();
    UpdateTVShoppingDeliveryCountdown(&tv_shopping);
    npcs.DayUpdate(clock, event_state, farmer, farm);
    npcs.InitializeSchedules(*this);
    if (npcs.gotz.IsConstructionComplete()) {
        switch (npcs.gotz.GetConstruction()) {
        case Gotz::CONSTRUCTION_NONE:
            break;
        case Gotz::CONSTRUCTION_UPGRADE_FARMHOUSE:
            if (farm.farm_house.GetUpgradeLevel() <= FARMHOUSE_UPGRADE_FIRST_EXTENSION)
                farm.farm_house.UpgradeHouseLevel();
            else
                farm.farm_house.AddBathroom();
            break;
        case Gotz::CONSTRUCTION_UPGRADE_COOP:
            farm.coop.Upgrade();
            break;
        case Gotz::CONSTRUCTION_UPGRADE_BARN:
            farm.barn.Upgrade();
            break;
        case Gotz::CONSTRUCTION_BUILD_TOWN_COTTAGE:
            MarkTownCottageOwned();
            break;
        case Gotz::CONSTRUCTION_WINDOW_WITH_SHUTTERS:
            farm.farm_house.SetWindowStyle(0);
            break;
        case Gotz::CONSTRUCTION_WINDOW_WITHOUT_SHUTTERS:
            farm.farm_house.SetWindowStyle(1);
            break;
        case Gotz::CONSTRUCTION_ROUND_WINDOW:
            farm.farm_house.SetWindowStyle(2);
            break;
        case Gotz::CONSTRUCTION_RED_MAILBOX:
            farm.farm_house.SetMailboxStyle(0);
            break;
        case Gotz::CONSTRUCTION_BLUE_MAILBOX:
            farm.farm_house.SetMailboxStyle(1);
            break;
        case Gotz::CONSTRUCTION_STRANGE_MAILBOX:
            farm.farm_house.SetMailboxStyle(2);
            break;
        case Gotz::CONSTRUCTION_RED_DOGHOUSE:
            farm.farm_house.SetDoghouseStyle(0);
            break;
        case Gotz::CONSTRUCTION_BLUE_DOGHOUSE:
            farm.farm_house.SetDoghouseStyle(1);
            break;
        case Gotz::CONSTRUCTION_STRANGE_DOGHOUSE:
            farm.farm_house.SetDoghouseStyle(2);
            break;
        }
        npcs.gotz.FinishConstruction();
    } else {
        npcs.gotz.UpdateConstructionWorksite();
    }
    if (npcs.saibara.IsOrderComplete()) {
        switch (static_cast<i32>(npcs.saibara.GetOrder())) {
        case BLACKSMITH_ORDER_MAYONNAISE_MAKER:
            if (!farm.coop.method_0800C5C4())
                farm.coop.method_0800C888();
            break;
        case BLACKSMITH_ORDER_CHEESE_MAKER:
            if (!farm.barn.method_0800CF00())
                farm.barn.method_0800D3A0();
            break;
        case BLACKSMITH_ORDER_YARN_MAKER:
            if (!farm.barn.method_0800CF08())
                farm.barn.method_0800D3B8();
            break;
        }
    }
    if (clock.calendar.date.GetDay() == 0)
        StartMoneyAccountSeason(&money_account);
    else
        StartMoneyAccountDay(&money_account);
    field_items.Reset();
    ResetWildDogRuntimeState(wild_dog);
    mountain_cottage_fireplace_lit = false;
    town_cottage_fireplace_lit = false;
}


bool GameStateSaveImage::CollectShippingRevenue()
{
    u32 value = farm.shipping_bin.GetValueShipped();
    AddMoneyToAccount(&money_account, value);
    // The shooting-star wish doubles this settlement, even if it is zero.
    // Consume the pending bonus here; do not change product prices.
    if (shooting_star_shipping_bonus != 0) {
        AddMoneyToAccount(&money_account, value);
        shooting_star_shipping_bonus = 0;
    }
    farm.shipping_bin.ResetValueShipped();
    return value != 0;
}

void GameStateSaveImage::MarkSmallFishOfferedAtBeach() { offered_small_fish_at_beach = true; }

bool GameStateSaveImage::UpdateHarvestingMinigameRecord(u32 value)
{
    if (value > 99) value = 99;
    if (sprite_harvesting_record < value) {
        sprite_harvesting_record = value;
        return true;
    }
    return false;
}

bool GameStateSaveImage::UpdateAnimalCareMinigameRecord(u32 value)
{
    if (value > 99) value = 99;
    if (sprite_animal_care_record < value) {
        sprite_animal_care_record = value;
        return true;
    }
    return false;
}

bool GameStateSaveImage::UpdateWateringMinigameRecord(u32 value)
{
    if (value > 99) value = 99;
    if (sprite_watering_record < value) {
        sprite_watering_record = value;
        return true;
    }
    return false;
}

void InitializeGameDisplayOptions(GameDisplayOptions * options)
{
    options->control_scheme = 0;
    options->show_clock = 1;
    options->show_portrait = 1;
    options->show_nameplate = 1;
}

void InitializeTVShoppingOrderState(TVShoppingOrderState * state)
{
    state->selection = TV_SHOPPING_ITEM_NONE;
    state->pending_item = TV_SHOPPING_ITEM_NONE;
    state->countdown = 0;
}

u32 GetTVShoppingSelection(TVShoppingOrderState const * state)
{
    return state->selection;
}

u32 GetTVShoppingPendingItem(TVShoppingOrderState const * state)
{
    return state->pending_item;
}

bool IsTVShoppingDeliveryReady(TVShoppingOrderState const * state)
{
    return state->pending_item != TV_SHOPPING_ITEM_NONE && state->countdown == 0;
}

void SetTVShoppingSelection(TVShoppingOrderState * state, u32 item)
{
    state->selection = item;
}

void ConfirmTVShoppingOrder(TVShoppingOrderState * state)
{
    state->pending_item = state->selection;
    state->countdown = 2;
}

void CompleteTVShoppingDelivery(TVShoppingOrderState * state)
{
    if (state->pending_item == state->selection)
        state->selection = TV_SHOPPING_ITEM_NONE;
    state->pending_item = TV_SHOPPING_ITEM_NONE;
}

void UpdateTVShoppingDeliveryCountdown(TVShoppingOrderState * state)
{
    if (state->selection != TV_SHOPPING_ITEM_NONE &&
        state->pending_item != TV_SHOPPING_ITEM_NONE && state->countdown != 0)
        --state->countdown;
}

u32 CalculateSaveImageChecksum(GameStateSaveImage const * image, u32 count)
{
    u32 sum = 0;
    if (image != nullptr && count != 0) {
        u8 const * cursor = reinterpret_cast<u8 const *>(image);
        do {
            sum += *cursor++;
        } while (--count != 0);
    }
    return sum;
}

u32 GetSaveImageRecordSize()
{
    return sizeof(SramSaveRecord);
}

u32 WriteGameStateSaveImage(GameStateSaveImage const * image, SramAccess * access, u32 offset)
{
    u32 const record_offset = offset;
    u32 const size = sizeof(*image);
    u32 error;
    u32 stage;

    if (!access->Write(offset, &size, sizeof(size))) {
        error = SramAccess::GetStatus();
        stage = GAME_STATE_SAVE_WRITE_SIZE_ERROR;
    } else {
        offset += offsetof(SramSaveRecord, image);
        if (!access->Write(offset, image, size)) {
            error = SramAccess::GetStatus();
            stage = GAME_STATE_SAVE_WRITE_IMAGE_ERROR;
        } else {
            offset = record_offset + offsetof(SramSaveRecord, checksum);
            u32 const checksum = CalculateSaveImageChecksum(image, size);
            if (access->Write(offset, &checksum, sizeof(checksum)))
                return 0;

            error = SramAccess::GetStatus();
            stage = GAME_STATE_SAVE_WRITE_CHECKSUM_ERROR;
        }
    }
    return error | stage;
}

GameStateSaveImage::GameStateSaveImage(SramAccess & access, u32 offset, u32 & status)
    : farm(gText_LoadError), farmer(gText_LoadError, GameDate(SEASON_SPRING, 0)),
      dog(gText_LoadError), ball_location(MAP_NONE, 0, 0), link_record(1)
{
    status = 0;
    u32 stored_size = 0;
    // Use the validated length for both the image read and its checksum.
    u32 image_bytes;
    if (!access.Read(&stored_size, offset, sizeof(stored_size)) ||
        (image_bytes = stored_size) != sizeof(*this)) {
        status |= GAME_STATE_SAVE_READ_RECORD_ERROR | SramAccess::GetStatus();
        return;
    }
    if (!access.Read(this, offset + offsetof(SramSaveRecord, image), image_bytes)) {
        status |= GAME_STATE_SAVE_READ_IMAGE_ERROR | SramAccess::GetStatus();
        return;
    }
    u32 const checksum_offset = offset + offsetof(SramSaveRecord, checksum);
    u32 checksum = 0;
    if (!access.Read(&checksum, checksum_offset, sizeof(checksum))) {
        status |= GAME_STATE_SAVE_READ_CHECKSUM_ERROR | SramAccess::GetStatus();
        return;
    }
    if (CalculateSaveImageChecksum(this, image_bytes) != checksum)
        status |= GAME_STATE_SAVE_READ_RECORD_ERROR | SramAccess::GetStatus();
}

static inline void AppendMemorialAnimalName(FixedStr<899> & output, char const * name)
{
    FixedStr<899> & message = output;
    // The zero quotient keeps the length and copy operands separate in agbcp.
    char const * name_for_length = name
        + static_cast<u8>(reinterpret_cast<uptr>(name)) / 256u;
    u32 used = strlen(message);
    char * destination = &message[used];
    u32 remaining = message.MAX_LENGTH - used;
    if (remaining != 0) {
        u32 length = min_inl<u32>(strlen(name_for_length), remaining);
        memcpy(destination, name, length);
        destination[length] = '\0';
    }
}

extern "C" void AppendAnimalMemorialNames(GameSceneState * state,
    MaryLivestockLifeState life_state, FixedStr<899> & output)
{
    // The original copies both controls before iterating over the animals.
    char line_break_storage[sizeof("\r\n")];
    char wait_storage[sizeof("\x01")];
    memcpy(line_break_storage, gText_AnimalMemorial_LineBreak, sizeof(line_break_storage));
    memcpy(wait_storage, gText_AnimalMemorial_Continue, sizeof(wait_storage));
    char const * const line_break = gText_AnimalMemorial_LineBreak;
    char const * const wait = gText_AnimalMemorial_Continue;
    bool first = true;
    u32 count = 0;
    u32 const chicken_capacity = state->save->farm.coop.GetCapacity();
    for (u32 i = 0; i < chicken_capacity; ++i) {
        Chicken * animal = state->save->farm.coop.GetChicken(i);
        if (animal != nullptr && animal->GetLifeState() == life_state) {
            if (first)
                first = false;
            else
                output += line_break;
            AppendMemorialAnimalName(output, animal->GetName());
            if (++count > 2) {
                output += wait;
                count = 0;
            }
        }
    }
    u32 const barn_capacity = state->save->farm.barn.GetCapacity();
    char const * barn_text;
    for (u32 i = 0; i < barn_capacity; ++i) {
        Cow * animal = state->save->farm.barn.GetCow(i);
        if (animal != nullptr && animal->GetLifeState() == life_state) {
            if (first)
                first = false;
            else {
                barn_text = line_break;
                output += barn_text;
            }
            barn_text = animal->GetName();
            AppendMemorialAnimalName(output, barn_text);
            if (++count > 2) {
                output += wait;
                count = 0;
            }
        }
    }
    for (u32 i = 0; i < barn_capacity; ++i) {
        Sheep * animal = state->save->farm.barn.GetSheep(i);
        if (animal != nullptr && animal->GetLifeState() == life_state) {
            if (first)
                first = false;
            else {
                barn_text = line_break;
                output += barn_text;
            }
            barn_text = animal->GetName();
            AppendMemorialAnimalName(output, barn_text);
            if (++count > 2) {
                output += wait;
                count = 0;
            }
        }
    }
    if (count != 0)
        output += wait;
}



// DayUpdate compares tomorrow with these 25 one-based calendar dates before
// choosing random weather. The next object's alignment supplies the gap.
u8 const gMandatorySunnyCalendarDates[] ALIGN(1) = {
    SEASON_SPRING | DAY_01 << 2,
    SEASON_SPRING | DAY_17 << 2,
    SEASON_SPRING | DAY_18 << 2,
    SEASON_SPRING | DAY_21 << 2,
    SEASON_SPRING | DAY_22 << 2,
    SEASON_SPRING | DAY_30 << 2,
    SEASON_SUMMER | DAY_01 << 2,
    SEASON_SUMMER | DAY_06 << 2,
    SEASON_SUMMER | DAY_07 << 2,
    SEASON_SUMMER | DAY_19 << 2,
    SEASON_SUMMER | DAY_20 << 2,
    SEASON_SUMMER | DAY_24 << 2,
    SEASON_FALL | DAY_02 << 2,
    SEASON_FALL | DAY_03 << 2,
    SEASON_FALL | DAY_08 << 2,
    SEASON_FALL | DAY_09 << 2,
    SEASON_FALL | DAY_13 << 2,
    SEASON_FALL | DAY_17 << 2,
    SEASON_FALL | DAY_18 << 2,
    SEASON_FALL | DAY_20 << 2,
    SEASON_FALL | DAY_21 << 2,
    SEASON_FALL | DAY_30 << 2,
    SEASON_WINTER | DAY_14 << 2,
    SEASON_WINTER | DAY_24 << 2,
    SEASON_WINTER | DAY_30 << 2,
};
