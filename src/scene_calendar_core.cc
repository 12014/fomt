#include <algorithm>
#include <new>
#include "npc_collection.hh"
#include "hardware_blend_owner.hh"
#include "thumb_register_scope.h"
#include "obj_palette_collection.hh"
// The native core reads this actual saved-image layout and its existing API.
#include "game_state.hh"
#include "scene_calendar_core.hh"

#include "hardware_display_state.hh"
#include "hardware_dma.hh"
#include "compression.hh"
#include "gbaio.h"

inline CalendarTextVariables::CalendarTextVariables()
    : day(0), season(0), partner_name(nullptr)
{
}

inline CalendarSprite::CalendarSprite(IndexedResourceProvider * archive)
    : resource(archive, 0, 0x100)
{
}

extern "C" u8 const gCalendarUiIndexedResourceArchive[];
extern "C" u8 const gCalendarMarkerIndexedResourceArchive[];
extern "C" u8 const gUiHandCursorArchive[];

CalendarSceneCore::CalendarSceneCore(GameStateSaveImage * image)
    : HardwareContext(HardwareInputRepeatParameters(30, 1)), image(image), dialogue_mode(0),
      ui(::operator new(sizeof(UiStateOwner)), 15, dialogue_mode),
      music_player_1(1), music_player_0(0), music_player_2(2),
      glyph_archive(gCalendarUiIndexedResourceArchive),
      marker_archive(gCalendarMarkerIndexedResourceArchive),
      cursor_archive(gUiHandCursorArchive),
      glyph_sprite(&glyph_archive), marker_sprite(&marker_archive), cursor_sprite(&cursor_archive),
      glyph_tiles(7), marker_tiles(6), cursor_tiles(4), date(SEASON_SPRING, 0)
{
    // Preserve the original saved register set during member construction.
    asm("" : : : "r10");
    date = this->image->clock.calendar.date;
    u32 value = this->image->clock.calendar.year.encoded;
    u32 remainder = value << 29;
    u32 cycles = value >> 3;
    u32 elapsed = cycles * 7;
    year = (remainder >> 29) + elapsed - 1;
    // The date rolls over at 06:00. Only the low five bits of the first clock byte hold the hour.
    if ((static_cast<u32>(*reinterpret_cast<u8 const *>(&this->image->clock.calendar.time))
            << 27 >> 27) < 6) {
        GameDate & current = date;
        u32 previous_day = current.GetDay();
        if (previous_day == 0) {
            current.season = static_cast<Season>(current.GetSeason() - 1);
            previous_day = 29;
        } else {
            --previous_day;
        }
        current.day = previous_day;
        if (date.GetSeason() == SEASON_WINTER && date.GetDay() == 29)
            --year;
    }

    switch (date.GetSeason()) {
    case SEASON_SPRING: season = SEASON_SPRING; break;
    case SEASON_SUMMER: season = SEASON_SUMMER; break;
    case SEASON_FALL:   season = SEASON_FALL;   break;
    case SEASON_WINTER: season = SEASON_WINTER; break;
    }

    if (this->image->npcs.GetPartnerCharacterId() == 0) {
        // Keep the unsigned year sentinel and the two signed date stores separate.
        i16 * year_slot = &wedding_year;
        i32 missing_year = 0xFFFF;
        asm("" : "+l"(missing_year));
        *year_slot = missing_year;
        i16 * season_slot = &wedding_season;
        i32 missing_season = -1;
        asm("" : "+l"(missing_season));
        *season_slot = missing_season;
        i16 * day_slot = &wedding_day;
        i32 missing_day = -1;
        *day_slot = missing_day;
    } else {
        WeddingDate const & wedding = this->image->npcs.GetWeddingDate();
        u32 max_year = 200;
        u32 encoded = wedding.encoded_year;
        u32 anniversary = (encoded >> 3) * 7 + (encoded << 29 >> 29);
        wedding_year = std::min(max_year, anniversary) - 1;
        switch (wedding.date.GetSeason()) {
        case SEASON_SPRING: wedding_season = SEASON_SPRING; break;
        case SEASON_SUMMER: wedding_season = SEASON_SUMMER; break;
        case SEASON_FALL:   wedding_season = SEASON_FALL;   break;
        case SEASON_WINTER: wedding_season = SEASON_WINTER; break;
        }
        wedding_day = wedding.date.GetDay() + 1;
    }
}

