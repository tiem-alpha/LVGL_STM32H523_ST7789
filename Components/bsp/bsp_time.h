/**
 * @file    bsp_time.h
 * @brief   Platform-independent time and blocking delay abstraction.
 *
 * @author  Nguyen Tiem
 * @date    2026
 * @copyright Copyright (c) 2026 Nguyen Tiem. All rights reserved.
 */

#ifndef BSP_TIME_H
#define BSP_TIME_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/**
 * @brief Blocking delay in milliseconds.
 * @param ms Duration in milliseconds.
 */
void bsp_delay_ms(uint32_t ms);

/**
 * @brief Get monotonic system uptime in milliseconds.
 * @return Current tick count in milliseconds.
 */
uint32_t bsp_get_tick_ms(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_TIME_H */
