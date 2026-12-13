#include "npc_schedule.hh"
#include "byte_search.h"
#include "npc_collection.hh"
#include "game_state.hh"
#include "npc_schedule_rick.hh"
#include "npc_schedule_popuri.hh"
#include "npc_schedule_lillia.hh"
#include "npc_schedule_child.hh"
#include "npc_schedule_cliff.hh"
#include "npc_schedule_zack.hh"
#include "npc_schedule_doctor.hh"
#include "npc_schedule_ellen.hh"
#include "npc_schedule_jeff.hh"
#include "npc_schedule_karen.hh"
#include "npc_schedule_sasha.hh"
#include "npc_schedule_doug.hh"
#include "npc_schedule_ann.hh"
#include "npc_schedule_lou.hh"
#include "npc_schedule_basil.hh"
#include "npc_schedule_mary.hh"
#include "npc_schedule_anna.hh"
#include "npc_schedule_won.hh"
#include "npc_schedule_thomas.hh"
#include "npc_schedule_elli.hh"
#include "npc_schedule_stu.hh"
#include "npc_schedule_duke.hh"
#include "npc_schedule_manna.hh"
#include "npc_schedule_van.hh"
#include "npc_schedule_harris.hh"
#include "npc_schedule_carter.hh"
#include "npc_schedule_kai.hh"
#include "npc_schedule_gray.hh"
#include "npc_schedule_saibara.hh"
#include "npc_schedule_gotz.hh"
#include "npc_schedule_may.hh"
#include "npc_schedule_barley.hh"
#include "time_of_day.hh"
#include <string.h>

static inline void PreviousGameDate(GameDate & date)
{
    u32 day = date.GetDay();
    if (day == 0) {
        GameDate::SeasonValue previous(date.GetSeason());
        previous -= 1;
        date.season = previous.value;
        day = 29;
    } else {
        day = day - 1;
    }
    date.day = day;
}

struct PACKED ScheduleWeekday {
    MaryDayOfWeek value : 3;

    explicit ScheduleWeekday(u32 days)
    {
        if (days > DAY_OF_WEEK_SATURDAY)
            days %= DAY_OF_WEEK_SATURDAY + 1;

        // Replace only the low three bits of r6, preserving its upper bits.
        register u32 raw asm("r6");
        asm ("" : "=l"(raw));
        u32 upper = ~7u;
        u32 const weekday = days & 7;
        upper &= raw;
        raw = upper | weekday;
        reinterpret_cast<u8 &>(*this) = raw;
    }
};

GameDayDate::GameDayDate(GameCalendar const & calendar)
{
    GameDate date(calendar.date);

    u32 cycle_year = calendar.year.GetCycleYear();
    u32 season = calendar.date.GetSeason();
    u32 day = calendar.date.GetDay();
    cycle_year += 6;
    day += season * 30 + cycle_year * 120;
    ScheduleWeekday weekday(day);
    // Retain the native callee-save set selected for the packed temporaries.
    __asm__ volatile ("" : : : "r9", "sl");
    u32 year = calendar.GetYear(200);

    // Read the full calendar word. The hour occupies bits 16 through 20.
    u32 packed;
    memcpy(&packed, &calendar, sizeof(packed));
    if (((packed << 11) >> 27) < 6) {
        PreviousGameDate(date);
        if (date.GetSeason() == SEASON_WINTER && date.GetDay() == 29)
            --year;
        weekday.value = static_cast<MaryDayOfWeek>(
            weekday.value > 1 ? weekday.value - 1 : 6);
    }
    this->year = year;
    this->season = date.GetSeason();
    this->day = date.GetDay() + 1;
    this->weekday = weekday.value;
}

u8 const gNpcFestivalScheduleDates[] ALIGN(1) = {
    DATE_NEW_YEAR_FESTIVAL,
    DATE_SPRING_HORSE_RACE,
    DATE_COOKING_FESTIVAL,
    DATE_BEACH_DAY,
    DATE_CHICKEN_FESTIVAL,
    DATE_COW_FESTIVAL,
    DATE_FIREWORKS_FESTIVAL,
    DATE_MUSIC_FESTIVAL,
    DATE_HARVEST_FESTIVAL,
    DATE_FULL_MOON_FESTIVAL,
    DATE_FALL_HORSE_RACE,
    DATE_SHEEP_FESTIVAL,
    DATE_STARRY_NIGHT_FESTIVAL,
    DATE_YEAR_END_GATHERING,
};

