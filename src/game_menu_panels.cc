#include "utility/container_algorithms.hh"
#include "game_menu_item_icon_ops.hh"
#include "game_menu_command_queue_ops.hh"
#include "game_menu_panels.hh"
#include "game_menu_lifetimes.hh"
#include "hardware_dma_queue.hh"
#include "gbaio.h"
#include "font_draw.hh"
#include "font_decimal.hh"
#include "sprite_oam.h"
#include "thumb_register_scope.h"

static inline MenuGridPosition GetSpriteMenuTilePosition(MenuGridPosition const & source)
{
    MenuGridPosition position = source;
    position.x += 15;
    return position;
}


InitializedGameMenuItemIcon::InitializedGameMenuItemIcon()
{
    quantity = 0;
    tiles = nullptr;
    palette = nullptr;
}

InitializedGameMenuItemIcon::InitializedGameMenuItemIcon(u8 const * data, u16 index, u32 count)
{
    IndexedResourceArchive archive(data);
    GameSceneMenuResourceState sprite(&archive, index, 256);
    IndexedResourceGroupResult group = sprite.handle.GetGroupData();
    tiles = group.tiles.GetData();
    palette = group.palettes.GetData();
    quantity = count;
}

GameMenuItemIcon * InitializeMenuItemIconFromData(GameMenuItemIcon * icon, IndexedResourceTileUnit const * tiles, IndexedResourcePaletteBank const * palette, u32 quantity)
{
    icon->tiles = tiles;
    icon->palette = palette;
    icon->quantity = quantity;
    return icon;
}

void SetMenuItemIconQuantity(GameMenuItemIcon * icon, u32 quantity)
{
    icon->quantity = quantity;
}

u32 GetMenuItemIconQuantity(GameMenuItemIcon const * icon)
{
    return icon->quantity;
}

void LoadMenuItemIconFromArchive(GameMenuItemIcon * icon, u8 const * data, u16 index, u32 quantity)
{
    IndexedResourceArchive archive(data);
    GameSceneMenuResourceState sprite(&archive, index, 256);
    IndexedResourceGroupResult group = sprite.handle.GetGroupData();
    icon->tiles = group.tiles.GetData();
    icon->palette = group.palettes.GetData();
    icon->quantity = quantity;
}

void SetMenuItemIconData(GameMenuItemIcon * icon, IndexedResourceTileUnit const * tiles, IndexedResourcePaletteBank const * palette, u32 quantity)
{
    icon->tiles = tiles;
    icon->palette = palette;
    icon->quantity = quantity;
}

void ClearMenuItemIcon(GameMenuItemIcon * icon)
{
    icon->quantity = 0;
    icon->tiles = nullptr;
    icon->palette = nullptr;
}

GameMenuPanel::GameMenuPanel(HardwareLinkedList * list)
    : link_list(list), commands()
{
}

GameMenuPanel::~GameMenuPanel()
{
    GameSceneMenuCommandIterator current = commands.Begin();
    GameSceneMenuCommandIterator end = commands.End();
    while (current != end)
    {
        delete *current;
        ++current;
    }
}

extern "C" void QueueMenuPanelTilemapRect(GameMenuPanel * panel, u16 * destination,
    u16 first_tile, u32 width, u32 height, u16 palette, u32 row_stride)
{
    FontTilemapRectCommand * command = new FontTilemapRectCommand(destination,
        first_tile, width, height, palette, row_stride);
    panel->commands.Insert(panel->commands.End(), command);
    panel->link_list->Append(command);
}

extern "C" void QueueMenuPanelDecimal(GameMenuPanel * panel, u32 value,
    u16 * right_tile, u16 base_tile, u16 palette, u32 row_stride)
{
    FontTilemapSingleTileDecimalCommand * command = new FontTilemapSingleTileDecimalCommand(
        value, right_tile, base_tile, palette, row_stride);
    panel->commands.Insert(panel->commands.End(), command);
    panel->link_list->Append(command);
}

void GameMenuPanel::PruneCompletedCommands()
{
    GameSceneMenuCommandIterator current = commands.Begin();
    GameSceneMenuCommandIterator end = commands.End();
    while (current != end)
    {
        HardwareLinkBase * command = *current;
        bool linked = command->previous_slot != nullptr;
        if (!linked)
        {
            delete command;
            current = commands.Erase(current);
        }
        else
            ++current;
    }
}

