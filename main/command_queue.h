#pragma once
#include "app_types.h"
// Một producer UART và một consumer Control. Bên gọi giữ spinlock khi chia sẻ.
typedef struct {
    command_t items[QUEUE_LEN];
    unsigned head, used, drops;
} inbox_t;
bool inbox_push(inbox_t *q, command_t cmd);
bool inbox_pop(inbox_t *q, command_t *cmd);
