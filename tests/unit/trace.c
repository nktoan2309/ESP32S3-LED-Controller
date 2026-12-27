// The same program runs against frozen and working sources. Print fields, never padding.
#include "button.h"
#include "app_fsm.h"
#include "effect_engine.h"
#include "uart_cmd.h"
#include <stdio.h>

int main(void)
{
    buttons_t keys = {0};
    edge_t raw[KEY_COUNT] = {0};
    command_t out[KEY_COUNT];
    uint32_t t = UINT32_MAX - 200;
    const unsigned widths[] = {1, 29, 30, 31, 1999, 2000, 2001, 5000};
    for (unsigned mask = 1; mask < 16; ++mask)
        for (unsigned w = 0; w < 8; ++w) {
            unsigned d = widths[w];
            unsigned samples[] = {0, 1, 29, 30, 31, 1999, 2000, 2001, 4999};
            for (unsigned j = 0; j < 13; ++j) {
                unsigned dt = j < 9 ? samples[j] : d + (j == 9 ? 0 : j == 10 ? 29 : j == 11 ? 30 : 100);
                if (j < 9 && dt >= d) continue;
                for (unsigned i = 0; i < KEY_COUNT; ++i) {
                    bool down = dt < d && (mask & (1u << i));
                    if (raw[i].down != down)
                        raw[i] = (edge_t){down, t + dt};
                }
                unsigned n = button_events(&keys, raw, t + dt, out);
                printf("%u %u", t + dt, n);
                for (unsigned k = 0; k < n; ++k)
                    printf(" %d/%d", out[k].action, out[k].value);
                for (unsigned i = 0; i < KEY_COUNT; ++i) {
                    button_t b = keys.key[i];
                    printf(" %d%d%d/%u/%d/%u", b.stable, b.fired, b.blocked, b.start,
                           b.observed.down, b.observed.since);
                }
                puts("");
            }
            t += d + 190;
        }
    for (unsigned m = 1; m <= 9; ++m)
        for (unsigned s = 1; s <= 3; ++s) {
            app_t a;
            uint32_t now = 0;
            app_init(&a, defaults(), now);
            app_command(&a, (command_t){MODE, m});
            app_command(&a, (command_t){SPEED, s});
            app_command(&a, (command_t){START, 0});
            for (unsigned step = 0; step < 650; ++step) {
                if (step == 530) app_command(&a, (command_t){PAUSE, 0});
                if (step == 540) app_command(&a, (command_t){RESUME, 0});
                if (step == 560) app_command(&a, (command_t){AUTO, 1});
                if (step == 620) app_command(&a, (command_t){RESET, 0});
                now += step < 530 ? (s == 1 ? 500 : s == 2 ? 250 : 100) : 1009;
                app_advance(&a, now);
                printf("%d %d %d %d %d %d %u %u %u %u %d", a.state, a.mode, a.mask, a.direction,
                       a.phase, effect_light(&a), a.last_ms, a.led_ms, a.breath_ms, a.auto_ms, a.cfg.speed);
#ifdef TRACE_DUAL
                printf(" %d %d %u\n", a.cycles, a.cfg.display, a.notice_ms);
#else
                printf(" %d %d %u\n", a.digit, a.display, a.digit_ms);
#endif
            }
        }
    line_t line = {0};
    const char *stream = "start\r\npause\nresume\rmode 5\nspeed 2\nmode -2\nauto on\nreset\n"
                         "test 25\ncycles\nstats\nhelp\nmode 0\b9\n1234567890123456789012345678901234567890123456789012\n";
    for (; *stream; ++stream)
        if (uart_feed(&line, *stream, out))
            printf("uart %d %d\n", out[0].action, out[0].value);
    return 0;
}
