#ifndef RUCKSACK_HH
#define RUCKSACK_HH

#include "prelude.h"

#include "rucksack_item.hh"
#include <new>

#include "rucksack_types.hh"

template <typename T>
inline Rucksack::Slots<T>::Slots(Slots const & other) : m_size(0)
{
    u32 active = other.m_size;
    // Subtract a signed displacement to keep the original Thumb operand order.
    const_iterator last = other.begin() - (-static_cast<i32>(active));
    iterator destination = begin();
    const_iterator first = other.begin();
    for (iterator current = destination; first != last; ++first, ++current)
        new (current) T(*first);
    m_size = active;
}

#endif // RUCKSACK_HH