inline GameMenuIconList::GameMenuIconList(u32 const & size, GameMenuItemIcon const & value)
{
    u32 const requested_count = size;
    GameMenuItemIcon const * prototype = &value;
    count = 0;
    if (requested_count <= ARRAY_COUNT(storage)) {
        uninitialized_fill_n_ptrs(storage, requested_count, *prototype);
        count = requested_count;
    }
}

GameMenuTilemapPanel::GameMenuTilemapPanel(HardwareDmaQueue * queue,
    HardwareLinkedList * list, u32 count, char const * title, bool show)
    : GameMenuPanel(list), icons(count, InitializedGameMenuItemIcon()), dma_queue(queue),
      show_header(show), header_icon(), heading(title), item_count(count)
{
}

static inline void ClearMenuFrameRows(u16 * background, u16 * frame)
{
    for (int row = 19; row >= 0; --row) {
        FillHardwareDma3(0x00030003, frame, 28);
        FillHardwareDma3(0x03ff03ff, background, 32);
        background += 32;
        frame += 32;
    }
}

template <u32 Tile>
static inline void PrepareMenuHeadingTransfer(DmaTransferDescriptor * transfer, void const * glyph, u32 bytes)
{
    transfer->SetCopy(glyph, BG_CHAR_BLOCKS[0] + Tile * TILE_SIZE_4BPP, bytes);
}

void GameMenuTilemapPanel::DrawFrame()
{
    u16 * background = BG_VRAM_DATA->screen_rows[30][0];
    u16 * frame = BG_VRAM_DATA->screen_rows[31][0];
    ClearMenuFrameRows(background, frame);

    MenuGridPosition position = gMenuGridTilePositions[0];
    if (show_header) {
        QueueMenuPanelTilemapRect(this,
            BG_VRAM_DATA->screen_rows[31][position.GetY()] + position.GetX(),
            0x1c, 2, 2, 1, 32);
    }
    for (u32 index = 0; index < icons.count; ++index) {
        position = (&gMenuGridTilePositions[1])[index];
        QueueMenuPanelTilemapRect(this,
            BG_VRAM_DATA->screen_rows[31][position.GetY()] + position.GetX(),
            0x1c, 2, 2, 1, 32);
    }

    bool no_heading = heading.IsEmpty();
    if (no_heading)
        return;
    {
        UiTextTileDimensions size(8, 2);
        Clear2DGfxBuffer(size.Pack(), glyph_tiles, 0);
    }
    i32 x = 64 - 8 * strlen(heading);
    {
        UiTextTileDimensions size(8, 2);
        DrawStringTo2DGfxBufferExt(size.Pack(),
            glyph_tiles, x, 0, heading, no_heading, 1);
    }
    // In the native build the draw call and the queue growth each set up
    // their own constant arguments; do not keep the foreground color live.
    asm volatile ("" : : : "r5", "r9");
    u32 bytes = sizeof(glyph_tiles);
    HardwareDmaQueue * queue = dma_queue;
    DmaTransferDescriptor transfer;
    PrepareMenuHeadingTransfer<0x58>(&transfer, glyph_tiles, bytes);
    queue->PushBack(transfer);
    QueueMenuPanelTilemapRect(this, BG_VRAM_DATA->screen_rows[30][0] + 6,
        0x58, 8, 2, 0, 32);
}

GameMenuItemIcon * GameMenuTilemapPanel::GetCellIcon(u32 index)
{
    return &this->icons[index];
}

GameMenuItemIcon * GameMenuTilemapPanel::GetHeaderIcon()
{
    return &this->header_icon;
}

