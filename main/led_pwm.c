#include "outputs.h"
#include "driver/ledc.h"
#include "esp_check.h"

#define GROUP LEDC_LOW_SPEED_MODE
static int last[2] = {-1, -1};
static void level(int ch, unsigned light)
{
    int high = high_ticks(light);
    if (last[ch] == high)
        return;
    if (high == 0 || high == PWM_STEPS) {
        ESP_ERROR_CHECK(ledc_stop(GROUP, ch, high == PWM_STEPS));
    } else {
        ESP_ERROR_CHECK(ledc_set_duty(GROUP, ch, high));
        ESP_ERROR_CHECK(ledc_update_duty(GROUP, ch));
    }
    last[ch] = high;
}
void pwm_write(unsigned led, unsigned display)
{
    level(0, led);
    level(1, display);
}
void pwm_init(void)
{
    const ledc_timer_config_t timer = {.speed_mode = GROUP,
                                       .timer_num = LEDC_TIMER_0,
                                       .duty_resolution = PWM_BITS,
                                       .freq_hz = PWM_HZ,
                                       .clk_cfg = LEDC_USE_APB_CLK};
    ESP_ERROR_CHECK(ledc_timer_config(&timer));
    // Only LEDC owns OE. Both registers have been latched to safe values.
    for (int ch = 0; ch < 2; ch++) {
        const ledc_channel_config_t channel = {.gpio_num = ch ? PIN_OE_SEG : PIN_OE,
                                               .speed_mode = GROUP,
                                               .channel = ch,
                                               .timer_sel = LEDC_TIMER_0,
                                               .duty = PWM_STEPS - 1,
                                               .hpoint = 0,
                                               .intr_type = LEDC_INTR_DISABLE};
        ESP_ERROR_CHECK(ledc_channel_config(&channel));
        level(ch, 0);
    }
}
