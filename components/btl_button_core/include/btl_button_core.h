#pragma once
#include <stdbool.h>
#include <stdint.h>

enum { BTL_DEBOUNCE_MS = 30, BTL_HOLD_MS = 2000 };
typedef enum { BTL_NONE, BTL_SHORT, BTL_LONG } btl_press_t;
typedef struct {
    bool down;
    uint32_t since;
} btl_edge_t;
typedef struct {
    bool stable, fired, blocked;
    uint32_t start;
    btl_edge_t observed;
} btl_button_t;

// Only the adapter uses blocked for simultaneous key suppression.
btl_press_t btl_button_update(btl_button_t *key, btl_edge_t edge, uint32_t now);