// The caller always supplies storage for the transition owner. Placement must not test it for null.
struct CalendarPlacement {};

inline void * operator new(size_t, void * pointer, CalendarPlacement)
{
    return pointer;
}

static inline u32 AdvanceCalendarCursor(u8 & cursor, u32 last)
{
    u32 next = cursor;
    if (next <= last - 1) {
        ++next;
        cursor = next;
        return next & 0xFF;
    }
    return 0;
}

static inline u32 RetreatCalendarCursor(u8 & cursor, u32 last)
{
    u32 next = cursor;
    if (next != 0) {
        --next;
        cursor = next;
        return next & 0xFF;
    }
    return last;
}

// Expose the hidden result slot so the final transfer constructs the owner in place.
extern "C" SceneTransitionOwner * RunCalendarScene(SceneTransitionOwner * result,
    CalendarSceneCore * core) asm("Run__17CalendarSceneCore");

extern "C" SceneTransitionOwner * RunCalendarScene(SceneTransitionOwner * result,
    CalendarSceneCore * core)
{
    EnableHardwareForcedBlank(core);
    core->LoadGraphics();
    core->BuildMonthGrid();
    HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
    HardwareDisplayRegisterValue mask(BLDCNT_TGT1_ALL);
    display->SetBlendControl(mask);
    HardwareBlendOwner blend(new HardwareBlendObject(GetHardwareDisplayState(&core->state)));
    blend.object->blend.Begin(0x889, 1, 1);
    GetHardwareCommandList(&core->state)->Append(blend.object);
    core->dialogue_phase = 2;
    core->phase = 0;
    u32 finished = 0;
    do {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        switch (core->phase) {
        case 0: {
            if (!blend.IsQueued())
                core->phase = 1;
            break;
        }
        case 1: {
            i32 valid = 0;
            do {
                if (static_cast<u16>(GetHardwareRepeatedKeys(&core->state)) & DPAD_RIGHT) {
                    u32 next = AdvanceCalendarCursor(core->cursor_column, 6);
                    // Keep the wrapped column store separate from the in-range update.
                    (&core->cursor_column)[static_cast<u16>(next) >> 16] = next;
                    core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
                } else if (static_cast<u16>(GetHardwareRepeatedKeys(&core->state)) & DPAD_LEFT) {
                    u32 next = RetreatCalendarCursor(core->cursor_column, 6);
                    // Keep the wrapped column store separate from the in-range update.
                    (&core->cursor_column)[static_cast<u16>(next) >> 16] = next;
                    core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
                } else if (static_cast<u16>(GetHardwareRepeatedKeys(&core->state)) & DPAD_DOWN) {
                    core->cursor_row = AdvanceCalendarCursor(core->cursor_row, 5);
                    core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
                } else if (static_cast<u16>(GetHardwareRepeatedKeys(&core->state)) & DPAD_UP) {
                    core->cursor_row = RetreatCalendarCursor(core->cursor_row, 5);
                    core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
                }
                if (core->days[core->cursor_row][core->cursor_column])
                    valid = 1;
            } while (!valid);
            if (static_cast<u16>(GetHardwarePressedKeys(&core->state)) & A_BUTTON) {
                core->selected_event = 99;
                for (i32 index = 1; index < 10; ++index) {
                    u8 const * base = reinterpret_cast<u8 const *>(core) + index * sizeof(CalendarEventMarker);
                    CalendarEventMarker const & event = *reinterpret_cast<CalendarEventMarker const *>(
                        base + offsetof(CalendarSceneCore, events));
                    // Both offsets fold to zero, keeping the packed row and column reads separate.
                    if (event.event_id != -1
                        && static_cast<u32>(core->events[index].icon.column)
                            + (static_cast<u16>(index) >> 16) == core->cursor_column
                        && static_cast<u32>(core->events[index].position.row)
                            + (static_cast<u16>(reinterpret_cast<uptr>(&event)) >> 16) == core->cursor_row) {
                        core->text_variables.day = base[offsetof(CalendarSceneCore, events)
                            + offsetof(CalendarEventMarker, day)];
                        core->text_variables.season = core->season;
                        core->selected_event = event.event_id;
                        break;
                    }
                }
                core->dialogue_phase = 0;
                core->phase = 2;
            } else {
                i32 cancel = 0;
                if ((static_cast<u16>(GetHardwarePressedKeys(&core->state)) & B_BUTTON)
                    || (static_cast<u16>(GetHardwarePressedKeys(&core->state)) & START_BUTTON))
                    cancel = 1;
                if (cancel)
                    core->phase = 3;
            }
            break;
        }
        case 2:
            if (core->dialogue_phase == 2)
                core->phase = 1;
            break;
        case 3:
            {
                HardwareBlendObject * active = blend.object;
                i32 speed = 0x889;
                active->blend.End(speed, 1, 1);
            }
            GetHardwareCommandList(&core->state)->Append(blend.object);
            core->phase = 4;
            break;
        case 4: {
            if (!blend.IsQueued())
                finished = 1;
            break;
        }
        }
        core->UpdateDialogue();
        core->Draw();
    } while (!finished);
    SceneTransitionOwner next;
    SceneTransitionOwnerTransfer handoff = next;
    new (result, CalendarPlacement()) SceneTransitionOwner(handoff.release());
    return result;
}

