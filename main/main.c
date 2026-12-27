#include <stdio.h>
#include <string.h>
#include "app_fsm.h"
#include "app_timer.h"
#include "console.h"
#include "effect_engine.h"
#include "outputs.h"
#include "storage.h"
#include "uart_cmd.h"
#include "esp_check.h"
#include "esp_system.h"

enum { CONTROL_STACK = 6144, CONTROL_PRIORITY = 6 };
static app_t app;
static store_t store;
static unsigned alarms, key_events;

static void render(void)
{
    char text[3];
    publish(screen(&app, text));
    pwm_write(effect_light(&app), app.cfg.display ? app.cfg.screen * 10u : 0);
}

static void load_settings(void)
{
    settings_t cfg = defaults();
    store_result_t result = store_load(&store, &cfg);
    if (result == STORE_ERROR) {
        puts("[V6B] NVS read error, keeping RAM settings");
        return;
    }
    if (result == STORE_BAD)
        puts("[V6B] Invalid NVS record, using defaults");
    if (result == STORE_EMPTY)
        puts("[V6B] NVS empty, using defaults");
    app_init(&app, cfg, now_ms());
}

static void dispatch(command_t cmd)
{
    settings_t old = app.cfg;
    switch (cmd.action) {
    case HELP:
        puts(command_help);
        return;
    case STATUS:
        console_status(&app);
        return;
    case CYCLES:
        printf("cycles=%02u\n", app.cycles);
        return;
    case TIMER_STATS:
    case SCAN_STATS:
        report_scan();
        return;
    case STATS:
        console_stats(alarms, key_events, store.dirty);
        return;
    case CMD_INVALID:
        puts("[V6B] Invalid command. Type help");
        return;
    case SAVE:
        puts(store_save(&store, app.cfg) ? "[V6B] Saved" : "[V6B] NVS save error");
        return;
    case LOAD:
        load_settings();
        break;
    default:
        if (!app_command(&app, cmd)) {
            puts("[V6B] Command unavailable in current state");
            return;
        }
        if (cmd.action == RESET || cmd.action == FACTORY_RESET) {
            store.dirty = false;
            render();
            if (cmd.action == FACTORY_RESET && !store_factory(&store))
                puts("[V6B] NVS erase failed");
        } else if (memcmp(&old, &app.cfg, sizeof(old))) {
            store_changed(&store, app.cfg, now_ms());
        }
    }
    render();
    console_status(&app);
}

static void control_worker(void *unused)
{
    (void)unused;
    TaskHandle_t owner = xTaskGetCurrentTaskHandle();

    app_init(&app, defaults(), now_ms());
    load_settings();
    char text[3];
    scanner_start(screen(&app, text));
    render();
    events_init(owner);
    console_init();
    puts("[" VERSION "] SPI2 mode0 1MHz MSB U2:U1 16bit | GPTimer UP APB/80 1MHz absolute IRQ | LEDC "
         "OE14/15 2kHz 10bit");
    puts("MUX left/right 1000us slot 5us blank target 500Hz/digit | type help");
    console_status(&app);
    buttons_t buttons = {0};
    for (;;) {
        uint32_t flags;
        xTaskNotifyWait(0, UINT32_MAX, &flags, portMAX_DELAY);
        edge_t raw[KEY_COUNT];
        command_t events[KEY_COUNT], cmd;
        uint32_t now = events_snapshot(raw, &alarms);
        app_advance(&app, now);
        unsigned n = button_events(&buttons, raw, now, events);
        key_events += n;
        bool reset = n && (events[0].action == RESET || events[0].action == FACTORY_RESET);
        bool have = console_next(reset, &cmd);
        if (have && (cmd.action == RESET || cmd.action == FACTORY_RESET)) {
            if (reset && events[0].action == FACTORY_RESET)
                cmd = events[0];
            dispatch(cmd);
        } else {
            for (unsigned i = 0; i < n; ++i)
                dispatch(events[i]);
            if (have)
                dispatch(cmd);
        }
        render();
        // Lấy lại mốc sau xử lý, tránh trừ ngược nếu lệnh vừa đặt hạn mới.
        if (!raw[KEY_COUNT - 1].down && !buttons.key[KEY_COUNT - 1].stable && store_due(&store, now_ms()) &&
            !store_save(&store, app.cfg)) {
            store.changed = now_ms();
            puts("[V6B] NVS error, retry in 3s");
        }
    }
}

void app_main(void)
{
    if (xTaskCreatePinnedToCore(control_worker, "led_control", CONTROL_STACK, NULL, CONTROL_PRIORITY, NULL,
                                0) != pdPASS)
        ESP_ERROR_CHECK(ESP_ERR_NO_MEM);
}
