#ifndef THUMB_REGISTER_SCOPE_H
#define THUMB_REGISTER_SCOPE_H

// agbcp weights register references by loop depth even in single-pass loops.
// The preprocessor adds one scope per step for depths 0 through 11.
#define THUMB_REGISTER_SCOPE(depth, statement) \
    THUMB_SCOPE_EXPAND(THUMB_SCOPE_REPEAT(depth, statement))

#define THUMB_SCOPE_REPEAT(depth, statement) \
    THUMB_SCOPE_JOIN(THUMB_SCOPE_CASE_, THUMB_SCOPE_IS_ZERO(depth))(depth, statement)
#define THUMB_SCOPE_CASE_1(depth, statement) statement
#define THUMB_SCOPE_CASE_0(depth, statement) \
    do { \
        THUMB_SCOPE_DELAY(THUMB_SCOPE_AGAIN)()(THUMB_SCOPE_JOIN(THUMB_SCOPE_PREV_, depth), statement); \
    } while (0)
#define THUMB_SCOPE_AGAIN() THUMB_SCOPE_REPEAT

#define THUMB_SCOPE_JOIN(a, b) THUMB_SCOPE_JOIN_IMPL(a, b)
#define THUMB_SCOPE_JOIN_IMPL(a, b) a##b
#define THUMB_SCOPE_IS_ZERO(depth) THUMB_SCOPE_CHECK(THUMB_SCOPE_JOIN(THUMB_SCOPE_ZERO_, depth))
#define THUMB_SCOPE_ZERO_0 ~, 1
#define THUMB_SCOPE_CHECK(...) THUMB_SCOPE_SECOND(__VA_ARGS__, 0)
#define THUMB_SCOPE_SECOND(first, second, ...) second

// A macro cannot expand itself during the same scan.
#define THUMB_SCOPE_EMPTY()
#define THUMB_SCOPE_DEFER(next) next THUMB_SCOPE_EMPTY()
#define THUMB_SCOPE_DELAY(next) next THUMB_SCOPE_DEFER(THUMB_SCOPE_EMPTY)()

// Rescan the deferred expansion until every nested scope has been emitted.
#define THUMB_SCOPE_EXPAND(...) THUMB_SCOPE_EXPAND_3(THUMB_SCOPE_EXPAND_3(THUMB_SCOPE_EXPAND_3(__VA_ARGS__)))
#define THUMB_SCOPE_EXPAND_3(...) THUMB_SCOPE_EXPAND_2(THUMB_SCOPE_EXPAND_2(THUMB_SCOPE_EXPAND_2(__VA_ARGS__)))
#define THUMB_SCOPE_EXPAND_2(...) THUMB_SCOPE_EXPAND_1(THUMB_SCOPE_EXPAND_1(THUMB_SCOPE_EXPAND_1(__VA_ARGS__)))
#define THUMB_SCOPE_EXPAND_1(...) __VA_ARGS__

#define THUMB_SCOPE_PREV_1 0
#define THUMB_SCOPE_PREV_2 1
#define THUMB_SCOPE_PREV_3 2
#define THUMB_SCOPE_PREV_4 3
#define THUMB_SCOPE_PREV_5 4
#define THUMB_SCOPE_PREV_6 5
#define THUMB_SCOPE_PREV_7 6
#define THUMB_SCOPE_PREV_8 7
#define THUMB_SCOPE_PREV_9 8
#define THUMB_SCOPE_PREV_10 9
#define THUMB_SCOPE_PREV_11 10

#ifdef __cplusplus
// Empty barriers adjust the old optimizer's expression table without emitting instructions.
template <int N>
static inline void KeepThumbStackOrder()
{
    KeepThumbStackOrder<N / 2>();
    KeepThumbStackOrder<N - N / 2>();
}

template <>
inline void KeepThumbStackOrder<1>()
{
    asm("");
}
#endif

#endif
