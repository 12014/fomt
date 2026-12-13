#include <new>
#include "prelude.h"
#include "gbaio.h"
#include "ui_text_window.hh"
#include "map_clock_status.hh"
#include "time_of_day_types.hh"

#include "fomt_constants.hh"

#include <string.h>

enum {
    MAP_CLOCK_STATUS_INDICATOR_TILE_COUNT = 4,
    MAP_CLOCK_STATUS_TOOL_BUTTON_GROUP = 5,
};

static inline u8 const * GetMapClockStatusGlyph(u32 index)
{
    return gMapClockStatusGlyphTiles + index * TILE_SIZE_4BPP;
}

inline MapClockStatusHudData::MapClockStatusHudData()
    : weather_and_button_archive(gMapClockStatusHudSpriteArchive),
      tool_icon_archive(gCommonIndexedResourceArchive),
      palette_dirty(1), weather(WEATHER_SUNNY), weather_tiles(2),
      weather_tiles_dirty(1), tool_icon_visible(0), tool_icon_tiles(2),
      tool_icon_dirty(1), tool_button_tiles(2), tool_button_tiles_dirty(1)
{
#if defined(REGION_DE)
    u8 const * middle_glyph = GetMapClockStatusGlyph(29);
    u32 (&first_label_tile)[8] = date_tiles.tiles[4];
    date_tiles.SetTile(5, middle_glyph);
    date_tiles.SetTile(first_label_tile, GetMapClockStatusGlyph(28));
    date_tiles.SetTile(6, GetMapClockStatusGlyph(30));
#elif defined(REGION_JP) || defined(REGION_US) || defined(REGION_EU)
    date_tiles.SetTile(5, GetMapClockStatusGlyph(29));
#endif
#if defined(REGION_JP)
    time_tiles.SetTile(0, GetMapClockStatusGlyph(21));
    time_tiles.SetTile(1, GetMapClockStatusGlyph(19));
    // Slot 2 belongs to the weekday setter; this fixed glyph occupies slot 3.
    time_tiles.SetTile(3, GetMapClockStatusGlyph(20));
#endif
    u8 blank[TILE_SIZE_4BPP];
    memset(blank, 0, sizeof(blank));
    time_tiles.SetTile(7, blank);
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    time_tiles.SetTile(3, blank);
#endif
}

MapClockStatusHudWidget::MapClockStatusHudWidget(u32 background, u32 screen,
    u32 palette, u32 mode)
    : ControlWidget(128, 136, 112, 24, background, screen, palette, mode), content()
{
}

MapClockStatusHudWidget::~MapClockStatusHudWidget()
{
}

MapClockStatusHudContent::MapClockStatusHudContent()
    : state(new MapClockStatusHudData)
{
}

MapClockStatusHudContent::~MapClockStatusHudContent()
{
    delete state;
}

static inline bool HudHasHandle(ObjPaletteCollectionEntry const & entry)
{
    return entry.handle != 0;
}

static inline bool HudHasHandle(ObjTileCollectionEntry const & entry)
{
    return entry.handle != 0;
}

static inline void QueueHudCopy(HardwareDmaCopyLink & link,
    void const * source, void * destination, u32 bytes, HardwareLinkedList * queue)
{
    link.source = source;
    link.destination = destination;
    link.byte_count = bytes;
    queue->Append(&link);
}

static inline void SubmitHudSprite(HardwareSpriteBufferState * buffer,
    HardwareSpriteOamRecord const & sprite)
{
    u32 count = buffer->sprite_count;
    if (count < ARRAY_COUNT(buffer->sprites)) {
        HardwareSpriteOamSlot & destination = buffer->sprites[count];
        memcpy(&destination, &sprite, offsetof(HardwareSpriteOamRecord, affine_coefficient));
        buffer->sprite_count = count + 1;
    }
}

static inline u32 HudPaletteBank(ObjPaletteCollectionEntry & entry)
{
    return GetObjPaletteBank(&entry, entry.handle);
}

static inline void DrawHudTileBuffer(MapClockStatusHudTileBuffer & tiles,
    i32 x, i32 y, u32 palette, HardwareSpriteBufferState * buffer, HardwareLinkedList * queue)
{
    if (HudHasHandle(tiles.tile_allocation)) {
        u32 tile = tiles.tile_allocation.GetTileIndex();
        if (tiles.dirty && !tiles.upload.IsQueued()) {
            QueueHudCopy(tiles.upload, tiles.tiles,
                OBJ_VRAM_TILES[tile], 256, queue);
            tiles.dirty = 0;
        }
        HardwareSpriteOamRecord sprite = {};
        sprite.mosaic = 1;
        sprite.shape = 1;
        sprite.size = 2;
        sprite.y = y;
        sprite.x = x;
        sprite.tile_index = tile;
        sprite.palette_bank = static_cast<u16>(palette);
        SubmitHudSprite(buffer, sprite);
    }
}

