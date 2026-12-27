#pragma once
#include <stdbool.h>
#include <stdint.h>

enum {
    MODE_COUNT = 9,
    SPEED_COUNT = 3,
    BRIGHTNESS_STEP = 20,
    MAX_LIGHT = 100,
    DIGITS = 10,
    AUTO_MS = 10000,
    SAVE_MS = 3000,
    CONFIG_VERSION = 2,
    DEBOUNCE_MS = 30,
    HOLD_MS = 2000,
    KEY_COUNT = 4,
    QUEUE_LEN = 16
};
typedef enum { IDLE, RUNNING, PAUSED } state_t;
typedef enum {
    CMD_INVALID,
    HELP,
    STATUS,
    STATS,
    START,
    PAUSE,
    RESUME,
    RESET,
    FACTORY_RESET,
    MODE,
    SPEED,
    BRIGHTNESS,
    AUTO,
    DISPLAY,
    SAVE,
    LOAD,
    TOGGLE_RUN,
    NEXT_MODE,
    NEXT_SPEED,
    NEXT_LIGHT,
    TOGGLE_AUTO,
    TOGGLE_DISPLAY,
    SCREEN_LIGHT,
    CYCLES,
    SCAN_STATS,
    TIMER_STATS,
    TEST_PAIR,
    TEST_END
} action_t;
typedef struct {
    action_t action;
    int value;
} command_t;
// Một blob cố định, không ghi con trỏ, enum hoặc padding của FSM xuống flash.
typedef struct {
    uint8_t version, mode, speed, brightness, automatic, display, screen;
} settings_t;
typedef struct {
    state_t state;
    settings_t cfg; // mode được chọn bằng tay, độc lập với mode đang chạy AUTO
    uint8_t mode, cycles, mask;
    char notice[3];
    uint32_t notice_ms;
    int test_pair;
    int8_t direction;
    uint16_t phase;
    uint32_t last_ms, led_ms, breath_ms, auto_ms;
} app_t;
