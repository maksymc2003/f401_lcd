#pragma once

#include <stdint.h>

#define SEG7_SEGMENTS_PORT GPIOA
#define SEG7_SEGMENTS_FIRST_PIN 0

#define SEG7_DIGITS_PORT GPIOB
#define SEG7_DIGITS_FIRST_PIN 12

#define SEG7_DIGITS_COUNT 4

#define SEG7_MULTIPLEX_DELAY 4

void seg7_set_digit(uint8_t idx, uint8_t number);
void seg7_set_number(uint16_t number);

void seg7_process(void);
