/**
 * @file    board_config.h
 * @brief   MCU-independent compile-time board configuration.
 *
 * Contains only pure C macros (display driver selection, panel dimensions,
 * rotation, color inversion) with zero MCU vendor HAL dependencies so that
 * upper layers (display, lvgl_port, ui) remain 100% portable and unit-testable.
 *
 * @author  Nguyen Tiem
 * @date    2026
 * @copyright Copyright (c) 2026 Nguyen Tiem. All rights reserved.
 */

#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

/** @name Display Driver Selection
 *  Enable exactly one display controller driver.
 *  @{ */
#define BOARD_DISPLAY_ST7789        1
/** @} */

/** @name Display Panel Parameters
 *  @{ */
#define BOARD_LCD_WIDTH             240U               /**< Native panel width in pixels. */
#define BOARD_LCD_HEIGHT            240U               /**< Native panel height in pixels. */
#define BOARD_LCD_ROTATION          DISPLAY_ROTATION_0 /**< Default startup rotation. */
#define BOARD_LCD_INVERT_COLORS     true               /**< Enable color inversion (IPS panels). */
/** @} */

#ifdef __cplusplus
}
#endif

#endif /* BOARD_CONFIG_H */
