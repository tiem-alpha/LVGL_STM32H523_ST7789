/**
 * @file    display.h
 * @brief   High-level static display driver interface.
 *
 * Provides a hardware- and controller-agnostic API for upper layers
 * (application, LVGL port) using compile-time driver selection configured
 * in board_config.h.
 *
 * @author  Nguyen Tiem
 * @date    2026
 * @copyright Copyright (c) 2026 Nguyen Tiem. All rights reserved.
 */

#ifndef DISPLAY_H
#define DISPLAY_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** @brief Status codes returned by display operations. */
typedef enum {
    DISPLAY_OK = 0,          /**< Operation completed successfully. */
    DISPLAY_ERR = -1,        /**< Generic hardware or bus error. */
    DISPLAY_BUSY = -2,       /**< Display bus is busy with an ongoing transfer. */
    DISPLAY_INVALID_ARG = -3 /**< One or more arguments are invalid. */
} display_status_t;

/** @brief Display orientation angles (clockwise). */
typedef enum {
    DISPLAY_ROTATION_0 = 0,   /**< 0 degrees (portrait default). */
    DISPLAY_ROTATION_90 = 1,  /**< 90 degrees clockwise. */
    DISPLAY_ROTATION_180 = 2, /**< 180 degrees. */
    DISPLAY_ROTATION_270 = 3  /**< 270 degrees clockwise. */
} display_rotation_t;

/**
 * @brief Callback invoked when an asynchronous region transfer completes.
 * @param user_data User-defined context pointer registered via display_set_tx_cplt_cb().
 */
typedef void (*display_tx_cplt_cb_t)(void *user_data);

/**
 * @brief Initialize the underlying display bus and LCD controller.
 * @return DISPLAY_OK on success, or a negative display_status_t error code.
 */
display_status_t display_init(void);

/**
 * @brief Draw a rectangular pixel region synchronously (blocking).
 * @param x    Left X coordinate in pixels.
 * @param y    Top Y coordinate in pixels.
 * @param w    Region width in pixels.
 * @param h    Region height in pixels.
 * @param data Pointer to RGB565 big-endian pixel buffer.
 * @param len  Buffer length in bytes (must be >= w * h * 2).
 * @return DISPLAY_OK on success, or an error code.
 */
display_status_t display_draw_region(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data, size_t len);

/**
 * @brief Draw a rectangular pixel region asynchronously using DMA.
 * @param x    Left X coordinate in pixels.
 * @param y    Top Y coordinate in pixels.
 * @param w    Region width in pixels.
 * @param h    Region height in pixels.
 * @param data Pointer to RGB565 big-endian pixel buffer (must stay valid until callback).
 * @param len  Buffer length in bytes.
 * @return DISPLAY_OK if transfer started, DISPLAY_BUSY if DMA is active, or an error code.
 */
display_status_t display_draw_region_async(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data, size_t len);

/**
 * @brief Set display rotation and update active width/height and offsets.
 * @param rotation Desired orientation.
 * @return DISPLAY_OK on success, or DISPLAY_INVALID_ARG / bus error.
 */
display_status_t display_set_rotation(display_rotation_t rotation);

/**
 * @brief Enter or exit low-power sleep mode.
 * @param enter true to enter sleep mode (backlight off), false to wake up.
 * @return DISPLAY_OK on success, or an error code.
 */
display_status_t display_sleep(bool enter);

/**
 * @brief Control display backlight state.
 * @param on true to turn backlight on, false to turn off.
 * @return DISPLAY_OK on success.
 */
display_status_t display_set_backlight(bool on);

/**
 * @brief Enable or disable color inversion (required by most IPS panels).
 * @param invert true to invert colors, false for normal mode.
 * @return DISPLAY_OK on success, or an error code.
 */
display_status_t display_invert_colors(bool invert);

/**
 * @brief Fill a rectangular area with a solid RGB565 color (blocking).
 * @param x      Left X coordinate in pixels.
 * @param y      Top Y coordinate in pixels.
 * @param w      Rectangle width in pixels.
 * @param h      Rectangle height in pixels.
 * @param rgb565 Solid color value in RGB565 format.
 * @return DISPLAY_OK on success, or an error code.
 */
display_status_t display_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565);

/**
 * @brief Check whether an asynchronous display transfer is currently in progress.
 * @return true if busy, false if idle.
 */
bool display_is_busy(void);

/**
 * @brief Register a callback for asynchronous transfer completion.
 * @param cb        Callback function pointer (may be invoked from ISR context).
 * @param user_data Context pointer passed back to @p cb.
 */
void display_set_tx_cplt_cb(display_tx_cplt_cb_t cb, void *user_data);

/**
 * @brief Get current active display width in pixels (accounts for rotation).
 * @return Active width in pixels.
 */
uint16_t display_get_width(void);

/**
 * @brief Get current active display height in pixels (accounts for rotation).
 * @return Active height in pixels.
 */
uint16_t display_get_height(void);

#ifdef __cplusplus
}
#endif

#endif /* DISPLAY_H */
