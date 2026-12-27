#pragma once
#include <stdint.h>

enum {
    PIN_DATA = 11,
    PIN_CLOCK = 12,
    PIN_LATCH = 13,
    PIN_OE = 14,
    PIN_OE_SEG = 15,
    PIN_LEFT = 4,
    PIN_RIGHT = 5,
    SW_START = 8,
    SW_MODE = 2,
    SW_SPEED = 10,
    SW_RESET = 18,
    SPI_HZ = 1000000,
    PWM_HZ = 2000,
    PWM_BITS = 10,
    PWM_STEPS = 1 << PWM_BITS,

    TIMER_HZ = 1000000,
    UART_BAUD = 115200
};
#define BUTTON_PINS {SW_START, SW_MODE, SW_SPEED, SW_RESET}
