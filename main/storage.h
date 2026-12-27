#pragma once
#include "app_types.h"
typedef struct {
    settings_t saved;
    bool exists, dirty;
    uint32_t changed;
} store_t;
typedef enum { STORE_OK, STORE_EMPTY, STORE_BAD, STORE_ERROR } store_result_t;
store_result_t store_load(store_t *s, settings_t *cfg);
void store_changed(store_t *s, settings_t cfg, uint32_t now);
bool store_due(const store_t *s, uint32_t now);
bool store_save(store_t *s, settings_t cfg);
bool store_factory(store_t *s);
// Adapter dùng NVS trên ESP32, bộ nhớ giả trong unit test.
store_result_t blob_read(settings_t *cfg);
bool blob_write(const settings_t *cfg); // NULL chỉ xóa khóa cấu hình V6
