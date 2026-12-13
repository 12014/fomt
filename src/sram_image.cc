#include "sram_image.hh"
#include "sram_access.hh"
#include "types.h"

#include <string.h>

u8 IsValidSramImage(SramAccess *source)
{
    u8 header[sizeof(gSramImageSignature)];
    u32 flags;
    u32 state;
    u8 result;

    source->Read(header, 0, sizeof(header));
    if (SramAccess::GetStatus() != 0)
        return 0;

    flags = 0;
    source->Read(&flags, offsetof(SramImageHeader, present_slots), sizeof(flags));
    if (SramAccess::GetStatus() != 0)
        return 0;

    state = 0;
    source->Read(&state, offsetof(SramImageHeader, last_slot), sizeof(state));
    if (SramAccess::GetStatus() != 0)
        return 0;

    result = 0;
    if (memcmp(header, gSramImageSignature, sizeof(header)) == 0)
    {
        if ((flags & 3) == flags)
        {
            if (state <= 1)
                result = 1;
        }
    }

    return result;
}

void InitializeSramImageHeader(SramAccess *destination)
{
    u32 zero;

    destination->Write(0, gSramImageSignature, sizeof(gSramImageSignature));
    if (SramAccess::GetStatus() != 0)
        return;

    zero = 0;
    destination->Write(offsetof(SramImageHeader, present_slots), &zero, sizeof(zero));
    if (SramAccess::GetStatus() != 0)
        return;

    destination->Write(offsetof(SramImageHeader, last_slot), &zero, sizeof(zero));
}

u32 GetSramSaveSlotMask(SramAccess *source)
{
    u32 value;

    if (!IsValidSramImage(source))
        return 0;

    value = 0;
    source->Read(&value, offsetof(SramImageHeader, present_slots), sizeof(value));
    if (SramAccess::GetStatus() != 0)
        return 0;

    return value;
}

u32 GetSramSaveSlotOffset(SramAccess const *unused, u32 index)
{
    u32 multiplier = SRAM_SAVE_SLOT_BYTES;
    return index * multiplier + sizeof(SramImageHeader);
}

void MarkSramSaveSlotPresent(SramAccess *source, u32 index)
{
    u32 value = 0;

    source->Read(&value, offsetof(SramImageHeader, present_slots), sizeof(value));
    if (SramAccess::GetStatus() == 0)
    {
        value |= 1 << index;
        source->Write(offsetof(SramImageHeader, present_slots), &value, sizeof(value));
    }
}

void ClearSramSaveSlotPresent(SramAccess *source, u32 index)
{
    u32 value = 0;

    source->Read(&value, offsetof(SramImageHeader, present_slots), sizeof(value));
    if (SramAccess::GetStatus() == 0)
    {
        value &= ~(1 << index);
        source->Write(offsetof(SramImageHeader, present_slots), &value, sizeof(value));
    }
}

void SetLastUsedSramSaveSlot(SramAccess *destination, u32 value)
{
    destination->Write(offsetof(SramImageHeader, last_slot), &value, sizeof(value));
}

u32 GetLastUsedSramSaveSlot(SramAccess *source)
{
    u32 value;

    if (!IsValidSramImage(source))
        return 0;

    value = 0;
    source->Read(&value, offsetof(SramImageHeader, last_slot), sizeof(value));
    if (SramAccess::GetStatus() != 0)
        return 0;

    return value;
}

// The persisted signature and its physically adjacent runtime strings are
// region-owned text.  Keeping the include here preserves their exact ROM
// order after the SRAM routines above.
#include FOMT_TEXT_INCLUDE(sram_image.cc)
