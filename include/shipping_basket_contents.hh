#ifndef SHIPPING_BASKET_CONTENTS_HH
#define SHIPPING_BASKET_CONTENTS_HH

#include "actor.hh"
#include <placement_new.h>

struct ShippingBasketContents
{
    ShippingBasketContents();
    ShippingBasketContents(ShippingBasketContents const & other) : count(0)
    {
        u32 const active_count = other.count;
        u8 const * source = other.product_ids;
        u8 const * last = source + active_count;
        u8 const * first = source;
        u8 * destination = product_ids;
        for (; first != last; ++first, ++destination)
            new (destination) u8(*first);
        count = active_count;
        location = other.location;
    }
    ~ShippingBasketContents()
    {
        u8 * last = product_ids + count;
        u8 * first = product_ids;
        while (first != last) {
            first->~u8();
            ++first;
        }
    }

    u32 GetSize() const;
    u8 * Begin();
    u8 * End();
    Location GetLocation() const;
    void PushBack(u32 product_id);
    void SetLocation(Location const & value);
    void Clear();

    // Only the first count slots contain live product IDs. The constructor
    // leaves inactive slots and the save-image padding untouched.
    /* +00 */ u32 count;
    /* +04 */ u8 product_ids[30];
    /* +24 */ Location location ALIGN(4);
};


#endif // SHIPPING_BASKET_CONTENTS_HH
