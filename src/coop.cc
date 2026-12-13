#include "coop.hh"

#include "utility/popcnt.hh"

#include <stdlib.h> // rand
#include <algorithm>
#include <new>

Coop::Coop()
    : upgrade_level(0), stored_bushel_count(0), unk_001_3(false), unk_001_4(0), has_contest_animal(false), longest_lived_chicken_age(0)
{
}

Vec2 Coop::method_0800C554()
{
    return Vec2(0x78, 0xD8);
}

u32 Coop::GetUpgradeLevel() const
{
    return upgrade_level;
}

u32 Coop::GetStoredBushelCount() const
{
    return stored_bushel_count;
}

u32 Coop::GetCapacity() const
{
    return std::min<u32>(MAX_CAPACITY, 4 + upgrade_level * 4);
}

bool Coop::HasBushelForEnt(u32 ent_idx) const
{
    if (ent_idx < GetCapacity())
        return !!(unk_001_4 & (1 << ent_idx));

    return false;
}

bool Coop::method_0800C5C4() const
{
    return unk_001_3;
}

Chicken const * Coop::GetChicken(u32 ent_idx) const
{
    if (ent_idx < GetCapacity())
        return ent[ent_idx].GetChicken();

    return nullptr;
}

int Coop::GetNextFreeEnt(u32 ent_idx) const
{
    u32 capacity = GetCapacity();

    while (ent_idx < capacity)
    {
        if (ent[ent_idx].IsFree())
            return ent_idx;

        ent_idx++;
    }

    return -1;
}

u32 Coop::CountChickens() const
{
    u32 capacity = GetCapacity();
    u32 result = 0;

    for (u32 idx = 0; idx < capacity; idx++)
    {
        if (ent[idx].GetChicken() != nullptr)
            result++;
    }

    return result;
}

u32 Coop::GetIncubatorCapacity() const
{
    return upgrade_level == 0 ? 1 : 2;
}

bool Coop::IsIncubatorOccupied(u32 incubator_idx) const
{
    if (incubator_idx < GetIncubatorCapacity())
    {
        return incubator[incubator_idx].IsOccupied();
    }

    return false;
}

Coop::Egg const * Coop::GetEgg(u32 ent_idx) const
{
    if (ent_idx < GetCapacity())
    {
        if (static_cast<u16>(egg[ent_idx].location.map) < MAP_NONE)
            return &egg[ent_idx];
    }

    return nullptr;
}

int Coop::GetContestAnimalIndex() const
{
    if (has_contest_animal)
        return contest_animal_index;

    return -1;
}

Vec2 Coop::method_0800C6F0(u32 ent_idx) const
{
    u32 capacity = GetCapacity();

    if (ent_idx >= capacity)
        ent_idx %= capacity;

    u32 x_off = ent_idx * 24;

    return Vec2(136 + x_off, 96);
}

bool Coop::ShouldHatch(u32 incubator_idx) SHOULD_BE(const)
{
    if (incubator_idx < GetIncubatorCapacity())
        return incubator[incubator_idx].ShouldHatch();

    return false;
}

Vec2 Coop::method_0800C748(u32 incubator_idx) const
{
    return Vec2(40, 152 - 32 * incubator_idx);
}

u32 Coop::GetLongestLivedChickenAge() const
{
    return longest_lived_chicken_age;
}

char const * Coop::GetLongestLivedChickenName() const
{
    return longest_lived_chicken_name;
}

void Coop::Upgrade()
{
    if (upgrade_level == 0)
        upgrade_level += 1;
}

void Coop::AddStoredBushels(u32 amount)
{
    stored_bushel_count = std::min<u32>(MAX_STORED_BUSHELS, stored_bushel_count + amount);
}

void Coop::SubtractStoredBushels(u32 amount)
{
    if (stored_bushel_count <= amount)
        stored_bushel_count = 0;
    else
        stored_bushel_count -= amount;
}

void Coop::SetEntBushel(u32 ent_idx)
{
    if (ent_idx < GetCapacity())
    {
        if ((unk_001_4 & (1 << ent_idx)) == 0)
            unk_001_4 |= (1 << ent_idx);
    }
}

void Coop::ClearEntBushel(u32 ent_idx)
{
    if (ent_idx < GetCapacity())
    {
        if ((unk_001_4 & (1 << ent_idx)) != 0)
            unk_001_4 &= ~(1 << ent_idx);
    }
}

void Coop::method_0800C888()
{
    unk_001_3 = true;
}

Chicken * Coop::GetChicken(u32 ent_idx)
{
    if (ent_idx < GetCapacity())
        return ent[ent_idx].GetChicken();

    return nullptr;
}