void DrawMapClockStatusHud(MapClockStatusHudContent const * hud, i32 x, i32 y,
    HardwareSpriteBufferState * buffer, HardwareLinkedList * queue)
{
    MapClockStatusHudData * state = hud->state;
    if (!HudHasHandle(state->palette)) return;
    u32 palette = HudPaletteBank(state->palette);
    if (state->palette_dirty && !state->palette_upload.IsQueued()) {
        QueueHudCopy(state->palette_upload,
            state->weather_and_button_archive.GetGroupData(WEATHER_SUNNY).palettes.data,
            OBJ_PLTT_BANKS[palette], PLTT_SIZE_4BPP, queue);
        state->palette_dirty = 0;
    }
    i32 draw_x = x + 4;
    i32 draw_y = y + 4;
    DrawHudTileBuffer(state->date_tiles, draw_x, draw_y, palette, buffer, queue);
    DrawHudTileBuffer(state->time_tiles, draw_x + 32, draw_y, palette, buffer, queue);
    HardwareSpriteOamRecord base = {};
    base.mosaic = 1;
    base.size = 1;
    if (HudHasHandle(state->weather_tiles)) {
        u32 tile = state->weather_tiles.GetTileIndex();
        if (state->weather_tiles_dirty && !state->weather_tile_upload.IsQueued()) {
            IndexedResourceGroupResult group = ResolveIndexedResourceGroup(&state->weather_and_button_archive, state->weather);
            QueueHudCopy(state->weather_tile_upload, group.tiles.data,
                OBJ_VRAM_TILES[tile],
                MAP_CLOCK_STATUS_INDICATOR_TILE_COUNT * TILE_SIZE_4BPP, queue);
            state->weather_tiles_dirty = 0;
        }
        HardwareSpriteOamRecord sprite = base;
        sprite.y = draw_y;
        sprite.x = draw_x + 64;
        sprite.tile_index = tile;
        sprite.palette_bank = static_cast<u16>(palette);
        SubmitHudSprite(buffer, sprite);
    }
    if (!HudHasHandle(state->tool_icon_tiles) || !HudHasHandle(state->tool_icon_palette)) return;
    HardwareSpriteOamRecord sprite = base;
    sprite.y = draw_y;
    sprite.x = draw_x + 88;
    if (state->tool_icon_visible) {
        u32 tile = state->tool_icon_tiles.GetTileIndex();
        u32 tool_palette = HudPaletteBank(state->tool_icon_palette);
        if (state->tool_icon_dirty) {
            IndexedResourceGroupResult group = ResolveIndexedResourceGroup(&state->tool_icon_archive, state->tool_icon_id);
            if (!state->tool_tile_upload.IsQueued()) {
                QueueHudCopy(state->tool_tile_upload, group.tiles.data,
                    OBJ_VRAM_TILES[tile], 128, queue);
            }
            if (!state->tool_palette_upload.IsQueued()) {
                QueueHudCopy(state->tool_palette_upload, group.palettes.data,
                    OBJ_PLTT_BANKS[tool_palette], PLTT_SIZE_4BPP, queue);
            }
            state->tool_icon_dirty = 0;
        }
        sprite.tile_index = tile;
        sprite.palette_bank = static_cast<u16>(tool_palette);
        SubmitHudSprite(buffer, sprite);
    }
    if (HudHasHandle(state->tool_button_tiles)) {
        u32 tile = state->tool_button_tiles.GetTileIndex();
        if (state->tool_button_tiles_dirty && !state->tool_button_upload.IsQueued()) {
            IndexedResourceGroupResult group = ResolveIndexedResourceGroup(
                &state->weather_and_button_archive, MAP_CLOCK_STATUS_TOOL_BUTTON_GROUP);
            QueueHudCopy(state->tool_button_upload, group.tiles.data,
                OBJ_VRAM_TILES[tile],
                MAP_CLOCK_STATUS_INDICATOR_TILE_COUNT * TILE_SIZE_4BPP, queue);
            state->tool_button_tiles_dirty = 0;
        }
        HardwareSpriteOamRecord & record = sprite;
        record.tile_index = tile;
        record.palette_bank = palette;
        SubmitHudSprite(buffer, sprite);
    }
}

