/**
 * @file    bsp_spi.c
 * @brief   STM32H5xx HAL implementation of bsp_spi.h.
 *
 * Translates portable bsp_spi_config_t parameters into STM32H5 SPI peripheral
 * registers, manages blocking/DMA transmit, and dispatches DMA completion ISRs.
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
    uint32_t default_prescaler;
    uint32_t timeout_ms;
} bsp_spi_map_t;

static const bsp_spi_map_t s_spi_map[BSP_SPI_COUNT] = {
    [BSP_SPI_LCD] = {
        .hspi              = BOARD_LCD_SPI,
        .instance          = BOARD_LCD_SPI_INSTANCE,
        .default_prescaler = BOARD_LCD_SPI_PRESCALER,
        .timeout_ms        = BOARD_LCD_SPI_TIMEOUT_MS,
    },
};

static bsp_spi_tx_cplt_cb_t s_tx_cplt_cb[BSP_SPI_COUNT] = { NULL };

static uint32_t compute_prescaler(uint32_t target_hz, uint32_t fallback_prescaler)
{
    if (target_hz == 0U) {
        return fallback_prescaler;
    }

    uint32_t src_hz = HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_SPI1);
    if (src_hz == 0U) {
        return fallback_prescaler;
    }

    static const uint32_t prescalers[] = {
        SPI_BAUDRATEPRESCALER_2,
        SPI_BAUDRATEPRESCALER_4,
        SPI_BAUDRATEPRESCALER_8,
        SPI_BAUDRATEPRESCALER_16,
        SPI_BAUDRATEPRESCALER_32,
        SPI_BAUDRATEPRESCALER_64,
        SPI_BAUDRATEPRESCALER_128,
        SPI_BAUDRATEPRESCALER_256,
    };

    for (uint32_t i = 0U; i < ARRAY_SIZE(prescalers); i++) {
        uint32_t div = 2U << i;
        if ((src_hz / div) <= target_hz) {
            return prescalers[i];
        }
    }

    return SPI_BAUDRATEPRESCALER_256;
}

bool bsp_spi_init(bsp_spi_t bus, const bsp_spi_config_t *cfg)
{
    if (bus >= BSP_SPI_COUNT) {
        return false;
    }

    const bsp_spi_map_t *m = &s_spi_map[bus];
    SPI_HandleTypeDef *hspi = m->hspi;

    bsp_spi_mode_t mode        = (cfg != NULL) ? cfg->mode      : BSP_SPI_MODE_0;
    bsp_spi_bit_order_t order  = (cfg != NULL) ? cfg->order     : BSP_SPI_BIT_ORDER_MSB;
    uint8_t data_bits          = ((cfg != NULL) && (cfg->data_bits != 0U)) ? cfg->data_bits : 8U;
    uint32_t target_hz         = (cfg != NULL) ? cfg->clock_hz  : 0U;

    s_tx_cplt_cb[bus] = NULL;

    hspi->Instance                     = m->instance;
    hspi->Init.Mode                    = SPI_MODE_MASTER;
    hspi->Init.Direction               = SPI_DIRECTION_2LINES;
    hspi->Init.DataSize                = (data_bits == 16U) ? SPI_DATASIZE_16BIT : SPI_DATASIZE_8BIT;
    hspi->Init.CLKPolarity             = ((mode == BSP_SPI_MODE_2) || (mode == BSP_SPI_MODE_3))
                                             ? SPI_POLARITY_HIGH : SPI_POLARITY_LOW;
    hspi->Init.CLKPhase                = ((mode == BSP_SPI_MODE_1) || (mode == BSP_SPI_MODE_3))
                                             ? SPI_PHASE_2EDGE : SPI_PHASE_1EDGE;
    hspi->Init.NSS                     = SPI_NSS_SOFT;
    hspi->Init.BaudRatePrescaler       = compute_prescaler(target_hz, m->default_prescaler);
    hspi->Init.FirstBit                = (order == BSP_SPI_BIT_ORDER_LSB)
                                             ? SPI_FIRSTBIT_LSB : SPI_FIRSTBIT_MSB;
    hspi->Init.TIMode                  = SPI_TIMODE_DISABLE;
    hspi->Init.CRCCalculation          = SPI_CRCCALCULATION_DISABLE;
    hspi->Init.CRCPolynomial           = 0x7U;
    hspi->Init.NSSPMode                = SPI_NSS_PULSE_DISABLE;
    hspi->Init.NSSPolarity             = SPI_NSS_POLARITY_LOW;
    hspi->Init.FifoThreshold           = SPI_FIFO_THRESHOLD_01DATA;
    hspi->Init.MasterSSIdleness        = SPI_MASTER_SS_IDLENESS_00CYCLE;
    hspi->Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
    hspi->Init.MasterReceiverAutoSusp  = SPI_MASTER_RX_AUTOSUSP_DISABLE;
    hspi->Init.MasterKeepIOState       = SPI_MASTER_KEEP_IO_STATE_DISABLE;
    hspi->Init.IOSwap                  = SPI_IO_SWAP_DISABLE;
    hspi->Init.ReadyMasterManagement   = SPI_RDY_MASTER_MANAGEMENT_INTERNALLY;
    hspi->Init.ReadyPolarity           = SPI_RDY_POLARITY_HIGH;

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