void CalendarSceneCore::UpdateDialogue()
{
    UiStateOwner * window = ui.Get();
    HardwareCoreState * hardware = GetHardwareCoreState(&this->state);
    HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&this->state);
    HardwareDisplayState * display = GetHardwareDisplayState(&this->state);
    HardwareLinkedList * commands = GetHardwareCommandList(&this->state);
    HardwareInterruptList * interrupts = GetHardwareInterruptList(&this->state);
    HardwareMusicPlayerSlot * music = &music_player_1;
    switch (window->Update(&hardware->input, sprites, display, commands, interrupts, music))
    {
    case 0:
        if (dialogue_phase == 0)
        {
            OpenUiWindowImmediately(ui.Get());
            dialogue_phase = 3;
        }
        else
            dialogue_phase = 2;
        break;
    case 1:
    case 2:
        break;
    case 3:
        if (dialogue_phase == 5)
        {
            CloseUiWindowImmediately(ui.Get());
            dialogue_phase = 1;
        }
        else if (dialogue_phase == 3)
        {
            dialogue_phase = 5;
            switch (selected_event)
            {
            case 0:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_NewYearFestival, 0,
                    &text_variables);
                break;
            case 1:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_SpringThanksgiving, 0,
                    &text_variables);
                break;
            case 2:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_SpringHorseRace, 0,
                    &text_variables);
                break;
            case 3:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_CookingFestival, 0,
                    &text_variables);
                break;
            case 4:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_BeachDay, 0,
                    &text_variables);
                break;
            case 5:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_ChickenFestival, 0,
                    &text_variables);
                break;
            case 6:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_CowFestival, 0,
                    &text_variables);
                break;
            case 7:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_FireworksFestival, 0,
                    &text_variables);
                break;
            case 8:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_MusicFestival, 0,
                    &text_variables);
                break;
            case 9:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_HarvestFestival, 0,
                    &text_variables);
                break;
            case 10:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_FullMoonFestival, 0,
                    &text_variables);
                break;
            case 11:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_FallHorseRace, 0,
                    &text_variables);
                break;
            case 12:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_SheepFestival, 0,
                    &text_variables);
                break;
            case 13:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_PumpkinFestival, 0,
                    &text_variables);
                break;
            case 14:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_WinterThanksgiving, 0,
                    &text_variables);
                break;
            case 15:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_StarryNightFestival, 0,
                    &text_variables);
                break;
            case 16:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_YearEndGathering, 0,
                    &text_variables);
                break;
            case 17:
                {
                    NpcCollection const & npcs = image->npcs;
                    text_variables.partner_name = npcs.GetCharacterName(npcs.GetPartnerCharacterId());
                }
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_Marriage, 0,
                    &text_variables);
                break;
            case 18:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_WeddingAnniversary, 0,
                    &text_variables);
                break;
            default:
                SetUiWindowTextAtSpeedWithVariables(ui.Get(),
                    gText_Calendar_Festival_NoPlans, 0,
                    &text_variables);
                break;
            }
        }
        break;
    case 4:
    case 5:
    case 6:
        break;
    }
}

