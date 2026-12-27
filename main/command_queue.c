#include "command_queue.h"

bool inbox_push(inbox_t *q, command_t cmd)
{
    // RESET loại các thao tác cũ để chúng không bật lại LED sau reset.
    if (cmd.action == RESET || cmd.action == FACTORY_RESET) {
        if (cmd.action == RESET && q->used && q->items[q->head].action == FACTORY_RESET)
            return true;
        q->used = 0;
    }
    if (q->used == QUEUE_LEN) {
        ++q->drops;
        return false;
    }
    q->items[(q->head + q->used) % QUEUE_LEN] = cmd;
    ++q->used;
    return true;
}

bool inbox_pop(inbox_t *q, command_t *cmd)
{
    if (!q->used)
        return false;
    *cmd = q->items[q->head];
    q->head = (q->head + 1) % QUEUE_LEN;
    --q->used;
    return true;
}
