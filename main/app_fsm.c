#include "app_fsm.h"
#include "effect_engine.h"

settings_t defaults(void)
{
    return (settings_t){CONFIG_VERSION, 1, 1, MAX_LIGHT, 0, 1, 100};
}

bool valid_command(command_t cmd)
{
    int n = cmd.value;
    switch (cmd.action) {
    case MODE:
        return n >= 1 && n <= MODE_COUNT;
    case SPEED:
        return n >= 1 && n <= SPEED_COUNT;
    case SCREEN_LIGHT:
    case BRIGHTNESS:
        return n >= 0 && n <= MAX_LIGHT && n % BRIGHTNESS_STEP == 0;
    case TEST_PAIR:
        return n >= 0 && n < 100;
    case AUTO:
    case DISPLAY:
        return n == 0 || n == 1;
    default:
        return cmd.action > CMD_INVALID && cmd.action <= TEST_END && n == 0;
    }
}

bool valid_settings(settings_t c)
{
    return c.version == CONFIG_VERSION && valid_command((command_t){MODE, c.mode}) &&
           valid_command((command_t){SPEED, c.speed}) &&
           valid_command((command_t){BRIGHTNESS, c.brightness}) && c.automatic <= 1 && c.display <= 1 &&
           valid_command((command_t){SCREEN_LIGHT, c.screen});
}

const char *state_name(state_t state)
{
    return state == IDLE ? "IDLE" : state == RUNNING ? "RUNNING" : "PAUSED";
}

void app_init(app_t *a, settings_t cfg, uint32_t now)
{
    if (!valid_settings(cfg))
        cfg = defaults();
    *a = (app_t){.state = IDLE, .test_pair = -1, .cfg = cfg, .mode = cfg.mode, .last_ms = now};
    effect_begin(a);
}

void app_advance(app_t *a, uint32_t now)
{
    uint32_t elapsed = now - a->last_ms; // phép trừ unsigned qua vòng 32 bit
    a->last_ms = now;
    if (now - a->notice_ms >= 2000)
        a->notice[0] = 0;
    if (a->state != RUNNING)
        return;
    if (a->cfg.automatic) {
        uint64_t total = (uint64_t)a->auto_ms + elapsed;
        a->auto_ms = total % AUTO_MS;
        if (total >= AUTO_MS) {
            a->mode = (a->mode - 1 + total / AUTO_MS) % MODE_COUNT + 1;
            effect_begin(a);
            elapsed = a->auto_ms;
        }
    }
    effect_advance(a, elapsed);
}

bool app_command(app_t *a, command_t cmd)
{
    if (!valid_command(cmd))
        return false;
    if (cmd.action == TOGGLE_RUN)
        cmd.action = a->state == IDLE ? START : a->state == RUNNING ? PAUSE : RESUME;
    if (cmd.action == TOGGLE_DISPLAY)
        cmd = (command_t){DISPLAY, !a->cfg.display};
    if (cmd.action == TOGGLE_AUTO)
        cmd = (command_t){AUTO, !a->cfg.automatic};
    if (cmd.action == NEXT_MODE)
        cmd = (command_t){MODE, a->mode % MODE_COUNT + 1};
    if (cmd.action == NEXT_SPEED)
        cmd = (command_t){SPEED, a->cfg.speed % SPEED_COUNT + 1};
    if (cmd.action == NEXT_LIGHT)
        cmd = (command_t){BRIGHTNESS, a->cfg.brightness % MAX_LIGHT + BRIGHTNESS_STEP};
    char left = 0, right = 0;
    switch (cmd.action) {
    case START:
        if (a->state != IDLE)
            return false;
        a->state = RUNNING;
        effect_begin(a);
        break;
    case PAUSE:
        if (a->state != RUNNING)
            return false;
        a->state = PAUSED;
        break;
    case RESUME:
        if (a->state != PAUSED)
            return false;
        a->state = RUNNING;
        break;
    case MODE:
        if (a->mode != cmd.value) {
            a->mode = cmd.value;
            effect_begin(a);
        }
        a->cfg.mode = a->mode;
        a->auto_ms = 0;
        left = 'F';
        right = '0' + a->mode;
        break;
    case SPEED:
        effect_speed(a, cmd.value);
        left = 'S';
        right = '0' + cmd.value;
        break;
    case BRIGHTNESS:
    case SCREEN_LIGHT:
        if (cmd.action == BRIGHTNESS)
            a->cfg.brightness = cmd.value;
        else
            a->cfg.screen = cmd.value;
        left = cmd.value == 100 ? 'H' : '0' + cmd.value / 10;
        right = cmd.value == 100 ? 'I' : '0' + cmd.value % 10;
        break;
    case AUTO:
        if (a->cfg.automatic != cmd.value)
            a->auto_ms = 0;
        a->cfg.automatic = cmd.value;
        if (cmd.value) {
            left = 'A';
            right = 'U';
        } else {
            if (a->mode != a->cfg.mode) {
                a->mode = a->cfg.mode;
                effect_begin(a);
            }
            left = 'F';
            right = '0' + a->mode;
        }
        break;
    case DISPLAY:
        a->cfg.display = cmd.value;
        a->notice[0] = 0;
        break;
    case TEST_PAIR:
        a->test_pair = cmd.value;
        break;
    case TEST_END:
        a->test_pair = -1;
        a->notice[0] = 0;
        break;
    case RESET:
    case FACTORY_RESET: {
        settings_t cfg = defaults();
        if (cmd.action == RESET) {
            cfg.brightness = a->cfg.brightness;
            cfg.screen = a->cfg.screen;
        }
        app_init(a, cfg, a->last_ms);
        break;
    }
    default:
        return false;
    }
    if (left) {
        a->notice[0] = left;
        a->notice[1] = right;
        a->notice_ms = a->last_ms;
    }
    return true;
}