extern u8 const gUiSceneBackgroundLayer0Tilemap[];
extern u8 const gUiSceneBackgroundLayer1Tilemap[];
extern u8 const gUiSceneBackgroundLayer2Tilemap[];
extern u8 const gUiSceneBackgroundTiles[];
extern u16 const gCalendarBackgroundPalette[];

void CalendarSceneCore::LoadGraphics()
{
    HardwareCoreState * const * context = &this->state;
    WriteHardwareDisplayRegister(GetHardwareDisplayState(context)->registers.background_scroll[1][0], 0);
    WriteHardwareDisplayRegister(GetHardwareDisplayState(context)->registers.background_scroll[1][1], 0);
    WriteHardwareDisplayRegister(GetHardwareDisplayState(context)->registers.background_scroll[2][0], 0);
    WriteHardwareDisplayRegister(GetHardwareDisplayState(context)->registers.background_scroll[2][1], 0);
    WriteHardwareDisplayRegister(GetHardwareDisplayState(context)->registers.background_scroll[3][0], 0);
    WriteHardwareDisplayRegister(GetHardwareDisplayState(context)->registers.background_scroll[3][1], 0);
    FillHardwareDma3(0, &BG_CHAR_BLOCKS[1][BG_CHAR_SIZE - TILE_SIZE_4BPP], TILE_SIZE_4BPP);
    u16 * const layer_0_tilemap = BG_SCREEN_BLOCKS[28];
    FillHardwareDma3(~0u, layer_0_tilemap, BG_SCREEN_SIZE);
    u16 * const layer_1_tilemap = BG_SCREEN_BLOCKS[29];
    FillHardwareDma3(~0u, layer_1_tilemap, BG_SCREEN_SIZE);
    u16 * const layer_2_tilemap = BG_SCREEN_BLOCKS[30];
    FillHardwareDma3(~0u, layer_2_tilemap, BG_SCREEN_SIZE);
    Unpack(gUiSceneBackgroundLayer0Tilemap, layer_0_tilemap);
    Unpack(gUiSceneBackgroundLayer1Tilemap, layer_1_tilemap);
    Unpack(gUiSceneBackgroundLayer2Tilemap, layer_2_tilemap);
    Unpack(gUiSceneBackgroundTiles, BG_CHAR_BLOCKS[0]);
    CopyHardwareDma3(gCalendarBackgroundPalette, BG_PLTT_BANKS[0], BG_PLTT_SIZE);
    GetHardwareDisplayState(context)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON);
    GetHardwareDisplayState(context)->SetBackgroundFlags(3,
        BGCNT_PRIORITY(3) | BGCNT_MOSAIC | BGCNT_SCREENBASE(28));
    GetHardwareDisplayState(context)->SetBackgroundFlags(2,
        BGCNT_PRIORITY(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(29));
    GetHardwareDisplayState(context)->SetBackgroundFlags(1,
        BGCNT_PRIORITY(2) | BGCNT_MOSAIC | BGCNT_SCREENBASE(30));

    IndexedResourceGroupResult group;
    group = cursor_archive.GetGroupData(0);
    CopyHardwareDma3(group.palettes.GetData(),
        OBJ_PLTT_BANKS[cursor_palette.GetIndex()], group.palettes.GetByteCount());
    CopyHardwareDma3(group.tiles.GetData(),
        OBJ_VRAM_TILES[cursor_tiles.GetTileIndex()], group.tiles.GetByteCount());

    ResolveIndexedResourceHandle(&glyph_sprite.resource, 0);
    group = glyph_sprite.resource.GetGroupData();
    CopyHardwareDma3(group.palettes.GetData(),
        OBJ_PLTT_BANKS[weekday_palette.GetIndex()], group.palettes.GetByteCount());
    ResolveIndexedResourceHandle(&glyph_sprite.resource, 15);
    group = glyph_sprite.resource.GetGroupData();
    CopyHardwareDma3(group.palettes.GetData(),
        OBJ_PLTT_BANKS[sunday_palette.GetIndex()], group.palettes.GetByteCount());
    ResolveIndexedResourceHandle(&glyph_sprite.resource, 21);
    group = glyph_sprite.resource.GetGroupData();
    CopyHardwareDma3(group.palettes.GetData(),
        OBJ_PLTT_BANKS[saturday_palette.GetIndex()], group.palettes.GetByteCount());

    i32 tile_offset = 0;
    for (i32 index = 0; index < 22; ++index) {
        ResolveIndexedResourceHandle(&glyph_sprite.resource, index);
        group = glyph_sprite.resource.GetGroupData();
        glyph_tile_offsets[index] = tile_offset;
        CopyHardwareDma3(group.tiles.GetData(),
            OBJ_VRAM_TILES[glyph_tiles.GetTileIndex() + tile_offset],
            group.tiles.GetByteCount());
        tile_offset += group.tiles.GetByteCount() >> 5;
    }
    ResolveIndexedResourceHandle(&marker_sprite.resource, 0);
    group = marker_sprite.resource.GetGroupData();
    CopyHardwareDma3(group.palettes.GetData(),
        OBJ_PLTT_BANKS[marker_palette.GetIndex()], group.palettes.GetByteCount());
    tile_offset = 0;
    for (i32 index = 0; index < 4; ++index) {
        ResolveIndexedResourceHandle(&marker_sprite.resource, index);
        group = marker_sprite.resource.GetGroupData();
        marker_tile_offsets[index] = tile_offset;
        CopyHardwareDma3(group.tiles.GetData(),
            OBJ_VRAM_TILES[marker_tiles.GetTileIndex() + tile_offset],
            group.tiles.GetByteCount());
        tile_offset += group.tiles.GetByteCount() >> 5;
    }
}


