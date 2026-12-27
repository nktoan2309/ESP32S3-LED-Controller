#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app_fsm.h"
#include "button.h"
#include "outputs.h"

static void verify(app_t *app, const char *pair, unsigned left, unsigned right)
{
    char text[3];
    frame_t frame = screen(app, text);
    assert(!strcmp(text, pair) && frame.visible);
    for (int i = 0; i < 2; ++i) {
        uint8_t bytes[2];
        pack(&frame, i, bytes);
        assert(bytes[0] == (i ? right : left) && bytes[1] == app->mask);
    }
    printf("%s %02X %02X\n", text, left, right);
}

int main(void)
{
    app_t app;
    app_init(&app, defaults(), 0);
    buttons_t keys = {0};
    edge_t raw[KEY_COUNT] = {0};
    command_t events[KEY_COUNT];
    const state_t states[] = {RUNNING, PAUSED, RUNNING};
    for (unsigned i = 0; i < 3; ++i) {
        unsigned t = 1000*i+100;
        raw[0]=(edge_t){true,t};
        assert(!button_events(&keys, raw, t+29, events));
        assert(!button_events(&keys, raw, t+30, events));
        raw[0]=(edge_t){false,t+300};
        assert(!button_events(&keys, raw, t+329, events));
        assert(button_events(&keys, raw, t+330, events)==1);
        assert(events[0].action==TOGGLE_RUN && app_command(&app,events[0]));
        assert(app.state==states[i]);
    }
    assert(app_command(&app,(command_t){RESET,0}));
    assert(high_ticks(app.cfg.screen*10u)==0);
    verify(&app,"00",0xc0,0xc0);
    const int numbers[] = {11,25,88,99};
    const unsigned codes[][2]={{0xf9,0xf9},{0xa4,0x92},{0x80,0x80},{0x90,0x90}};
    for (unsigned i=0;i<4;++i) {
        assert(app_command(&app,(command_t){TEST_PAIR,numbers[i]}));
        char s[3]={(char)('0'+numbers[i]/10),(char)('0'+numbers[i]%10),0};
        verify(&app,s,codes[i][0],codes[i][1]);
    }
    assert(app_command(&app,(command_t){TEST_END,0}));
    const command_t commands[]={{MODE,1},{MODE,9},{SPEED,1},{SPEED,3}};
    const char *words[]={"F1","F9","S1","S3"};
    const unsigned bytes[][2]={{0x8e,0xf9},{0x8e,0x90},{0x92,0xf9},{0x92,0xb0}};
    for (unsigned i=0;i<4;++i) {
        assert(app_command(&app,commands[i]));
        verify(&app,words[i],bytes[i][0],bytes[i][1]);
    }
    app_advance(&app,3000);
    assert(app_command(&app,(command_t){START,0}));
    assert(app_command(&app,(command_t){PAUSE,0}));
    verify(&app,"PA",0x8c,0x88);
    assert(app_command(&app,(command_t){AUTO,1}));
    verify(&app,"AU",0x88,0xc1);
    assert(app_command(&app,(command_t){SCREEN_LIGHT,100}));
    verify(&app,"HI",0x89,0xf9);
    puts("Host only: 12 display pairs and 3 short START events OK");
}
