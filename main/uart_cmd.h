#pragma once
#include "app_types.h"
enum { LINE_MAX_V6 = 48 };
typedef struct {
    char data[LINE_MAX_V6];
    unsigned used;
    bool discard;
} line_t;
bool uart_feed(line_t *line, unsigned char ch, command_t *out);
command_t parse_command(const char *line);
extern const char command_help[];
