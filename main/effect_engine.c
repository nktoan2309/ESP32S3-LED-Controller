#include "effect_engine.h"
#include "btl_effect_core.h"

static const uint16_t periods[] = {500, 250, 100};
static const uint16_t breathing[] = {4000, 2000, 1000};
static const uint16_t lengths[] = {8, 8, 14, 8, 4, 4, 2, 256, 1};

static void pattern(app_t *a)
{
    a->mask = btl_pattern(a->mode, a->phase, &a->direction);
}

void effect_begin(app_t *a)
{
    a->led_ms = a->breath_ms = a->phase = 0;
    a->cycles = 0;
    pattern(a);
    if (a->state == IDLE)
        a->mask = 0;
}

// Giữ phần dư để deadline sau không bị trôi khi task thức dậy muộn.
static uint32_t steps(uint32_t *rem, uint32_t elapsed, uint32_t period)
{
    uint64_t sum = (uint64_t)*rem + elapsed;
    *rem = sum % period;
    return sum / period;
}

void effect_advance(app_t *a, uint32_t elapsed)
{
    unsigned speed = a->cfg.speed - 1;
    unsigned cycle = lengths[a->mode - 1];
    // Count completed sequences, including complete wraps when the task wakes late.
    uint32_t completed;
    if (a->mode == 9) {
        completed = steps(&a->breath_ms, elapsed, breathing[speed]);
    } else {
        uint32_t n = steps(&a->led_ms, elapsed, periods[speed]);
        uint32_t position = a->phase + n;
        completed = position / cycle;
        a->phase = position % cycle;
        if (n)
            pattern(a);
    }
    a->cycles = (a->cycles + completed) % 100;
}

void effect_speed(app_t *a, unsigned speed)
{
    unsigned old = a->cfg.speed - 1, next = speed - 1;
    a->led_ms = a->led_ms * periods[next] / periods[old];
    a->breath_ms = a->breath_ms * breathing[next] / breathing[old];
    a->cfg.speed = speed;
}

uint16_t effect_light(const app_t *a)
{
    if (a->state == IDLE)
        return 0;
    uint32_t limit = 10u * a->cfg.brightness;
    if (a->mode != 9)
        return limit;
    // Đường cong smoothstep đối xứng. Đỉnh ở đầu chu kỳ, không cần float.
    uint32_t half = breathing[a->cfg.speed - 1] / 2;
    return btl_breath(a->breath_ms, half, limit);
}
