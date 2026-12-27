#pragma once
#include "outputs.h"
// Pure state machine, inlined in the IRAM handler and exercised on the host.
#define INLINE static inline __attribute__((always_inline))
#define COUNTER_MASK ((1ULL << 54) - 1)
enum { SLOT = 1000, BLANK = 5, ON_TIME = SLOT - BLANK, GUARD = 32 };
typedef enum { INIT, SHOW_LEFT, BLANK_TO_RIGHT, SHOW_RIGHT, BLANK_TO_LEFT, FAULT_SAFE } phase_t;
typedef struct {
    uint64_t due; // next ideal comparison in the 54-bit domain
    phase_t phase;
    unsigned side; // side of pending shift-register word
    unsigned missed, slots, pairs;
} scan_t;

INLINE uint64_t advance_us(uint64_t base, uint32_t interval)
{
    return (base + interval) & COUNTER_MASK;
}
INLINE uint64_t age_us(uint64_t now, uint64_t then)
{
    return (now - then) & COUNTER_MASK;
}
INLINE bool is_blank(phase_t p)
{
    return p == BLANK_TO_LEFT || p == BLANK_TO_RIGHT;
}
INLINE uint32_t select_bit(unsigned side, bool visible)
{
    return visible ? 1u << (side ? PIN_RIGHT : PIN_LEFT) : 0;
}
// Bounded recovery. Jump over whole slots, retaining phase for ordinary delays.
// For stalls longer than 2^32 us resynchronize in a single operation.
INLINE void skip_slot(scan_t *s, uint64_t late)
{
    // Keep the multiplication representable in 32 bits in the IRAM fast path.
    if (late > UINT32_MAX - SLOT) {
        ++s->missed;
        s->due = advance_us(s->due + late, SLOT);
        s->phase = FAULT_SAFE;
        return;
    }
    uint32_t skip = 1 + (uint32_t)late / SLOT;
    s->missed += skip;
    s->due = advance_us(s->due, skip * SLOT);
    s->phase = FAULT_SAFE;
}
INLINE bool wrap_bridge(uint64_t at, uint64_t now)
{
    return at < now && age_us(at, now) < (1ULL << 53);
}
// Both selects must be HIGH before this function is called.
INLINE bool blank_edge(scan_t *s, bool ready, uint64_t late)
{
    if (!ready || late >= SLOT - GUARD) {
        skip_slot(s, late + GUARD);
        return false;
    }
    s->phase = s->side ? BLANK_TO_RIGHT : BLANK_TO_LEFT;
    s->due = advance_us(s->due, BLANK);
    return true;
}
// A successful latch consumes the word even if a stall prevents showing it.
INLINE uint32_t show_edge(scan_t *s, bool visible, uint64_t late)
{
    if (late >= ON_TIME - GUARD) {
        s->due = (s->due - BLANK) & COUNTER_MASK;
        skip_slot(s, late + BLANK + GUARD);
        s->side = 0;
        return 0;
    }
    uint32_t pin = select_bit(s->side, visible);
    s->phase = s->side ? SHOW_RIGHT : SHOW_LEFT;
    ++s->slots;
    s->pairs += s->side;
    s->side ^= 1;
    s->due = advance_us(s->due, ON_TIME);
    return pin;
}
typedef struct {
    frame_t frozen;
} pair_buffer_t;
INLINE frame_t pair_word(pair_buffer_t *b, frame_t pending, unsigned side)
{
    if (!side)
        b->frozen = pending;
    return b->frozen;
}
