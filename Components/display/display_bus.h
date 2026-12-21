/**
 * @file    display_bus.h
 * @brief   Abstract static display bus interface for LCD/OLED panel drivers.
 *
 * Decouples display controller drivers (e.g. ST7789, ILI9341, SSD1306) from
 * the physical transport protocol (SPI, 8080 parallel, I2C).
 *
 * @author  Nguyen Tiem
 * @date    2026
 * @copyright Copyright (c) 2026 Nguyen Tiem. All rights reserved.
 */

#ifndef DISPLAY_BUS_H
#define DISPLAY_BUS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** @brief Status codes returned by display bus operations. */
typedef enum {
    DISPLAY_BUS_OK = 0,          /**< Operation completed successfully. */
    DISPLAY_BUS_ERR = -1,        /**< Transport error. */
    DISPLAY_BUS_BUSY = -2,       /**< Bus is busy with an ongoing DMA transfer. */
    DISPLAY_BUS_INVALID_ARG = -3 /**< Invalid argument passed to bus API. */
} display_bus_status_t;

/**
 * @brief Callback invoked when an asynchronous bus transfer finishes.
 * @param user_data User-defined context pointer.
 */
typedef void (*display_bus_tx_cplt_cb_t)(void *user_data);

/**
 * @brief Initialize the display bus state and underlying hardware port.
 * @return DISPLAY_BUS_OK on success.
 */
display_bus_status_t display_bus_init(void);

/**
 * @brief Send a single 8-bit command byte to the display controller (blocking).
 * @param cmd Command byte.
 * @return DISPLAY_BUS_OK on success, DISPLAY_BUS_BUSY, or DISPLAY_BUS_ERR.
 */
display_bus_status_t display_bus_write_command(uint8_t cmd);

/**
 * @brief Send a data buffer to the display controller (blocking).
 * @param data Pointer to data buffer.
 * @param len  Number of bytes to transmit.
 * @return DISPLAY_BUS_OK on success, or an error code.
 */
display_bus_status_t display_bus_write_data(const uint8_t *data, size_t len);

/**
 * @brief Start an asynchronous (DMA) data transfer to the display controller.
 * @param data Pointer to data buffer (must remain valid until completion callback).
 * @param len  Number of bytes to transmit (automatically chunked if > 65535).
 * @return DISPLAY_BUS_OK if started, DISPLAY_BUS_BUSY, or an error code.
 */
display_bus_status_t display_bus_transfer(const uint8_t *data, size_t len);

/**
 * @brief Check if an asynchronous bus transfer is currently active.
 * @return true if busy, false otherwise.
 */
bool display_bus_is_busy(void);

/**
 * @brief Register a completion callback for display_bus_transfer().
 * @param cb        Callback function (called from DMA ISR context).
 * @param user_data Context pointer forwarded to @p cb.
 */
void display_bus_set_tx_cplt_cb(display_bus_tx_cplt_cb_t cb, void *user_data);

/**
 * @brief Drive the display hardware reset line.
 * @param active true to assert reset, false to release reset.
 */
void display_bus_set_reset(bool active);

/**
 * @brief Control the display backlight line.
 * @param on true to enable backlight, false to disable.
 */
void display_bus_set_backlight(bool on);

/**
 * @brief Blocking millisecond delay.
 * @param ms Delay duration in milliseconds.
 */
void display_bus_delay_ms(uint32_t ms);

#ifdef __cplusplus
}
#endif

#endif /* DISPLAY_BUS_H */
