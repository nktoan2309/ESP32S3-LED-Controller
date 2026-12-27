#include "btl_button_core.h"

static btl_press_t settle(btl_button_t *key, btl_edge_t edge, uint32_t now)
{
    if (edge.down != key->stable && now - edge.since >= BTL_DEBOUNCE_MS) {
        key->stable = edge.down;
        if (edge.down) {
            key->start = edge.since;
            key->fired = false;
        } else if (!key->fired) {
            // Thả ở 1999 ms vẫn là short dù xác nhận release sau mốc 2 s.
            key->fired = true;
            return edge.since - key->start >= BTL_HOLD_MS ? BTL_LONG : BTL_SHORT;
        }
    }
    if (edge.down && key->stable && !key->fired && now - key->start >= BTL_HOLD_MS) {
        key->fired = true;
        return BTL_LONG;
    }
    return BTL_NONE;
}

btl_press_t btl_button_update(btl_button_t *key, btl_edge_t edge, uint32_t now)
{
    // Nếu cạnh đến giữa hai alarm, xét đoạn mức trước đến chính mốc cạnh mới.
    // Ví dụ LOW từ 101 đến 132 ms vẫn hợp lệ dù alarm cuối ở 130 ms.
    btl_press_t earlier = BTL_NONE;
    if (edge.down != key->observed.down) {
        earlier = settle(key, key->observed, edge.since);
    }
    key->observed = edge;
    btl_press_t current = settle(key, edge, now);
    return earlier ? earlier : current;
}

