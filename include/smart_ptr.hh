#ifndef SMART_PTR_HH
#define SMART_PTR_HH

#include "prelude.h"

// Copies transfer ownership, as in C++98 auto_ptr.
template <typename T>
struct SmartPtr
{
private:
    // A returned temporary cannot bind to SmartPtr &. Cache the pointer
    // while keeping the original slot available to clear on transfer.
    struct Transfer
    {
        T *& source;
        T * value;

        Transfer(T *& slot, T * ptr) : source(slot), value(ptr) {}

        T * Move() const
        {
            T * result = value;
            source = nullptr;
            return result;
        }
    };

public:
    typedef T element_type;

    explicit SmartPtr(T * ptr = nullptr)
        : inner(ptr)
    {
    }

    SmartPtr & operator=(T * ptr)
    {
        T * previous = inner;
        if (ptr != previous)
            delete previous;
        inner = ptr;
        return *this;
    }

    ~SmartPtr() { delete inner; }

    T & operator*() const { return *inner; }

    T * operator->() const { return inner; }

    T * Get() const { return inner; }

    T * Move()
    {
        T * tmp = inner;
        inner = nullptr;
        return tmp;
    }

    SmartPtr(SmartPtr & other) : inner(other.Move()) {}

    SmartPtr(Transfer other) : inner(other.Move()) {}

    operator Transfer() { return Transfer(inner, inner); }

    SmartPtr & operator=(SmartPtr & other)
    {
        return operator=(other.Move());
    }

    SmartPtr & operator=(Transfer other)
    {
        return operator=(other.Move());
    }

private:
    /* +00 */ T * inner;
};

#endif // SMART_PTR_HH
