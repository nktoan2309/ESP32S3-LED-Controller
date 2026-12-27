#pragma once
#include "app_types.h"
void console_init(void);
bool console_next(bool reset, command_t *cmd);
void console_status(const app_t *app);
void console_stats(unsigned alarms, unsigned key_events, bool dirty);
