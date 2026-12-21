#include "lcd_bus_spi.h"

#define LCD_BUS_SPI_DEFAULT_TIMEOUT_MS 100U

static inline void cs_low(const lcd_bus_spi_t *c)
{
    if (c->cfg.cs_port != NULL) {
        HAL_GPIO_WritePin(c->cfg.cs_port, c->cfg.cs_pin, GPIO_PIN_RESET);
    }
}

static inline void cs_high(const lcd_bus_spi_t *c)
{
    if (c->cfg.cs_port != NULL) {
        HAL_GPIO_WritePin(c->cfg.cs_port, c->cfg.cs_pin, GPIO_PIN_SET);
    }
}

static display_bus_status_t spi_bus_write_command(display_bus_t *bus, uint8_t cmd)
{
    lcd_bus_spi_t *c = (lcd_bus_spi_t *)bus->ctx;
    if (c->dma_busy) {
        return DISPLAY_BUS_BUSY;
    }

    cs_low(c);
    HAL_GPIO_WritePin(c->cfg.dc_port, c->cfg.dc_pin, GPIO_PIN_RESET);
    HAL_StatusTypeDef st = HAL_SPI_Transmit(c->cfg.hspi, &cmd, 1U, c->cfg.timeout_ms);
    cs_high(c);

    return (st == HAL_OK) ? DISPLAY_BUS_OK : DISPLAY_BUS_ERR;
}

static display_bus_status_t spi_bus_write_data(display_bus_t *bus, const uint8_t *data, size_t len)
{
    lcd_bus_spi_t *c = (lcd_bus_spi_t *)bus->ctx;
    if ((data == NULL) || (len == 0U)) {
        return DISPLAY_BUS_INVALID_ARG;
    }
    if (c->dma_busy) {
        return DISPLAY_BUS_BUSY;
    }

    cs_low(c);
    HAL_GPIO_WritePin(c->cfg.dc_port, c->cfg.dc_pin, GPIO_PIN_SET);

    HAL_StatusTypeDef st = HAL_OK;
    while (len > 0U) {
        uint16_t chunk = (len > 0xFFFFU) ? 0xFFFFU : (uint16_t)len;
        st = HAL_SPI_Transmit(c->cfg.hspi, (uint8_t *)data, chunk, c->cfg.timeout_ms);
        if (st != HAL_OK) {
            break;
        }
        data += chunk;
        len -= chunk;
    }

    cs_high(c);
    return (st == HAL_OK) ? DISPLAY_BUS_OK : DISPLAY_BUS_ERR;
}

static display_bus_status_t spi_bus_transfer(display_bus_t *bus, const uint8_t *data, size_t len)
{
    lcd_bus_spi_t *c = (lcd_bus_spi_t *)bus->ctx;
    if ((data == NULL) || (len == 0U)) {
        return DISPLAY_BUS_INVALID_ARG;
    }
    if (c->dma_busy) {
        return DISPLAY_BUS_BUSY;
    }

    uint16_t chunk = (len > 0xFFFFU) ? 0xFFFFU : (uint16_t)len;
    c->dma_busy = true;
    c->dma_ptr = data + chunk;
    c->dma_remaining = len - chunk;

    cs_low(c);
    HAL_GPIO_WritePin(c->cfg.dc_port, c->cfg.dc_pin, GPIO_PIN_SET);

    if (HAL_SPI_Transmit_DMA(c->cfg.hspi, (uint8_t *)data, chunk) != HAL_OK) {
        cs_high(c);
        c->dma_busy = false;
        c->dma_ptr = NULL;
        c->dma_remaining = 0U;
        return DISPLAY_BUS_ERR;
    }

    return DISPLAY_BUS_OK;
}

static bool spi_bus_is_busy(const display_bus_t *bus)
{
    const lcd_bus_spi_t *c = (const lcd_bus_spi_t *)bus->ctx;
    return c->dma_busy;
}

static void spi_bus_set_tx_cplt_cb(display_bus_t *bus, display_bus_tx_cplt_cb_t cb, void *user_data)
{
    lcd_bus_spi_t *c = (lcd_bus_spi_t *)bus->ctx;
    c->tx_cplt_cb = cb;
    c->tx_cplt_user_data = user_data;
}

static void spi_bus_set_reset(display_bus_t *bus, bool active)
{
    lcd_bus_spi_t *c = (lcd_bus_spi_t *)bus->ctx;
    if (c->cfg.rst_port != NULL) {
        HAL_GPIO_WritePin(c->cfg.rst_port, c->cfg.rst_pin, active ? GPIO_PIN_RESET : GPIO_PIN_SET);
    }
}

static void spi_bus_set_backlight(display_bus_t *bus, bool on)
{
    lcd_bus_spi_t *c = (lcd_bus_spi_t *)bus->ctx;
    if (c->cfg.blk_port != NULL) {
        HAL_GPIO_WritePin(c->cfg.blk_port, c->cfg.blk_pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }
}

static void spi_bus_delay_ms(display_bus_t *bus, uint32_t ms)
{
    (void)bus;
    HAL_Delay(ms);
}

static const display_bus_ops_t s_lcd_bus_spi_ops = {
    .write_command  = spi_bus_write_command,
    .write_data     = spi_bus_write_data,
    .transfer       = spi_bus_transfer,
    .is_busy        = spi_bus_is_busy,
    .set_tx_cplt_cb = spi_bus_set_tx_cplt_cb,
    .set_reset      = spi_bus_set_reset,
    .set_backlight  = spi_bus_set_backlight,
    .delay_ms       = spi_bus_delay_ms,
};

display_bus_status_t lcd_bus_spi_init(lcd_bus_spi_t *inst, const lcd_bus_spi_config_t *cfg)
{
    if ((inst == NULL) || (cfg == NULL) || (cfg->hspi == NULL)) {
        return DISPLAY_BUS_INVALID_ARG;
    }

    inst->cfg = *cfg;
    if (inst->cfg.timeout_ms == 0U) {
        inst->cfg.timeout_ms = LCD_BUS_SPI_DEFAULT_TIMEOUT_MS;
    }

    inst->dma_busy          = false;
    inst->dma_ptr           = NULL;
    inst->dma_remaining     = 0U;
    inst->tx_cplt_cb        = NULL;
    inst->tx_cplt_user_data = NULL;

    inst->base.ops = &s_lcd_bus_spi_ops;
    inst->base.ctx = inst;

    cs_high(inst);
    return DISPLAY_BUS_OK;
}

void lcd_bus_spi_tx_cplt_isr(lcd_bus_spi_t *inst, SPI_HandleTypeDef *hspi)
{
    if ((inst == NULL) || (hspi != inst->cfg.hspi) || (!inst->dma_busy)) {
        return;
    }

    if (inst->dma_remaining > 0U) {
        uint16_t chunk = (inst->dma_remaining > 0xFFFFU) ? 0xFFFFU : (uint16_t)inst->dma_remaining;
        const uint8_t *next_ptr = inst->dma_ptr;
        inst->dma_ptr += chunk;
        inst->dma_remaining -= chunk;

        if (HAL_SPI_Transmit_DMA(inst->cfg.hspi, (uint8_t *)next_ptr, chunk) == HAL_OK) {
            return;
        }
    }

    cs_high(inst);
    inst->dma_busy = false;
    inst->dma_ptr = NULL;
    inst->dma_remaining = 0U;

    if (inst->tx_cplt_cb != NULL) {
        inst->tx_cplt_cb(inst->tx_cplt_user_data);
    }
}
