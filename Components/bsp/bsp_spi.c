/**
 * @file    bsp_spi.c
 * @brief   STM32H5xx HAL implementation of bsp_spi.h.
 *
 * Owns SPI peripheral initialization (via board_config.h), blocking/DMA
 * transmission, and DMA Tx-complete ISR dispatch.
 *
 * @author  Nguyen Tiem
 * @date    2026
 * @copyright Copyright (c) 2026 Nguyen Tiem. All rights reserved.
 */

#include "bsp_spi.h"
#include "bsp_hw_stm32.h"

typedef struct {
    SPI_HandleTypeDef *hspi;
    SPI_TypeDef *instance;
    uint32_t prescaler;
    uint32_t timeout_ms;
} bsp_spi_map_t;

static const bsp_spi_map_t s_spi_map[BSP_SPI_COUNT] = {
    [BSP_SPI_LCD] = {
        .hspi       = BOARD_LCD_SPI,
        .instance   = BOARD_LCD_SPI_INSTANCE,
        .prescaler  = BOARD_LCD_SPI_PRESCALER,
        .timeout_ms = BOARD_LCD_SPI_TIMEOUT_MS,
    },
};

static bsp_spi_tx_cplt_cb_t s_tx_cplt_cb[BSP_SPI_COUNT] = { NULL };

bool bsp_spi_init(bsp_spi_t bus)
{
    if (bus >= BSP_SPI_COUNT) {
        return false;
    }

    const bsp_spi_map_t *m = &s_spi_map[bus];
    SPI_HandleTypeDef *hspi = m->hspi;

    s_tx_cplt_cb[bus] = NULL;

    hspi->Instance                        = m->instance;
    hspi->Init.Mode                       = SPI_MODE_MASTER;
    hspi->Init.Direction                  = SPI_DIRECTION_2LINES;
    hspi->Init.DataSize                   = SPI_DATASIZE_8BIT;
    hspi->Init.CLKPolarity                = SPI_POLARITY_LOW;
    hspi->Init.CLKPhase                   = SPI_PHASE_1EDGE;
    hspi->Init.NSS                        = SPI_NSS_SOFT;
    hspi->Init.BaudRatePrescaler          = m->prescaler;
    hspi->Init.FirstBit                   = SPI_FIRSTBIT_MSB;
    hspi->Init.TIMode                     = SPI_TIMODE_DISABLE;
    hspi->Init.CRCCalculation             = SPI_CRCCALCULATION_DISABLE;
    hspi->Init.CRCPolynomial              = 0x7U;
    hspi->Init.NSSPMode                   = SPI_NSS_PULSE_DISABLE;
    hspi->Init.NSSPolarity                = SPI_NSS_POLARITY_LOW;
    hspi->Init.FifoThreshold              = SPI_FIFO_THRESHOLD_01DATA;
    hspi->Init.MasterSSIdleness           = SPI_MASTER_SS_IDLENESS_00CYCLE;
    hspi->Init.MasterInterDataIdleness    = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
    hspi->Init.MasterReceiverAutoSusp     = SPI_MASTER_RX_AUTOSUSP_DISABLE;
    hspi->Init.MasterKeepIOState          = SPI_MASTER_KEEP_IO_STATE_DISABLE;
    hspi->Init.IOSwap                     = SPI_IO_SWAP_DISABLE;
    hspi->Init.ReadyMasterManagement      = SPI_RDY_MASTER_MANAGEMENT_INTERNALLY;
    hspi->Init.ReadyPolarity              = SPI_RDY_POLARITY_HIGH;

    return HAL_SPI_Init(hspi) == HAL_OK;
}

void bsp_spi_set_tx_cplt_cb(bsp_spi_t bus, bsp_spi_tx_cplt_cb_t cb)
{
    if (bus < BSP_SPI_COUNT) {
        s_tx_cplt_cb[bus] = cb;
    }
}

bool bsp_spi_tx(bsp_spi_t bus, const uint8_t *data, uint16_t len)
{
    if ((bus >= BSP_SPI_COUNT) || (data == NULL) || (len == 0U)) {
        return false;
    }

    return HAL_SPI_Transmit(s_spi_map[bus].hspi, (uint8_t *)data, len, s_spi_map[bus].timeout_ms) == HAL_OK;
}

bool bsp_spi_tx_dma(bsp_spi_t bus, const uint8_t *data, uint16_t len)
{
    if ((bus >= BSP_SPI_COUNT) || (data == NULL) || (len == 0U)) {
        return false;
    }

    return HAL_SPI_Transmit_DMA(s_spi_map[bus].hspi, (uint8_t *)data, len) == HAL_OK;
}

void bsp_spi_tx_cplt_isr(void *hw_handle)
{
    for (uint32_t i = 0U; i < (uint32_t)BSP_SPI_COUNT; i++) {
        if ((s_spi_map[i].hspi == hw_handle) && (s_tx_cplt_cb[i] != NULL)) {
            s_tx_cplt_cb[i]();
            break;
        }
    }
}
