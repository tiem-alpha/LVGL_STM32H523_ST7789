/**
 * @file    display_bus_spi.c
 * @brief   Portable 4-wire SPI display bus implementation over BSP abstractions.
 *
 * Implements display_bus.h using bsp_spi.h, bsp_gpio.h, and bsp_time.h with
 * zero MCU vendor HAL dependencies. Handles >64 KB DMA transfers automatically
 * via chunk chaining.
 *
 * @author  Nguyen Tiem
 * @date    2026
 * @copyright Copyright (c) 2026 Nguyen Tiem. All rights reserved.
 */

#include "display_bus.h"
#include "bsp_spi.h"
#include "bsp_gpio.h"
#include "bsp_time.h"

static volatile bool s_dma_busy = false;
static const uint8_t *s_dma_ptr = NULL;
static size_t s_dma_remaining = 0U;
static display_bus_tx_cplt_cb_t s_tx_cplt_cb = NULL;
static void *s_tx_cplt_user_data = NULL;

static void on_dma_chunk_done(void)
{
    if (!s_dma_busy) {
        return;
    }

    if (s_dma_remaining > 0U) {
        uint16_t chunk = (s_dma_remaining > 0xFFFFU) ? 0xFFFFU : (uint16_t)s_dma_remaining;
        const uint8_t *next_ptr = s_dma_ptr;
        s_dma_ptr += chunk;
        s_dma_remaining -= chunk;

        if (bsp_spi_tx_dma(BSP_SPI_LCD, next_ptr, chunk)) {
            return;
        }
    }

    bsp_gpio_set(BSP_GPIO_LCD_CS, BSP_GPIO_INACTIVE);
    s_dma_busy = false;
    s_dma_ptr = NULL;
    s_dma_remaining = 0U;

    if (s_tx_cplt_cb != NULL) {
        s_tx_cplt_cb(s_tx_cplt_user_data);
    }
}

display_bus_status_t display_bus_init(void)
{
    s_dma_busy          = false;
    s_dma_ptr           = NULL;
    s_dma_remaining     = 0U;
    s_tx_cplt_cb        = NULL;
    s_tx_cplt_user_data = NULL;

    bsp_gpio_init();

    const bsp_spi_config_t spi_cfg = {
        .clock_hz  = 0U, /* Use board default SPI clock */
        .mode      = BSP_SPI_MODE_0,
        .order     = BSP_SPI_BIT_ORDER_MSB,
        .data_bits = 8U,
    };
    if (!bsp_spi_init(BSP_SPI_LCD, &spi_cfg)) {
        return DISPLAY_BUS_ERR;
    }

    bsp_spi_set_tx_cplt_cb(BSP_SPI_LCD, on_dma_chunk_done);
    bsp_gpio_set(BSP_GPIO_LCD_CS, BSP_GPIO_INACTIVE);
    return DISPLAY_BUS_OK;
}

display_bus_status_t display_bus_write_command(uint8_t cmd)
{
    if (s_dma_busy) {
        return DISPLAY_BUS_BUSY;
    }

    bsp_gpio_set(BSP_GPIO_LCD_CS, BSP_GPIO_ACTIVE);
    bsp_gpio_set(BSP_GPIO_LCD_DC, BSP_GPIO_INACTIVE);
    bool ok = bsp_spi_tx(BSP_SPI_LCD, &cmd, 1U);
    bsp_gpio_set(BSP_GPIO_LCD_CS, BSP_GPIO_INACTIVE);

    return ok ? DISPLAY_BUS_OK : DISPLAY_BUS_ERR;
}

display_bus_status_t display_bus_write_data(const uint8_t *data, size_t len)
{
    if ((data == NULL) || (len == 0U)) {
        return DISPLAY_BUS_INVALID_ARG;
    }
    if (s_dma_busy) {
        return DISPLAY_BUS_BUSY;
    }

    bsp_gpio_set(BSP_GPIO_LCD_CS, BSP_GPIO_ACTIVE);
    bsp_gpio_set(BSP_GPIO_LCD_DC, BSP_GPIO_ACTIVE);

    bool ok = true;
    while (len > 0U) {
        uint16_t chunk = (len > 0xFFFFU) ? 0xFFFFU : (uint16_t)len;
        if (!bsp_spi_tx(BSP_SPI_LCD, data, chunk)) {
            ok = false;
            break;
        }
        data += chunk;
        len -= chunk;
    }

    bsp_gpio_set(BSP_GPIO_LCD_CS, BSP_GPIO_INACTIVE);
    return ok ? DISPLAY_BUS_OK : DISPLAY_BUS_ERR;
}

display_bus_status_t display_bus_transfer(const uint8_t *data, size_t len)
{
    if ((data == NULL) || (len == 0U)) {
        return DISPLAY_BUS_INVALID_ARG;
    }
    if (s_dma_busy) {
        return DISPLAY_BUS_BUSY;
    }

    uint16_t chunk = (len > 0xFFFFU) ? 0xFFFFU : (uint16_t)len;
    s_dma_busy = true;
    s_dma_ptr = data + chunk;
    s_dma_remaining = len - chunk;

    bsp_gpio_set(BSP_GPIO_LCD_CS, BSP_GPIO_ACTIVE);
    bsp_gpio_set(BSP_GPIO_LCD_DC, BSP_GPIO_ACTIVE);

    if (!bsp_spi_tx_dma(BSP_SPI_LCD, data, chunk)) {
        bsp_gpio_set(BSP_GPIO_LCD_CS, BSP_GPIO_INACTIVE);
        s_dma_busy = false;
        s_dma_ptr = NULL;
        s_dma_remaining = 0U;
        return DISPLAY_BUS_ERR;
    }

    return DISPLAY_BUS_OK;
}

bool display_bus_is_busy(void)
{
    return s_dma_busy;
}

void display_bus_set_tx_cplt_cb(display_bus_tx_cplt_cb_t cb, void *user_data)
{
    s_tx_cplt_cb = cb;
    s_tx_cplt_user_data = user_data;
}

void display_bus_set_reset(bool active)
{
    bsp_gpio_set(BSP_GPIO_LCD_RST, active ? BSP_GPIO_ACTIVE : BSP_GPIO_INACTIVE);
}

void display_bus_set_backlight(bool on)
{
    bsp_gpio_set(BSP_GPIO_LCD_BL, on ? BSP_GPIO_ACTIVE : BSP_GPIO_INACTIVE);
}

void display_bus_delay_ms(uint32_t ms)
{
    bsp_delay_ms(ms);
}