void GameMenuTilemapPanel::SetCellIcon(u32 index, u8 const * archive, u16 icon, u32 quantity)
{
    LoadMenuItemIconFromArchive(&this->icons[index], archive, icon, quantity);
    {
        IndexedResourceTileUnit const * source = this->icons[index].GetTiles();
        HardwareDmaQueue * queue = this->dma_queue;
        QueueHardwareDmaTransfer(queue, source,
            &BG_CHAR_BLOCKS[0][0x34 * TILE_SIZE_4BPP + index * (4 * TILE_SIZE_4BPP)], 4 * TILE_SIZE_4BPP);
    }
    {
        IndexedResourcePaletteBank const * source = this->icons[index].GetPalette();
        HardwareDmaQueue * queue = this->dma_queue;
        QueueHardwareDmaTransfer(queue, source,
            BG_PLTT_BANKS[index + 3], PLTT_SIZE_4BPP);
    }

    MenuGridPosition position = (&gMenuGridTilePositions[1])[index];
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY()] + position.GetX(),
        0x34 + index * 4, 2, 2, index + 3, 32);
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY() + 2] + position.GetX(),
        0x54, 2, 1, 0, 32);
    if (quantity > 1)
        QueueMenuPanelDecimal(this, quantity,
            &BG_VRAM_DATA->screen_rows[30][position.GetY() + 2][position.GetX() + 1],
            0x20, 0, 32);
}


void GameMenuTilemapPanel::SetCellIcon(u32 index,
    IndexedResourceTileUnit const * tiles,
    IndexedResourcePaletteBank const * palette, u32 quantity)
{
    SetMenuItemIconData(&this->icons[index], tiles, palette, quantity);
    {
        IndexedResourceTileUnit const * source = tiles;
        HardwareDmaQueue * queue = this->dma_queue;
        QueueHardwareDmaTransfer(queue, source,
            &BG_CHAR_BLOCKS[0][0x34 * TILE_SIZE_4BPP + index * (4 * TILE_SIZE_4BPP)], 4 * TILE_SIZE_4BPP);
    }
    {
        IndexedResourcePaletteBank const * source = palette;
        HardwareDmaQueue * queue = this->dma_queue;
        QueueHardwareDmaTransfer(queue, source,
            BG_PLTT_BANKS[index + 3], PLTT_SIZE_4BPP);
    }

    MenuGridPosition position = (&gMenuGridTilePositions[1])[index];
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY()] + position.GetX(),
        0x34 + index * 4, 2, 2, index + 3, 32);
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY() + 2] + position.GetX(),
        0x54, 2, 1, 0, 32);
    if (quantity > 1)
        QueueMenuPanelDecimal(this, quantity,
            &BG_VRAM_DATA->screen_rows[30][position.GetY() + 2][position.GetX() + 1],
            0x20, 0, 32);
}



void GameMenuTilemapPanel::SetCellQuantity(u32 index, u32 quantity)
{
    SetMenuItemIconQuantity(&this->icons[index], quantity);
    MenuGridPosition position = (&gMenuGridTilePositions[1])[index];
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY() + 2] + position.GetX(),
        0x54, 2, 1, 0, 32);
    if (quantity > 1)
        QueueMenuPanelDecimal(this, quantity,
            &BG_VRAM_DATA->screen_rows[30][position.GetY() + 2][position.GetX() + 1],
            0x20, 0, 32);
}

void GameMenuTilemapPanel::SetHeaderQuantity(u32 quantity)
{
    SetMenuItemIconQuantity(&this->header_icon, quantity);
    MenuGridPosition position = gMenuGridTilePositions[0];
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY() + 2] + position.GetX(),
        0x54, 2, 1, 0, 32);
    if (quantity > 1)
        QueueMenuPanelDecimal(this, quantity,
            &BG_VRAM_DATA->screen_rows[30][position.GetY() + 2][position.GetX() + 1],
            0x20, 0, 32);
}

void GameMenuTilemapPanel::ClearCellIcon(u32 index)
{
    ClearMenuItemIcon(&this->icons[index]);
    MenuGridPosition position = (&gMenuGridTilePositions[1])[index];
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY()] + position.GetX(),
        0x54, 2, 2, 0, 32);
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY() + 2] + position.GetX(),
        0x54, 2, 1, 0, 32);
}

