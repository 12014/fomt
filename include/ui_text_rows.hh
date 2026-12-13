#ifndef UI_TEXT_ROWS_HH
#define UI_TEXT_ROWS_HH

#include "prelude.h"
#include "smart_ptr.hh"
#include "font_draw.hh"
#include "gbaio.h"
#include "gbasvc.h"
#include "hardware_dma.hh"
#include "hardware_linked_list.hh"
#include "obj_palette_pool.hh"
#include "obj_tile_collection.hh"
#include "utility/container_algorithms.hh"
#include <string.h>

struct UiDmaTransferQueue;

// The output base supplies native no-op cursor/page defaults and a byte-valued
// stop query. Concrete output storage below owns its three glyph rows.
// The input adapter below stores a copied key snapshot and a byte-valued gate;
// variable-store implementations still have additional native storage.

// Plain inline storage types precede the explicit virtual interface.
// The dialogue text output owns three rows with seven glyph buffers each.
struct UiTextTileBuffer4x2
{
    // Buffers intentionally start uninitialized, including the inline array.
    UiTextTileBuffer4x2() {}
    u32 unk_00;
    u32 tiles[64];
};

struct UiTextRowEntry
{
    SmartPtr<UiTextTileBuffer4x2> pixels;
    ObjTileCollectionEntry state;
    bool changed;
    UiTextRowEntry() : pixels(new UiTextTileBuffer4x2), changed(false) {}
};

struct UiTextRow
{
    UiTextRowEntry entries[7];
    UiTextRowEntry & Entry(unsigned index) { return entries[index]; }
};

struct UiTextTileDimensions
{
    u16 width;
    u16 height;
    UiTextTileDimensions(u16 first, u16 second) : width(first), height(second) {}

    // The tile routines take the GBA halfword pair as one word.
    u32 Pack() const
    {
        u32 packed;
        memcpy(&packed, this, sizeof(packed));
        return packed;
    }
};

// Only the counted descriptors have been initialized.
struct UiDmaTransferQueue
{
    u32 count;
    DmaTransferDescriptor storage[8];

    UiDmaTransferQueue() : count(0) {}
    bool Empty() const { return count == 0; }
    ~UiDmaTransferQueue()
    {
        typedef __type_traits<DmaTransferDescriptor>::has_trivial_destructor Trait;
        DmaTransferDescriptor * last = storage + count;
        destroy_range_inl(storage, last, Trait());
    }
};

#pragma interface "ui_text_commands.hh"
struct UiTextOutput
{
    virtual ~UiTextOutput() {}
    virtual bool Emit(u32 code) = 0;
    virtual void CarriageReturn() {}
    virtual void LineFeed() {}
    virtual void NextPage() {}
    virtual u8 ShouldStop() { return false; }
};

#pragma interface "ui_text_commands.hh"
struct UiTextInput
{
    virtual ~UiTextInput() {}
    virtual bool Fast() { return false; }
    virtual bool WaitForInput() { return false; }
    virtual bool Resume() { return true; }
};

// A repeating BG tile upload. Alternating mode toggles its nibble mask each
// run; it is not compression. That mode requires at least one 32-byte tile.
#pragma interface "ui_text_commands.hh"
struct UiTextTileCopyCommand : HardwareLinkBase
{
    UiTextTileCopyCommand(u32 const *, u32 *, u32, bool);
    virtual bool Run();
    u32 const * source;
    u32 * destination;
    u16 tile_count : 14;
    u16 nibble_phase : 1;
    u16 alternate_nibbles : 1;
};

#pragma interface "ui_text_commands.hh"
struct UiTextRowOutput : UiTextOutput
{
    UiTextRowOutput(ObjPaletteCollectionEntry *, ObjTileCollection const &);
    virtual bool Emit(u32);
    virtual void CarriageReturn();
    virtual void LineFeed();
    virtual void NextPage();
    // Return the stored byte unchanged; do not normalize it to a C++ bool.
    virtual u8 ShouldStop();
    ObjPaletteCollectionEntry * palette;
    SmartPtr<UiTextRow> rows[3];
    u16 cursor_column;
    u16 cursor_row;
    u8 top_row;
    u8 pause_for_upload;
    u8 upload_pending;
    u8 page_has_text;
};

// The native UI update copies input.pressed into this word-sized snapshot.
// Only its low eight key bits are queried; allow_resume gates resumption.
#pragma interface "ui_text_commands.hh"
struct UiTextInputAdapter : UiTextInput
{
    virtual ~UiTextInputAdapter() {}
    UiTextInputAdapter(u32 const &, u8);
    virtual bool Fast();
    virtual bool WaitForInput();
    virtual bool Resume();
    u32 pressed;
    u8 allow_resume;
};

#pragma interface "ui_text_commands.hh"
struct UiDmaTransferCommand : HardwareLinkBase
{
    inline UiDmaTransferCommand(UiDmaTransferQueue & value);
    UiDmaTransferQueue * queue;
    virtual bool Run();
};

// Upload changed glyph buffers from the three physical rows, then retire
// this queued command. The output storage and its resource handles are borrowed.
static inline UiTextRowEntry & GetUiTextEntry(UiTextRowOutput & object,
    int row, int column)
{
    return object.rows[row]->Entry(column);
}

static inline void UploadUiTextOutput(UiTextRowOutput * object)
{
    for (int row = 0; row <= 2; ++row)
    {
        int column = 0;
        for (; column <= 6; ++column)
        {
            UiTextRowEntry & entry = GetUiTextEntry(*object, row, column);
            if (entry.changed)
            {
                if (entry.state.HasHandle())
                {
                    u32 const * pixels = entry.pixels->tiles;
                    u32 const index = entry.state.GetTileIndex();
                    CpuFastSet(pixels, OBJ_VRAM_TILES[index], 64);
                }
                entry.changed = false;
            }
        }
    }
    if (object->pause_for_upload)
        object->pause_for_upload = 0;
    if (object->upload_pending)
        object->upload_pending = 0;
}

#pragma interface "ui_text_commands.hh"
struct UiTextOutputUploadCommand : HardwareLinkBase
{
    inline UiTextOutputUploadCommand(UiTextRowOutput * const & value);
    virtual bool Run();
    UiTextRowOutput * output;
};

// One-shot window setup: a background screen block, border tile index,
// background palette bank and hand-cursor OBJ palette bank. The upper nine
// bits retain their previous value and still have no established meaning.
#pragma interface "ui_text_commands.hh"
struct UiTextWindowSetupCommand : HardwareLinkBase
{
    UiTextWindowSetupCommand(u32, u32, u32, u32);
    virtual bool Run();
    unsigned screen_block : 5;
    unsigned first_tile : 10;
    unsigned background_palette : 4;
    unsigned cursor_palette : 4;
    unsigned unk_0c_23 : 9;
};

static inline int GetUiTextPhysicalRow(UiTextRowOutput const * object, int row)
{
    int result = row + object->top_row;
    if (result > 2)
        result -= 3;
    return result;
}

static inline bool HasUiTextAdvanceKeys(u8 value)
{
    return value;
}

#endif // UI_TEXT_ROWS_HH
