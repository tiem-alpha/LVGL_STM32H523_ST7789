#include "bsp_display.h"
#include "main.h"
#include "display_bus.h"
#include "st7789_panel.h"
#include "log.h"

#define BSP_SPI_TIMEOUT_MS 100U

typedef struct {
    SPI_HandleTypeDef *hspi;
    GPIO_TypeDef *cs_port;
    uint16_t cs_pin;
    GPIO_TypeDef *dc_port;
    uint16_t dc_pin;
    GPIO_TypeDef *rst_port;
    uint16_t rst_pin;
    GPIO_TypeDef *blk_port;
    uint16_t blk_pin;

    volatile bool dma_busy;
    const uint8_t *dma_ptr;
    size_t dma_remaining;
    display_bus_tx_cplt_cb_t tx_cplt_cb;
    void *tx_cplt_user_data;
} bsp_spi_bus_ctx_t;

static bsp_spi_bus_ctx_t s_bus_ctx;
static display_bus_t s_bus;
static st7789_panel_t s_panel;

static inline void cs_low(const bsp_spi_bus_ctx_t *c)
{
    if (c->cs_port != NULL) {
        HAL_GPIO_WritePin(c->cs_port, c->cs_pin, GPIO_PIN_RESET);
    }
}

static inline void cs_high(const bsp_spi_bus_ctx_t *c)
{
    if (c->cs_port != NULL) {
        HAL_GPIO_WritePin(c->cs_port, c->cs_pin, GPIO_PIN_SET);
    }
}

static display_bus_status_t bsp_bus_write_cmd(display_bus_t *bus, uint8_t cmd)
{
    bsp_spi_bus_ctx_t *c = (bsp_spi_bus_ctx_t *)bus->ctx;
    if (c->dma_busy) {
        return DISPLAY_BUS_BUSY;
    }

    cs_low(c);
    HAL_GPIO_WritePin(c->dc_port, c->dc_pin, GPIO_PIN_RESET);
    HAL_StatusTypeDef st = HAL_SPI_Transmit(c->hspi, &cmd, 1U, BSP_SPI_TIMEOUT_MS);
    cs_high(c);

    return (st == HAL_OK) ? DISPLAY_BUS_OK : DISPLAY_BUS_ERR;
}

static display_bus_status_t bsp_bus_write_data(display_bus_t *bus, const uint8_t *data, size_t len)
{
    bsp_spi_bus_ctx_t *c = (bsp_spi_bus_ctx_t *)bus->ctx;
    if ((data == NULL) || (len == 0U)) {
        return DISPLAY_BUS_INVALID_ARG;
    }
    if (c->dma_busy) {
        return DISPLAY_BUS_BUSY;
    }

    cs_low(c);
    HAL_GPIO_WritePin(c->dc_port, c->dc_pin, GPIO_PIN_SET);

    HAL_StatusTypeDef st = HAL_OK;
    while (len > 0U) {
        uint16_t chunk = (len > 0xFFFFU) ? 0xFFFFU : (uint16_t)len;
        st = HAL_SPI_Transmit(c->hspi, (uint8_t *)data, chunk, BSP_SPI_TIMEOUT_MS);
        if (st != HAL_OK) {
            break;
        }
        data += chunk;
        len -= chunk;
    }

    cs_high(c);
    return (st == HAL_OK) ? DISPLAY_BUS_OK : DISPLAY_BUS_ERR;
}

static display_bus_status_t bsp_bus_write_data_async(display_bus_t *bus, const uint8_t *data, size_t len)
{
    bsp_spi_bus_ctx_t *c = (bsp_spi_bus_ctx_t *)bus->ctx;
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
    HAL_GPIO_WritePin(c->dc_port, c->dc_pin, GPIO_PIN_SET);

    if (HAL_SPI_Transmit_DMA(c->hspi, (uint8_t *)data, chunk) != HAL_OK) {
        cs_high(c);
        c->dma_busy = false;
        c->dma_ptr = NULL;
        c->dma_remaining = 0U;
        return DISPLAY_BUS_ERR;
    }

    return DISPLAY_BUS_OK;
}

static bool bsp_bus_is_busy(const display_bus_t *bus)
{
    const bsp_spi_bus_ctx_t *c = (const bsp_spi_bus_ctx_t *)bus->ctx;
    return c->dma_busy;
}

static void bsp_bus_set_tx_cplt_cb(display_bus_t *bus, display_bus_tx_cplt_cb_t cb, void *user_data)
{
    bsp_spi_bus_ctx_t *c = (bsp_spi_bus_ctx_t *)bus->ctx;
    c->tx_cplt_cb = cb;
    c->tx_cplt_user_data = user_data;
}