void CalendarSceneCore::BuildMonthGrid()
{
    // Clear each week right to left, retaining the row displacement before advancing the line.
    i32 line = 0;
    u8 blank = 0;
    u8 * cells = reinterpret_cast<u8 *>(this) + offsetof(CalendarSceneCore, days);
    do {
        i32 offset = line * 8;
        i32 next = line + 1;
        offset -= line;
        i32 remaining = 6;
        u8 * cell = reinterpret_cast<u8 *>(offset + reinterpret_cast<uptr>(cells));
        cell += 6;
        do {
            *cell = blank;
            --cell;
        } while (--remaining >= 0);
        line = next;
    } while (line < 6);
    for (i32 index = 0; index < 10; ++index)
        events[index].event_id = -1;

    // Keep the elapsed month count in r1 up to the weekday calculation.
    register i32 months asm("r1") = year * 4;
    months += season;
    asm("" : "+l"(months));

    i32 row;
    i32 event_index;
    i32 day;
    i32 column = months * 2 % 7;
    CalendarFestivalDate const * festivals = gCalendarFestivalDates;
    row = 0;
    event_index = 1;
    day = 1;
    GameDate const & current = date;
    do {
        days[row][column] = day;
        if (current.GetDay() + 1 == day) {
            // Keep the original cursor store order inside the month loop.
            THUMB_REGISTER_SCOPE(2, cursor_column = column);
            cursor_row = row;
        }

        for (i32 festival = 0; festival < 17; ++festival) {
            i32 offset = festival * static_cast<i32>(sizeof(CalendarFestivalDate));
            if (festivals[festival].season != season)
                continue;
            u8 const * day_table = &festivals[0].day;
            if (*reinterpret_cast<u8 const *>(offset + reinterpret_cast<uptr>(day_table)) == day) {
                // The festival ID uses a single byte store at the start of the marker.
                u8 * base = reinterpret_cast<u8 *>(this) + event_index * sizeof(CalendarEventMarker);
                u32 field = offsetof(CalendarSceneCore, events);
                base[field] = festival;
                field = row;
                events[event_index].day = day;
                events[event_index].icon.index = 1;
                events[event_index].icon.column = column;
                events[event_index].position.row = row;

                // This unused key folds away but keeps the two marker cursors in separate registers.
                u32 packed = field;
                u32 key = (packed << 4) | column;
                packed = (key << 8) | day;
                key = (packed << 8) | static_cast<u8>(festival);
                ++event_index;
            }
        }

        i32 this_year = year;
        if (this_year != -1 && season == wedding_season && day == wedding_day) {
            if (this_year == wedding_year) {
                events[event_index].event_id = 17;
                events[event_index].icon.index = 2;
            } else {
                events[event_index].event_id = 18;
                events[event_index].icon.index = 3;
            }
            events[event_index].day = day;
            events[event_index].icon.column = column;
            events[event_index].position.row = row;
            ++event_index;
        }
        ++column;
        if (column > 6) {
            column = 0;
            ++row;
        }
        day = static_cast<u8>(day + 1);
    } while (static_cast<u32>(day) <= 30);
}

