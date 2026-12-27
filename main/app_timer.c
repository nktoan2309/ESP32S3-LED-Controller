#include "app_timer.h"
#include "board_config.h"
#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_timer.h"
#include <string.h>

static TaskHandle_t control;
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static const int pins[] = BUTTON_PINS;
static edge_t latest[KEY_COUNT];
static esp_timer_handle_t beat;
static unsigned ticks;

uint32_t now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

static void on_beat(void *ctx)
{
    portENTER_CRITICAL(&lock);
    ++ticks;
    portEXIT_CRITICAL(&lock);
    xTaskNotify((TaskHandle_t)ctx, WAKE_TIMER, eSetBits);
}

static void on_edge(void *arg)
{
    unsigned i = (uintptr_t)arg;
    BaseType_t wake = pdFALSE;
    // Ghi đè cạnh cũ của riêng phím này. Bounce không chiếm chỗ queue UART.
    portENTER_CRITICAL_ISR(&lock);
    latest[i] = (edge_t){gpio_get_level(pins[i]) == 0, now_ms()};
    portEXIT_CRITICAL_ISR(&lock);
    xTaskNotifyFromISR(control, WAKE_KEY, eSetBits, &wake);
    if (wake)
        portYIELD_FROM_ISR();
}

uint32_t events_snapshot(edge_t raw[KEY_COUNT], unsigned *alarms)
{
    portENTER_CRITICAL(&lock);
    uint32_t now = now_ms();
    memcpy(raw, latest, sizeof(latest));
    *alarms = ticks;
    portEXIT_CRITICAL(&lock);
    return now;
}

void events_init(TaskHandle_t owner)
{
    control = owner;
    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    for (unsigned i = 0; i < KEY_COUNT; ++i) {
        gpio_config_t pin = {
            .pin_bit_mask = 1ULL << pins[i], .mode = GPIO_MODE_INPUT, .intr_type = GPIO_INTR_ANYEDGE};
        ESP_ERROR_CHECK(gpio_config(&pin));
        ESP_ERROR_CHECK(gpio_isr_handler_add(pins[i], on_edge, (void *)(uintptr_t)i));
        portENTER_CRITICAL(&lock);
        latest[i] = (edge_t){gpio_get_level(pins[i]) == 0, now_ms()};
        portEXIT_CRITICAL(&lock);
    }
    const esp_timer_create_args_t tick = {
        .callback = on_beat, .arg = owner, .name = "logic", .skip_unhandled_events = true};
    ESP_ERROR_CHECK(esp_timer_create(&tick, &beat));
    ESP_ERROR_CHECK(esp_timer_start_periodic(beat, 10000));
}
