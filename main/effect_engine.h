#pragma once
#include "app_types.h"
void effect_begin(app_t *a);
void effect_advance(app_t *a, uint32_t elapsed);
uint16_t effect_light(const app_t *a); // 0..1000 phần nghìn

void effect_speed(app_t *a, unsigned speed);
