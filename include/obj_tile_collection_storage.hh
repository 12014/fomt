#ifndef OBJ_TILE_COLLECTION_STORAGE_HH
#define OBJ_TILE_COLLECTION_STORAGE_HH

// Native software size classes (size_shift 0..7), not a hardware maximum.
#define OBJ_TILE_COLLECTION_GROUP_COUNT 8

#include "prelude.h"
#include "obj_tile_pool.hh"
#ifdef __cplusplus
#include "allocation_failure.hh"
#include <stdlib.h>
#endif

struct ObjTileCollectionEntry {
    struct ObjTilePoolOwner owner;
    u32 handle;
#ifdef __cplusplus
    ObjTileCollectionEntry()
    {
        handle = 0;
    }

    ObjTileCollectionEntry & operator=(ObjTileCollectionEntry const & value)
    {
        if (&value != this)
        {
            ReleaseObjTileHandle(this, handle);
            handle = RetainObjTileHandle(this, value.handle);
        }
        return *this;
    }

    ObjTileCollectionEntry(u32 size_shift)
    {
        handle = AllocateObjTileHandle(this, size_shift);
    }

    ObjTileCollectionEntry(ObjTileCollectionEntry const & value)
    {
        handle = RetainObjTileHandle(this, value.handle);
    }

    void Clear()
    {
        ReleaseObjTileHandle(this, handle);
        handle = 0;
    }

    void Reset(u32 size_shift)
    {
        ReleaseObjTileHandle(this, handle);
        handle = AllocateObjTileHandle(this, size_shift);
    }

    bool HasHandle() const { return handle != 0; }

    u32 GetTileIndex() const
    { return GetObjTileIndex(this, handle); }

    ~ObjTileCollectionEntry()
    {
        ReleaseObjTileHandle(this, handle);
    }
#endif
};

struct ObjTileCollectionAllocationPrefix {
    // The original constructors leave this field untouched.
    u8 unk_00[4];
#ifdef __cplusplus
    ObjTileCollectionAllocationPrefix() {}
    ObjTileCollectionAllocationPrefix(ObjTileCollectionAllocationPrefix const &) {}
#endif
};

struct ObjTileCollectionAllocation {
    struct ObjTileCollectionAllocationPrefix prefix;
    struct ObjTileCollectionEntry * end;
#ifdef __cplusplus
    ObjTileCollectionAllocation(ObjTileCollectionAllocationPrefix const & prefix)
        : prefix(prefix), end(0) {}
#endif
};

struct ObjTileCollectionGroup {
    struct ObjTileCollectionEntry * start;
    struct ObjTileCollectionEntry * end;
    struct ObjTileCollectionAllocation allocation;
    struct ObjTileCollectionEntry * cursor;
#ifdef __cplusplus
    ObjTileCollectionGroup()
        : start(0), end(0), allocation(ObjTileCollectionAllocationPrefix()) {}
    void PushBack(ObjTileCollectionEntry const & value);
    void Populate(u8 const & count, u32 group_index);
    // Native initialization reserves before setting cursor; this method does
    // not relocate a cursor that already points into an existing buffer.
    void Reserve(u32 count);

private:
    ObjTileCollectionEntry * CopyEntries(ObjTileCollectionEntry const * first,
        ObjTileCollectionEntry const * last, ObjTileCollectionEntry * result);
    ObjTileCollectionEntry * FillEntries(ObjTileCollectionEntry * first,
        u32 count, ObjTileCollectionEntry const & value);
    void Grow(ObjTileCollectionEntry * old_end, u32 count, ObjTileCollectionEntry const & value);
    static void * AllocateBytes(u32 bytes);
    ObjTileCollectionEntry * Allocate(u32 count);
    ObjTileCollectionEntry * AllocateAndCopy(u32 count,
        ObjTileCollectionEntry * first, ObjTileCollectionEntry * last);
#endif
};

#ifdef __cplusplus
inline void * ObjTileCollectionGroup::AllocateBytes(u32 bytes)
{
    u32 const & bytes_requested = bytes;
    void * result = malloc(bytes_requested);
    void * const & allocation = result;
    if (allocation == nullptr)
        result = RetryMemoryAllocation(bytes_requested);
    return result;
}

inline ObjTileCollectionEntry * ObjTileCollectionGroup::Allocate(u32 count)
{
    return count != 0
        ? static_cast<ObjTileCollectionEntry *>(AllocateBytes(count * sizeof(ObjTileCollectionEntry)))
        : 0;
}

#endif

struct ObjTileCollectionStorage {
    struct ObjTileCollectionGroup groups[OBJ_TILE_COLLECTION_GROUP_COUNT];
#ifdef __cplusplus
    explicit ObjTileCollectionStorage(u8 const * counts);
#endif
};

#endif // OBJ_TILE_COLLECTION_STORAGE_HH