void GameMenuTilemapPanel::SetHeaderIcon(u8 const * archive, u16 icon, u32 quantity)
{
    LoadMenuItemIconFromArchive(&this->header_icon, archive, icon, quantity);
    {
        IndexedResourceTileUnit const * source = this->header_icon.GetTiles();
        HardwareDmaQueue * queue = this->dma_queue;
        QueueHardwareDmaTransfer(queue, source,
            &BG_CHAR_BLOCKS[0][0x30 * TILE_SIZE_4BPP], 4 * TILE_SIZE_4BPP);
    }
    {
        IndexedResourcePaletteBank const * source = this->header_icon.GetPalette();
        HardwareDmaQueue * queue = this->dma_queue;
        QueueHardwareDmaTransfer(queue, source,
            BG_PLTT_BANKS[2], PLTT_SIZE_4BPP);
    }

    MenuGridPosition position = gMenuGridTilePositions[0];
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY()] + position.GetX(),
        0x30, 2, 2, 2, 32);
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY() + 2] + position.GetX(),
        0x54, 2, 1, 0, 32);
    if (GetMenuItemIconQuantity(&this->header_icon) > 1)
        QueueMenuPanelDecimal(this, GetMenuItemIconQuantity(&this->header_icon),
            &BG_VRAM_DATA->screen_rows[30][position.GetY() + 2][position.GetX() + 1],
            0x20, 0, 32);
}



void GameMenuTilemapPanel::SetHeaderIcon(IndexedResourceTileUnit const * tiles,
    IndexedResourcePaletteBank const * palette, u32 quantity)
{
    SetMenuItemIconData(&this->header_icon, tiles, palette, quantity);
    {
        IndexedResourceTileUnit const * source = this->header_icon.GetTiles();
        HardwareDmaQueue * queue = this->dma_queue;
        QueueHardwareDmaTransfer(queue, source,
            &BG_CHAR_BLOCKS[0][0x30 * TILE_SIZE_4BPP], 4 * TILE_SIZE_4BPP);
    }
    {
        IndexedResourcePaletteBank const * source = this->header_icon.GetPalette();
        HardwareDmaQueue * queue = this->dma_queue;
        QueueHardwareDmaTransfer(queue, source,
            BG_PLTT_BANKS[2], PLTT_SIZE_4BPP);
    }

    MenuGridPosition position = gMenuGridTilePositions[0];
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY()] + position.GetX(),
        0x30, 2, 2, 2, 32);
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY() + 2] + position.GetX(),
        0x54, 2, 1, 0, 32);
    if (GetMenuItemIconQuantity(&this->header_icon) > 1)
        QueueMenuPanelDecimal(this, GetMenuItemIconQuantity(&this->header_icon),
            &BG_VRAM_DATA->screen_rows[30][position.GetY() + 2][position.GetX() + 1],
            0x20, 0, 32);
}


void GameMenuTilemapPanel::ClearHeaderIcon()
{
    ClearMenuItemIcon(&this->header_icon);
    MenuGridPosition position = gMenuGridTilePositions[0];
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY()] + position.GetX(),
        0x54, 2, 2, 0, 32);
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY() + 2] + position.GetX(),
        0x54, 2, 1, 0, 32);
}


MenuGridPosition GetMenuGridLeftCellPosition(GameMenuPanel const *, i32 index)
{
    return (&gMenuGridPositions[1])[index];
}

MenuGridPosition GetMenuGridLeftHeaderPosition(GameMenuPanel const *)
{
    return gMenuGridPositions[0];
}

void GameMenuTilemapPanel::PruneCompletedCommands()
{
    GameMenuPanel::PruneCompletedCommands();
}

inline GameMenuSpritePaletteSlot::GameMenuSpritePaletteSlot()
    : ObjPaletteCollectionEntry(false)
{
}

GameMenuSpritePanel::GameMenuSpritePanel(HardwareDmaQueue * queue,
    HardwareLinkedList * list, u32 count, char const * title, bool show)
    : GameMenuPanel(list), icons(count, InitializedGameMenuItemIcon()), dma_queue(queue),
      show_header(show), header_icon(), heading(title), item_count(count)
{
    for (u32 i = 0; i < ARRAY_COUNT(item_tiles); ++i) {
        item_tiles[i].Reset(2);
        item_palettes[i].Reset();
    }
    if (show) {
        header_tiles.Reset(2);
        header_palette.Reset();
    }
}

