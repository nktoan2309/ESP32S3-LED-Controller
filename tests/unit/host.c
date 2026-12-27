#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app_fsm.h"
#include "effect_engine.h"
#include "button.h"
#include "command_queue.h"
#include "uart_cmd.h"
#include "storage.h"
#include "scan.h"

static app_t a;
static unsigned checks;
#define CHECK(expr)                                                                                        \
    do {                                                                                                   \
        ++checks;                                                                                          \
        assert(expr);                                                                                      \
    } while (0)
static void send_cmd(action_t action, int value)
{
    CHECK(app_command(&a, (command_t){action, value}));
}

static void effects(void)
{
    static const uint8_t seq[][14] = {{1, 2, 4, 8, 16, 32, 64, 128},
                                      {128, 64, 32, 16, 8, 4, 2, 1},
                                      {1, 2, 4, 8, 16, 32, 64, 128, 64, 32, 16, 8, 4, 2},
                                      {1, 3, 7, 15, 31, 63, 127, 255},
                                      {24, 60, 126, 255},
                                      {129, 195, 231, 255},
                                      {170, 85}};
    const unsigned length[] = {8, 8, 14, 8, 4, 4, 2};
    const unsigned ms[] = {500, 250, 100}, cycle[] = {4000, 2000, 1000};

    for (int m = 1; m <= 9; m++)
        for (int s = 1; s <= 3; s++) {
            app_init(&a, defaults(), 0);
            send_cmd(MODE, m);
            send_cmd(SPEED, s);
            CHECK(a.state == IDLE && a.cycles == 0 && !a.mask);
            send_cmd(TOGGLE_RUN, 0);
            unsigned step = ms[s - 1];
            for (unsigned i = 0; i <= 260; i++) {
                uint8_t expected = m <= 7 ? seq[m - 1][i % length[m - 1]] : m == 8 ? (uint8_t)i : 255;
                CHECK(a.mask == expected);
                CHECK(a.cycles ==
                      (m == 9 ? i * step / cycle[s - 1] : i / (m == 8 ? 256 : length[m - 1])) % 100);
                app_advance(&a, (i + 1) * step - 1);
                CHECK(a.mask == expected);
                CHECK(a.cycles ==
                      (m == 9 ? ((i + 1) * step - 1) / cycle[s - 1] : i / (m == 8 ? 256 : length[m - 1])) %
                          100);
                app_advance(&a, (i + 1) * step);
            }
            if (m == 9) {
                for (int level = 0; level <= 100; level += 20) {
                    send_cmd(BRIGHTNESS, level);
                    send_cmd(MODE, 1);
                    send_cmd(MODE, 9);
                    uint32_t origin = a.last_ms;
                    unsigned old = effect_light(&a);
                    CHECK(old == (unsigned)level * 10);
                    for (unsigned t = 10; t <= cycle[s - 1]; t += 10) {
                        app_advance(&a, origin + t);
                        unsigned light = effect_light(&a);
                        CHECK(light <= (unsigned)level * 10);
                        CHECK(t <= cycle[s - 1] / 2 ? light <= old : light >= old);
                        if (t == cycle[s - 1] / 2)
                            CHECK(light == 0);
                        old = light;
                    }
                    CHECK(old == (unsigned)level * 10);
                }
            }
        }
}

