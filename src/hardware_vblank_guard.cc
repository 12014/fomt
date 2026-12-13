#include "hardware_vblank_binding.hh"
#include "gbaio.h"

void ClearVBlankGuardedCommandList(HardwareLinkedList * list)
{
    InterruptGuard guard(INTR_FLAG_VBLANK);
    list->HardwareLinkedList::Clear();
}
