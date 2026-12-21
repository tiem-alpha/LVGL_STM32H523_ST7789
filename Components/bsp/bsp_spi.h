/**
 * @file    bsp_spi.h
 * @brief   Platform-independent SPI bus abstraction for board peripherals.
 *
 * Provides blocking and DMA-based SPI transmit APIs indexed by logical
 * bsp_spi_t channels mapped in board_config.h.
 *
 * @author  Nguyen Tiem
 * @date    2026
 * @copyright Copyright (c) 2026 Nguyen Tiem. All rights reserved.
 */

#ifndef BSP_SPI_H
#define BSP_SPI_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

/** @brief Logical SPI channels configured on the board. */
typedef enum {
    BSP_SPI_LCD = 0, /**< SPI channel connected to the display panel. */
    BSP_SPI_COUNT    /**< Total number of configured SPI channels. */
} bsp_spi_t;

/** @brief Callback invoked from ISR context when a DMA transmit completes. */
typedef void (*bsp_spi_tx_cplt_cb_t)(void);

/**
 * @brief Initialize the hardware SPI peripheral, SCK/MISO/MOSI pins, and DMA for a logical channel.
 * @param bus Logical SPI channel.
 * @return true on success, false on error.
 */
bool bsp_spi_init(bsp_spi_t bus);

/**
 * @brief Register a DMA transmit-complete callback for a logical SPI channel.
 * @param bus Logical SPI channel.
 * @param cb  Callback function pointer (invoked in ISR context).
 */
void bsp_spi_set_tx_cplt_cb(bsp_spi_t bus, bsp_spi_tx_cplt_cb_t cb);

/**
 * @brief Perform a blocking SPI transmit.
 * @param bus  Logical SPI channel.
 * @param data Pointer to transmit buffer.
 * @param len  Number of bytes to transmit (1..65535).
 * @return true on success, false on error or timeout.
 */
bool bsp_spi_tx(bsp_spi_t bus, const uint8_t *data, uint16_t len);

/**
 * @brief Start a non-blocking SPI DMA transmit.
 * @param bus  Logical SPI channel.
 * @param data Pointer to transmit buffer (must remain valid until callback).
 * @param len  Number of bytes to transmit (1..65535).
 * @return true if DMA started successfully, false otherwise.
 */
bool bsp_spi_tx_dma(bsp_spi_t bus, const uint8_t *data, uint16_t len);

/**
 * @brief Forward vendor SPI Tx-complete ISR handle here (e.g. HAL_SPI_TxCpltCallback).
 * @param hw_handle Opaque pointer to the vendor SPI handle (e.g. SPI_HandleTypeDef *).
 */
void bsp_spi_tx_cplt_isr(void *hw_handle);

#ifdef __cplusplus
}
#endif

#endif /* BSP_SPI_H */
