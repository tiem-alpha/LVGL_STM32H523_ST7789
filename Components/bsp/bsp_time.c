/**
 * @file    bsp_time.c
 * @brief   STM32H5xx HAL implementation of bsp_time.h.
 *
 * @author  Nguyen Tiem
 * @date    2026
 * @copyright Copyright (c) 2026 Nguyen Tiem. All rights reserved.
 */

#include "bsp_time.h"
#include "stm32h5xx_hal.h"

void bsp_delay_ms(uint32_t ms)
{
    HAL_Delay(ms);
}

uint32_t bsp_get_tick_ms(void)
{
    return HAL_GetTick();
}