static void bsp_bus_set_reset(display_bus_t *bus, bool active)
{
    bsp_spi_bus_ctx_t *c = (bsp_spi_bus_ctx_t *)bus->ctx;
    if (c->rst_port != NULL) {
        HAL_GPIO_WritePin(c->rst_port, c->rst_pin, active ? GPIO_PIN_RESET : GPIO_PIN_SET);
    }
}

static void bsp_bus_set_backlight(display_bus_t *bus, bool on)
{
    bsp_spi_bus_ctx_t *c = (bsp_spi_bus_ctx_t *)bus->ctx;
    if (c->blk_port != NULL) {
        HAL_GPIO_WritePin(c->blk_port, c->blk_pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }
}

static void bsp_bus_delay_ms(display_bus_t *bus, uint32_t ms)
{
    (void)bus;
    HAL_Delay(ms);
}

static const display_bus_ops_t s_bsp_spi_bus_ops = {
    .write_cmd        = bsp_bus_write_cmd,
    .write_data       = bsp_bus_write_data,
    .write_data_async = bsp_bus_write_data_async,
    .is_busy          = bsp_bus_is_busy,
    .set_tx_cplt_cb   = bsp_bus_set_tx_cplt_cb,
    .set_reset        = bsp_bus_set_reset,
    .set_backlight    = bsp_bus_set_backlight,
    .delay_ms         = bsp_bus_delay_ms,
};

display_panel_t *bsp_display_init(SPI_HandleTypeDef *hspi)
{
    if (hspi == NULL) {
        return NULL;
    }

    s_bus_ctx.hspi              = hspi;
    s_bus_ctx.cs_port           = LCD_CS_GPIO_Port;
    s_bus_ctx.cs_pin            = LCD_CS_Pin;
    s_bus_ctx.dc_port           = LCD_DC_GPIO_Port;
    s_bus_ctx.dc_pin            = LCD_DC_Pin;
    s_bus_ctx.rst_port          = LCD_RST_GPIO_Port;
    s_bus_ctx.rst_pin           = LCD_RST_Pin;
    s_bus_ctx.blk_port          = LCD_BL_GPIO_Port;
    s_bus_ctx.blk_pin           = LCD_BL_Pin;
    s_bus_ctx.dma_busy          = false;
    s_bus_ctx.dma_ptr           = NULL;
    s_bus_ctx.dma_remaining     = 0U;
    s_bus_ctx.tx_cplt_cb        = NULL;
    s_bus_ctx.tx_cplt_user_data = NULL;

    s_bus.ops = &s_bsp_spi_bus_ops;
    s_bus.ctx = &s_bus_ctx;

    cs_high(&s_bus_ctx);

    st7789_panel_config_t panel_cfg = {
        .bus           = &s_bus,
        .width         = 240U,
        .height        = 240U,
        .rotation      = DISPLAY_ROTATION_0,
        .invert_colors = true,
    };

    if (st7789_panel_create(&s_panel, &panel_cfg) != DISPLAY_OK) {
        log_println("[BSP] st7789_panel_create failed");
        return NULL;
    }

    display_panel_t *panel = st7789_panel_get_interface(&s_panel);
    if (display_panel_init(panel) != DISPLAY_OK) {
        log_println("[BSP] display_panel_init failed");
        return NULL;
    }

    log_println("[BSP] Display ST7789 240x240 initialized (SPI1 + GPDMA)");
    return panel;
}

void bsp_display_spi_tx_cplt_isr(SPI_HandleTypeDef *hspi)
{
    if ((hspi != s_bus_ctx.hspi) || (!s_bus_ctx.dma_busy)) {
        return;
    }

    if (s_bus_ctx.dma_remaining > 0U) {
        uint16_t chunk = (s_bus_ctx.dma_remaining > 0xFFFFU) ? 0xFFFFU : (uint16_t)s_bus_ctx.dma_remaining;
        const uint8_t *next_ptr = s_bus_ctx.dma_ptr;
        s_bus_ctx.dma_ptr += chunk;
        s_bus_ctx.dma_remaining -= chunk;

        if (HAL_SPI_Transmit_DMA(s_bus_ctx.hspi, (uint8_t *)next_ptr, chunk) == HAL_OK) {
            return;
        }
    }

    cs_high(&s_bus_ctx);
    s_bus_ctx.dma_busy = false;
    s_bus_ctx.dma_ptr = NULL;
    s_bus_ctx.dma_remaining = 0U;

    if (s_bus_ctx.tx_cplt_cb != NULL) {
        s_bus_ctx.tx_cplt_cb(s_bus_ctx.tx_cplt_user_data);
    }
}
