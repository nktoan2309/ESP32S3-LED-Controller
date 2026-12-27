#include <stdio.h>
#include <inttypes.h>
#include "app_fsm.h"
#include "app_timer.h"
#include "command_queue.h"
#include "outputs.h"
#include "uart_cmd.h"
#include "driver/uart.h"
#include "esp_check.h"
#include "esp_system.h"
#include "esp_timer.h"

#include "console.h"
enum { UART_STACK = 3584, UART_PRIORITY = 4, RX_BYTES = 1024 };
static TaskHandle_t owner, reader;
static portMUX_TYPE inbox_lock = portMUX_INITIALIZER_UNLOCKED;
static inbox_t inbox;
static void uart_worker(void *unused)
{
    (void)unused;
    line_t line = {0};
    unsigned char byte;
    for (;;) {
        int n = uart_read_bytes(UART_NUM_0, &byte, 1, portMAX_DELAY);
        if (n < 0)
            ESP_ERROR_CHECK(ESP_FAIL);
        command_t cmd;
        if (n == 1 && uart_feed(&line, byte, &cmd)) {
            portENTER_CRITICAL(&inbox_lock);
            bool ok = inbox_push(&inbox, cmd);
            portEXIT_CRITICAL(&inbox_lock);
            if (ok)
                xTaskNotify(owner, WAKE_CMD, eSetBits);
        }
    }
}

void console_init(void)
{
    owner = xTaskGetCurrentTaskHandle();
    const uart_config_t config = {.baud_rate = UART_BAUD,
                                  .data_bits = UART_DATA_8_BITS,
                                  .parity = UART_PARITY_DISABLE,
                                  .stop_bits = UART_STOP_BITS_1,
                                  .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
                                  .source_clk = UART_SCLK_DEFAULT};
    // RX qua driver. Console IDF giữ TX mặc định, không cài thêm VFS đọc stdin.
    ESP_ERROR_CHECK(uart_driver_install(UART_NUM_0, RX_BYTES, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(UART_NUM_0, &config));
    if (xTaskCreatePinnedToCore(uart_worker, "uart_rx", UART_STACK, NULL, UART_PRIORITY, &reader, 0) !=
        pdPASS)
        ESP_ERROR_CHECK(ESP_ERR_NO_MEM);
}

void console_status(const app_t *app)
{
    char text[3];
    screen(app, text);
    printf("[" VERSION "] State=%s Mode=%u Speed=%u LED=%u%% DisplayBrightness=%u%% Auto=%s Display=%s "
           "cycles=%02u pair=[%s] Mask=0x%02X manual=%u test=%d\n",
           state_name(app->state), app->mode, app->cfg.speed, app->cfg.brightness, app->cfg.screen,
           app->cfg.automatic ? "ON" : "OFF", app->cfg.display ? "ON" : "OFF", app->cycles, text, app->mask,
           app->cfg.mode, app->test_pair);
}

void console_stats(unsigned alarms, unsigned key_events, bool dirty)
{
    portENTER_CRITICAL(&inbox_lock);
    unsigned dropped = inbox.drops;
    portEXIT_CRITICAL(&inbox_lock);
    printf("[V6B] uptime_ms=%" PRId64 " heap=%" PRIu32 " min_heap=%" PRIu32
           " stack_free_min(control/uart)=%u/%u\n",
           esp_timer_get_time() / 1000, esp_get_free_heap_size(), esp_get_minimum_free_heap_size(),
           (unsigned)uxTaskGetStackHighWaterMark(owner), (unsigned)uxTaskGetStackHighWaterMark(reader));
    printf("buttons=%u queue_drop=%u beats=%u pending_save=%u\n", key_events, dropped, alarms, dirty);
    report_scan();
}

bool console_next(bool reset, command_t *cmd)
{
    portENTER_CRITICAL(&inbox_lock);
    if (reset && inbox.used && inbox.items[inbox.head].action != FACTORY_RESET)
        inbox.used = 0;
    bool have = inbox_pop(&inbox, cmd);
    bool more = inbox.used != 0;
    portEXIT_CRITICAL(&inbox_lock);
    if (more)
        xTaskNotify(owner, WAKE_CMD, eSetBits);
    return have;
}
