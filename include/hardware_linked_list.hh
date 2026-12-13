#ifndef HARDWARE_LINKED_LIST_HH
#define HARDWARE_LINKED_LIST_HH

#include "prelude.h"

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
    virtual void Append(HardwareLinkBase * link);
    virtual void Remove(HardwareLinkBase * link);
    virtual void Clear();
    virtual void Splice(HardwareLinkedList * source);
    virtual void Swap(HardwareLinkedList * other);
#endif
};

#ifndef __cplusplus
// The VBlank cleanup routine calls the destructor from C.
void DestroyHardwareLinkedList(struct HardwareLinkedList * list, u32 flags);
#endif

EXTERN_C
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
