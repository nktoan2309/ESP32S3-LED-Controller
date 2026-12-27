#pragma once
#include "app_types.h"

#include "btl_button_core.h"
typedef btl_edge_t edge_t;
typedef btl_button_t button_t;
typedef struct {
    button_t key[KEY_COUNT];
} buttons_t;
unsigned button_events(buttons_t *keys, const edge_t raw[KEY_COUNT], uint32_t now,
                       command_t out[KEY_COUNT]);
