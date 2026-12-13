#include "rucksack.hh"
#include "game_state_types.hh"
#include "obj_palette_collection.hh"
#include "prelude.h"
#include "gbaio.h"
#include "game_scene.hh"
#include "town_map.hh"
#include "farm_map_screen.hh"
#include "game_menu.hh"
#include "calendar.hh"
#include "compression.hh"
#include "hardware_dma.hh"
#include "hardware_blend.hh"
#include "hardware_sound.hh"
#include "ui_text_window_border.hh"
#include <memory>
#include <algorithm>

static inline void * AllocateTownMapMarkerBytes(u32 bytes)
{
    void * storage = malloc(bytes);
    if (storage == nullptr)
        storage = RetryMemoryAllocation(bytes);
    return storage;
}

static inline TownMapMarker * AllocateTownMapMarkers(u32 count)
{
    return count != 0
        ? static_cast<TownMapMarker *>(AllocateTownMapMarkerBytes(count * sizeof(TownMapMarker)))
        : nullptr;
}

static inline TownMapMarker * CopyTownMapMarkers(TownMapMarker * first, TownMapMarker * last,
    TownMapMarker * destination)
{
    for (; first != last; first++, destination++)
        std::construct(destination, *first);
    return destination;
}

static inline TownMapMarker * FillTownMapMarkers(u32 count, TownMapMarker * destination,
    TownMapMarker const * value)
{
    for (; count != 0; count--, destination++)
        std::construct(destination, *value);
    return destination;
}

static inline void GrowTownMapMarkers(TownMapMarkers * markers, TownMapMarker * old_end,
    u32 count, TownMapMarker const * value)
{
    u32 size = markers->last - markers->first;
    u32 capacity = size + std::max(size, count);
    TownMapMarker * replacement = AllocateTownMapMarkers(capacity);
    TownMapMarker * end;
    end = replacement;
    end = CopyTownMapMarkers(markers->first, old_end, end);
    if (count == 1) {
        std::construct(end, *value);
        end++;
    } else {
        end = FillTownMapMarkers(count, end, value);
    }
    {
        TownMapMarker * last = markers->last;
        for (TownMapMarker * marker = markers->first; marker != last; marker++)
            marker->~TownMapMarker();
    }
    if (markers->first != nullptr)
        free(markers->first);
    {
        TownMapMarker * capacity_end = reinterpret_cast<TownMapMarker *>(
            capacity * sizeof(TownMapMarker) + reinterpret_cast<uptr>(replacement));
        markers->first = replacement;
        markers->last = end;
        markers->allocation.end = capacity_end;
    }
}

inline void TownMapMarkers::PushBack(TownMapMarker const & value)
{
    if (last != allocation.end) {
        std::construct(last, value);
        last++;
    } else {
        GrowTownMapMarkers(this, last, 1, &value);
    }
}

void FadeInTownMap(TownMapUiCore * core)
{
    GetHardwareDisplayState(&core->state)->SetBlendControl(BLDCNT_TGT1_ALL);
    HardwareBlendObject blend(GetHardwareDisplayState(&core->state));
    blend.blend.Begin(0x889, 1, 1);
    GetHardwareCommandList(&core->state)->Append(&blend);
    while (blend.IsLinked()) {
        DrawTownMap(core);
        UpdateHardwareFrame(core);
    }
}

void FadeOutTownMap(TownMapUiCore * core)
{
    GetHardwareDisplayState(&core->state)->SetBlendControl(BLDCNT_TGT1_ALL);
    HardwareBlendObject blend(GetHardwareDisplayState(&core->state));
    blend.blend.End(0x889, 1, 1);
    GetHardwareCommandList(&core->state)->Append(&blend);
    while (blend.IsLinked()) {
        DrawTownMap(core);
        UpdateHardwareFrame(core);
    }
}

extern "C" void UpdateTownMapUi(TownMapUiCore * core)
{
    HardwareMusicPlayerSlot * music = nullptr;
    HardwareInputState input(0);
    HardwareCoreState * const * hardware = &core->state;
    core->ui.Update(&input, GetHardwareSpriteBuffer(hardware),
        GetHardwareDisplayState(hardware), GetHardwareCommandList(hardware),
        GetHardwareInterruptList(hardware), music);
}

extern "C" void CopyBgMap30x13(void const *, u32 map_block, u16 const * source)
{
    u32 next_row;

    for (u32 row = 0; row <= 12; row = next_row)
    {
        u32 column = 0;
        u32 row_offset = row << 6;

        next_row = row + 1;

        volatile u16 * destination = reinterpret_cast<volatile u16 *>(
            BG_SCREEN_ADDR(map_block) + row_offset);

        for (; column <= 29; column++)
            destination[column] = *source++;
    }
}

extern "C" void CopyBgMapRect(
    void const *,
    u32 map_block,
    u32 x,
    u32 y,
    u32 width,
    u32 height,
    u16 const * source)
{
    u32 max_x = x + width;
    u32 max_y = y + height;

    for (; y < max_y; y++)
    {
        for (u32 column = x; column < max_x; column++)
        {
            volatile u16 * destination = BG_SCREEN_BLOCKS[map_block] + y * 32 + column;

            *destination = *source++;
        }
    }
}

extern "C" {
extern u8 const gTownMapNonWinterTiles[];
extern u8 const gTownMapWinterTiles[];
extern u16 const gTownMapNonWinterPalette[];
extern u16 const gTownMapWinterPalette[];
extern u16 const gTownMapNonWinterBaseTilemap[];
extern u16 const gTownMapWinterBaseTilemap[];
extern u16 const gTownMapNonWinterOverlayTilemap[];
extern u16 const gTownMapWinterOverlayTilemap[];
extern u16 const gTownMapSpringTilemapPatch[];
extern u16 const gTownMapFallTilemapPatch[];
extern u16 const gTownMapSummerTilemapPatch[];
extern u16 const gTownMapMountainCottageWinterTilemap[];
extern u16 const gTownMapMountainCottageTilemap[];
extern u16 const gTownMapTownCottageWinterTilemap[];
extern u16 const gTownMapTownCottageTilemap[];
extern u16 const gTownMapSeasideCottageWinterTilemap[];
extern u16 const gTownMapSeasideCottageTilemap[];
}

extern "C" void LoadTownMapBackground(TownMapUiCore * core)
{
    u32 season = GetCalendarEffectiveSeason(core->save->clock.calendar);
    bool winter = season == SEASON_WINTER;
    Unpack(winter ? gTownMapWinterTiles : gTownMapNonWinterTiles,
        BG_CHAR_BLOCKS[0]);
    CopyHardwareDma3(winter ? gTownMapWinterPalette : gTownMapNonWinterPalette,
        BG_PLTT_BANKS[1], 6 * PLTT_SIZE_4BPP);
    CopyBgMap30x13(core, 30, winter ? gTownMapWinterBaseTilemap : gTownMapNonWinterBaseTilemap);
    CopyBgMap30x13(core, 29, winter ? gTownMapWinterOverlayTilemap : gTownMapNonWinterOverlayTilemap);
    if (season == SEASON_SPRING)
        CopyBgMapRect(core, 30, 10, 10, 5, 3, gTownMapSpringTilemapPatch);
    else if (season == SEASON_FALL)
        CopyBgMapRect(core, 30, 10, 10, 5, 3, gTownMapFallTilemapPatch);
    if (season == SEASON_SUMMER)
        CopyBgMapRect(core, 29, 24, 7, 3, 2, gTownMapSummerTilemapPatch);
    if (core->save->HasMountainCottage())
        CopyBgMapRect(core, 29, 0, 5, 3, 2,
            winter ? gTownMapMountainCottageWinterTilemap : gTownMapMountainCottageTilemap);
    if (core->save->HasTownCottage())
        CopyBgMapRect(core, 29, 14, 5, 2, 2,
            winter ? gTownMapTownCottageWinterTilemap : gTownMapTownCottageTilemap);
    if (core->save->HasSeasideCottage())
        CopyBgMapRect(core, 29, 27, 6, 3, 3,
            winter ? gTownMapSeasideCottageWinterTilemap : gTownMapSeasideCottageTilemap);
}

