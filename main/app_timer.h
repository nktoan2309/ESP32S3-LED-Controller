#pragma once
#include "button.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
enum { WAKE_TIMER = 1, WAKE_KEY = 2, WAKE_CMD = 4 };
void events_init(TaskHandle_t owner);
uint32_t events_snapshot(edge_t raw[KEY_COUNT], unsigned *alarms);
uint32_t now_ms(void);
