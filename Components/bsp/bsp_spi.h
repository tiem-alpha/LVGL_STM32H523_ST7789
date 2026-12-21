/**
 * @file    bsp_spi.h
 * @brief   Platform-independent SPI bus abstraction for board peripherals.
 *
 * Provides MCU-independent SPI configuration (mode, bit order, data width,
 * clock frequency) along with blocking and DMA transmit APIs indexed by
 * logical bsp_spi_t channels.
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

/** @brief Standard SPI clock polarity and phase modes. */
typedef enum {
    BSP_SPI_MODE_0 = 0, /**< CPOL = 0, CPHA = 0 (1st edge). */
    BSP_SPI_MODE_1 = 1, /**< CPOL = 0, CPHA = 1 (2nd edge). */
    BSP_SPI_MODE_2 = 2, /**< CPOL = 1, CPHA = 0 (1st edge). */
    BSP_SPI_MODE_3 = 3  /**< CPOL = 1, CPHA = 1 (2nd edge). */
} bsp_spi_mode_t;

/** @brief SPI frame bit transmission order. */
typedef enum {
    BSP_SPI_BIT_ORDER_MSB = 0, /**< Most significant bit first. */
    BSP_SPI_BIT_ORDER_LSB = 1  /**< Least significant bit first. */
} bsp_spi_bit_order_t;

/** @brief MCU-independent SPI bus configuration parameters. */
typedef struct {
    uint32_t clock_hz;         /**< Desired SPI clock in Hz (0 = use board default prescaler). */
    bsp_spi_mode_t mode;       /**< SPI clock mode (0..3). */
    bsp_spi_bit_order_t order; /**< Bit transmission order (MSB/LSB). */
    uint8_t data_bits;         /**< Frame size in bits (8 or 16; 0 = default 8). */
} bsp_spi_config_t;

/** @brief Callback invoked from ISR context when a DMA transmit completes. */
typedef void (*bsp_spi_tx_cplt_cb_t)(void);

/**
 * @brief Initialize a logical SPI channel with the given portable configuration.
 * @param bus Logical SPI channel.
 * @param cfg Pointer to SPI configuration (NULL uses Mode 0, MSB, 8-bit, board default speed).
 * @return true on success, false on error.
 */
bool bsp_spi_init(bsp_spi_t bus, const bsp_spi_config_t *cfg);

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
