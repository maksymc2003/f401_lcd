#include "us_utils.h"

#include "stm32f4xx_hal.h"

extern uint32_t SystemCoreClock;

uint32_t us_get_micros(void) 
{
    uint32_t ms, val, load;

    do 
    {
        ms = HAL_GetTick();
        val = SysTick->VAL;
        load = SysTick->LOAD;
    } 
    while (ms != HAL_GetTick());

    uint32_t elapsed_ticks = load - val;

    uint32_t ticks_per_us = SystemCoreClock / 1000000;

    return (ms * 1000) + (elapsed_ticks / ticks_per_us);
}

void us_delay(uint32_t us) 
{
    uint32_t start = us_get_micros();
    while ((us_get_micros() - start) < us);
}