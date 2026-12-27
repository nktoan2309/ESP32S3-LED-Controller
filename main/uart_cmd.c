#include "uart_cmd.h"
#include "app_fsm.h"
#include <string.h>
const char command_help[] =
    "help status stats start pause resume reset factory-reset save load\n"
    "mode 1..9 | speed 1..3 | brightness 0/20/40/60/80/100 | auto on/off | display on/off\n"
    "display-brightness 0/20/40/60/80/100 | cycles | scan-stats | timer-stats | test 00..99 | test-end";

command_t parse_command(const char *line)
{
    static const struct {
        const char *word;
        action_t cmd;
    } table[] = {{"help", HELP},
                 {"status", STATUS},
                 {"stats", STATS},
                 {"start", START},
                 {"pause", PAUSE},
                 {"resume", RESUME},
                 {"reset", RESET},
                 {"factory-reset", FACTORY_RESET},
                 {"save", SAVE},
                 {"load", LOAD},
                 {"mode", MODE},
                 {"speed", SPEED},
                 {"brightness", BRIGHTNESS},
                 {"auto", AUTO},
                 {"display", DISPLAY},
                 {"display-brightness", SCREEN_LIGHT},
                 {"cycles", CYCLES},
                 {"scan-stats", SCAN_STATS},
                 {"timer-stats", TIMER_STATS},
                 {"test", TEST_PAIR},
                 {"test-end", TEST_END}};
    command_t bad = {0};
    while (*line == ' ' || *line == '\t')
        ++line;
    size_t len = strcspn(line, " \t");
    action_t op = CMD_INVALID;
    for (unsigned i = 0; i < sizeof(table) / sizeof(table[0]); ++i)
        if (len == strlen(table[i].word) && !strncmp(line, table[i].word, len))
            op = table[i].cmd;
    const char *arg = line + len;
    arg += strspn(arg, " \t");
    size_t n = strcspn(arg, " \t");
    if (arg[n + strspn(arg + n, " \t")])
        return bad;
    int value = 0;
    if (op == AUTO || op == DISPLAY) {
        if (n == 2 && !strncmp(arg, "on", 2))
            value = 1;
        else if (n != 3 || strncmp(arg, "off", 3))
            return bad;
    } else if (op == MODE || op == SPEED || op == BRIGHTNESS || op == SCREEN_LIGHT || op == TEST_PAIR) {
        if (!n || n > 3)
            return bad;
        for (size_t i = 0; i < n; ++i) {
            if (arg[i] < '0' || arg[i] > '9')
                return bad;
            value = value * 10 + arg[i] - '0';
        }
    } else if (n)
        return bad;
    command_t cmd = {op, value};
    return valid_command(cmd) ? cmd : bad;
}

bool uart_feed(line_t *line, unsigned char ch, command_t *out)
{
    if (ch == '\n' || ch == '\r') {
        bool ready = line->used || line->discard;
        line->data[line->used] = 0;
        *out = line->discard ? (command_t){0} : parse_command(line->data);
        *line = (line_t){0};
        return ready;
    }
    if (ch == 8 || ch == 127) {
        if (line->used)
            --line->used;
    } else if (line->used >= LINE_MAX_V6 - 1 || (ch < 32 && ch != '\t') || ch > 126) {
        line->discard = true; // Loại cả dòng, không thực thi prefix hợp lệ
    } else if (!line->discard)
        line->data[line->used++] = (char)ch;
    return false;
}