void GameMenuSpritePanel::DrawFrame()
{
    u16 * background = BG_VRAM_DATA->screen_rows[30][0] + 15;
    u16 * frame = BG_VRAM_DATA->screen_rows[31][0] + 17;
    ClearMenuFrameRows(background, frame);

    MenuGridPosition position = GetSpriteMenuTilePosition(gMenuGridTilePositions[0]);
    if (show_header) {
        QueueMenuPanelTilemapRect(this,
            BG_VRAM_DATA->screen_rows[31][position.GetY()] + position.GetX(),
            0x1c, 2, 2, 1, 32);
    }
    for (u32 index = 0; index < icons.count; ++index) {
        position = GetSpriteMenuTilePosition((&gMenuGridTilePositions[1])[index]);
        QueueMenuPanelTilemapRect(this,
            BG_VRAM_DATA->screen_rows[31][position.GetY()] + position.GetX(),
            0x1c, 2, 2, 1, 32);
    }

    bool no_heading = heading.IsEmpty();
    if (no_heading)
        return;
    {
        UiTextTileDimensions size(8, 2);
        Clear2DGfxBuffer(size.Pack(), glyph_tiles, 0);
    }
    i32 x = 64 - 8 * strlen(heading);
    {
        UiTextTileDimensions size(8, 2);
        DrawStringTo2DGfxBufferExt(size.Pack(),
            glyph_tiles, x, 0, heading, no_heading, 1);
    }
    // In the native build the draw call and the queue growth each set up
    // their own constant arguments; do not keep the foreground color live.
    asm volatile ("" : : : "r5", "r9");
    u32 bytes = sizeof(glyph_tiles);
    HardwareDmaQueue * queue = dma_queue;
    DmaTransferDescriptor transfer;
    PrepareMenuHeadingTransfer<0x68>(&transfer, glyph_tiles, bytes);
    queue->PushBack(transfer);
    QueueMenuPanelTilemapRect(this, BG_VRAM_DATA->screen_rows[30][0] + 21,
        0x68, 8, 2, 0, 32);
}

static inline u8 AreIconTilesOrPaletteMissing(u8 const * tile_field)
{
    // The cursor starts at the tile pointer and advances by a complete icon record.
    i32 empty = 0;
    if (!*reinterpret_cast<IndexedResourceTileUnit const * const *>(tile_field) ||
        !*reinterpret_cast<IndexedResourcePaletteBank const * const *>(tile_field
            + offsetof(GameMenuItemIcon, palette) - offsetof(GameMenuItemIcon, tiles)))
    {
        empty = 1;
    }
    return empty;
}

static inline void AppendMenuIconOam(u8 * raw_buffer, HardwareSpriteOamEntry const * entry)
{
    HardwareSpriteBufferState * buffer = reinterpret_cast<HardwareSpriteBufferState *>(raw_buffer);
    u32 count = buffer->sprite_count;
    if (count < ARRAY_COUNT(buffer->sprites))
    {
        // Write the first three OAM attributes through their packed word view.
        // The fourth halfword holds matrix data.
        HardwareSpriteOamWords * slot = &buffer->sprites[count].words;
        slot->position_and_mode = reinterpret_cast<HardwareSpriteOamWords const *>(entry)->position_and_mode;
        slot->tile_palette = reinterpret_cast<HardwareSpriteOamWords const *>(entry)->tile_palette;
        buffer->sprite_count = count + 1;
    }
}

static inline u8 AreHeaderIconTilesOrPaletteMissing(GameMenuItemIcon const * icon)
{
    i32 empty = 0;
    if (icon->tiles == nullptr || icon->palette == nullptr)
        empty = 1;
    return empty;
}

