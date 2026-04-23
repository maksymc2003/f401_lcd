#include "seg7.h"

#include "stm32f4xx_hal.h"

static const uint8_t seg7_digits_lut[] = 
{
    0b1000000, // 0
    0b1111001, // 1
    0b0100100, // 2
    0b0110000, // 3
    0b0011001, // 4
    0b0010010, // 5
    0b0000010, // 6
    0b1111000, // 7
    0b0000000, // 8
    0b0010000, // 9
    0b0001000, // A
    0b0000011, // b
    0b1000110, // C
    0b0100001, // d
    0b0000110, // E
    0b0001110, // F
};

static uint8_t seg7_display_data[SEG7_DIGITS_COUNT];
static uint8_t seg7_current_digit = 0;

static uint32_t seg7_last_tick;

static void _seg7_clear_segments(void)
{
    SEG7_SEGMENTS_PORT->BSRR = 0b1111111 << SEG7_SEGMENTS_FIRST_PIN;
}

static void _seg7_set_segments(uint8_t segments)
{
    SEG7_SEGMENTS_PORT->BSRR = (~segments << SEG7_SEGMENTS_FIRST_PIN) << 16U;
}

static void _seg7_clear_digits(void)
{
    SEG7_DIGITS_PORT->BSRR = 0b1111 << SEG7_DIGITS_FIRST_PIN;
}

static void _seg7_set_digits(uint8_t digits)
{
    SEG7_DIGITS_PORT->BSRR = (digits << SEG7_DIGITS_FIRST_PIN) << 16U;
}

static uint32_t _seg7_get_tick()
{
    return HAL_GetTick();
}

void seg7_set_digit(uint8_t idx, uint8_t number)
{
    if(idx > SEG7_DIGITS_COUNT) return;
    if(number > 15) return;

    seg7_display_data[idx] = number;
}

void seg7_set_number(uint16_t number)
{
    uint32_t div = 1;

    for (uint8_t i = 0; i < SEG7_DIGITS_COUNT; i++)
    {
        seg7_display_data[i] = (number / (div) % 10);
        div *= 10;
    }
}

void seg7_process(void)
{
    if(_seg7_get_tick() - seg7_last_tick >= SEG7_MULTIPLEX_DELAY)
    {
        _seg7_clear_digits();
        _seg7_clear_segments();

        _seg7_set_segments(seg7_digits_lut[seg7_display_data[seg7_current_digit]]);
        _seg7_set_digits(1 << seg7_current_digit);

        seg7_current_digit = (seg7_current_digit + 1) % SEG7_DIGITS_COUNT;

        seg7_last_tick = _seg7_get_tick();
    }
}