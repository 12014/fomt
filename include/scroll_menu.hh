#ifndef SCROLL_MENU_HH
#define SCROLL_MENU_HH

#include "prelude.h"
#include "hardware_context.hh"
#include "resource_handle.hh"
#include "smart_ptr.hh"
#include "scroll_state.hh"
#include "new_game_ui.hh"

struct ScrollMenu;
struct GameStateSaveImage;

// Both row formats are selected by their vertical position while scrolling.
struct ScrollMenuSpriteRow
{
    i16 y;
    i32 x;
    u8 const * tiles;
    u16 const * palette;
};

struct ScrollMenuTransferRow
{
    i16 y;
    void const * source;
    void * destination;
    u32 size;
};

struct ScrollMenuRowAllocator
{
    ScrollMenuRowAllocator() {}
    ScrollMenuRowAllocator(ScrollMenuRowAllocator const &) {}
};

template <class Row>
struct ScrollMenuRowAllocation
{
    ScrollMenuRowAllocator allocator;
    Row * end;

    ScrollMenuRowAllocation(ScrollMenuRowAllocator const & value)
        : allocator(value), end(nullptr) {}
};

template <class Row>
struct ScrollMenuRows
{
    inline void PushBack(Row const & value);

private:
    static inline Row * FillRows(Row * first, u32 count, Row const & value);
    inline void Grow(Row * old_end, u32 count, Row const & value);

public:
    ScrollMenuRows(ScrollMenuRowAllocator const & allocator = ScrollMenuRowAllocator())
        : first(nullptr), last(nullptr), allocation(allocator) {}

    ~ScrollMenuRows()
    {
        destroy_ptrs(first, last);
        if (first != nullptr)
            free(first);
    }

    Row * first;
    Row * last;
    ScrollMenuRowAllocation<Row> allocation;
};

typedef ScrollMenuRows<ScrollMenuSpriteRow> ScrollMenuSpriteRows;
typedef ScrollMenuRows<ScrollMenuTransferRow> ScrollMenuTransferRows;

#pragma interface "scroll_menu.hh"
struct ScrollMenuPage
{
    ScrollMenuPage(ScrollMenu * menu, GameStateSaveImage const * save, u32 rows, char const * title);
    virtual ~ScrollMenuPage();
    virtual u32 Draw();

    void SetPosition(i16 position);
    i16 GetMaximumScrollPosition() const;
    ScrollState * GetScrollState() const;
    ScrollMenu * GetMenu() const;

    ScrollMenu * menu;
    SmartPtr<ScrollState> scroll;
    NewGameTextTileBuffer<22> title;
    GameStateSaveImage const * save_image;
    i16 scroll_position;
    ScrollMenuSpriteRows sprites;
    ScrollMenuTransferRows transfers;
};

// Each menu owns its current page and deletes it through the page interface.
typedef SmartPtr<ScrollMenuPage> ScrollMenuPageOwner;

struct ScrollMenuSprite
{
    inline ScrollMenuSprite(IndexedResourceProvider * provider, u32 index, i16 x, i16 y);

    i16 x;
    i16 y;
    IndexedResourceHandle handle;
    IndexedResourceSpriteParameters parameters;
    u8 visible;
};

#pragma interface "scroll_menu.hh"
struct ScrollMenu : HardwareContext
{
    ScrollMenu(u8 allow_select_exit);
    // RunScrollMenu dispatches left/right as 0/1 through virtual slot 0x0C.
    virtual void ChangePage(i32 direction) = 0;

    ScrollMenuPageOwner page;
    IndexedResourceArchive archive;
    ScrollMenuSprite scroll_up;
    ScrollMenuSprite scroll_down;
    ScrollMenuSprite next_page;
    ScrollMenuSprite previous_page;
    u8 allow_select_exit;
};

EXTERN_C

void UpdateScrollMenu(ScrollMenu * menu);
void RunScrollMenu(ScrollMenu * menu);
void ClearScrollMenuPage(ScrollMenu * menu);
void SetScrollMenuPage(ScrollMenu * menu, ScrollMenuPageOwner page);
void SetScrollMenuPosition(ScrollMenu * context, i32 scroll_position);
i32 GetScrollMenuPosition(ScrollMenu const * context);

EXTERN_C_END

extern u16 const gScrollMenuDigitGlyphs[];

#endif // SCROLL_MENU_HH
