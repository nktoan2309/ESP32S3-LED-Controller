#include "scan.h"
#include <inttypes.h>
#include <stdatomic.h>
#include <stdio.h>
#include "driver/gptimer.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/gpio_reg.h"
#include "soc/soc.h"
#include "esp_check.h"
#include "esp_timer.h"

#define SELECTS (BIT(PIN_LEFT) | BIT(PIN_RIGHT))
#define LATCH BIT(PIN_LATCH)
#define OFF() REG_WRITE(GPIO_OUT_W1TS_REG, SELECTS)
_Static_assert(ATOMIC_INT_LOCK_FREE == 2, "ISR mailbox requires lock-free publication");
static spi_device_handle_t spi;
static gptimer_handle_t timer;
static TaskHandle_t worker;
static scan_t scan;
static portMUX_TYPE guard = portMUX_INITIALIZER_UNLOCKED;
static frame_t pending;
static atomic_uint ready; // 0 empty, 1 latched word will be dark, 2 visible
static bool visible;
static struct metrics {
    unsigned irq, errors, late, shifted, max_spi, alarm_errors, max_entry, max_blank, min_blank;
    uint64_t off_at, last_blank, sum_blank, alarms_at, blank_n;
    unsigned max_jitter;
    bool previous_show;
    uint64_t last_show;
} stats;
static bool bridging;

void publish(frame_t f)
{
    portENTER_CRITICAL(&guard);
    pending = f;
    portEXIT_CRITICAL(&guard);
}

// Executed only in task context. STCP stays LOW from the first clock to completion.
static bool preload(frame_t f, unsigned side)
{
    spi_transaction_t t = {.flags = SPI_TRANS_USE_TXDATA, .length = 16};
    pack(&f, side, t.tx_data);
    REG_WRITE(GPIO_OUT_W1TC_REG, LATCH);
    int64_t before = esp_timer_get_time();
    esp_err_t rc = spi_device_polling_transmit(spi, &t);
    unsigned took = (unsigned)(esp_timer_get_time() - before);
    if (took > stats.max_spi)
        stats.max_spi = took;
    if (rc != ESP_OK) {
        ++stats.errors;
        return false;
    }
    ++stats.shifted;
    return true;
}

static void preload_worker(void *arg)
{
    pair_buffer_t pair = {0};
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        if (atomic_load_explicit(&ready, memory_order_acquire))
            continue;
        portENTER_CRITICAL(&guard);
        const unsigned side = scan.side;
        frame_t f = pair_word(&pair, pending, side);
        portEXIT_CRITICAL(&guard);
        if (preload(f, side))
            atomic_store_explicit(&ready, 1u + f.visible, memory_order_release);
        // A failed transfer remains uncommitted. The next empty slot requests a retry.
    }
}

INLINE uint64_t counter(gptimer_handle_t t)
{
    uint64_t n = 0;
    gptimer_get_raw_count(t, &n);
    return n;
}

INLINE void arm(gptimer_handle_t t, uint64_t at, uint64_t now)
{
    // A smaller target before wrap would trigger immediately on an up counter.
    bridging = wrap_bridge(at, now);
    const gptimer_alarm_config_t cfg = {.alarm_count = bridging ? COUNTER_MASK : at,
                                        .flags.auto_reload_on_alarm = false};
    stats.alarms_at = cfg.alarm_count;
    if (gptimer_set_alarm_action(t, &cfg) != ESP_OK) {
        OFF();
        ++stats.alarm_errors;
        scan.phase = FAULT_SAFE;
    }
}

// This interrupt and the sole SPI writer are installed on CPU0. No task can
// interleave with the ISR on that CPU. A frozen pair lives in the writer.
static bool IRAM_ATTR alarm_cb(gptimer_handle_t t, const gptimer_alarm_event_data_t *ev, void *ctx)
{
    BaseType_t wake = pdFALSE;
    bool request = false;
    ++stats.irq;
    uint64_t entry = age_us(ev->count_value, ev->alarm_value);
    if (entry > stats.max_entry)
        stats.max_entry = (unsigned)entry;
    if (bridging) {
        bridging = false;
        uint64_t n = counter(t);
        if (age_us(scan.due, n) < (1ULL << 53) && n != scan.due && n < scan.due) {
            arm(t, scan.due, n);
            return false;
        }
    }
    if (!is_blank(scan.phase)) {
        OFF();
        uint64_t off = counter(t);
        stats.off_at = off;
        unsigned word = atomic_load_explicit(&ready, memory_order_acquire);
        if (blank_edge(&scan, word != 0, age_us(off, scan.due))) {
            visible = (word == 2);
            uint64_t target = scan.due;
            // A past comparison would refire immediately. Track late programming
            // separately and keep the next OFF edge anchored to the ideal grid.
            if (age_us(target, off) > BLANK || target == off) {
                ++stats.late;
                ++scan.missed;
                target = advance_us(off, BLANK);
            }
            arm(t, target, off);
            // Both transistors were disabled before rearming. The next interrupt
            // cannot run until this one returns, even if the compare just fired.
            if (scan.phase != FAULT_SAFE)
                REG_WRITE(GPIO_OUT_W1TS_REG, LATCH);
            return false;
        }
        request = !word;
        arm(t, scan.due, off);
    } else {
        uint64_t n = counter(t);
        uint32_t pin = show_edge(&scan, visible, age_us(n, scan.due));
        if (pin)
            REG_WRITE(GPIO_OUT_W1TC_REG, pin);
        uint64_t shown = counter(t);
        uint64_t span = age_us(shown, stats.off_at);
        if (pin && stats.previous_show) {
            uint64_t dt = age_us(shown, stats.last_show);
            uint64_t jitter = dt > SLOT ? dt - SLOT : SLOT - dt;
            if (jitter > stats.max_jitter)
                stats.max_jitter = jitter > UINT32_MAX ? UINT32_MAX : (unsigned)jitter;
        }
        stats.previous_show = pin != 0;
        stats.last_show = shown;
        if (scan.phase != FAULT_SAFE) {
            stats.last_blank = span;
            if (!stats.blank_n || span < stats.min_blank)
                stats.min_blank = (unsigned)span;
            if (span > stats.max_blank)
                stats.max_blank = (unsigned)span;
            stats.sum_blank += span;
            ++stats.blank_n;
        }
        atomic_store_explicit(&ready, 0, memory_order_release);
        arm(t, scan.due, n);
        request = true;
    }
    if (request)
        vTaskNotifyGiveFromISR(worker, &wake);
    return wake == pdTRUE;
}