void GameMenuSpritePanel::DrawItemIcons(HardwareSpriteBufferState * buffer)
{
    u8 * panel_base = reinterpret_cast<u8 *>(this);
    // Preserve the buffer's saved register across both OAM submissions.
    u8 * raw_buffer = reinterpret_cast<u8 *>(buffer);
    // Keep the mask as a local value so agbcp uses the original temporary register.
    u32 y_mask = ~0xffu;

    // agbcp uses the loop note to keep the original register allocation across the prune call.
    THUMB_REGISTER_SCOPE(1, GameMenuPanel::PruneCompletedCommands());

    u32 index = 0;
    if (index < this->icons.count)
    {
        // Keep the count address separate from the two field cursors.
        u8 const * count_address = panel_base
            + offsetof(GameMenuSpritePanel, icons) + offsetof(GameMenuIconList, count);
        u32 const * count = reinterpret_cast<u32 const *>(count_address);
        u8 const * handle_field = reinterpret_cast<u8 const *>(&this->item_tiles[0].handle);
        u8 const * tile_field = reinterpret_cast<u8 const *>(&this->icons.storage[0].tiles);
        do
        {
            i32 empty = AreIconTilesOrPaletteMissing(tile_field);
            if (!empty)
            {
                // Both coordinates are taken from a single aligned word.
                u32 position = reinterpret_cast<u32 const *>(gMenuGridTilePositions + 1)[index];
                u32 x;
                u32 y;
                i32 tile_index;
                i32 palette_bank;
                x = (position + 15) << 24;
                position &= y_mask;
                x >>= 21;
                y = (position << 16) >> 21;
                {
                    // The receivers use the current index, while the handles use the advancing cursor.
                    u32 offset = index * sizeof(this->item_tiles[0]);
                    u8 * tile_slot = reinterpret_cast<u8 *>(offset + reinterpret_cast<u32>(panel_base));
                    tile_slot += offsetof(GameMenuSpritePanel, item_tiles);
                    tile_index = GetObjTileIndex(tile_slot, *reinterpret_cast<u32 const *>(handle_field));
                    offset += reinterpret_cast<u32>(panel_base);
                    offset += offsetof(GameMenuSpritePanel, item_palettes);
                    palette_bank = GetObjPaletteBank(reinterpret_cast<u8 *>(offset), *reinterpret_cast<u32 const *>(
                        handle_field + offsetof(GameMenuSpritePanel, item_palettes[0].handle)
                        - offsetof(GameMenuSpritePanel, item_tiles[0].handle)));
                }

                HardwareSpriteOamEntry entry = InitializeMosaicSpriteOam(x, y,
                    tile_index, palette_bank, 1, ST_OAM_SIZE_1, empty);
                AppendMenuIconOam(raw_buffer, &entry);
            }
            handle_field += sizeof(this->item_tiles[0]);
            tile_field += sizeof(this->icons.storage[0]);
            ++index;
        } while (index < *count);
    }

    {
        i32 empty = AreHeaderIconTilesOrPaletteMissing(reinterpret_cast<GameMenuItemIcon const *>(
            panel_base + offsetof(GameMenuSpritePanel, header_icon)));
        if (!empty)
        {
            u32 position = *reinterpret_cast<u32 const *>(&gMenuGridTilePositions[0]);
            u32 x = static_cast<u8>(position + 15) * 8;
            u32 y = static_cast<u8>(position >> 8) * 8;
            i32 tile_index;
            {
                u8 * slot = panel_base + offsetof(GameMenuSpritePanel, header_tiles);
                tile_index = GetObjTileIndex(slot, reinterpret_cast<ObjTileCollectionEntry *>(slot)->handle);
            }
            i32 palette_bank;
            {
                u8 * slot = panel_base + offsetof(GameMenuSpritePanel, header_palette);
                palette_bank = GetObjPaletteBank(slot, reinterpret_cast<GameMenuSpritePaletteSlot *>(slot)->handle);
            }

            HardwareSpriteOamEntry entry = InitializeMosaicSpriteOam(x, y,
                tile_index, palette_bank, 1, ST_OAM_SIZE_1, empty);
            AppendMenuIconOam(raw_buffer, &entry);
        }
    }
}

GameMenuItemIcon * GameMenuSpritePanel::GetCellIcon(u32 index)
{
    return &this->icons[index];
}

GameMenuItemIcon * GameMenuSpritePanel::GetHeaderIcon()
{
    return &this->header_icon;
}