static inline void WriteCalendarSeason(MapClockStatusHudData * state, int season)
{
    u32 tiles[2];
    switch (season) {
    default:
    case SEASON_SPRING: tiles[0] = 11; tiles[1] = 12; break;
    case SEASON_SUMMER: tiles[0] = 13; tiles[1] = 14; break;
    case SEASON_FALL:   tiles[0] = 15; tiles[1] = 16; break;
    case SEASON_WINTER: tiles[0] = 17; tiles[1] = 18; break;
    }
    memcpy(state->date_tiles.tiles[0], GetMapClockStatusGlyph(tiles[0]), TILE_SIZE_4BPP);
    state->date_tiles.dirty = 1;
    state->date_tiles.SetTile(1, GetMapClockStatusGlyph(tiles[1]));
}

static inline void WriteCalendarTens(MapClockStatusHudData * state, u32 index, i32 tens)
{
    if (tens > 0) {
        state->date_tiles.SetTile(index, GetMapClockStatusGlyph(tens));
    } else {
        u8 blank[TILE_SIZE_4BPP];
        memset(blank, 0, sizeof(blank));
        state->date_tiles.SetTile(index, blank);
    }
}

static inline void WriteCalendarWeekday(MapClockStatusHudData * state, u32 weekday)
{
#if defined(REGION_JP)
    state->time_tiles.SetTile(MAP_CLOCK_TIME_WEEKDAY_FIRST_TILE, GetMapClockStatusGlyph(weekday + 21));
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    u32 tiles[3];
    switch (weekday) {
    default:
    case DAY_OF_WEEK_SUNDAY:    tiles[0] = 96;  tiles[1] = 97;  tiles[2] = 98;  break;
    case DAY_OF_WEEK_MONDAY:    tiles[0] = 99;  tiles[1] = 100; tiles[2] = 101; break;
    case DAY_OF_WEEK_TUESDAY:   tiles[0] = 102; tiles[1] = 103; tiles[2] = 104; break;
    case DAY_OF_WEEK_WEDNESDAY: tiles[0] = 105; tiles[1] = 106; tiles[2] = 107; break;
    case DAY_OF_WEEK_THURSDAY:  tiles[0] = 108; tiles[1] = 109; tiles[2] = 110; break;
    case DAY_OF_WEEK_FRIDAY:    tiles[0] = 111; tiles[1] = 112; tiles[2] = 113; break;
    case DAY_OF_WEEK_SATURDAY:  tiles[0] = 114; tiles[1] = 115; tiles[2] = 116; break;
    }
    memcpy(state->time_tiles.tiles[MAP_CLOCK_TIME_WEEKDAY_FIRST_TILE],
        GetMapClockStatusGlyph(tiles[0]), TILE_SIZE_4BPP);
    state->time_tiles.dirty = 1;
    state->time_tiles.SetTile(MAP_CLOCK_TIME_WEEKDAY_FIRST_TILE + 1, GetMapClockStatusGlyph(tiles[1]));
    state->time_tiles.SetTile(MAP_CLOCK_TIME_WEEKDAY_FIRST_TILE + 2, GetMapClockStatusGlyph(tiles[2]));
#endif
}

static inline void WriteCalendarHour(MapClockStatusHudData * state, u32 hour)
{
#if defined(REGION_JP) || defined(REGION_US) || defined(REGION_EU)
    u32 meridiem = 30;
    if (hour <= 11)
        meridiem = 28;
    state->date_tiles.SetTile(4, GetMapClockStatusGlyph(meridiem));
#if defined(REGION_JP)
    u32 display_hour = hour;
    if (display_hour > 11)
        display_hour -= 12;
#elif defined(REGION_US) || defined(REGION_EU)
    u32 display_hour = 12;
    if (hour != 12) {
        display_hour = hour;
        if (display_hour > 11)
            display_hour -= 12;
    }
#endif
#elif defined(REGION_DE)
    u32 display_hour = hour;
#endif
    i32 tens = display_hour / 10;
    u32 ones = display_hour % 10;
    WriteCalendarTens(state, MAP_CLOCK_DATE_HOUR_TENS_TILE, tens);
    u8 const * ones_tile = GetMapClockStatusGlyph(ones);
#if defined(REGION_DE)
    // The 24-hour layout puts the hour units in the time buffer.
    state->time_tiles.SetTile(4, ones_tile);
#elif defined(REGION_JP) || defined(REGION_US) || defined(REGION_EU)
    state->date_tiles.SetTile(7, ones_tile);
#endif
}