void CalendarSceneCore::Draw()
{
    IndexedResourceSpriteParameters parameters;
    IndexedResourceGroupResult group;
    UpdateIndexedResourceHandle(&cursor_sprite.resource);
    group = cursor_sprite.resource.GetGroupData();
    parameters = cursor_sprite.parameters;
    parameters.x = cursor_column * 34 + 16;
    parameters.y = cursor_row * 20 + 48;
    parameters.tile_offset = cursor_tiles.GetTileIndex();
    parameters.palette_offset = cursor_palette.GetIndex();
    parameters.priority = 1;
    parameters.mosaic = 1;
    DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&this->state),
        group.sprites.Data(), group.sprites.Count(), &parameters);
    for (i32 index = 0; index < 10; ++index) {
        CalendarEventMarker const & event = events[index];
        if (event.event_id != -1) {
            CalendarEventMarker::Position const & position = event.position;
            CalendarEventMarker::Icon const & icon = event.icon;
            ResolveIndexedResourceHandle(&marker_sprite.resource, icon.index);
            group = marker_sprite.resource.GetGroupData();
            parameters = marker_sprite.parameters;
            parameters.x = icon.column * 34 + 10;
            parameters.y = position.row * 20 + 42;
            u32 first_tile = marker_tiles.GetTileIndex();
            parameters.tile_offset = marker_tile_offsets[icon.index] + first_tile;
            parameters.palette_offset = marker_palette.GetIndex();
            parameters.priority = 1;
            parameters.mosaic = 1;
            DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&this->state),
                group.sprites.Data(), group.sprites.Count(), &parameters);
        }
    }
    i16 display_year = year + 1;
    if (display_year > 200)
        display_year = 200;
    DrawNumber(17, 1, display_year, 3, 0);
    DrawGlyph(65, 2, 10, 0);
    DrawGlyph(128, 2, season + 11, 0);
#if defined(REGION_JP)
    i32 x = 10;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    i32 x = 6;
#endif
    for (i32 column = 0; column < 7; x += 34, ++column) {
        i32 palette = 0;
        if (column == 0)
            palette = 1;
        else if (column == 6)
            palette = 2;
        DrawGlyph(x, 21, column + 15, palette);
    }
    for (i32 row = 0; row < 6; ++row) {
        for (i32 column = 0; column < 7; ++column) {
            if (days[row][column] != 0) {
                i32 palette = 0;
                if (column == 0)
                    palette = 1;
                else if (column == 6)
                    palette = 2;
                DrawNumber(2 + column * 34, 42 + row * 20, days[row][column], 2, palette);
            }
        }
    }
}

void CalendarSceneCore::DrawNumber(i32 x, i32 y, i32 value, i32 width, i32 palette)
{
    i32 divisor = width;
    bool started = false;
    i32 digit;
    if (divisor > 1)
    {
        --divisor;
        digit = 10;
        while (divisor > 1)
        {
            digit *= 10;
            --divisor;
        }
        divisor = digit;
    }
    else
        divisor = 1;

    while (divisor > 0)
    {
        if (divisor == 1)
            started = true;
        digit = value / divisor;
        if (digit != 0 || started)
        {
            DrawGlyph(x, y, digit, palette);
            started = true;
        }
        x += 16;
        value -= digit * divisor;
        divisor /= 10;
    }
}