void GameMenuSpritePanel::SetCellIcon(u32 index, u8 const * archive, u16 icon, u32 quantity)
{
    InitializedGameMenuItemIcon source_icon(archive, icon, quantity);
    LoadMenuItemIconFromArchive(&this->icons[index], archive, icon, quantity);
    u32 tile_index = this->item_tiles[index].GetTileIndex();
    // The zero term preserves agbcp's original spill order for the palette and grid position.
    u16 const palette_remainder = (tile_index % 2u) / 2u;
    u32 palette_bank = palette_remainder + this->item_palettes[index].GetIndex();
    MenuGridPosition position = GetSpriteMenuTilePosition((&gMenuGridTilePositions[1])[index]);
    {
        IndexedResourceTileUnit const * source = source_icon.GetTiles();
        HardwareDmaQueue * queue = this->dma_queue;
        QueueHardwareDmaTransfer(queue, source,
            OBJ_VRAM_TILES[tile_index], 4 * TILE_SIZE_4BPP);
    }
    {
        IndexedResourcePaletteBank const * source = source_icon.GetPalette();
        HardwareDmaQueue * queue = this->dma_queue;
        QueueHardwareDmaTransfer(queue, source,
            OBJ_PLTT_BANKS[palette_bank], PLTT_SIZE_4BPP);
    }
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY() + 2] + position.GetX(),
        0x54, 2, 1, 0, 32);
    if (quantity > 1)
        QueueMenuPanelDecimal(this, quantity,
            &BG_VRAM_DATA->screen_rows[30][position.GetY() + 2][position.GetX() + 1],
            0x20, 0, 32);
}


void GameMenuSpritePanel::SetCellIcon(u32 index,
    IndexedResourceTileUnit const * tiles,
    IndexedResourcePaletteBank const * palette, u32 quantity)
{
    SetMenuItemIconData(&this->icons[index], tiles, palette, quantity);
    u32 tile_index = this->item_tiles[index].GetTileIndex();
    u32 palette_bank = this->item_palettes[index].GetIndex();
    MenuGridPosition position = GetSpriteMenuTilePosition((&gMenuGridTilePositions[1])[index]);
    {
        IndexedResourceTileUnit const * source = tiles;
        HardwareDmaQueue * queue = this->dma_queue;
        QueueHardwareDmaTransfer(queue, source,
            OBJ_VRAM_TILES[tile_index], 4 * TILE_SIZE_4BPP);
    }
    {
        IndexedResourcePaletteBank const * source = palette;
        HardwareDmaQueue * queue = this->dma_queue;
        QueueHardwareDmaTransfer(queue, source,
            OBJ_PLTT_BANKS[palette_bank], PLTT_SIZE_4BPP);
    }
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY() + 2] + position.GetX(),
        0x54, 2, 1, 0, 32);
    if (quantity > 1)
        QueueMenuPanelDecimal(this, quantity,
            &BG_VRAM_DATA->screen_rows[30][position.GetY() + 2][position.GetX() + 1],
            0x20, 0, 32);
}




void GameMenuSpritePanel::SetCellQuantity(u32 index, u32 quantity)
{
    SetMenuItemIconQuantity(&this->icons[index], quantity);
    MenuGridPosition position = GetSpriteMenuTilePosition((&gMenuGridTilePositions[1])[index]);
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY() + 2] + position.GetX(),
        0x54, 2, 1, 0, 32);
    if (quantity > 1)
        QueueMenuPanelDecimal(this, quantity,
            &BG_VRAM_DATA->screen_rows[30][position.GetY() + 2][position.GetX() + 1],
            0x20, 0, 32);
}

void GameMenuSpritePanel::ClearCellIcon(u32 index)
{
    ClearMenuItemIcon(&this->icons[index]);
    MenuGridPosition position = GetSpriteMenuTilePosition((&gMenuGridTilePositions[1])[index]);
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY() + 2] + position.GetX(),
        0x54, 2, 1, 0, 32);
}

void GameMenuSpritePanel::SetHeaderIcon(u8 const * archive, u16 icon, u32 quantity)
{
    LoadMenuItemIconFromArchive(&this->header_icon, archive, icon, quantity);
    u32 tile_index = this->header_tiles.GetTileIndex();
    u32 palette_bank = this->header_palette.GetIndex();

    // These zero offsets preserve agbcp's spill order for the two uploads and tile position.
    {
        IndexedResourceTileUnit const * source = this->header_icon.GetTiles();
        HardwareDmaQueue * queue = this->dma_queue;
        QueueHardwareDmaTransfer(queue, source,
            reinterpret_cast<void *>(OBJ_VRAM0 + tile_index * TILE_SIZE_4BPP + (tile_index % 2u) / 2u),
            4 * TILE_SIZE_4BPP);
    }
    {
        IndexedResourcePaletteBank const * source = this->header_icon.GetPalette();
        HardwareDmaQueue * queue = this->dma_queue;
        QueueHardwareDmaTransfer(queue, source,
            reinterpret_cast<void *>(OBJ_PLTT + palette_bank * PLTT_SIZE_4BPP + (palette_bank % 2u) / 2u),
            PLTT_SIZE_4BPP);
    }
    MenuGridPosition position = GetSpriteMenuTilePosition(gMenuGridTilePositions[0]);
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY() + 2]
            + position.GetX() + (quantity % 8u) / 8u,
        0x54, 2, 1, 0, 32);
    if (quantity > 1)
        QueueMenuPanelDecimal(this, quantity,
            &BG_VRAM_DATA->screen_rows[30][position.GetY() + 2][position.GetX() + 1],
            0x20, 0, 32);
}