extern "C" void UpdateTownMapHotspot(TownMapUiCore * core, i32 delta_x, i32 delta_y)
{
    i32 x = core->cursor_x + delta_x;
    if (x > 232 * 256)
        x = 232 * 256;
    else if (x < 8 * 256)
        x = 8 * 256;
    i32 y = core->cursor_y + delta_y;
    if (y > 96 * 256)
        y = 96 * 256;
    else if (y < 4 * 256)
        y = 4 * 256;
    core->cursor_x = x;
    core->cursor_y = y;
    i32 pixel_x = x / 256;
    i32 pixel_y = y / 256;
    if (delta_x == 0 && delta_y == 0) {
        IndexedResourceHandle & cursor = core->cursor;
        UpdateIndexedResourceHandle(&cursor);
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        DrawResourceSprite(&core->renderer, buffer, cursor.GetGroupData(), pixel_x, pixel_y);
    } else {
        DrawResourceSprite(&core->renderer,
            GetHardwareSpriteBuffer(&core->state),
            core->cursor_group, pixel_x, pixel_y);
    }
    i32 hotspot = core->current_hotspot;
    if (delta_x != 0 || delta_y != 0) {
        hotspot = TOWN_MAP_HOTSPOT_COUNT;
        if (core->save->HasMountainCottage() && TownMapHotspotContains(core, pixel_x, pixel_y, &gTownMapHotspots[0]))
            hotspot = 0;
        else if (core->save->HasTownCottage() && TownMapHotspotContains(core, pixel_x, pixel_y, &gTownMapHotspots[2]))
            hotspot = 2;
        else if (core->save->HasSeasideCottage() && TownMapHotspotContains(core, pixel_x, pixel_y, &gTownMapHotspots[1]))
            hotspot = 1;
        else {
            i32 first = core->save->display_options.show_clock ? 3 : 9;
            for (i32 index = first; index < TOWN_MAP_HOTSPOT_COUNT; ++index) {
                if (TownMapHotspotContains(core, pixel_x, pixel_y, &gTownMapHotspots[index])) {
                    hotspot = index;
                    break;
                }
            }
        }
        core->current_hotspot = hotspot;
    }
    char const * text;
    switch (hotspot) {
    case TOWN_MAP_HOTSPOT_COUNT:
        text = gText_TownMap_Empty;
        break;
    case 29:
        text = core->show_alternate_text
            ? static_cast<char const *>(core->farm_label)
            : static_cast<char const *>(core->farm_description);
        break;
    case 10:
        if (core->show_alternate_text && core->save->npcs.mary.GetRivalEventCount() > 4)
            text = gText_TownMap_LibraryOpeningHours;
        else
            text = core->show_alternate_text ? gTownMapHotspots[10].alternate_text : gTownMapHotspots[10].primary_text;
        break;
    default:
        text = core->show_alternate_text ? gTownMapHotspots[hotspot].alternate_text : gTownMapHotspots[hotspot].primary_text;
        break;
    }
    if (text == nullptr)
        text = gText_TownMap_Empty;
    if (text != core->description_text) {
        SetUiWindowTextAtSpeedWithVariables(&core->ui, text, 0, nullptr);
        core->description_text = text;
    }
}

extern "C" bool TownMapHotspotContains(
    void const *, u32 cursor_x, u32 cursor_y, TownMapHotspot const * hotspot)
{
    bool result = false;

    if (hotspot->min_cursor_x <= cursor_x &&
        cursor_x <= hotspot->max_cursor_x &&
        hotspot->min_cursor_y <= cursor_y &&
        cursor_y <= hotspot->max_cursor_y)
        result = true;

    return result;
}

// The native tree insertion uses caller storage for its nontrivial iterator result.
extern "C" void InsertTownMapMarkerCountWithHint(TownMapMarkerIterator * result,
    TownMapMarkerCounts * counts, TownMapMarkerIterator const * hint,
    TownMapMarkerCountEntry const * value);

struct TownMapMarkerLookup {
    TownMapMarkerIterator position;
    TownMapMarkerIterator end;
    TownMapMarkerIterator inserted;
    TownMapMarkerIterator previous;
    TownMapMarkerCountEntry entry;
    TownMapMarkerIterator hint;
};

// Stack slots are always available. Keep ordinary placement construction
// for copies into the marker queue's allocated storage.
struct TownMapStackPlacement {};

inline void * operator new(size_t, void * storage, TownMapStackPlacement)
{
    return storage;
}

static inline bool TownMapPositionLess(TownMapMarkerPosition const * lhs, TownMapMarkerPosition const * rhs)
{
    return *lhs < *rhs;
}

static inline bool TownMapIteratorsEqual(RedBlackTreeNode ** lhs, RedBlackTreeNode ** rhs)
{
    return *lhs == *rhs;
}

static inline void FindTownMapPositionLowerBound(RedBlackTreeNode ** result, TownMapMarkerCounts * counts,
    TownMapMarkerPosition const * position)
{
    RedBlackTreeNode * lower_bound = counts->header;
    RedBlackTreeNode * node = lower_bound->parent;
    while (node != nullptr) {
        i32 less = TownMapPositionLess(&static_cast<TownMapMarkerNode *>(node)->entry.position, position);
        if (!less) {
            lower_bound = node;
            node = lower_bound->left;
        } else {
            node = node->right;
        }
    }
    *result = lower_bound;
}

void AddTownMapMarker(TownMapUiCore * core, Location const * location, u32 resource_id)
{
    enum {
        MapFieldShift = 32 - 10,
        MarkerSpacing = 8,
        MarkerScrollDelta = 256,
    };
    struct {
        u8 marker[sizeof(TownMapMarker)] ALIGN(4);
        u8 lookup[sizeof(TownMapMarkerLookup)] ALIGN(4);
    } storage;

    if (resource_id >= core->marker_archive.GetEntryDescriptorCount())
        return;

    TownMapMarkerPosition const * position = nullptr;
    u32 map = (static_cast<u32>(location->GetMap()) << MapFieldShift) >> MapFieldShift;
    if (map < TOWN_MAP_AREA_LOOKUP_COUNT) {
        TownMapAreaLookup const * area = &gTownMapAreaLookup[map];
        TownMapAreaBounds const * bounds = area->bounds;
        if (bounds != nullptr) {
            i32 x = location->GetX();
            i32 y = location->GetY();
            TownMapAreaBounds const * region = bounds;
            while (region->min_x < region->max_x && region->min_y < region->max_y) {
                if (region->min_x <= x && x < region->max_x
                    && region->min_y <= y && y < region->max_y) {
                    position = &region->marker_position;
                    break;
                }
                region++;
            }
        }
        if (position == nullptr)
            position = &area->marker_position;
    } else if (map - MAP_SPRING_MINE_FLOOR_0 <= MAP_SPRING_MINE_FLOOR_255 - MAP_SPRING_MINE_FLOOR_0) {
        position = &gTownMapAreaLookupFallback_034To133.marker_position;
    } else if (map - MAP_LAKE_MINE_FLOOR_0 <= MAP_LAKE_MINE_FLOOR_255 - MAP_LAKE_MINE_FLOOR_0) {
        position = &gTownMapAreaLookupFallback_134To233.marker_position;
    }
    if (position == nullptr)
        return;

    TownMapMarker * marker = reinterpret_cast<TownMapMarker *>(storage.marker);
    TownMapMarkerCounts * counts = &core->marker_counts;
    // Keep the lookup member accesses relative to the shared stack slot.
    new (storage.lookup) TownMapMarkerLookup;
    FindTownMapPositionLowerBound(&reinterpret_cast<TownMapMarkerLookup *>(storage.lookup)->position.node,
        counts, position);

    bool needs_insert = false;
    reinterpret_cast<TownMapMarkerLookup *>(storage.lookup)->end.node = counts->header;
    if (TownMapIteratorsEqual(&reinterpret_cast<TownMapMarkerLookup *>(storage.lookup)->position.node,
            &reinterpret_cast<TownMapMarkerLookup *>(storage.lookup)->end.node)
        || TownMapPositionLess(position, &static_cast<TownMapMarkerNode *>(
            reinterpret_cast<TownMapMarkerLookup *>(storage.lookup)->position.node)->entry.position))
        needs_insert = true;
    if (needs_insert) {
        reinterpret_cast<TownMapMarkerLookup *>(storage.lookup)->previous.node =
            reinterpret_cast<TownMapMarkerLookup *>(storage.lookup)->position.node;
        {
            i32 count = 0;
            TownMapMarkerCountEntry * entry = &reinterpret_cast<TownMapMarkerLookup *>(storage.lookup)->entry;
            entry->position = *position;
            entry->count = count;
        }
        {
            TownMapMarkerIterator * hint = &reinterpret_cast<TownMapMarkerLookup *>(storage.lookup)->hint;
            reinterpret_cast<TownMapMarkerLookup *>(storage.lookup)->hint =
                reinterpret_cast<TownMapMarkerLookup *>(storage.lookup)->previous;
            InsertTownMapMarkerCountWithHint(&reinterpret_cast<TownMapMarkerLookup *>(storage.lookup)->inserted,
                counts, hint, &reinterpret_cast<TownMapMarkerLookup *>(storage.lookup)->entry);
        }
        reinterpret_cast<TownMapMarkerLookup *>(storage.lookup)->position.node =
            reinterpret_cast<TownMapMarkerLookup *>(storage.lookup)->inserted.node;
    }

    RedBlackTreeNode * node = reinterpret_cast<TownMapMarkerLookup *>(storage.lookup)->position.node;
    u32 x = position->x;
    u8 count = static_cast<TownMapMarkerNode *>(node)->entry.count++;
    u8 y = position->y;
    u32 stacked_x = static_cast<u8>(count) * MarkerSpacing + x;

    // The resource handle reuses the space occupied by the completed lookup.
    reinterpret_cast<TownMapMarkerLookup *>(storage.lookup)->~TownMapMarkerLookup();
    new (storage.lookup) IndexedResourceHandle(&core->marker_archive, resource_id, MarkerScrollDelta);
    new (marker, TownMapStackPlacement()) TownMapMarker(
        stacked_x, y, *reinterpret_cast<IndexedResourceHandle *>(storage.lookup));

    core->markers.PushBack(*reinterpret_cast<TownMapMarker *>(storage.marker));
}