void CalendarSceneCore::DrawGlyph(i32 x, i32 y, i32 glyph, i32 palette)
{
    IndexedResourceSpriteParameters parameters;
    IndexedResourceGroupResult group;
    IndexedResourceHandle & handle = glyph_sprite.resource;
    ResolveIndexedResourceHandle(&handle, glyph);
    group = handle.GetGroupData();
    parameters = glyph_sprite.parameters;
    parameters.x = x;
    parameters.y = y;
    u32 first_tile = glyph_tiles.GetTileIndex();
    parameters.tile_offset = glyph_tile_offsets[glyph] + first_tile;
    switch (palette) {
    case 0:
        parameters.palette_offset = weekday_palette.GetIndex();
        break;
    case 1:
        parameters.palette_offset = sunday_palette.GetIndex();
        break;
    case 2:
        parameters.palette_offset = saturday_palette.GetIndex();
        break;
    }
    parameters.priority = 1;
    parameters.mosaic = 1;
    DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&this->state),
        group.sprites.Data(), group.sprites.Count(), &parameters);
}



#include FOMT_TEXT_INCLUDE(scene_calendar_core_1.cc)

// The native calendar scans 17 season/day pairs at this byte-aligned boundary.
CalendarFestivalDate const gCalendarFestivalDates[] ALIGN(1) = {
    { SEASON_OF(DATE_NEW_YEAR_FESTIVAL),     DAY_OF(DATE_NEW_YEAR_FESTIVAL)     },
    { SEASON_OF(DATE_SPRING_THANKSGIVING),   DAY_OF(DATE_SPRING_THANKSGIVING)   },
    { SEASON_OF(DATE_SPRING_HORSE_RACE),     DAY_OF(DATE_SPRING_HORSE_RACE)     },
    { SEASON_OF(DATE_COOKING_FESTIVAL),      DAY_OF(DATE_COOKING_FESTIVAL)      },
    { SEASON_OF(DATE_BEACH_DAY),             DAY_OF(DATE_BEACH_DAY)             },
    { SEASON_OF(DATE_CHICKEN_FESTIVAL),      DAY_OF(DATE_CHICKEN_FESTIVAL)      },
    { SEASON_OF(DATE_COW_FESTIVAL),          DAY_OF(DATE_COW_FESTIVAL)          },
    { SEASON_OF(DATE_FIREWORKS_FESTIVAL),    DAY_OF(DATE_FIREWORKS_FESTIVAL)    },
    { SEASON_OF(DATE_MUSIC_FESTIVAL),        DAY_OF(DATE_MUSIC_FESTIVAL)        },
    { SEASON_OF(DATE_HARVEST_FESTIVAL),      DAY_OF(DATE_HARVEST_FESTIVAL)      },
    { SEASON_OF(DATE_FULL_MOON_FESTIVAL),    DAY_OF(DATE_FULL_MOON_FESTIVAL)    },
    { SEASON_OF(DATE_FALL_HORSE_RACE),       DAY_OF(DATE_FALL_HORSE_RACE)       },
    { SEASON_OF(DATE_SHEEP_FESTIVAL),        DAY_OF(DATE_SHEEP_FESTIVAL)        },
    { SEASON_OF(DATE_PUMPKIN_FESTIVAL),      DAY_OF(DATE_PUMPKIN_FESTIVAL)      },
    { SEASON_OF(DATE_WINTER_THANKSGIVING),   DAY_OF(DATE_WINTER_THANKSGIVING)   },
    { SEASON_OF(DATE_STARRY_NIGHT_FESTIVAL), DAY_OF(DATE_STARRY_NIGHT_FESTIVAL) },
    { SEASON_OF(DATE_YEAR_END_GATHERING),    DAY_OF(DATE_YEAR_END_GATHERING)    },
};

#include FOMT_TEXT_INCLUDE(scene_calendar_core_2.cc)