extern "C" void UpdateMapClockStatusHudCalendar(MapClockStatusHudContent const * hud,
    GameCalendar const & calendar, u8 show_colon)
{
    MapClockStatusHudData * state = hud->state;
    WriteCalendarSeason(state, calendar.date.GetSeason());

    u32 const day = calendar.date.GetDay() + 1;
    u32 cycle_year = calendar.year.GetCycleYear();
    u32 season = calendar.date.GetSeason();
    cycle_year += 6;
    u32 days = season * 30 + cycle_year * 120 + day - 1;
    u32 weekday = GameWeekday(days).value;

    i32 tens = day / 10;
    u32 ones = day % 10;
    WriteCalendarTens(state, 2, tens);
    state->date_tiles.SetTile(3, GetMapClockStatusGlyph(ones));
    WriteCalendarWeekday(state, weekday);

    // The clock reads the full calendar word and takes the hour from bits 16-20.
    u32 calendar_word;
    memcpy(&calendar_word, &calendar, sizeof(calendar_word));
#if defined(REGION_DE)
    u32 hour = (calendar_word << 11) >> 27;
#elif defined(REGION_JP) || defined(REGION_US) || defined(REGION_EU)
    // Keep the hour in r0 until the 12-hour conversion starts.
    register u32 hour asm("r0") = (calendar_word << 11) >> 27;
    asm("" : : "l"(hour));
#endif
    WriteCalendarHour(state, hour);

    u32 minute_digits = (calendar.time.clock_minute / 10) * 10;
    u32 minute_tens = minute_digits / 10;
    u32 minute_ones = minute_digits % 10;
    u8 const * tens_pixels = GetMapClockStatusGlyph(minute_tens);
#if defined(REGION_JP) || defined(REGION_US) || defined(REGION_EU)
    // The 12-hour layouts take the colon tile address before writing the minutes.
    u32 (&colon)[8] = state->time_tiles.tiles[MAP_CLOCK_TIME_COLON_TILE];
#elif defined(REGION_DE)
    u32 const colon = MAP_CLOCK_TIME_COLON_TILE;
#endif
    state->time_tiles.SetTile(MAP_CLOCK_TIME_MINUTE_TENS_TILE, tens_pixels);
    state->time_tiles.SetTile(MAP_CLOCK_TIME_MINUTE_TENS_TILE + 1, GetMapClockStatusGlyph(minute_ones));

    if (show_colon) {
        state->time_tiles.SetTile(colon, GetMapClockStatusGlyph(10));
    } else {
        u8 blank[TILE_SIZE_4BPP];
        memset(blank, 0, sizeof(blank));
        state->time_tiles.SetTile(colon, blank);
    }
}

void SetMapClockStatusHudSeason(MapClockStatusHudContent const * hud, int season)
{
    WriteCalendarSeason(hud->state, season);
}

void SetMapClockStatusHudDayAndWeekday(MapClockStatusHudContent const * hud,
    u32 day, u32 weekday)
{
    MapClockStatusHudData * state = hud->state;
    i32 tens = day / 10;
    u32 ones = day % 10;
    WriteCalendarTens(state, 2, tens);
    u8 const * ones_tile = GetMapClockStatusGlyph(ones);
    memcpy(state->date_tiles.tiles[3], ones_tile, TILE_SIZE_4BPP);
    state->date_tiles.dirty = 1;
    WriteCalendarWeekday(state, weekday);
}

void SetMapClockStatusHudHour(MapClockStatusHudContent const * hud, u32 hour)
{
    WriteCalendarHour(hud->state, hour);
}

void SetMapClockStatusHudColonVisible(MapClockStatusHudContent const * hud, u8 visible)
{
    MapClockStatusHudData * state = hud->state;
    if (visible != 0) {
        u8 const * colon = GetMapClockStatusGlyph(10);
        memcpy(state->time_tiles.tiles[MAP_CLOCK_TIME_COLON_TILE], colon, TILE_SIZE_4BPP);
        state->time_tiles.dirty = 1;
    } else {
        u8 blank[TILE_SIZE_4BPP];
        memset(blank, 0, sizeof(blank));
        u8 const * pixels = blank;
        memcpy(state->time_tiles.tiles[MAP_CLOCK_TIME_COLON_TILE], pixels, TILE_SIZE_4BPP);
        state->time_tiles.dirty = 1;
    }
}