void DrawTownMap(TownMapUiCore * core)
{
    UpdateTownMapUi(core);
    TownMapMarkers const & entries = core->markers;
    TownMapMarker * marker = entries.first;
    TownMapMarker * end = entries.last;
    for (; marker != end; ++marker) {
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        DrawResourceSprite(&core->renderer, buffer, marker->resource.GetGroupData(), marker->x, marker->y);
    }
    if (core->save->display_options.show_clock) {
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        HardwareLinkedList * queue = GetHardwareCommandList(&core->state);
        DrawMapClockStatusHud(&core->clock, 152, 80, buffer, queue);
    }
}

extern "C" {
extern u8 TownMapUiCoreVTable[] asm("__vt_13TownMapUiCore");
extern u8 TownMapUiSceneVTable[] asm("__vt_14TownMapUiScene");

void ReadTownMapFarmerLocation(ActorLocation *, Farmer const *) asm("GetLocation__C6Farmer");
void ReadTownMapActorLocation(ActorLocation *, Actor const *) asm("GetLocation__C5Actor");
void ReadTownMapBasketLocation(Location *, ShippingBasketContents const *)
    asm("GetLocation__C22ShippingBasketContents");
void ReadTownMapArchiveGroup(IndexedResourceGroupResult *, IndexedResourceArchive const *, u32)
    asm("GetGroupData__C22IndexedResourceArchiveUi");
void ReadTownMapArchiveResult(IndexedResourceResult *, IndexedResourceArchive const *, u32)
    asm("Resolve__C22IndexedResourceArchiveUi");
// The original field access consumes these packed and legacy return ABIs.
u8 ReadTownMapArticleId(HeldItem const *) asm("GetArticle__C8HeldItem");
i32 ReadTownMapHeldItemKind(HeldItem const *) asm("GetKind__C8HeldItem");
i32 FindTownMapShelfArticle(Shelf const *, u32) asm("GetFirstSlotWith__C5ShelfUi");
void * CopyTownMapBytes(void *, void const *, u32) asm("memcpy");
u32 TownMapTextLength(void const *) asm("strlen");
}

// Delay folding the legacy Thumb address dependencies until register allocation.
// These adjustments are zero and do not change the address or counter value.
#define TOWN_MAP_HALFWORD_DEPENDENCY(value) (((u32)(u16)(uptr)(value)) >> 16)
#define TOWN_MAP_BYTE_DEPENDENCY(value) (((u32)(u8)(uptr)(value)) >> 8)

static inline u8 * AppendTownMapText(u8 * text, char const * suffix)
{
    u8 * original = text;
    u32 length = TownMapTextLength(text);
    u8 * end = text + length;
    u32 remaining = FixedStr<127>::MAX_LENGTH - length;
    if (remaining != 0) {
        u32 size = TownMapTextLength(suffix);
        if (size > remaining)
            size = remaining;
        CopyTownMapBytes(end, suffix, size);
        end[size] = 0;
    }
    return original;
}

static inline u8 * AppendTownMapFarmName(u8 * text, char const * name)
{
    u8 * original = text;
    // Keep the source of the length calculation live separately from the copy.
    char const * measure = name + TOWN_MAP_HALFWORD_DEPENDENCY(name);
    u32 length = TownMapTextLength(text);
    u8 * end = text + length;
    u32 remaining = FixedStr<127>::MAX_LENGTH - length;
    if (remaining != 0) {
        u32 size = TownMapTextLength(measure);
        if (size > remaining)
            size = remaining;
        CopyTownMapBytes(end, name, size);
        end[size] = 0;
    }
    return original;
}

static inline u8 * AppendTownMapFarmName(u8 * text, GameStateSaveImage const * save)
{
    char const * name = save->farm.GetName();
    return AppendTownMapFarmName(text, name);
}

static inline void SetTownMapShelfLocation(Location * location)
{
    u32 map = MAP_FARMHOUSE;
    location->map = static_cast<MaryMapId>(map);
    location->x = 0;
    location->y = 0;
}

enum TownMapMarkerIndex {
    TOWN_MAP_MARKER_PLAYER,
    TOWN_MAP_MARKER_DOG,
    TOWN_MAP_MARKER_BALL,
    TOWN_MAP_MARKER_SHIPPING_BASKET,
    TOWN_MAP_MARKER_COUNT,
};

struct TownMapConstructionState {
    SceneTransition * continuation;
    u8 window_tiles[sizeof(ObjTileCollection)] ALIGN(4);
    u8 window_palette[sizeof(ObjPaletteCollection)] ALIGN(4);
    // Keep the cursor result after the original container-policy temporary slots.
    u8 container_policy_storage[3 * sizeof(uptr)];
    union {
        u8 cursor_group[sizeof(IndexedResourceGroupResult)];
        u16 marker_ids[TOWN_MAP_MARKER_COUNT];
    } cursor;
    u8 marker_group[sizeof(IndexedResourceGroupResult)];
    u8 returned_entries[sizeof(IndexedResourceResult)] ALIGN(4);
    u8 resolved_entries[sizeof(IndexedResourceResult)] ALIGN(4);
    u8 held_article_id;
};

// Location returns borrow the former cursor group's second range after loading.
#define TOWN_MAP_CONSTRUCT_LOCATION(state, value) \
    reinterpret_cast<ActorLocation *>(reinterpret_cast<u8 *>(&(state).cursor) \
        + offsetof(IndexedResourceGroupResult, tiles) + (value))

// The native constructor receives the incoming owner slot and a word-sized flag.
extern "C" TownMapUiScene * ConstructTownMapScene(TownMapUiScene * scene,
    GameStateSaveImage * image, SceneTransitionOwner * input, i32 can_teleport)
    asm("__14TownMapUiSceneP18GameStateSaveImageG20SceneTransitionOwnerb");