static void buttons(void)
{
    const action_t shorts[] = {TOGGLE_RUN, NEXT_MODE, NEXT_SPEED, RESET};
    const action_t longs[] = {TOGGLE_DISPLAY, TOGGLE_AUTO, NEXT_LIGHT, FACTORY_RESET};
    command_t out[4];
    for (unsigned i = 0; i < 4; i++)
        for (unsigned t = 1999; t <= 2001; t++) {
            edge_t raw[4] = {0};
            buttons_t keys = {0};
            raw[i] = (edge_t){true, 100};
            CHECK(!button_events(&keys, raw, 129, out));
            CHECK(!button_events(&keys, raw, 130, out));
            CHECK(!button_events(&keys, raw, 2099, out));
            if (t >= 2000) {
                CHECK(button_events(&keys, raw, 100 + t, out) == 1 && out[0].action == longs[i]);
                CHECK(!button_events(&keys, raw, 100 + t, out));
            }
            raw[i] = (edge_t){false, 100 + t};
            CHECK(!button_events(&keys, raw, 129 + t, out));
            unsigned n = button_events(&keys, raw, 130 + t, out);
            CHECK(t == 1999 ? n == 1 && out[0].action == shorts[i] : !n);
        }
    buttons_t keys = {0};
    edge_t raw[4] = {0};
    raw[0] = (edge_t){true, 0};
    CHECK(!button_events(&keys, raw, 28, out));
    raw[0] = (edge_t){false, 29};
    CHECK(!button_events(&keys, raw, 60, out));
    for (unsigned duration = 29; duration <= 31; ++duration) {
        buttons_t between = {0};
        raw[0] = (edge_t){true, 101};
        CHECK(!button_events(&between, raw, 101, out));
        CHECK(!button_events(&between, raw, 129, out));
        raw[0] = (edge_t){false, 101 + duration};
        CHECK(!button_events(&between, raw, 101 + duration, out));
        CHECK(button_events(&between, raw, 131 + duration, out) == (duration >= 30));
    }
    for (unsigned i = 0; i < 4; ++i)
        raw[i] = (edge_t){true, 100};
    CHECK(!button_events(&keys, raw, 131, out));
    raw[3] = (edge_t){false, 200};
    CHECK(button_events(&keys, raw, 230, out) == 1 && out[0].action == RESET);
    CHECK(!button_events(&keys, raw, 10000, out));
    for (unsigned i = 0; i < 3; ++i)
        raw[i] = (edge_t){false, 10100};
    CHECK(!button_events(&keys, raw, 10131, out));
    for (unsigned i = 0; i < 3; ++i)
        raw[i] = (edge_t){true, 10200};
    CHECK(!button_events(&keys, raw, 10230, out));
    CHECK(button_events(&keys, raw, 12200, out) == 3);
    CHECK(!button_events(&keys, raw, 40000, out));
    CHECK(!button_events(&keys, raw, 80000, out));
    keys = (buttons_t){0};
    memset(raw, 0, sizeof(raw));
    for (unsigned i = 100; i < 150; i++) {
        raw[1] = (edge_t){i % 2 != 0, i};
        CHECK(!button_events(&keys, raw, i, out));
    }
    CHECK(!button_events(&keys, raw, 179, out));
    raw[1] = (edge_t){false, 180};
    CHECK(button_events(&keys, raw, 210, out) == 1 && out[0].action == NEXT_MODE);
}

static void commands(void)
{
    static const char *valid[] = {"help",    "status",   "stats",         "start",         "pause",
                                  "resume",  "reset",    "factory-reset", "mode 1",        "mode 9",
                                  "speed 1", "speed 3",  "brightness 0",  "brightness 20", "brightness 100",
                                  "auto on", "auto off", "display on",    "display off",   "save",
                                  "load"};
    for (unsigned i = 0; i < sizeof(valid) / sizeof(*valid); i++)
        CHECK(parse_command(valid[i]).action != CMD_INVALID);
    const char *bad[] = {"",          "mode 0",       "speed 4",  "mode 10",       "speed",
                         "auto 1",    "display true", "start 0",  "brightness 99", "brightness 120",
                         "reset now", "mode -1",      "mode 3 4", "help please",   "mode 999999999"};
    for (unsigned i = 0; i < sizeof(bad) / sizeof(*bad); i++)
        CHECK(parse_command(bad[i]).action == CMD_INVALID);
    line_t line = {0};
    command_t cmd;
    const char *input = "  speed\t 2 \r\n";
    unsigned lines = 0;
    while (*input)
        if (uart_feed(&line, *input++, &cmd)) {
            lines++;
            CHECK(cmd.action == SPEED && cmd.value == 2);
        }
    CHECK(lines == 1);
    for (unsigned i = 0; i < 100; i++)
        CHECK(!uart_feed(&line, 'a', &cmd));
    CHECK(uart_feed(&line, '\n', &cmd) && cmd.action == CMD_INVALID);
    inbox_t q = {0};
    for (int i = 0; i < 16; i++)
        CHECK(inbox_push(&q, (command_t){STATUS, i}));
    CHECK(!inbox_push(&q, (command_t){START, 0}) && q.drops == 1);
    for (int i = 0; i < 16; i++)
        CHECK(inbox_pop(&q, &cmd) && cmd.value == i);
    CHECK(!inbox_pop(&q, &cmd));
    for (int i = 0; i < 16; i++)
        inbox_push(&q, (command_t){NEXT_MODE, 0});
    CHECK(inbox_push(&q, (command_t){RESET, 0}) && q.used == 1);
    CHECK(inbox_pop(&q, &cmd) && cmd.action == RESET);
}

