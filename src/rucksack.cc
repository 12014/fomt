#include "rucksack.hh"
#include "thumb_register_scope.h"
#include <memory>

template <typename T>
Rucksack::Slots<T>::Slots(u32 size, T const & value)
    : m_size(0)
{
    std::uninitialized_fill_n(begin(), size, value);
    m_size = size;
}

Rucksack::Rucksack()
    : items(2, RucksackItem()), tools(2, ToolStack())
{
}

u32 Rucksack::GetUpgradeLevel() const
{
    u32 size = items.size();

    if (size < 2)
        return LEVEL_0;

    if (size < 4)
        return LEVEL_0;

    if (size < 8)
        return LEVEL_1;

    return LEVEL_2;
}

u32 Rucksack::GetSize() const
{
    return items.size();
}

RucksackItem const & Rucksack::GetItemAt(u32 idx) const
{
    return items[idx];
}

bool Rucksack::HasNoItems() const
{
    RucksackItem const * begin = items.begin();
    RucksackItem const * end = items.end();

    for (RucksackItem const * it = begin; it != end; ++it)
    {
        if (!it->IsEmpty())
            return false;
    }

    return true;
}

u32 Rucksack::GetFirstFreeItemSlot() const
{
    u32 idx = 0;

    RucksackItem const * begin = items.begin();
    RucksackItem const * end = items.end();

    for (RucksackItem const * it = begin; it != end; ++it, ++idx)
    {
        if (it->IsEmpty())
            return idx;
    }

    return static_cast<u32>(-1);
}

u32 Rucksack::GetLastFreeItemSlot() const
{
    typedef Slots<RucksackItem>::const_reverse_iterator It;

    u32 idx = items.size() - 1;

    It end = items.rend();
    It it = items.rbegin();

    for (; it != end; ++it, --idx)
    {
        if (it->IsEmpty())
            return idx;
    }

    return static_cast<u32>(-1);
}

u32 Rucksack::GetFirstSlotWithFood(u32 food_id) const
{
    int idx = 0;

    RucksackItem const * begin = items.begin();
    RucksackItem const * end = items.end();

    for (RucksackItem const * it = begin; it != end; ++it, ++idx)
    {
        if (!it->IsEmpty() && it->GetKind() == RucksackItem::KIND_FOOD && it->GetFood().GetId() == food_id)
            return idx;
    }

    return static_cast<u32>(-1);
}

u32 Rucksack::GetFirstSlotWithArticle(u32 article_id) const
{
    u32 idx = 0;

    RucksackItem const * begin = items.begin();
    RucksackItem const * end = items.end();

    for (RucksackItem const * it = begin; it != end; ++it, ++idx)
    {
        if (!it->IsEmpty() && it->GetKind() == RucksackItem::KIND_ARTICLE && it->GetArticle().GetId() == article_id)
            return idx;
    }

    return static_cast<u32>(-1);
}

u32 Rucksack::GetEmptyItemSlotCount() const
{
    u32 count = 0;

    RucksackItem const * begin = items.begin();
    RucksackItem const * end = items.end();

    for (RucksackItem const * it = begin; it != end; ++it)
    {
        if (it->IsEmpty())
            count++;
    }

    return count;
}

u32 Rucksack::GetAmountOfFood(u32 food_id) const
{
    u32 count = 0;

    RucksackItem const * begin = items.begin();
    RucksackItem const * end = items.end();

    for (RucksackItem const * it = begin; it != end; ++it)
    {
        if (!it->IsEmpty() && it->GetKind() == RucksackItem::KIND_FOOD && it->GetFood().GetId() == food_id)
            count++;
    }

    return count;
}

u32 Rucksack::GetAmountOfArticles(u32 article_id) const
{
    u32 count = 0;

    RucksackItem const * begin = items.begin();
    RucksackItem const * end = items.end();

    for (RucksackItem const * it = begin; it != end; ++it)
    {
        if (!it->IsEmpty() && it->GetKind() == RucksackItem::KIND_ARTICLE && it->GetArticle().GetId() == article_id)
            count++;
    }

    return count;
}

ToolStack const & Rucksack::GetToolAt(u32 idx) const
{
    return tools[idx];
}

bool Rucksack::HasNoTools() const
{
    ToolStack const * begin = tools.begin();
    ToolStack const * end = tools.end();

    for (ToolStack const * it = begin; it != end; ++it)
    {
        if (!it->IsEmpty())
            return false;
    }

    return true;
}

u32 Rucksack::GetFirstFreeToolSlot() const
{
    u32 idx = 0;

    ToolStack const * begin = tools.begin();
    ToolStack const * end = tools.end();

    for (ToolStack const * it = begin; it != end; ++it, ++idx)
    {
        if (it->IsEmpty())
            return idx;
    }

    return static_cast<u32>(-1);
}