extern "C" u32 IsNpcScheduleDateListed(u32 season, u32 day)
{
    // The caller supplies a one-based day.
    u32 key = season * 30 - 1;
    key += day;
    u8 const * first = gNpcFestivalScheduleDates;
    u8 const * end = first;
    end += ARRAY_COUNT(gNpcFestivalScheduleDates);
    u8 const * found = std::lower_bound(first, end, key, UnsignedByteLess());
    return found != end && !(key < *found);
}


void Npc::InitializeSchedule(ScheduleInfo const & info, GameStateSaveImage const * context)
{
    u32 selected = info.select_schedule(context);
    PathInfo const * path = nullptr;
    // Preserve all four native null/empty checks. num_schedules is not used
    // as a bound here; the selector supplies the index, without clamping it.
    if (info.schedules != nullptr) {
        Schedule const * schedule = info.schedules[selected];
        if (schedule != nullptr && schedule->num_time_entries != 0
            && schedule->time_entries != nullptr)
            path = schedule->time_entries[0].path;
    }
    ActorLocation initial = path != nullptr
        ? ActorLocation(Location(path->location_start, path->x_start, path->y_start), path->facing_start)
        : ActorLocation(Location(MAP_NONE, 0, 0), FACING_DOWN);
    SetLocation(initial);
    schedule_index = selected;
    schedule_entry_index = 0;
    path_point_index = 0;
    path_wait_frames = 0;
}

// Initialize the 31 regular NPC schedules, then the child when present.
void NpcCollection::InitializeSchedules(GameStateSaveImage const & state)
{
    lillia.InitializeSchedule(gLilliaScheduleData.descriptor, &state);
    rick.InitializeSchedule(gRickScheduleData.descriptor, &state);
    popuri.InitializeSchedule(gPopuriScheduleData.descriptor, &state);
    barley.InitializeSchedule(gBarleyScheduleData.descriptor, &state);
    may.InitializeSchedule(gMayScheduleData.descriptor, &state);
    saibara.InitializeSchedule(gSaibaraScheduleData.descriptor, &state);
    gray.InitializeSchedule(gGrayScheduleData.descriptor, &state);
    duke.InitializeSchedule(gDukeScheduleData.descriptor, &state);
    manna.InitializeSchedule(gMannaScheduleData.descriptor, &state);
    basil.InitializeSchedule(gBasilScheduleData.descriptor, &state);
    anna.InitializeSchedule(gAnnaScheduleData.descriptor, &state);
    mary.InitializeSchedule(gMaryScheduleData.descriptor, &state);
    thomas.InitializeSchedule(gThomasScheduleData.descriptor, &state);
    harris.InitializeSchedule(gHarrisScheduleData.descriptor, &state);
    ellen.InitializeSchedule(gEllenScheduleData.descriptor, &state);
    stu.InitializeSchedule(gStuScheduleData.descriptor, &state);
    jeff.InitializeSchedule(gJeffScheduleData.descriptor, &state);
    sasha.InitializeSchedule(gSashaScheduleData.descriptor, &state);
    karen.InitializeSchedule(gKarenScheduleData.descriptor, &state);
    doctor.InitializeSchedule(gDoctorScheduleData.descriptor, &state);
    elli.InitializeSchedule(gElliScheduleData.descriptor, &state);
    carter.InitializeSchedule(gCarterScheduleData.descriptor, &state);
    cliff.InitializeSchedule(gCliffScheduleData.descriptor, &state);
    doug.InitializeSchedule(gDougScheduleData.descriptor, &state);
    ann.InitializeSchedule(gAnnScheduleData.descriptor, &state);
    kai.InitializeSchedule(gKaiScheduleData.descriptor, &state);
    gotz.InitializeSchedule(gGotzScheduleData.descriptor, &state);
    zack.InitializeSchedule(gZackScheduleData.descriptor, &state);
    won.InitializeSchedule(gWonScheduleData.descriptor, &state);
    van.InitializeSchedule(gVanScheduleData.descriptor, &state);
    lou.InitializeSchedule(gLouScheduleData.descriptor, &state);
    Child * current_child = GetChild();
    if (current_child != nullptr) {
        current_child->InitializeSchedule(gChildScheduleData.descriptor, &state);
    }
}