int Coop::InsertChicken(Chicken const & to_copy)
{
    for (int idx = GetNextFreeEnt(0); idx >= 0; idx = GetNextFreeEnt(idx + 1))
    {
        if (ent[idx].Insert(to_copy))
            return idx;
    }

    return -1;
}

void Coop::Remove(u32 ent_idx)
{
    if (ent_idx < GetCapacity())
    {
        ent[ent_idx].Remove();
    }
}

void Coop::RemoveAndRecordLifespan(u32 ent_idx)
{
    Chicken * chicken = GetChicken(ent_idx);

    if (chicken != nullptr)
    {
        u32 age = chicken->GetAge();

        if (longest_lived_chicken_age < age)
        {
            longest_lived_chicken_age = age;
            longest_lived_chicken_name = chicken->GetName();
        }

        Remove(ent_idx);
    }
}

void Coop::BeginIncubation(u32 incubator_idx)
{
    if (incubator_idx < GetIncubatorCapacity())
    {
        incubator[incubator_idx].BeginIncubation();
    }
}

void Coop::method_0800C9B8(u32 ent_idx)
{
    if (ent_idx < GetCapacity())
    {
        egg[ent_idx].location.map = MAP_NONE;
    }
}

void Coop::DayUpdate()
{
    u32 feed_count = popcnt(unk_001_4);
    unk_001_4 = 0;

    for (u32 capacity = GetCapacity(), i = 0; i < capacity; ++i)
    {
        if (ent[i].IsFree())
            continue;

        Chicken * chicken = ent[i].GetChicken();

        if (chicken == nullptr)
            continue;

        if (has_contest_animal && i == contest_animal_index)
            chicken->SetFed();
        else if (!chicken->HasBeenFed())
        {
            if (chicken->GetGrowthStage() == Chicken::STAGE_0)
                chicken->SetFed();
            else if (feed_count != 0 && chicken->GetLocation().GetMap() == MAP_CHICKEN_COOP)
            {
                --feed_count;
                chicken->SetFed();
            }
        }

        chicken->DayUpdate();

        if (chicken->method_0809BCC0())
        {
            egg[i] = Egg(chicken->GetLocation(), chicken->ConsumeProduct());
        }
    }

    for (u32 capacity = GetIncubatorCapacity(), i = 0; i < capacity; ++i)
    {
        if (incubator[i].IsOccupied())
            incubator[i].DayUpdate();
    }
}

void Coop::SetContestAnimalIndex(u32 ent_idx)
{
    u32 capacity = GetCapacity();

    if (ent_idx >= capacity)
        ent_idx %= capacity;

    if (!ent[ent_idx].IsFree())
    {
        has_contest_animal = true;
        contest_animal_index = ent_idx;
    }
}

void Coop::ClearContestAnimalIndex()
{
    has_contest_animal = false;
}

int Coop::AttemptHatch(u32 incubator_idx)
{
    if (ShouldHatch(incubator_idx))
    {
        incubator[incubator_idx].Remove();

        Vec2 vec;
        vec = method_0800C748(incubator_idx);

        ActorLocation actor_location(Location(MAP_CHICKEN_COOP, vec.x, vec.y), 3);

        Chicken new_chicken(actor_location, 0, 0);
        new_chicken.AddAffection(rand() % 10);

        return InsertChicken(new_chicken);
    }

    return -1;
}

bool Coop::Ent::IsFree() const
{
    return !occupied;
}

Chicken const * Coop::Ent::GetChicken() const
{
    return !occupied ? nullptr : reinterpret_cast<Chicken const *>(&placeholder);
}

Chicken * Coop::Ent::GetChicken()
{
    return !occupied ? nullptr : reinterpret_cast<Chicken *>(&placeholder);
}

bool Coop::Ent::Insert(Chicken const & to_copy)
{
    if (!occupied)
    {
        new (&placeholder) Chicken(to_copy);

        occupied = true;

        return true;
    }

    return false;
}

void Coop::Ent::Remove()
{
    if (occupied)
        occupied = false;
}

bool Coop::Incubator::IsOccupied() const
{
    return occupied;
}

u32 Coop::Incubator::GetDaysLeft() const
{
    return occupied ? days_left : 0;
}

bool Coop::Incubator::ShouldHatch() SHOULD_BE(const)
{
    return occupied && days_left == 0;
}

void Coop::Incubator::BeginIncubation()
{
    occupied = true;
    days_left = 3;
}

void Coop::Incubator::DayUpdate()
{
    if (days_left > 0)
        days_left--;
}

void Coop::Incubator::Remove()
{
    occupied = false;
}