extern "C" TownMapUiScene * ConstructTownMapScene(TownMapUiScene * scene,
    GameStateSaveImage * image, SceneTransitionOwner * input, i32 can_teleport)
{
    TownMapConstructionState state;
    TownMapUiCore * core;

    *reinterpret_cast<void **>(scene) = TownMapUiSceneVTable;
    TownMapUiCore * allocated = static_cast<TownMapUiCore *>(::operator new(sizeof(TownMapUiCore)));
    state.continuation = input->release();

    ObjTileCollection * tile_slot = reinterpret_cast<ObjTileCollection *>(state.window_tiles);
    core = allocated;
    ConstructHardwareContext(core);
    InstallHardwareContextNativeVTable(core, TownMapUiCoreVTable);
    core->save = image;

    SceneTransition * continuation = state.continuation;
    state.continuation = nullptr;
    new (&core->continuation, TownMapStackPlacement()) SceneTransitionOwner(continuation);
    core->allow_teleport = can_teleport;
    core->show_alternate_text = false;

    new (tile_slot, TownMapStackPlacement()) ObjTileCollection();
    {
        // Form the first palette address in the original call argument register.
        u32 offset = TOWN_MAP_HALFWORD_DEPENDENCY(tile_slot) + offsetof(TownMapConstructionState, window_palette);
        new (reinterpret_cast<u8 *>(&state) + offset, TownMapStackPlacement()) ObjPaletteCollection();
    }
    u8 * palette_slot = state.window_palette;
    ConstructUiStateOwner(&core->ui, 0, 31, 15, 0,
        *tile_slot,
        *reinterpret_cast<ObjPaletteCollection *>(palette_slot));
    reinterpret_cast<ObjPaletteCollection *>(palette_slot)->~ObjPaletteCollection();
    tile_slot->~ObjTileCollection();

    new (&core->clock, TownMapStackPlacement()) MapClockStatusHudContent();
    new (&core->renderer, TownMapStackPlacement()) ResourceSpriteRenderer();
    IndexedResourceArchive * cursor_archive = &core->cursor_archive;
    ConstructIndexedResourceArchive(cursor_archive, gUiHandCursorArchive);
    ReadTownMapArchiveGroup(&core->cursor_group, cursor_archive, 0);
    // The legacy Thumb compiler lays out the provider, entry and rate in order.
    ConstructIndexedResourceHandle(&core->cursor,
        reinterpret_cast<IndexedResourceArchive *>(reinterpret_cast<u8 *>(cursor_archive)
            + TOWN_MAP_BYTE_DEPENDENCY(core)),
        TOWN_MAP_HALFWORD_DEPENDENCY(cursor_archive), TOWN_MAP_BYTE_DEPENDENCY(cursor_archive) + 256);

    core->cursor_x = 0;
    core->cursor_y = 0;
    core->current_hotspot = TOWN_MAP_HOTSPOT_COUNT;
    u8 * description_begin = reinterpret_cast<u8 *>(&core->farm_description[0]);
    *description_begin = 0;
    u8 * label_begin = reinterpret_cast<u8 *>(&core->farm_label[0]);
    *label_begin = 0;
    core->description_text = nullptr;
    IndexedResourceArchive * archive = &core->marker_archive;
    ConstructIndexedResourceArchive(archive, gFarmStatusMapIndexedResourceArchive);
    {
        TownMapMarkers * markers = &core->markers;
        markers->first = nullptr;
        markers->last = nullptr;
        TownMapMarkers::Allocation * allocation = &markers->allocation;
        allocation->end = nullptr;
    }

    // Keep the sentinel reloads around member initialization.
    TownMapMarkerCounts volatile * tree = &core->marker_counts;
    tree->header = nullptr;
    void * node = malloc(sizeof(TownMapMarkerNode));
    if (node == nullptr)
        node = RetryMemoryAllocation(sizeof(TownMapMarkerNode));
    tree->header = static_cast<RedBlackTreeNode *>(node);
    tree->node_count = 0;
    tree->unk_0C = 0;
    static_cast<RedBlackTreeNode *>(node)->black = false;
    static_cast<RedBlackTreeNode *>(node)->parent = nullptr;
    node = tree->header;
    static_cast<RedBlackTreeNode *>(node)->left = static_cast<RedBlackTreeNode *>(node);
    node = tree->header;
    static_cast<RedBlackTreeNode *>(node)->right = static_cast<RedBlackTreeNode *>(node);

    u32 cursor = 0;
    u32 cursor_count = cursor_archive->group_descriptor_count;
    u16 * marker_ids;
    u8 * label;
    IndexedResourceResult * returned;
    u8 * description;
    volatile IndexedResourceResult * snapshot;
    volatile IndexedResourceResult * entries;
    IndexedResourceArchive * marker_archive;
    description = reinterpret_cast<u8 *>(&core->farm_description[0]);
    label = reinterpret_cast<u8 *>(&core->farm_label[0]);
    marker_archive = &core->marker_archive;
    marker_ids = state.cursor.marker_ids;
    returned = reinterpret_cast<IndexedResourceResult *>(state.returned_entries);
    snapshot = reinterpret_cast<volatile IndexedResourceResult *>(state.resolved_entries);

    // Re-form each address from its stack slot for the original Thumb calls.
    while (cursor < cursor_count) {
        u32 output = TOWN_MAP_HALFWORD_DEPENDENCY(cursor) + offsetof(TownMapConstructionState, cursor);
        ReadTownMapArchiveGroup(reinterpret_cast<IndexedResourceGroupResult *>(
            reinterpret_cast<u8 *>(&state) + output), &core->cursor_archive, cursor);
        u32 group = TOWN_MAP_BYTE_DEPENDENCY(cursor) + offsetof(TownMapConstructionState, cursor);
        LoadResourceSprite(reinterpret_cast<ResourceSpriteRenderer *>(reinterpret_cast<u8 *>(&core->renderer)
            + TOWN_MAP_HALFWORD_DEPENDENCY(group)), reinterpret_cast<IndexedResourceGroupResult *>(
            reinterpret_cast<u8 *>(&state) + group));
        ++cursor;
    }
    {
        u16 const * ids = gTownMapResourceIds + TOWN_MAP_BYTE_DEPENDENCY(cursor_count);
        u32 offset = TOWN_MAP_HALFWORD_DEPENDENCY(cursor_count) + offsetof(TownMapConstructionState, cursor);
        CopyTownMapBytes(reinterpret_cast<u8 *>(&state) + offset, ids, sizeof(state.cursor.marker_ids));
    }

    u32 marker = 0;
    entries = snapshot;
    do {
        ReadTownMapArchiveResult(returned, marker_archive, ({
            u32 offset = marker * sizeof(*marker_ids);
            *reinterpret_cast<u16 const *>(reinterpret_cast<u8 const *>(marker_ids) + offset);
        }));
        new (state.resolved_entries, TownMapStackPlacement()) IndexedResourceResult(
            reinterpret_cast<IndexedResourceResult const &>(state.returned_entries));
        u32 entry = 0;
        u32 count;
        {
            IndexedResourceEntry * data =
                reinterpret_cast<volatile IndexedResourceResult &>(state.resolved_entries).entries;
            u32 present = 0;
            if (data != nullptr)
                present = const_cast<IndexedResourceResult *>(snapshot)->entry_count;
            count = present;
        }
        // Retain the bounds value across the outer counter increment.
        marker += 1 + TOWN_MAP_HALFWORD_DEPENDENCY(count);
        while (entry < count) {
            u16 group_id = ({
                // The Thumb group lookup forms this byte offset in r0.
                register u32 offset asm("r0") = entry * sizeof(IndexedResourceEntry);
                reinterpret_cast<IndexedResourceEntry *>(reinterpret_cast<u8 *>(entries->entries)
                    + offset)->group_index;
            });
            u32 output = TOWN_MAP_HALFWORD_DEPENDENCY(entry) + offsetof(TownMapConstructionState, marker_group);
            ReadTownMapArchiveGroup(reinterpret_cast<IndexedResourceGroupResult *>(
                reinterpret_cast<u8 *>(&state) + output), marker_archive, group_id);
            u32 group = TOWN_MAP_BYTE_DEPENDENCY(entry) + offsetof(TownMapConstructionState, marker_group);
            LoadResourceSprite(reinterpret_cast<ResourceSpriteRenderer *>(reinterpret_cast<u8 *>(&core->renderer)
                + TOWN_MAP_HALFWORD_DEPENDENCY(group)), reinterpret_cast<IndexedResourceGroupResult *>(
                reinterpret_cast<u8 *>(&state) + group));
            ++entry;
        }
    } while (marker <= ARRAY_COUNT(state.cursor.marker_ids) - 1);

    AppendTownMapText(AppendTownMapText(AppendTownMapFarmName(description, core->save),
        gText_TownMap_PlayerFarmNameSuffix), gText_TownMap_PlayerFarmDescription);
    AppendTownMapText(AppendTownMapFarmName(label, core->save), gText_TownMap_PlayerFarmLabel);

    // Keep the save pointer in the original register across the actor and basket calls.
    register GameStateSaveImage * save asm("r4") = core->save;
    Farmer * farmer = &save->farmer;
    // Retain the producer-specific address lifetimes of the shared location slot.
    ReadTownMapFarmerLocation(TOWN_MAP_CONSTRUCT_LOCATION(state, TOWN_MAP_HALFWORD_DEPENDENCY(farmer)), farmer);
    AddTownMapMarker(reinterpret_cast<TownMapUiCore *>(reinterpret_cast<u8 *>(core)
        + TOWN_MAP_HALFWORD_DEPENDENCY(farmer + 1)),
        TOWN_MAP_CONSTRUCT_LOCATION(state, TOWN_MAP_BYTE_DEPENDENCY(farmer)), TOWN_MAP_MARKER_PLAYER);

    GameStateSaveImage * dog_save = core->save;
    // Load the byte containing frisbee_tournament_player_dog_entry_selected.
    enum { FrisbeeContestantFlagsOffset = 0x50, DogSelectedBit = 4 };
    u8 contestant = reinterpret_cast<u8 const *>(&dog_save->event_state)[FrisbeeContestantFlagsOffset];
    if (static_cast<i32>(static_cast<u32>(contestant) << (31 - DogSelectedBit)) >= 0) {
        {
            Dog const * dog = &dog_save->dog;
            ReadTownMapActorLocation(TOWN_MAP_CONSTRUCT_LOCATION(state, TOWN_MAP_HALFWORD_DEPENDENCY(dog)), dog);
        }
        AddTownMapMarker(reinterpret_cast<TownMapUiCore *>(reinterpret_cast<u8 *>(core)
            + TOWN_MAP_HALFWORD_DEPENDENCY(save + 1)),
            TOWN_MAP_CONSTRUCT_LOCATION(state, TOWN_MAP_BYTE_DEPENDENCY(save)), TOWN_MAP_MARKER_DOG);
    }

    if (static_cast<u8>(farmer->HasShippingBasket())) {
        HeldItem const * held = &save->farmer.held_item;
        if (static_cast<u8>(IsHeldItemEmpty(held))
            || ReadTownMapHeldItemKind(held) != HeldItem::KIND_BASKET) {
            {
                ShippingBasketContents const * basket = &core->save->shipping_basket;
                ReadTownMapBasketLocation(TOWN_MAP_CONSTRUCT_LOCATION(state, TOWN_MAP_HALFWORD_DEPENDENCY(basket)), basket);
            }
            AddTownMapMarker(reinterpret_cast<TownMapUiCore *>(reinterpret_cast<u8 *>(core)
                + TOWN_MAP_HALFWORD_DEPENDENCY(held + 1)),
                TOWN_MAP_CONSTRUCT_LOCATION(state, TOWN_MAP_BYTE_DEPENDENCY(held)), TOWN_MAP_MARKER_SHIPPING_BASKET);
        }
    }

    if (static_cast<u8>(farmer->HasDogBall())) {
        HeldItem const * held = &farmer->held_item;
        if ((static_cast<u8>(IsHeldItemEmpty(held))
            || ReadTownMapHeldItemKind(held) != HeldItem::KIND_ARTICLE
            || (state.held_article_id = ReadTownMapArticleId(held),
                reinterpret_cast<Article *>(&state.held_article_id)->GetId() != ITEM_ARTICLE_BALL))
            && static_cast<i32>(farmer->rucksack.GetFirstSlotWithArticle(ITEM_ARTICLE_BALL)) < 0) {
            FarmHouse const & house = core->save->farm.farm_house;
            Shelf const * shelf = house.GetShelf();
            if (shelf == nullptr || FindTownMapShelfArticle(shelf, ITEM_ARTICLE_BALL) < 0) {
                AddTownMapMarker(core, &core->save->ball_location, TOWN_MAP_MARKER_BALL);
            } else {
                Location * location = TOWN_MAP_CONSTRUCT_LOCATION(state, TOWN_MAP_HALFWORD_DEPENDENCY(core));
                SetTownMapShelfLocation(location);
                AddTownMapMarker(core, location, TOWN_MAP_MARKER_BALL);
            }
        }
    }

    delete state.continuation;
    scene->core = core;
    delete input->get();
    return scene;
}