static settings_t fake;
static bool exists, fail;
static int writes;
store_result_t blob_read(settings_t *cfg)
{
    if (fail)
        return STORE_ERROR;
    if (!exists)
        return STORE_EMPTY;
    *cfg = fake;
    return STORE_OK;
}
bool blob_write(const settings_t *cfg)
{
    if (fail)
        return false;
    writes++;
    exists = cfg != NULL;
    if (cfg)
        fake = *cfg;
    return true;
}
static void storage(void)
{
    store_t s = {0};
    settings_t c;
    CHECK(store_load(&s, &c) == STORE_EMPTY && c.brightness == 100 && c.mode == 1);
    c.mode = 5;
    c.display = 0;
    c.screen = 40;
    store_changed(&s, c, UINT32_MAX - 999);
    CHECK(!store_due(&s, 1999) && store_due(&s, 2000));
    CHECK(store_save(&s, c) && writes == 1);
    CHECK(store_save(&s, c) && writes == 1);
    CHECK(store_load(&s, &c) == STORE_OK && c.mode == 5 && c.display == 0 && c.screen == 40);
    c.speed = 2;
    store_changed(&s, c, 3);
    c.speed = 1;
    store_changed(&s, c, 5);
    CHECK(!store_due(&s, 5000));
    fail = true;
    c.mode = 2;
    CHECK(!store_save(&s, c) && s.saved.mode == 5);
    CHECK(store_load(&s, &c) == STORE_ERROR);
    fail = false;
    CHECK(store_factory(&s) && !exists && !s.dirty);
    CHECK(store_load(&s, &c) == STORE_EMPTY && c.speed == 1);
    exists = true;
    for (unsigned i = 0; i < sizeof(settings_t); i++) {
        fake = defaults();
        ((unsigned char *)&fake)[i] = 255;
        CHECK(store_load(&s, &c) == STORE_BAD && c.mode == 1 && c.speed == 1 && c.brightness == 100);
        CHECK(!store_save(&s, fake));
    }
}

