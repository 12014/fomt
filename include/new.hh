#ifndef NEW_HH
#define NEW_HH

#include "prelude.h"

// The caller already owns suitably aligned storage. Unlike ordinary placement
// new, this overload lets agbcp construct there without a null check.
enum InPlaceStorage { InPlace };

inline void * operator new(size_t, InPlaceStorage, void * storage)
{
    return storage;
}

// Standard new operators use this independent runtime callback.
extern void (*__new_handler)();

EXTERN_C

// Native adapters to the ordinary C++ allocation/deallocation entries.
void * AllocateCppObjectMemory(u32 size);
void DeallocateCppObjectMemory(void * pointer);

EXTERN_C_END

#endif // NEW_HH
