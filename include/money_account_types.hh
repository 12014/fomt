#ifndef MONEY_ACCOUNT_TYPES_HH
#define MONEY_ACCOUNT_TYPES_HH

#include "prelude.h"

struct MoneyAccountRecord {
    u32 income;
    u32 expense;

    void Clear()
    {
        income = 0;
        expense = 0;
    }

    static void * operator new(size_t, void * storage) throw() { return storage; }
};

// The account keeps the current season's daily records and the four latest seasonal totals.
template <unsigned Capacity>
struct MoneyAccountHistory {
    // The owning initializer sets count; default construction preserves storage.
    MoneyAccountHistory() {}
    MoneyAccountHistory(MoneyAccountHistory const & other) : count(0)
    {
        u32 active = other.count;
        // Subtract a signed displacement to keep the scaled count first in the Thumb add.
        MoneyAccountRecord const * last = other.Begin() - (-static_cast<i32>(active));
        MoneyAccountRecord const * first = other.Begin();
        MoneyAccountRecord * destination = Begin();
        while (first != last) {
            new (destination) MoneyAccountRecord(*first);
            ++first;
            ++destination;
        }
        count = active;
    }

    // End only the active record lifetimes; do not clear or reset storage.
    ~MoneyAccountHistory()
    {
        MoneyAccountRecord * last = End();
        MoneyAccountRecord * first = Begin();
        while (first != last) {
            first->~MoneyAccountRecord();
            ++first;
        }
    }

    u32 count;
    // Clear new records explicitly so inactive slots keep their save bytes.
    MoneyAccountRecord storage[Capacity];

    u32 Size() const { return count; }
    bool Empty() const { return count == 0; }
    MoneyAccountRecord * Begin() { return storage; }
    MoneyAccountRecord const * Begin() const { return storage; }
    MoneyAccountRecord * End() { return &(*this)[count]; }

    void Append(MoneyAccountRecord const & value)
    {
        if (Size() < Capacity) {
            new (End()) MoneyAccountRecord(value);
            ++count;
        }
    }

    void Erase(MoneyAccountRecord * position)
    {
        if (count != 0) {
            MoneyAccountRecord * last = End();
            MoneyAccountRecord * next = position + 1;
            if (next != last) {
                MoneyAccountRecord * source = next;
                MoneyAccountRecord * destination = position;
                for (ptrdiff_t remaining = last - source; remaining > 0; --remaining) {
                    *destination = *source;
                    ++destination;
                    ++source;
                }
            }
            --count;
        }
    }

    inline void Erase(MoneyAccountRecord * first, MoneyAccountRecord * last);

    // The native reset assigns one record, within this history's capacity.
    // Construct newly active slots and end removed lifetimes without clearing
    // inactive storage or reducing this to a raw count assignment.
    inline void Assign(u32 size, MoneyAccountRecord const & value);

    // Index zero selects the newest record. Out-of-range indices select the
    // first slot, exactly as in the original readers (including an empty list).
    MoneyAccountRecord const * GetRecord(u32 index) const
    {
        if (index >= count)
            return Begin();
        return storage + (count - (index + 1));
    }

    // The original maximum readers require a nonempty history. Initialization
    // and the record update routines establish that invariant.
    MoneyAccountRecord const & Last() const
    {
        return (*this)[count - 1];
    }

    MoneyAccountRecord & Last()
    {
        return (*this)[count - 1];
    }

    MoneyAccountRecord & operator[](u32 index)
    {
        return storage[index];
    }

    MoneyAccountRecord const & operator[](u32 index) const
    {
        return storage[index];
    }
};

// Each native maximum is one income/expense pair, copied as an eight-byte value.
// Plain default initialization leaves it for InitializeMoneyAccount to fill.
struct MoneyAccountMaximumRecord {
    u32 income;
    u32 expense;
};

struct MoneyAccount {
    MoneyAccount();
    MoneyAccount(MoneyAccount const & other);
    ~MoneyAccount();

    u32 balance;
    u8 daily_total_exceeded_five_digits : 1;
    u8 balance_exceeded_eight_digits : 1;
    u8 unk_04_2 : 6;
    u8 unk_05[3];
    MoneyAccountHistory<30> daily_history;
    MoneyAccountHistory<4> seasonal_history;
    MoneyAccountMaximumRecord daily_maximum;
    MoneyAccountMaximumRecord seasonal_maximum;

    u32 GetBalance() const { return balance; }
};

EXTERN_C

MoneyAccount * InitializeMoneyAccount(MoneyAccount * account);
void AddMoneyToAccount(MoneyAccount * account, u32 amount);
bool SubtractMoneyFromAccount(MoneyAccount * account, u32 amount);
void StartMoneyAccountDay(MoneyAccount * account);
MoneyAccountRecord const * GetMoneyAccountDailyRecord(MoneyAccount const * account, u32 index);
MoneyAccountRecord const * GetMoneyAccountSeasonalRecord(MoneyAccount const * account, u32 index);
u32 GetMoneyAccountMaximumDailyIncome(MoneyAccount const * account);
u32 GetMoneyAccountMaximumDailyExpense(MoneyAccount const * account);
u32 GetMoneyAccountMaximumSeasonalIncome(MoneyAccount const * account);
u32 GetMoneyAccountMaximumSeasonalExpense(MoneyAccount const * account);

// Save the record maxima and begin the new season with empty daily and seasonal totals.
void StartMoneyAccountSeason(MoneyAccount * account);

EXTERN_C_END

inline MoneyAccount::MoneyAccount() { InitializeMoneyAccount(this); }

#endif // MONEY_ACCOUNT_TYPES_HH