void scanner_start(frame_t f)
{
    OFF();
    REG_WRITE(GPIO_OUT_W1TC_REG, LATCH);
    gpio_config_t pins = {.pin_bit_mask = SELECTS | LATCH, .mode = GPIO_MODE_OUTPUT};
    ESP_ERROR_CHECK(gpio_config(&pins));
    OFF();
    const spi_bus_config_t bus = {.mosi_io_num = PIN_DATA,
                                  .miso_io_num = -1,
                                  .sclk_io_num = PIN_CLOCK,
                                  .quadwp_io_num = -1,
                                  .quadhd_io_num = -1,
                                  .data4_io_num = -1,
                                  .data5_io_num = -1,
                                  .data6_io_num = -1,
                                  .data7_io_num = -1};
    const spi_device_interface_config_t dev = {
        .mode = 0, .clock_speed_hz = SPI_HZ, .spics_io_num = -1, .queue_size = 1};
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_DISABLED));
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &dev, &spi));
    // OE pins are still externally pulled up. Bootstrap the storage registers.
    frame_t safe = {{0xff, 0xff}, 0, 0};
    ESP_ERROR_CHECK(preload(safe, 0) ? ESP_OK : ESP_FAIL);
    REG_WRITE(GPIO_OUT_W1TS_REG, LATCH);
    pwm_init();
    publish(f);
    if (xTaskCreatePinnedToCore(preload_worker, "shift16", 4096, NULL, configMAX_PRIORITIES - 3, &worker,
                                0) != pdPASS)
        ESP_ERROR_CHECK(ESP_ERR_NO_MEM);
    gptimer_config_t cfg = {.clk_src = GPTIMER_CLK_SRC_APB,
                            .direction = GPTIMER_COUNT_UP,
                            .resolution_hz = TIMER_HZ,
                            .intr_priority = 3};
    gptimer_event_callbacks_t cb = {.on_alarm = alarm_cb};
    ESP_ERROR_CHECK(gptimer_new_timer(&cfg, &timer));
    ESP_ERROR_CHECK(gptimer_register_event_callbacks(timer, &cb, NULL));
    scan.due = SLOT;
    stats.alarms_at = SLOT;
    gptimer_alarm_config_t first = {.alarm_count = SLOT, .flags.auto_reload_on_alarm = false};
    ESP_ERROR_CHECK(gptimer_set_alarm_action(timer, &first));
    ESP_ERROR_CHECK(gptimer_enable(timer));
    xTaskNotifyGive(worker);
    ESP_ERROR_CHECK(gptimer_start(timer));
}

void report_scan(void)
{
    uint32_t hz = 0;
    ESP_ERROR_CHECK(gptimer_get_resolution(timer, &hz));
    portENTER_CRITICAL(&guard);
    struct metrics m = stats;
    scan_t s = scan;
    uint64_t now = counter(timer);
    portEXIT_CRITICAL(&guard);
    printf("show_jitter_abs_max_est_us=%u\n", m.max_jitter);
    printf("GPTimer UP Hz=%" PRIu32 " counter=%llu next_alarm=%llu phase=%u isr=%u frames=%u slots=%u "
           "missed=%u late_arm=%u alarm_err=%u\n",
           hz, now, m.alarms_at, (unsigned)s.phase, m.irq, s.pairs, s.slots, s.missed, m.late,
           m.alarm_errors);
    printf("spi=%u spi_error=%u driver_max_us=%u entry_late_max_us=%u "
           "blank_est_us(last/min/max/mean_x1000)=%llu/%u/%u/%llu\n",
           m.shifted, m.errors, m.max_spi, m.max_entry, m.last_blank, m.min_blank, m.max_blank,
           m.blank_n ? m.sum_blank * 1000 / m.blank_n : 0ULL);
}
