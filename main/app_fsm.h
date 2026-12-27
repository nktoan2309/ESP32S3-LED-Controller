#pragma once
#include "app_types.h"
settings_t defaults(void);
bool valid_settings(settings_t cfg);
bool valid_command(command_t cmd);
void app_init(app_t *a, settings_t cfg, uint32_t now);
void app_advance(app_t *a, uint32_t now);
bool app_command(app_t *a, command_t cmd);
const char *state_name(state_t state);
