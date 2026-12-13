#ifndef HARDWARE_INTERRUPT_GUARD_HH
#define HARDWARE_INTERRUPT_GUARD_HH

#include "hardware_linked_list.hh"
#include "interrupt.h"

#ifdef __cplusplus
// Restore only the interrupt bits that were enabled on entry. SRAM writes
// and hardware command updates use the same scoped protection.
class InterruptGuard {
public:
    explicit InterruptGuard(u16 mask) : enabled(mask & DisableInterrupts(mask)) {}
    ~InterruptGuard()
    {
        if (enabled)
            EnableInterrupts(enabled);
    }

private:
    u16 enabled;
};

#pragma interface "hardware_interrupt_guard.hh"
struct HardwareInterruptList : HardwareLinkedList {
    virtual ~HardwareInterruptList();
    virtual void Append(HardwareLinkBase * link);
    virtual void Remove(HardwareLinkBase * link);
    virtual void Clear() asm("ClearHardwareInterruptList");
    virtual void Splice(HardwareLinkedList * source);
    virtual void Swap(HardwareLinkedList * other);
};
#else
struct HardwareInterruptList {
    struct HardwareLinkedList list;
};
#endif

EXTERN_C

void ClearHardwareInterruptList(struct HardwareInterruptList * list);

EXTERN_C_END

#endif // HARDWARE_INTERRUPT_GUARD_HH
