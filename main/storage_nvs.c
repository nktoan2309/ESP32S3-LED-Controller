#include "storage.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"

#define NAMESPACE_V6 "hust_dual_v6b"
#define KEY_V6 "settings"
static bool initialized;

static esp_err_t open_store(nvs_open_mode_t mode, nvs_handle_t *handle)
{
    if (!initialized) {
        esp_err_t err = nvs_flash_init();
        if (err != ESP_OK) {
            ESP_LOGE("V6B", "NVS init: %s, partition preserved", esp_err_to_name(err));
            return err;
        }
        initialized = true;
    }
    return nvs_open(NAMESPACE_V6, mode, handle);
}

store_result_t blob_read(settings_t *cfg)
{
    nvs_handle_t handle;
    size_t len = sizeof(*cfg);
    esp_err_t err = open_store(NVS_READONLY, &handle);
    if (err == ESP_OK) {
        err = nvs_get_blob(handle, KEY_V6, cfg, &len);
        nvs_close(handle);
    }
    if (err == ESP_ERR_NVS_NOT_FOUND)
        return STORE_EMPTY;
    if (err == ESP_ERR_NVS_INVALID_LENGTH || err == ESP_ERR_NVS_TYPE_MISMATCH)
        return STORE_BAD;
    if (err != ESP_OK)
        return STORE_ERROR;
    return len == sizeof(*cfg) ? STORE_OK : STORE_BAD;
}

bool blob_write(const settings_t *cfg)
{
    nvs_handle_t handle;
    esp_err_t err = open_store(NVS_READWRITE, &handle);
    if (err != ESP_OK)
        return false;
    err = cfg ? nvs_set_blob(handle, KEY_V6, cfg, sizeof(*cfg)) : nvs_erase_key(handle, KEY_V6);
    if (!cfg && err == ESP_ERR_NVS_NOT_FOUND)
        err = ESP_OK;
    else if (err == ESP_OK)
        err = nvs_commit(handle);
    nvs_close(handle);
    return err == ESP_OK;
}