void GameMenuSpritePanel::SetHeaderIcon(IndexedResourceTileUnit const * tiles,
    IndexedResourcePaletteBank const * palette, u32 quantity)
{
    SetMenuItemIconData(&this->header_icon, tiles, palette, quantity);
    u32 tile_index = this->header_tiles.GetTileIndex();
    u32 palette_bank = this->header_palette.GetIndex();
    {
        IndexedResourceTileUnit const * source = this->header_icon.GetTiles();
        HardwareDmaQueue * queue = this->dma_queue;
        QueueHardwareDmaTransfer(queue, source,
            OBJ_VRAM_TILES[tile_index], 4 * TILE_SIZE_4BPP);
    }
    {
        IndexedResourcePaletteBank const * source = this->header_icon.GetPalette();
        HardwareDmaQueue * queue = this->dma_queue;
        QueueHardwareDmaTransfer(queue, source,
            OBJ_PLTT_BANKS[palette_bank], PLTT_SIZE_4BPP);
    }
    MenuGridPosition position = GetSpriteMenuTilePosition(gMenuGridTilePositions[0]);
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY() + 2] + position.GetX(),
        0x54, 2, 1, 0, 32);
    if (quantity > 1)
        QueueMenuPanelDecimal(this, quantity,
            &BG_VRAM_DATA->screen_rows[30][position.GetY() + 2][position.GetX() + 1],
            0x20, 0, 32);
}


void GameMenuSpritePanel::SetHeaderQuantity(u32 quantity)
{
    SetMenuItemIconQuantity(&this->header_icon, quantity);
    MenuGridPosition position = GetSpriteMenuTilePosition(gMenuGridTilePositions[0]);
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY() + 2] + position.GetX(),
        0x54, 2, 1, 0, 32);
    if (quantity > 1)
        QueueMenuPanelDecimal(this, quantity,
            &BG_VRAM_DATA->screen_rows[30][position.GetY() + 2][position.GetX() + 1],
            0x20, 0, 32);
}

void GameMenuSpritePanel::ClearHeaderIcon()
{
    ClearMenuItemIcon(&this->header_icon);
    MenuGridPosition position = GetSpriteMenuTilePosition(gMenuGridTilePositions[0]);
    QueueMenuPanelTilemapRect(this,
        BG_VRAM_DATA->screen_rows[30][position.GetY() + 2] + position.GetX(),
        0x54, 2, 1, 0, 32);
}



MenuGridPosition GetMenuGridRightCellPosition(GameMenuPanel const *, i32 index)
{
    MenuGridPosition position = (&gMenuGridPositions[1])[index];
    position.x += 120;
    return position;
}

MenuGridPosition GetMenuGridRightHeaderPosition(GameMenuPanel const *)
{
    MenuGridPosition position = gMenuGridPositions[0];
    position.x += 120;
    return position;
}

// Pixel coordinates: header, then cells 1..8 in selection order.
MenuGridPosition const gMenuGridPositions[9] = {
    { 16, 16 },
    { 16, 48 }, { 40, 48 }, { 64, 48 }, { 88, 48 },
    { 16, 80 }, { 40, 80 }, { 64, 80 }, { 88, 80 },
};

// Native text drawers copy one word, then read x/y as separate bytes to
// address a tilemap at y * 64 + x * 2. The aligned type supplies tail padding.
// Tile coordinates use the same header/cell selection order.
MenuGridPosition const gMenuGridTilePositions[9] = {
    { 2, 1 },
    { 2, 5 }, { 5, 5 }, { 8, 5 }, { 11, 5 },
    { 2, 9 }, { 5, 9 }, { 8, 9 }, { 11, 9 },
};