#undef TOWN_MAP_CONSTRUCT_LOCATION
#undef TOWN_MAP_HALFWORD_DEPENDENCY
#undef TOWN_MAP_BYTE_DEPENDENCY

TownMapUiScene::~TownMapUiScene()
{
    delete core;
}

// The display staging halfword and continuation pointer occupy the slot in separate phases.
union TownMapRunSlot {
    u16 display_flags;
    SceneTransition * transition;
};

struct TownMapTransitionHandoff {
    SceneTransition ** source;
    SceneTransition * saved;
};

struct TownMapRunState {
    SceneTransition * continuation;
    TownMapRunSlot first_slot;
    Location location;
    u8 audio_storage[sizeof(HardwareMusicPlayerSlot)] ALIGN(4);
    HardwareKeySnapshot keys;
    TownMapTransitionHandoff first_handoff;
    TownMapTransitionHandoff final_handoff;
};

static inline TownMapTransitionHandoff * StageTownMapTransition(
    TownMapTransitionHandoff * handoff, SceneTransition ** source)
{
    SceneTransition * transition = *source;
    handoff->source = source;
    handoff->saved = transition;
    return handoff;
}

static inline SceneTransition * ReleaseTownMapTransition(TownMapTransitionHandoff * handoff)
{
    SceneTransition * transition = handoff->saved;
    // Read back the source slot before clearing the final temporary owner.
    *static_cast<TownMapTransitionHandoff volatile *>(handoff)->source = nullptr;
    return transition;
}

// Stage each display value as a halfword before copying it to the register shadow.
#define STORE_TOWN_MAP_DISPLAY(register_shadow, value) \
    ({ TownMapRunSlot * slot = &state.first_slot; \
        *(register_shadow) = (static_cast<volatile u16 &>(slot->display_flags) = (value)); })

// Keep the call arguments in the same order as the original register setup.
static inline void FillTownMapBackground(i32 value, u32 address, u32 length)
{
    FillHardwareDma3(value, reinterpret_cast<void *>(address), length);
}

static inline void DrawTownMapClockBorder(u32 address)
{
    DrawUiTextWindowBorder(reinterpret_cast<u16 *>(address), 19, 10, 11, 3, 0, 15);
}

static inline void SetInitialTownMapHotspot(TownMapUiCore * core, i32 x, i32 y)
{
    UpdateTownMapHotspot(core, x, y);
}

static inline void SetTownMapSelectionLocation(Location * destination,
    TownMapHotspot const * hotspot, i32 x, i32 y)
{
    destination->map = static_cast<MaryMapId>(hotspot->map_id);
    destination->x = x;
    destination->y = y;
}

extern "C" void * CopyTownMapLocationBytes(void *, void const *, u32) asm("memcpy");

// The original virtual entry constructs the continuation in the caller's return slot.
extern "C" SceneTransitionOwner * RunTownMapScene(SceneTransitionOwner * result,
    TownMapUiScene * scene) asm("Run__14TownMapUiScene");

extern "C" SceneTransitionOwner * RunTownMapScene(SceneTransitionOwner * result,
    TownMapUiScene * scene)
{
    TownMapRunState state;
    SceneTransitionOwner * result_slot = result;
    TownMapUiCore * core = scene->core;
    HardwareDisplayRegisters * registers = &GetHardwareDisplayState(&core->state)->registers;
    HardwareDisplayRegisters * background = registers;
    enum {
        DisplayControl = DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP,
        ClockScreenBlock = 28,
    };
    STORE_TOWN_MAP_DISPLAY(&registers->control.dispcnt, DisplayControl);
    GameStateSaveImage * save = core->save;
    if (save->display_options.show_clock) {
        u16 control = DisplayControl | DISPCNT_BG1_ON;
        registers->control.dispcnt = control;
    }
    STORE_TOWN_MAP_DISPLAY(&background->background_control[3], BGCNT_SCREENBASE(30) | BGCNT_MOSAIC);
    STORE_TOWN_MAP_DISPLAY(&background->background_control[2], BGCNT_SCREENBASE(29) | BGCNT_MOSAIC);
    LoadTownMapBackground(core);
    STORE_TOWN_MAP_DISPLAY(&background->background_control[1],
        BGCNT_SCREENBASE(ClockScreenBlock) | BGCNT_MOSAIC | BGCNT_CHARBASE(2));

    {
        u32 const * tiles = gUiSharedTiles;
        u32 tile_bytes = gUiSharedTileByteCount;
        CopyHardwareDma3(tiles, BG_CHAR_BLOCKS[2], tile_bytes);
    }
    FillTownMapBackground(0, BG_VRAM + BG_VRAM_SIZE - TILE_SIZE_4BPP, TILE_SIZE_4BPP);
    FillTownMapBackground(-1, BG_SCREEN_ADDR(ClockScreenBlock), BG_SCREEN_SIZE);
    DrawTownMapClockBorder(BG_SCREEN_ADDR(ClockScreenBlock));

    UpdateMapClockStatusHudCalendar(&core->clock, core->save->clock.calendar, 1);
    SetMapClockStatusHudWeather(&core->clock, core->save->clock.weather_today);
    OpenUiWindowImmediately(&core->ui);
    {
        u16 * control = &background->background_control[0];
        *control |= BGCNT_MOSAIC;
    }
    SetInitialTownMapHotspot(core, 120 << 8, 50 << 8);
    FadeInTownMap(core);
    TownMapRunSlot * first_slot = &state.first_slot;

    for (;;) {
        UpdateHardwareInput(&core->state);
        i32 pressed = GetHardwarePressedKeys(&core->state);
        if (pressed & B_BUTTON)
            break;

        i32 toggle = A_BUTTON;
        // Keep the toggle value separate from the A-button test in the Thumb register allocation.
        asm("" : "+l"(toggle) : "l"(pressed));
        if (pressed & A_BUTTON) {
            if (core->allow_teleport == 1) {
                if (core->current_hotspot != TOWN_MAP_HOTSPOT_COUNT &&
                    static_cast<i32>(gTownMapHotspots[core->current_hotspot].map_id) <= MAP_LAKE_MINE_FLOOR_255) {
                    StartHardwareSong(AUDIO_SFX_FIREWORK_LAUNCH);
                    HardwareMusicPlayerSlot * audio = reinterpret_cast<HardwareMusicPlayerSlot *>(state.audio_storage);
                    ConstructHardwareMusicPlayerSlot(audio, 0);
                    audio->FadeOut(2);

                    TownMapHotspot const * hotspot = &gTownMapHotspots[core->current_hotspot];
                    static_cast<TownMapSelectionTransition *>(core->continuation.get())->has_selection = true;
                    {
                        Location * destination =
                            &static_cast<TownMapSelectionTransition *>(core->continuation.get())->location;
                        i32 x = static_cast<i16>(hotspot->map_x);
                        i32 y = static_cast<i16>(hotspot->map_y);
                        SetTownMapSelectionLocation(&state.location, hotspot, x, y);
                        CopyTownMapLocationBytes(destination, &state.location, sizeof(Location));
                    }
                    break;
                }
                StartHardwareSong(AUDIO_SFX_INCORRECT_ANSWER);
            } else {
                StartHardwareSong(AUDIO_SEQUENCE_202);
                u8 show_alternate = core->show_alternate_text;
                show_alternate ^= toggle;
                core->show_alternate_text = show_alternate;
            }
        }

        state.keys.value = GetHardwareHeldKeys(&core->state);
        i32 delta_x = 0;
        i32 delta_y = 0;
        i32 diagonal = 0;
        {
            HardwareKeySnapshot held = state.keys;
            // Normalize the directional keys one at a time in the original Thumb order.
            u32 down = held.value << 24;
            u32 up = held.value << 25;
            if ((down >> 31) != (up >> 31)) {
                u32 left = held.value << 26;
                u32 right = held.value << 27;
                diagonal = (left >> 31) != (right >> 31);
            }
        }
        i32 speed = 512;
        if (diagonal)
            speed = 362;
        {
            HardwareKeySnapshot * held = &state.keys;
            if (held->buttons.r)
                speed *= 2;
            if (held->buttons.l)
                speed /= 2;
            if (held->buttons.down)
                delta_y = speed;
            if (held->buttons.up)
                delta_y -= speed;
            if (held->buttons.left)
                delta_x = -speed;
            if (held->buttons.right)
                delta_x += speed;
        }
        UpdateTownMapHotspot(core, delta_x, delta_y);
        TownMapMarkers * markers = &core->markers;
        TownMapMarker * marker = markers->first;
        TownMapMarker * end = markers->last;
        while (marker != end) {
            UpdateIndexedResourceHandle(&marker->resource);
            ++marker;
        }
        DrawTownMap(core);
        UpdateHardwareFrame(core);
    }

    FadeOutTownMap(core);
    state.first_slot.transition = core->continuation.release();
    TownMapTransitionHandoff * first_handoff = StageTownMapTransition(&state.first_handoff, &state.first_slot.transition);
    {
        SceneTransition * continuation = first_handoff->saved;
        first_slot->transition = nullptr;
        state.continuation = continuation;
    }
    if (state.first_slot.transition != nullptr)
        delete state.first_slot.transition;

    StageTownMapTransition(&state.final_handoff, &state.continuation);
    new (result_slot, TownMapStackPlacement()) SceneTransitionOwner(ReleaseTownMapTransition(&state.final_handoff));
    delete state.continuation;
    return result;
}

