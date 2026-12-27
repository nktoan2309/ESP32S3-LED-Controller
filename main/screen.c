#include "outputs.h"
uint8_t glyph(char c)
{
    static const uint8_t digits[] = {0xc0, 0xf9, 0xa4, 0xb0, 0x99, 0x92, 0x82, 0xf8, 0x80, 0x90};
    if (c >= '0' && c <= '9')
        return digits[c - '0'];
    switch (c) {
    case 'F':
        return 0x8e;
    case 'S':
        return 0x92;
    case 'H':
        return 0x89;
    case 'I':
        return 0xf9;
    case 'A':
        return 0x88;
    case 'U':
        return 0xc1;
    case 'P':
        return 0x8c;
    default:
        return 0xff;
    }
}

frame_t screen(const app_t *a, char text[3])
{
    int value = a->test_pair >= 0 ? a->test_pair : a->cycles;
    text[0] = '0' + value / 10;
    text[1] = '0' + value % 10;
    text[2] = 0;
    if (!a->cfg.display) {
        text[0] = text[1] = ' ';
    } else if (a->test_pair < 0) {
        if (a->notice[0]) {
            text[0] = a->notice[0];
            text[1] = a->notice[1];
        } else if (a->state == PAUSED) {
            text[0] = 'P';
            text[1] = 'A';
        } else if (a->state == IDLE)
            text[0] = text[1] = '0';
    }
    return (frame_t){{glyph(text[0]), glyph(text[1])}, a->mask, a->cfg.display};
}