void SetMapClockStatusHudMinuteDigits(MapClockStatusHudContent const * hud, u32 value)
{
    MapClockStatusHudData * state = hud->state;
    u32 tens = value / 10;
    u32 ones = value % 10;
    u8 const * tens_tile = GetMapClockStatusGlyph(tens);
    memcpy(state->time_tiles.tiles[MAP_CLOCK_TIME_MINUTE_TENS_TILE], tens_tile, TILE_SIZE_4BPP);
    state->time_tiles.dirty = 1;
    u8 const * ones_tile = GetMapClockStatusGlyph(ones);
    memcpy(state->time_tiles.tiles[MAP_CLOCK_TIME_MINUTE_TENS_TILE + 1], ones_tile, TILE_SIZE_4BPP);
    state->time_tiles.dirty = 1;
}

void SetMapClockStatusHudWeather(MapClockStatusHudContent const * hud, u32 weather)
{
    MapClockStatusHudData * state = hud->state;
    u32 next = state->weather;
    switch (weather) {
    case WEATHER_SUNNY:     next = WEATHER_SUNNY;     break;
    case WEATHER_RAIN:      next = WEATHER_RAIN;      break;
    case WEATHER_SNOW:      next = WEATHER_SNOW;      break;
    case WEATHER_TYPHOON:   next = WEATHER_TYPHOON;   break;
    case WEATHER_SNOWSTORM: next = WEATHER_SNOWSTORM; break;
    }
    if (next != state->weather) {
        state->weather = next;
        state->weather_tiles_dirty = 1;
    }
}

void SetMapClockStatusHudToolIcon(MapClockStatusHudContent const * hud, u32 icon_id)
{
    MapClockStatusHudData * state = hud->state;
    if (state->tool_icon_visible == 0 || icon_id != state->tool_icon_id) {
        state->tool_icon_visible = 1;
        state->tool_icon_id = icon_id;
        state->tool_icon_dirty = 1;
    }
}

void ClearMapClockStatusHudToolIcon(MapClockStatusHudContent const * hud)
{
    MapClockStatusHudData * state = hud->state;
    if (state->tool_icon_visible != 0) {
        state->tool_icon_visible = 0;
        state->tool_icon_dirty = 1;
    }
}

void ClearMapClockStatusWidgetToolIcon(MapClockStatusHudWidget const * widget)
{
    ClearMapClockStatusHudToolIcon(&widget->content);
}

void SetMapClockStatusWidgetToolIcon(MapClockStatusHudWidget const * widget, u32 icon_id)
{
    SetMapClockStatusHudToolIcon(&widget->content, icon_id);
}

void SetMapClockStatusWidgetWeather(MapClockStatusHudWidget const * widget, u32 weather)
{
    SetMapClockStatusHudWeather(&widget->content, weather);
}

void SetMapClockStatusWidgetMinuteDigits(MapClockStatusHudWidget const * widget, u32 value)
{
    SetMapClockStatusHudMinuteDigits(&widget->content, value);
}

void SetMapClockStatusWidgetColonVisible(MapClockStatusHudWidget const * widget, u8 visible)
{
    SetMapClockStatusHudColonVisible(&widget->content, visible);
}

void SetMapClockStatusWidgetHour(MapClockStatusHudWidget const * widget, u32 hour)
{
    SetMapClockStatusHudHour(&widget->content, hour);
}

void SetMapClockStatusWidgetDayAndWeekday(MapClockStatusHudWidget const * widget, u32 day, u32 weekday)
{
    SetMapClockStatusHudDayAndWeekday(&widget->content, day, weekday);
}

void SetMapClockStatusWidgetSeason(MapClockStatusHudWidget const * widget, int season)
{
    SetMapClockStatusHudSeason(&widget->content, season);
}

void UpdateMapClockStatusWidgetCalendar(MapClockStatusHudWidget const * widget,
    GameCalendar const & calendar, u8 show_colon)
{
    UpdateMapClockStatusHudCalendar(&widget->content, calendar, show_colon);
}

u32 MapClockStatusHudWidget::Draw(
    HardwareSpriteBufferState * sprites, HardwareDisplayState * display,
    HardwareLinkedList * uploads, HardwareLinkedList * commands)
{
    u32 const state = Update(display, uploads, commands);
    if (state == 3) {
        i32 x = GetX();
        i32 y = GetY();
        DrawMapClockStatusHud(&content, x, y, sprites, uploads);
    }
    return state;
}