#undef STORE_TOWN_MAP_DISPLAY

// Preload the resource groups used by the four town map markers.
u16 const gTownMapResourceIds[] = {
        0x0000,
        0x0001,
        0x0003,
        0x0002,
    };

// The selected regional labels and descriptions immediately precede the
// native Town Map tables in all four ROMs.
#include FOMT_TEXT_INCLUDE(town_map_1.cc)

TownMapHotspot const gTownMapHotspots[TOWN_MAP_HOTSPOT_COUNT] = {
    { gText_TownMap_MountainCottageLabel         , gText_TownMap_MountainCottageLabel        , MAP_MOTHERS_HILL_MIDDLE, 0x0168, 0x0090, 0x02, 0x29, 0x14, 0x37 },
    { gText_TownMap_SeasideCottageLabel          , gText_TownMap_SeasideCottageLabel         , MAP_MINERAL_BEACH      , 0x0104, 0x01F8, 0xDB, 0x31, 0xEC, 0x42 },
    { gText_TownMap_TownCottageLabel             , gText_TownMap_TownCottageLabel            , MAP_SOUTH_SIDE_TOWN    , 0x0224, 0x006A, 0x70, 0x30, 0x7E, 0x3A },
    { gText_TownMap_TimeWindowSeasonDescription  , gText_TownMap_TimeWindowSeasonDescription , MAP_NONE               , 0x0000, 0x0000, 0x9C, 0x54, 0xAB, 0x5B },
    { gText_TownMap_TimeWindowDateDescription    , gText_TownMap_TimeWindowDateDescription   , MAP_NONE               , 0x0000, 0x0000, 0xAC, 0x54, 0xC3, 0x5B },
    { gText_TownMap_TimeWindowDayDescription     , gText_TownMap_TimeWindowDayDescription    , MAP_NONE               , 0x0000, 0x0000, 0xC4, 0x54, 0xDB, 0x5B },
    { gText_TownMap_TimeWindowTimeDescription    , gText_TownMap_TimeWindowTimeDescription   , MAP_NONE               , 0x0000, 0x0000, 0x9C, 0x5C, 0xDB, 0x68 },
    { gText_TownMap_TimeWindowWeatherDescription , gText_TownMap_TimeWindowWeatherDescription, MAP_NONE               , 0x0000, 0x0000, 0xDC, 0x54, 0xEC, 0x68 },
    { gText_TownMap_TimeWindowLabel              , gText_TownMap_TimeWindowLabel             , MAP_NONE               , 0x0000, 0x0000, 0x98, 0x50, 0xF0, 0x68 },
    { gText_TownMap_BasilHouseLabel              , gText_TownMap_BasilHouseLabel             , MAP_NORTH_SIDE_TOWN    , 0x00C8, 0x00A8, 0x50, 0x02, 0x58, 0x0F },
    { gText_TownMap_MaryLibraryDescription       , gText_TownMap_MaryLibraryHours            , MAP_NORTH_SIDE_TOWN    , 0x0114, 0x00B0, 0x59, 0x02, 0x5E, 0x0F },
    { gText_TownMap_EllenHouseLabel              , gText_TownMap_EllenHouseLabel             , MAP_NORTH_SIDE_TOWN    , 0x0190, 0x00A8, 0x61, 0x02, 0x6B, 0x0F },
    { gText_TownMap_MayorHouseLabel              , gText_TownMap_MayorHouseLabel             , MAP_NORTH_SIDE_TOWN    , 0x01E0, 0x00A8, 0x6D, 0x02, 0x77, 0x0F },
    { gText_TownMap_SupermarketDescription       , gText_TownMap_SupermarketHours            , MAP_NORTH_SIDE_TOWN    , 0x02B0, 0x00A8, 0x7C, 0x02, 0x8F, 0x0F },
    { gText_TownMap_MineralClinicDescription     , gText_TownMap_MineralClinicHours          , MAP_NORTH_SIDE_TOWN    , 0x0358, 0x00A8, 0x98, 0x02, 0xA8, 0x0F },
    { gText_TownMap_ChurchDescription            , gText_TownMap_ChurchHours                 , MAP_NORTH_SIDE_TOWN    , 0x04D0, 0x00A8, 0xB1, 0x02, 0xC7, 0x0F },
    { gText_TownMap_AjaWineryDescription         , gText_TownMap_AjaWineryHours              , MAP_NORTH_SIDE_TOWN    , 0x00E8, 0x01E8, 0x52, 0x16, 0x71, 0x22 },
    { gText_TownMap_DukeCellarLabel              , gText_TownMap_DukeCellarLabel             , MAP_NORTH_SIDE_TOWN    , 0x013C, 0x01D0, 0x61, 0x16, 0x68, 0x1E },
    { gText_TownMap_DougsInnDescription          , gText_TownMap_DougsInnHours               , MAP_NORTH_SIDE_TOWN    , 0x0278, 0x01F0, 0x78, 0x17, 0x8A, 0x22 },
    { gText_TownMap_HarvestSpritesHomeDescription, gText_TownMap_HarvestSpritesHomeHours     , MAP_BEHIND_CHURCH      , 0x0174, 0x0138, 0xD8, 0x00, 0xDF, 0x08 },
    { gText_TownMap_ZackHouseDescription         , gText_TownMap_ZackHouseLabel              , MAP_MINERAL_BEACH      , 0x00D4, 0x0078, 0xD2, 0x22, 0xDE, 0x2B },
    { gText_TownMap_KaiSeasideLodgeDescription   , gText_TownMap_KaiSeasideLodgeHours        , MAP_MINERAL_BEACH      , 0x0054, 0x0078, 0xC8, 0x22, 0xCF, 0x2B },
    { gText_TownMap_SaibaraBlacksmithDescription , gText_TownMap_SaibaraBlacksmithHours      , MAP_SOUTH_SIDE_TOWN    , 0x0128, 0x0078, 0x56, 0x2B, 0x68, 0x3A },
    { gText_TownMap_YodelFarmDescription         , gText_TownMap_YodelFarmHours              , MAP_SOUTH_SIDE_TOWN    , 0x03E0, 0x00F0, 0x94, 0x3C, 0xBF, 0x4E },
    { gText_TownMap_PoultryFarmDescription       , gText_TownMap_PoultryFarmHours            , MAP_SOUTH_SIDE_TOWN    , 0x023C, 0x00E8, 0x6C, 0x3C, 0x80, 0x4E },
    { gText_TownMap_WoodcutterHouseDescription   , gText_TownMap_WoodcutterHouseHours        , MAP_FOREST             , 0x0264, 0x00F8, 0x74, 0x51, 0x7B, 0x5D },
    { gText_TownMap_LakeMineDescription          , gText_TownMap_LakeMineLabel               , MAP_MOTHERS_HILL_MIDDLE, 0x01A8, 0x01C0, 0x04, 0x4A, 0x11, 0x55 },
    { gText_TownMap_SpringMineDescription        , gText_TownMap_SpringMineLabel             , MAP_MOTHERS_HILL_MIDDLE, 0x0384, 0x015E, 0x22, 0x3A, 0x2F, 0x45 },
    { gText_TownMap_HotSpringDescription         , gText_TownMap_HotSpringLabel              , MAP_MOTHERS_HILL_MIDDLE, 0x0358, 0x0218, 0x28, 0x4A, 0x37, 0x58 },
    { gText_TownMap_Empty                        , gText_TownMap_Empty                       , MAP_FARM               , 0x00E4, 0x0078, 0x41, 0x3D, 0x66, 0x59 },
    { gText_TownMap_NorthMineralTownDescription  , gText_TownMap_NorthMineralTownLabel       , MAP_NORTH_SIDE_TOWN    , 0x0068, 0x02A8, 0x41, 0x00, 0xC6, 0x27 },
    { gText_TownMap_RearChurchDescription        , gText_TownMap_RearChurchLabel             , MAP_BEHIND_CHURCH      , 0x014C, 0x0170, 0xC7, 0x00, 0xE4, 0x20 },
    { gText_TownMap_RoseSquareDescription        , gText_TownMap_RoseSquareLabel             , MAP_ROSE_SQUARE        , 0x00DC, 0x01B0, 0xAB, 0x28, 0xC7, 0x36 },
    { gText_TownMap_MineralBeachDescription      , gText_TownMap_MineralBeachLabel           , MAP_MINERAL_BEACH      , 0x0018, 0x0118, 0xC8, 0x21, 0xEA, 0x48 },
    { gText_TownMap_SouthMineralTownDescription  , gText_TownMap_SouthMineralTownLabel       , MAP_SOUTH_SIDE_TOWN    , 0x0068, 0x01F0, 0x41, 0x28, 0xAA, 0x3C },
    { gText_TownMap_SouthMineralTownDescription  , gText_TownMap_SouthMineralTownLabel       , MAP_SOUTH_SIDE_TOWN    , 0x0068, 0x01F0, 0x67, 0x37, 0xC7, 0x50 },
    { gText_TownMap_ForestDescription            , gText_TownMap_ForestLabel                 , MAP_FOREST             , 0x00A8, 0x0018, 0x67, 0x51, 0xC7, 0x5A },
    { gText_TownMap_ForestDescription            , gText_TownMap_ForestLabel                 , MAP_FOREST             , 0x00A8, 0x0018, 0x41, 0x5A, 0xB9, 0x67 },
    { gText_TownMap_MothersHillPeakDescription   , gText_TownMap_MothersHillPeakLabel        , MAP_MOTHERS_HILL_SUMMIT, 0x00EC, 0x01D0, 0x10, 0x00, 0x28, 0x14 },
    { gText_TownMap_MothersHillDescription       , gText_TownMap_MothersHillLabel            , MAP_MOTHERS_HILL_MIDDLE, 0x0497, 0x02F0, 0x00, 0x20, 0x40, 0x67 },
};

