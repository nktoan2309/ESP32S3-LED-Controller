#include "button.h"

_Static_assert((int)DEBOUNCE_MS == (int)BTL_DEBOUNCE_MS && (int)HOLD_MS == (int)BTL_HOLD_MS,
               "Button timing mismatch");

static action_t update(button_t *key, edge_t edge, uint32_t now, unsigned i)
{
    static const action_t short_action[] = {TOGGLE_RUN, NEXT_MODE, NEXT_SPEED, RESET};
    static const action_t long_action[] = {TOGGLE_DISPLAY, TOGGLE_AUTO, NEXT_LIGHT, FACTORY_RESET};
    btl_press_t event = btl_button_update(key, edge, now);
    if (event == BTL_LONG)
        return long_action[i];
    return event == BTL_SHORT ? short_action[i] : CMD_INVALID;
}

unsigned button_events(buttons_t *keys, const edge_t raw[KEY_COUNT], uint32_t now, command_t out[KEY_COUNT])
{
    const unsigned r = KEY_COUNT - 1;
    action_t reset = update(&keys->key[r], raw[r], now, r);
    bool priority = keys->key[r].stable || reset != CMD_INVALID;
    unsigned count = 0;
    if (reset)
        out[count++] = (command_t){reset, 0};
    for (unsigned i = 0; i < r; ++i) {
        button_t *key = &keys->key[i];
        action_t event = update(key, raw[i], now, i);
        if (priority && (raw[i].down || key->stable))
            key->blocked = true;
        if (!priority && !key->blocked && event)
            out[count++] = (command_t){event, 0};
        if (!key->stable && !raw[i].down && now - raw[i].since >= DEBOUNCE_MS)
            key->blocked = false;
    }
    return count;
}
