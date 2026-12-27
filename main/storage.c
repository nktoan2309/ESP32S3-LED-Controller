#include "storage.h"
#include "app_fsm.h"
#include <string.h>
_Static_assert(sizeof(settings_t) == 7, "V6B storage format");

store_result_t store_load(store_t *s, settings_t *cfg)
{
    settings_t data = {0};
    store_result_t result = blob_read(&data);
    if (result == STORE_ERROR)
        return result;
    if (result == STORE_OK && !valid_settings(data))
        result = STORE_BAD;
    *cfg = result == STORE_OK ? data : defaults();
    *s = (store_t){.exists = result == STORE_OK, .saved = *cfg};
    return result;
}
void store_changed(store_t *s, settings_t cfg, uint32_t now)
{
    s->dirty = memcmp(&s->saved, &cfg, sizeof(cfg)) != 0;
    s->changed = now;
}
bool store_due(const store_t *s, uint32_t now)
{
    return s->dirty && now - s->changed >= SAVE_MS;
}
bool store_save(store_t *s, settings_t cfg)
{
    if (!valid_settings(cfg))
        return false;
    if ((!s->exists || memcmp(&s->saved, &cfg, sizeof(cfg))) && !blob_write(&cfg))
        return false;
    *s = (store_t){.exists = true, .saved = cfg};
    return true;
}
bool store_factory(store_t *s)
{
    s->dirty = false;
    if (!blob_write(NULL))
        return false;
    *s = (store_t){.saved = defaults()};
    return true;
}