u32 Rucksack::GetLastFreeToolSlot() const
{
    typedef Slots<ToolStack>::const_reverse_iterator It;

    int idx = tools.size() - 1;

    It end = tools.rend();
    It it = tools.rbegin();

    for (; it != end; ++it, --idx)
    {
        if (it->IsEmpty())
            return idx;
    }

    return static_cast<u32>(-1);
}

u32 Rucksack::GetFirstSlotWithTool(u32 tool_id) const
{
    u32 idx = 0;

    ToolStack const * begin = tools.begin();
    ToolStack const * end = tools.end();

    for (ToolStack const * it = begin; it != end; ++it, ++idx)
    {
        if (!it->IsEmpty() && it->GetTool().GetId() == tool_id)
            return idx;
    }

    return static_cast<u32>(-1);
}

u32 Rucksack::GetAvailableSpaceForTool(u32 tool_id) const
{
    u32 available = 0;

    ToolStack const * begin = tools.begin();
    ToolStack const * end = tools.end();

    for (ToolStack const * it = begin; it != end; ++it)
    {
        if (it->IsEmpty())
        {
            available += ToolStack::MAX_AMOUNT;
        }
        else if (it->GetTool().GetId() == tool_id)
        {
            available += ToolStack::MAX_AMOUNT - it->GetAmount();
        }
    }

    return available;
}

u32 Rucksack::GetAmountOfTool(u32 tool_id) const
{
    u32 count = 0;

    ToolStack const * begin = tools.begin();
    ToolStack const * end = tools.end();

    for (ToolStack const * it = begin; it != end; ++it)
    {
        if (!it->IsEmpty() && it->GetTool().GetId() == tool_id)
        {
            count += it->GetAmount();
        }
    }

    return count;
}

template <typename T>
static inline void CopySlots(T * current, T * last, T * destination)
{
    for (; current != last; ++current, ++destination)
    {
        if (destination)
            *destination = *current;
    }
}

template <typename T>
static inline void FillSlots(T * current, u32 count, T const * value)
{
    for (; count != 0; --count, ++current)
        *current = *value;
}

template <typename T>
static inline void FillSlotRange(T * current, T * last, T const * value)
{
    for (; current != last; ++current)
        *current = *value;
}

template <>
inline void Rucksack::Slots<RucksackItem>::ResizeForUpgrade(u32 desired, RucksackItem const & empty_item)
{
    RucksackItem const * value = &empty_item;
    if (desired < m_size)
    {
        RucksackItem * const first = begin() + desired;
        RucksackItem * const last = end();
        // No slots follow this tail. The byte test preserves the original range erase.
        u32 has_surviving_slots = 0;
        RucksackItem * end = last;
        RucksackItem * current = first;
        if (*reinterpret_cast<u8 *>(&has_surviving_slots))
        {
            do
            {
                *current++ = *end++;
            } while (current != first);
        }
        for (; current != end; ++current)
            current->~RucksackItem();
        current = first;
        end = last;
        // Preserve the active slot count's register allocation after the traversal.
        THUMB_REGISTER_SCOPE(2, m_size -= end - current);
    }
    else
    {
        u32 count = desired - m_size;
        RucksackItem * const position = end();
        if (count != 0 && max_size() - m_size >= count)
        {
            u32 const remaining = m_size - (position - begin());
            RucksackItem * last = position;
            if (remaining > count)
            {
                RucksackItem * const tail = last - count;
                CopySlots(tail, last, last);
                // Keep the active count live in the original register through the backward copy.
                THUMB_REGISTER_SCOPE(4, m_size += count);
                RucksackItem * source = tail;
                for (i32 slots_to_shift = source - position; slots_to_shift > 0; --slots_to_shift)
                    *--last = *--source;
                FillSlots(position, count, value);
            }
            else
            {
                count -= remaining;
                {
                    u32 uninitialized_count = count;
                    RucksackItem * slot = last;
                    for (; uninitialized_count != 0; --uninitialized_count, ++slot)
                    {
                        if (slot)
                            *slot = *value;
                    }
                }
                m_size += count;
                CopySlots(position, last, last + count);
                m_size += remaining;
                FillSlotRange(position, last, value);
            }
        }
    }
}

