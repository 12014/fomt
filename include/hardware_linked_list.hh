#ifndef HARDWARE_LINKED_LIST_HH
#define HARDWARE_LINKED_LIST_HH

#include "prelude.h"

struct HardwareLinkedList;
struct HardwareLinkBase;

// Layout of the hardware command list virtual table in the native ABI.
struct HardwareLinkedListVTable {
    void const * metadata[2];
    u8 (*run)(struct HardwareLinkedList *);
    void (*destroy)(struct HardwareLinkedList *, u32);
    void (*append)(struct HardwareLinkedList *, struct HardwareLinkBase *);
    void (*remove)(struct HardwareLinkedList *, struct HardwareLinkBase *);
    void (*clear)(struct HardwareLinkedList *);
    void (*splice)(struct HardwareLinkedList *, struct HardwareLinkedList *);
    void (*swap)(struct HardwareLinkedList *, struct HardwareLinkedList *);
};

#ifdef __cplusplus
// The class owner emits the tables and the implicit HardwareLink destructor.
#pragma interface "hardware_linked_list_lifetimes.hh"
#endif

struct HardwareLinkBase {
    struct HardwareLinkBase ** previous_slot;
    struct HardwareLinkBase * next;
#ifdef __cplusplus
    HardwareLinkBase();
    u32 IsLinked() const;
    // The native list consumes the boolean result from the low byte.
    virtual bool Run() = 0;
    virtual ~HardwareLinkBase();
#else
    void ** vtable;
#endif
};

struct HardwareLink
#ifdef __cplusplus
    : HardwareLinkBase
#endif
{
#ifndef __cplusplus
    struct HardwareLinkBase ** previous_slot;
    struct HardwareLinkBase * next;
    void ** vtable;
#else
    virtual bool Run();
#endif
};

struct HardwareLinkedList
#ifdef __cplusplus
    : HardwareLinkBase
#endif
{
#ifndef __cplusplus
    struct HardwareLinkBase ** previous_slot;
    struct HardwareLinkBase * next;
    struct HardwareLinkedListVTable const * vtable;
#endif
    struct HardwareLinkBase * first;
    struct HardwareLink sentinel;
#ifdef __cplusplus
    HardwareLinkedList();
    virtual bool Run();
    virtual ~HardwareLinkedList() asm("DestroyHardwareLinkedList");
    virtual void Append(HardwareLinkBase * link) asm("AppendHardwareLink");
    virtual void Remove(HardwareLinkBase * link);
    virtual void Clear() asm("ClearHardwareLinkedList");
    virtual void Splice(HardwareLinkedList * source);
    virtual void Swap(HardwareLinkedList * other);
#endif
};

EXTERN_C

typedef void (*HardwareLinkVirtualFunction)(void);

// Direct entry points for C code and explicit nonvirtual calls.
void DestroyHardwareLinkedList(struct HardwareLinkedList * list, u32 flags);
#ifndef __cplusplus
#endif
void AppendHardwareLink(struct HardwareLinkedList * list, struct HardwareLinkBase * link);
void ClearHardwareLinkedList(struct HardwareLinkedList * list);
u32 IsHardwareLinkedListEmpty(struct HardwareLinkedList * list);

EXTERN_C_END

#ifdef __cplusplus
#pragma interface "hardware_linked_list.hh"
inline HardwareLinkBase::HardwareLinkBase()
    : previous_slot(0), next(0)
{
}

inline u32 HardwareLinkBase::IsLinked() const
{
    u32 value = (u32)previous_slot;
    return ((0 - value) | value) >> 31;
}

inline HardwareLinkedList::HardwareLinkedList()
    : HardwareLinkBase(), first(&sentinel), sentinel()
{
    sentinel.previous_slot = &first;
    sentinel.next = &sentinel;
}
#endif


#ifdef __cplusplus
#include "hardware_linked_list_lifetimes.hh"

// The build preprocesses headers into one stream. Restore ordinary linkage
// inference for subsequent classes instead of exporting their inline bodies.
#endif

#endif // HARDWARE_LINKED_LIST_HH