TownMapAreaLookup const gTownMapAreaLookup[TOWN_MAP_AREA_LOOKUP_COUNT] = {
        /* 0x00 */ { { 0x21, 0x5C }, gTownMapAreaBounds.map_000 },
        /* 0x01 */ { { 0xD3, 0x34 }, gTownMapAreaBounds.map_001 },
        /* 0x02 */ { { 0x54, 0x50 }, nullptr },
        /* 0x03 */ { { 0x8C, 0x5E }, gTownMapAreaBounds.map_003 },
        /* 0x04 */ { { 0xD0, 0x0C }, nullptr },
        /* 0x05 */ { { 0x8E, 0x1C }, gTownMapAreaBounds.map_005 },
        /* 0x06 */ { { 0xB8, 0x30 }, nullptr },
        /* 0x07 */ { { 0x8F, 0x3C }, gTownMapAreaBounds.map_007 },
        /* 0x08 */ { { 0x1B, 0x08 }, nullptr },
        /* 0x09 */ { { 0x62, 0x44 }, nullptr },
        /* 0x0A */ { { 0x7A, 0x41 }, nullptr },
        /* 0x0B */ { { 0x7A, 0x41 }, nullptr },
        /* 0x0C */ { { 0xBF, 0x0B }, nullptr },
        /* 0x0D */ { { 0xD8, 0x27 }, nullptr },
        /* 0x0E */ { { 0x66, 0x0B }, nullptr },
        /* 0x0F */ { { 0x85, 0x0B }, nullptr },
        /* 0x10 */ { { 0x85, 0x0B }, nullptr },
        /* 0x11 */ { { 0x44, 0x53 }, nullptr },
        /* 0x12 */ { { 0x0A, 0x31 }, nullptr },
        /* 0x13 */ { { 0x9E, 0x0B }, nullptr },
        /* 0x14 */ { { 0x9E, 0x0B }, nullptr },
        /* 0x15 */ { { 0x82, 0x1E }, nullptr },
        /* 0x16 */ { { 0x82, 0x1E }, nullptr },
        /* 0x17 */ { { 0x82, 0x1E }, nullptr },
        /* 0x18 */ { { 0x5B, 0x0B }, nullptr },
        /* 0x19 */ { { 0x5B, 0x0B }, nullptr },
        /* 0x1A */ { { 0x54, 0x0B }, nullptr },
        /* 0x1B */ { { 0x54, 0x0B }, nullptr },
        /* 0x1C */ { { 0xDB, 0x06 }, nullptr },
        /* 0x1D */ { { 0x48, 0x47 }, nullptr },
        /* 0x1E */ { { 0x72, 0x0B }, nullptr },
        /* 0x1F */ { { 0x58, 0x1E }, nullptr },
        /* 0x20 */ { { 0x58, 0x1E }, nullptr },
        /* 0x21 */ { { 0x64, 0x1A }, nullptr },
        /* 0x22 */ { { 0x64, 0x1A }, nullptr },
        /* 0x23 */ { { 0xE4, 0x35 }, nullptr },
        /* 0x24 */ { { 0xCB, 0x27 }, nullptr },
        /* 0x25 */ { { 0x5A, 0x44 }, nullptr },
        /* 0x26 */ { { 0x60, 0x31 }, nullptr },
        /* 0x27 */ { { 0x75, 0x34 }, nullptr },
        /* 0x28 */ { { 0x77, 0x58 }, nullptr },
        /* 0x29 */ { { 0x9D, 0x41 }, nullptr },
        /* 0x2A */ { { 0x9D, 0x41 }, nullptr },
        /* 0x2B */ { { 0x0A, 0x4F }, nullptr },
        /* 0x2C */ { { 0x00, 0x00 }, nullptr },
        /* 0x2D */ { { 0x00, 0x00 }, nullptr },
        /* 0x2E */ { { 0x00, 0x00 }, nullptr },
        /* 0x2F */ { { 0x00, 0x00 }, nullptr },
        /* 0x30 */ { { 0x00, 0x00 }, nullptr },
        /* 0x31 */ { { 0x00, 0x00 }, nullptr },
        /* 0x32 */ { { 0x00, 0x00 }, nullptr },
        /* 0x33 */ { { 0x00, 0x00 }, nullptr },
    };

TownMapAreaLookup const gTownMapAreaLookupFallback_034To133 = {
        { 0x28, 0x3F },
        nullptr,
    };

TownMapAreaLookup const gTownMapAreaLookupFallback_134To233 = {
        { 0x0A, 0x4F },
        nullptr,
    };

#include FOMT_TEXT_INCLUDE(town_map_2.cc)