static void view(const char *expect)
{
    char text[3];
    frame_t f = screen(&a, text);
    CHECK(!strcmp(text, expect));
    CHECK(f.glyph[0] == glyph(expect[0]) && f.glyph[1] == glyph(expect[1]));
}
static void fsm(void)
{
    app_init(&a, defaults(), 0);
    view("00");
    send_cmd(START, 0);
    app_advance(&a, 3999);
    CHECK(!a.cycles && a.mask == 128);
    app_advance(&a, 4000);
    view("01");
    send_cmd(DISPLAY, 0);
    view("  ");
    app_advance(&a, 8000);
    CHECK(a.cycles == 2 && effect_light(&a) == 1000);
    send_cmd(DISPLAY, 1);
    view("02");
    send_cmd(PAUSE, 0);
    view("PA");
    send_cmd(MODE, 8);
    view("F8");
    CHECK(!a.cycles);
    app_advance(&a, 9900);
    send_cmd(SPEED, 3);
    view("S3");
    app_advance(&a, 11899);
    view("S3");
    app_advance(&a, 11900);
    view("PA");
    send_cmd(RESUME, 0);
    app_advance(&a, 11900 + 25600 * 99);
    view("99");
    app_advance(&a, a.last_ms + 25600);
    view("00");
    send_cmd(BRIGHTNESS, 100);
    view("HI");
    send_cmd(NEXT_LIGHT, 0);
    view("20");
    send_cmd(SCREEN_LIGHT, 0);
    view("00");
    CHECK(a.cfg.brightness == 20);
    send_cmd(AUTO, 1);
    view("AU");
    app_advance(&a, a.last_ms + 9999);
    CHECK(a.mode == 8);
    send_cmd(PAUSE, 0);
    app_advance(&a, a.last_ms + 12000);
    send_cmd(RESUME, 0);
    app_advance(&a, a.last_ms + 1);
    CHECK(a.mode == 9 && a.cfg.mode == 8 && a.cycles == 0);
    app_advance(&a, a.last_ms + 10000);
    CHECK(a.mode == 1);
    send_cmd(AUTO, 0);
    CHECK(a.mode == 8);
    send_cmd(TEST_PAIR, 25);
    view("25");
    send_cmd(RESET, 0);
    view("00");
    send_cmd(FACTORY_RESET, 0);
    CHECK(a.cfg.screen == 100);
    app_init(&a, defaults(), UINT32_MAX - 999);
    send_cmd(MODE, 7);
    app_advance(&a, 999);
    view("F7");
    app_advance(&a, 1000);
    view("00");
    send_cmd(START, 0);
    app_advance(&a, 2250);
    CHECK(a.cycles == 1);
    send_cmd(SPEED, 2);
    send_cmd(BRIGHTNESS, 60);
    CHECK(a.cycles == 1);
    app_advance(&a, 2375);
    CHECK(a.cycles == 1 && a.mask == 0x55);
    app_advance(&a, 2625);
    CHECK(a.cycles == 2);
    line_t l = {0};
    command_t c;
    unsigned n = 0;
    for (const char *p = "cycles\rscan-stats\ntimer-stats\r\ndisplay-brightness 40\rtest 25\ntest-end\n";
         *p; p++)
        if (uart_feed(&l, *p, &c)) {
            CHECK(c.action != CMD_INVALID);
            n++;
        }
    CHECK(n == 6 && !parse_command("display-brightness 15").action && !parse_command("test 100").action);
}
static void scanner(void)
{
    const int gp[] = {PIN_DATA,  PIN_CLOCK, PIN_LATCH, PIN_OE,   PIN_OE_SEG, PIN_LEFT,
                      PIN_RIGHT, SW_START,  SW_MODE,   SW_SPEED, SW_RESET};
    const int expected[] = {11, 12, 13, 14, 15, 4, 5, 8, 2, 10, 18};
    CHECK(sizeof(gp) == sizeof(expected) && !memcmp(gp, expected, sizeof(gp)));
    const unsigned font[] = {0xc0, 0xf9, 0xa4, 0xb0, 0x99, 0x92, 0x82, 0xf8, 0x80,
                             0x90, 0x8e, 0x92, 0x89, 0xf9, 0x88, 0xc1, 0x8c, 0xff};
    for (unsigned i = 0; i < sizeof(font) / sizeof(*font); i++)
        CHECK(glyph("0123456789FSHIAUP "[i]) == font[i]);
    for (unsigned p = 0; p <= 100; p += 20)
        CHECK(high_ticks(p * 10) == 1024 - (p * 1024 + 50) / 100);
    pair_buffer_t b = {0};
    frame_t f = {{glyph('2'), glyph('5')}, 1, 1}, other = {{0x80, 0x80}, 0xff, 1};
    uint8_t tx[2];
    frame_t l = pair_word(&b, f, 0), r = pair_word(&b, other, 1);
    pack(&l, 0, tx);
    CHECK(tx[0] == 0xa4 && tx[1] == 1);
    pack(&r, 1, tx);
    CHECK(tx[0] == 0x92 && tx[1] == 1);
    for (unsigned mask = 0; mask < 256; mask++)
        for (int d = 0; d < 10; d++) {
            f.mask = mask;
            f.glyph[0] = glyph('0' + d);
            pack(&f, 0, tx);
            CHECK(tx[0] == font[d] && tx[1] == mask && (tx[0] & 128));
        }
    uint64_t origin = COUNTER_MASK - 3020;
    scan_t s = {.due = origin};
    CHECK(wrap_bridge(3, COUNTER_MASK - 2) && !wrap_bridge(50, 100) && !wrap_bridge(200, 100));
    scan_t stalled = {.due = 300};
    skip_slot(&stalled, UINT32_MAX - 2ULL);
    CHECK(age_us(stalled.due, 300ULL + UINT32_MAX - 2ULL) == SLOT);
    for (unsigned i = 0; i < 10000; i++) {
        uint64_t prev = s.due;
        CHECK(blank_edge(&s, true, i % 4) && is_blank(s.phase));
        CHECK(age_us(s.due, prev) == 5);
        uint32_t active = show_edge(&s, true, i % 17);
        CHECK(active == (1U << (i % 2 ? 5 : 4)) && !(active & (active - 1)));
        CHECK(age_us(s.due, origin) == (i + 1) * 1000ULL);
    }
    CHECK(s.missed == 0 && s.pairs == 5000);
    uint64_t before = s.due;
    CHECK(!blank_edge(&s, false, 0) && s.phase == FAULT_SAFE && s.missed == 1);
    CHECK(age_us(s.due, before) == 1000 && !s.side);
    CHECK(!blank_edge(&s, true, 3420) && age_us(s.due, before) == 5000);
    CHECK(blank_edge(&s, true, 1) && show_edge(&s, false, 1) == 0);
    CHECK(blank_edge(&s, true, 2) && show_edge(&s, true, 1200) == 0 && s.phase == FAULT_SAFE);
    CHECK(blank_edge(&s, true, 0) && show_edge(&s, true, 0) == (1u << 4));
}
int main(void)
{
    effects();
    fsm();
    buttons();
    commands();
    storage();
    scanner();
    printf("PASS %u checks, 27 effect/speed combinations, 10000 scan slots\n", checks);
}