template <>
inline void Rucksack::Slots<ToolStack>::ResizeForUpgrade(u32 desired, ToolStack const & empty_tool)
{
    ToolStack const * value = &empty_tool;
    if (desired < m_size)
    {
        ToolStack * const first = begin() + desired;
        ToolStack * const last = end();
        // The byte test preserves the original empty tail move.
        u32 has_surviving_slots = 0;
        ToolStack * end = last;
        ToolStack * current = first;
        if (*reinterpret_cast<u8 *>(&has_surviving_slots))
        {
            do
            {
                *current++ = *end++;
            } while (current != first);
        }
        for (; current != end; ++current)
            current->~ToolStack();
        current = first;
        end = last;
        m_size -= end - current;
    }
    else
    {
        u32 count = desired - m_size;
        ToolStack * const position = end();
        if (count != 0 && max_size() - m_size >= count)
        {
            u32 const remaining = m_size - (position - begin());
            ToolStack * last = position;
            if (remaining > count)
            {
                ToolStack * const tail = last - count;
                CopySlots(tail, last, last);
                m_size += count;
                ToolStack * source = tail;
                for (i32 slots_to_shift = source - position; slots_to_shift > 0; --slots_to_shift)
                    *--last = *--source;
                FillSlots(position, count, value);
            }
            else
            {
                count -= remaining;
                u32 uninitialized_count = count;
                ToolStack * destination = last;
                for (; uninitialized_count != 0; --uninitialized_count, ++destination)
                {
                    if (destination)
                        *destination = *value;
                }
                m_size += count;
                CopySlots(position, last, last + count);
                m_size += remaining;
                FillSlotRange(position, last, value);
            }
        }
    }
}

void Rucksack::Upgrade()
{
    u32 const level = GetUpgradeLevel();
    if (level > LEVEL_1)
        return;

    u32 const new_size = 2 << (level + 1);
    u32 slot;
    // The two empty slot values are constructed in the same stack storage.
    // Keep the zero-offset address calculation for the shared stack slot.
    u32 const tool_count = static_cast<u16>(tools.size());
    ToolStack * empty_tool = reinterpret_cast<ToolStack *>(reinterpret_cast<u8 *>(&slot)
        + (tool_count >> 16));
    empty_tool = reinterpret_cast<ToolStack *>(&slot);
    new (&slot) RucksackItem;
    // Preserve the shared slot's register across the item resize.
    RucksackItem const * const empty_item = reinterpret_cast<RucksackItem const *>(&slot);
    do {
        items.ResizeForUpgrade(new_size, *empty_item);
    } while (0);
    new (&slot) ToolStack;
    tools.ResizeForUpgrade(new_size, *empty_tool);
}



RucksackItem & Rucksack::GetItemAt(u32 idx)
{
    return items[idx];
}

RucksackItem Rucksack::ExtractItemAt(u32 idx)
{
    if (!items[idx].IsEmpty())
    {
        RucksackItem result(items[idx]);
        items[idx] = RucksackItem();
        return result;
    }

    return RucksackItem();
}

RucksackItem Rucksack::CycleItemBack(RucksackItem item)
{
    return items.push_back(item);
}

RucksackItem Rucksack::CycleItemFront(RucksackItem item)
{
    return items.push_front(item);
}

u32 Rucksack::AddAmountOfFood(u32 food_id, u32 amount)
{
    typedef Slots<RucksackItem>::iterator It;

    if ((int)food_id >= ITEM_FOOD_NONE)
        return amount;

    It begin = items.begin();
    It end = items.end();

    for (It it = begin; amount > 0 && it != end; ++it)
    {
        if (it->IsEmpty())
        {
            *it = RucksackItem(Food(food_id));
            amount--;
        }
    }

    return amount;
}

u32 Rucksack::AddAmountOfArticle(u32 article_id, u32 amount)
{
    typedef Slots<RucksackItem>::iterator It;

    if ((int)article_id >= ITEM_ARTICLE_NONE)
        return amount;

    It begin = items.begin();
    It end = items.end();

    for (It it = begin; amount > 0 && it != end; ++it)
    {
        if (it->IsEmpty())
        {
            *it = RucksackItem(Article(article_id));
            amount--;
        }
    }

    return amount;
}

ToolStack & Rucksack::GetToolAt(u32 idx)
{
    return tools[idx];
}

ToolStack Rucksack::ExtractToolAt(u32 idx)
{
    if (!tools[idx].IsEmpty())
    {
        ToolStack result(tools[idx]);
        tools[idx] = ToolStack();
        return result;
    }

    return ToolStack();
}

ToolStack Rucksack::CycleToolBack(ToolStack tool_stack)
{
    return tools.push_back(tool_stack);
}

ToolStack Rucksack::CycleToolFront(ToolStack tool_stack)
{
    return tools.push_front(tool_stack);
}

u32 Rucksack::AddAmountOfTool(u32 tool_id, u32 amount)
{
    typedef Slots<ToolStack>::iterator It;

    if ((int)tool_id >= ITEM_TOOL_NONE)
        return amount;

    It begin = tools.begin();
    It end = tools.end();

    for (ToolStack * it = begin; amount > 0 && it != end; ++it)
    {
        if (it->IsEmpty())
        {
            u32 added = std::min<u32>(amount, ToolStack::MAX_AMOUNT);
            *it = ToolStack(Tool(tool_id), added);
            amount -= added;
        }
        else if (it->GetTool().GetId() == tool_id)
        {
            u32 added = std::min<u32>(amount, ToolStack::MAX_AMOUNT - it->GetAmount());
            it->AddAmount(added);
            amount -= added;
        }
    }

    return amount;
}