TownMapAreaBoundsTables const gTownMapAreaBounds = {
    {
        // Map 0x000; its final all-zero record terminates the native scan.
        /* 0x00 */ { 0x00B8, 0x0020, 0x0148, 0x0128, { 0x04, 0x3C } },
        /* 0x01 */ { 0x0148, 0x0020, 0x01D8, 0x0140, { 0x14, 0x34 } },
        /* 0x02 */ { 0x01D8, 0x0000, 0x0280, 0x00F8, { 0x18, 0x30 } },
        /* 0x03 */ { 0x0280, 0x0028, 0x02D8, 0x00E0, { 0x24, 0x30 } },
        /* 0x04 */ { 0x0280, 0x00E0, 0x02A0, 0x0118, { 0x24, 0x30 } },
        /* 0x05 */ { 0x0278, 0x0118, 0x02F0, 0x0210, { 0x1C, 0x48 } },
        /* 0x06 */ { 0x0000, 0x012E, 0x0148, 0x01B8, { 0x06, 0x48 } },
        /* 0x07 */ { 0x0000, 0x01B8, 0x0088, 0x02C0, { 0x02, 0x54 } },
        /* 0x08 */ { 0x0088, 0x0298, 0x0280, 0x0308, { 0x10, 0x62 } },
        /* 0x09 */ { 0x0180, 0x01B8, 0x01D0, 0x01D8, { 0x0A, 0x56 } },
        /* 0x0A */ { 0x0088, 0x01C8, 0x0280, 0x0298, { 0x0C, 0x5C } },
        /* 0x0B */ { 0x00F0, 0x00F8, 0x0280, 0x0230, { 0x0C, 0x50 } },
        /* 0x0C */ { 0x0280, 0x0210, 0x0338, 0x02D8, { 0x20, 0x5A } },
        /* 0x0D */ { 0x0338, 0x0298, 0x04B0, 0x0318, { 0x30, 0x62 } },
        /* 0x0E */ { 0x0348, 0x0148, 0x0490, 0x01D0, { 0x30, 0x48 } },
        /* 0x0F */ { 0x0328, 0x0168, 0x034E, 0x0240, { 0x26, 0x50 } },
        /* 0x10 */ { 0x0350, 0x01C8, 0x04B0, 0x0270, { 0x38, 0x5A } },
        /* 0x11 */ { 0x0000, 0x0000, 0x0000, 0x0000, { 0x00, 0x00 } },
    },
    {
        // Map 0x003; its final all-zero record terminates the native scan.
        /* 0x00 */ { 0x0000, 0x00F0, 0x0098, 0x01E8, { 0x4C, 0x60 } },
        /* 0x01 */ { 0x0098, 0x0000, 0x00F2, 0x0188, { 0x50, 0x60 } },
        /* 0x02 */ { 0x00F2, 0x0000, 0x0148, 0x0188, { 0x58, 0x60 } },
        /* 0x03 */ { 0x0148, 0x0000, 0x0198, 0x0188, { 0x60, 0x60 } },
        /* 0x04 */ { 0x0198, 0x0000, 0x01E0, 0x0188, { 0x68, 0x60 } },
        /* 0x05 */ { 0x01E0, 0x0000, 0x0220, 0x0188, { 0x70, 0x60 } },
        /* 0x06 */ { 0x0220, 0x0010, 0x02E0, 0x0038, { 0x7C, 0x52 } },
        /* 0x07 */ { 0x0220, 0x00B8, 0x02C0, 0x0190, { 0x78, 0x60 } },
        /* 0x08 */ { 0x0220, 0x0000, 0x0378, 0x00B8, { 0x84, 0x54 } },
        /* 0x09 */ { 0x02C0, 0x00B8, 0x0378, 0x0178, { 0x8C, 0x5E } },
        /* 0x0A */ { 0x0000, 0x0000, 0x0000, 0x0000, { 0x00, 0x00 } },
    },
    {
        // Map 0x005; its final all-zero record terminates the native scan.
        /* 0x00 */ { 0x0048, 0x0250, 0x0088, 0x02C0, { 0x4E, 0x2A } },
        /* 0x01 */ { 0x0048, 0x01D8, 0x00A8, 0x02E6, { 0x4E, 0x26 } },
        /* 0x02 */ { 0x00A8, 0x01D8, 0x0118, 0x0228, { 0x58, 0x26 } },
        /* 0x03 */ { 0x0118, 0x0128, 0x01E8, 0x01E8, { 0x6A, 0x20 } },
        /* 0x04 */ { 0x0118, 0x0200, 0x01F0, 0x0228, { 0x6A, 0x26 } },
        /* 0x05 */ { 0x01F0, 0x01E0, 0x02E8, 0x0228, { 0x83, 0x26 } },
        /* 0x06 */ { 0x02E8, 0x01E0, 0x0370, 0x0228, { 0x8E, 0x26 } },
        /* 0x07 */ { 0x0370, 0x0200, 0x04B0, 0x0228, { 0xA4, 0x26 } },
        /* 0x08 */ { 0x0048, 0x0128, 0x0088, 0x01D8, { 0x4E, 0x1E } },
        /* 0x09 */ { 0x0048, 0x00B8, 0x00A8, 0x0128, { 0x4E, 0x13 } },
        /* 0x0A */ { 0x00A8, 0x00A0, 0x00F0, 0x00E8, { 0x54, 0x13 } },
        /* 0x0B */ { 0x00F0, 0x00A0, 0x0148, 0x00E8, { 0x5B, 0x13 } },
        /* 0x0C */ { 0x0148, 0x00A0, 0x01B8, 0x00E8, { 0x66, 0x13 } },
        /* 0x0D */ { 0x01B8, 0x00A0, 0x0208, 0x00E8, { 0x72, 0x13 } },
        /* 0x0E */ { 0x0208, 0x00C0, 0x0280, 0x00E8, { 0x80, 0x13 } },
        /* 0x0F */ { 0x0280, 0x00A0, 0x02E0, 0x00E8, { 0x88, 0x13 } },
        /* 0x10 */ { 0x0340, 0x00A0, 0x03C0, 0x00E8, { 0xA0, 0x13 } },
        /* 0x11 */ { 0x02E0, 0x0088, 0x0350, 0x0110, { 0x92, 0x13 } },
        /* 0x12 */ { 0x0310, 0x0110, 0x0348, 0x01E0, { 0x8E, 0x1C } },
        /* 0x13 */ { 0x03C0, 0x00C0, 0x0400, 0x00E8, { 0xAD, 0x13 } },
        /* 0x14 */ { 0x0400, 0x00C0, 0x04B0, 0x00E8, { 0xB6, 0x13 } },
        /* 0x15 */ { 0x04B0, 0x00C0, 0x0508, 0x0110, { 0xBC, 0x13 } },
        /* 0x16 */ { 0x0428, 0x0070, 0x04C0, 0x00A8, { 0xB4, 0x0C } },
        /* 0x17 */ { 0x04B8, 0x0000, 0x0518, 0x00C0, { 0xC4, 0x10 } },
        /* 0x18 */ { 0x04D0, 0x0110, 0x0508, 0x01D8, { 0xBD, 0x1C } },
        /* 0x19 */ { 0x04B0, 0x01D8, 0x0508, 0x02C0, { 0xBD, 0x25 } },
        /* 0x1A */ { 0x0000, 0x0000, 0x0000, 0x0000, { 0x00, 0x00 } },
    },
    {
        // Map 0x007; its final all-zero record terminates the native scan.
        /* 0x00 */ { 0x0048, 0x00E0, 0x0088, 0x0200, { 0x4E, 0x42 } },
        /* 0x01 */ { 0x0048, 0x0058, 0x00B0, 0x00E0, { 0x4E, 0x3A } },
        /* 0x02 */ { 0x0048, 0x0000, 0x0088, 0x0058, { 0x4E, 0x32 } },
        /* 0x03 */ { 0x00B0, 0x0070, 0x01A8, 0x00B0, { 0x60, 0x3A } },
        /* 0x04 */ { 0x0160, 0x00B0, 0x0270, 0x01D0, { 0x74, 0x48 } },
        /* 0x05 */ { 0x01A8, 0x0080, 0x0270, 0x00B0, { 0x76, 0x3A } },
        /* 0x06 */ { 0x01E0, 0x0010, 0x0250, 0x0080, { 0x76, 0x38 } },
        /* 0x07 */ { 0x0270, 0x0080, 0x0300, 0x00B0, { 0x87, 0x3A } },
        /* 0x08 */ { 0x0300, 0x0080, 0x0350, 0x00D0, { 0x8F, 0x3C } },
        /* 0x09 */ { 0x0310, 0x00D0, 0x0348, 0x01C0, { 0x8F, 0x46 } },
        /* 0x0A */ { 0x0310, 0x01C0, 0x0348, 0x0200, { 0x8F, 0x4E } },
        /* 0x0B */ { 0x0350, 0x00C0, 0x03B8, 0x00F0, { 0x98, 0x42 } },
        /* 0x0C */ { 0x0350, 0x00B0, 0x04E0, 0x01D0, { 0xAA, 0x44 } },
        /* 0x0D */ { 0x0350, 0x0080, 0x0400, 0x00B0, { 0x9C, 0x3A } },
        /* 0x0E */ { 0x0400, 0x0080, 0x0448, 0x00B0, { 0xAA, 0x3A } },
        /* 0x0F */ { 0x0448, 0x0000, 0x0512, 0x00B0, { 0xBC, 0x3A } },
        /* 0x10 */ { 0x0000, 0x0000, 0x0000, 0x0000, { 0x00, 0x00 } },
    },
    {
        // Map 0x001; its final all-zero record terminates the native scan.
        /* 0x00 */ { 0x00D8, 0x0178, 0x01F8, 0x0250, { 0xE0, 0x3C } },
        /* 0x01 */ { 0x0000, 0x0000, 0x0198, 0x0250, { 0xD3, 0x34 } },
        /* 0x02 */ { 0x0000, 0x0000, 0x0000, 0x0000, { 0x00, 0x00 } },
    },
};
