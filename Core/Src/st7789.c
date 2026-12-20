#include "st7789.h"

/* ST7789 commands */
#define ST7789_CMD_NOP     0x00U
#define ST7789_CMD_SWRESET 0x01U
#define ST7789_CMD_SLPIN   0x10U
#define ST7789_CMD_SLPOUT  0x11U
#define ST7789_CMD_NORON   0x13U
#define ST7789_CMD_INVOFF  0x20U
#define ST7789_CMD_INVON   0x21U
#define ST7789_CMD_DISPOFF 0x28U
#define ST7789_CMD_DISPON  0x29U
#define ST7789_CMD_CASET   0x2AU
#define ST7789_CMD_RASET   0x2BU
#define ST7789_CMD_RAMWR   0x2CU
#define ST7789_CMD_MADCTL  0x36U
#define ST7789_CMD_COLMOD  0x3AU

/* MADCTL bits */
#define ST7789_MADCTL_MY  0x80U
#define ST7789_MADCTL_MX  0x40U
#define ST7789_MADCTL_MV  0x20U
#define ST7789_MADCTL_ML  0x10U
#define ST7789_MADCTL_RGB 0x00U

#define ST7789_SPI_TIMEOUT    100U
#define ST7789_CHUNK_PIXELS   240U  /* 1 line (480 bytes) stack buffer for fills/copies */

static inline void st7789_cs_low(ST7789_HandleTypeDef *dev)
{
    if (dev->cfg.cs_port != NULL) {
        HAL_GPIO_WritePin(dev->cfg.cs_port, dev->cfg.cs_pin, GPIO_PIN_RESET);
    }
}

static inline void st7789_cs_high(ST7789_HandleTypeDef *dev)
{
    if (dev->cfg.cs_port != NULL) {
        HAL_GPIO_WritePin(dev->cfg.cs_port, dev->cfg.cs_pin, GPIO_PIN_SET);
    }
}

static inline void st7789_dc_cmd(ST7789_HandleTypeDef *dev)
{
    HAL_GPIO_WritePin(dev->cfg.dc_port, dev->cfg.dc_pin, GPIO_PIN_RESET);
}

static inline void st7789_dc_data(ST7789_HandleTypeDef *dev)
{
    HAL_GPIO_WritePin(dev->cfg.dc_port, dev->cfg.dc_pin, GPIO_PIN_SET);
}

static void st7789_write_cmd(ST7789_HandleTypeDef *dev, uint8_t cmd)
{
    st7789_cs_low(dev);
    st7789_dc_cmd(dev);
    HAL_SPI_Transmit(dev->cfg.hspi, &cmd, 1U, ST7789_SPI_TIMEOUT);
    st7789_cs_high(dev);
}

static void st7789_write_data(ST7789_HandleTypeDef *dev, const uint8_t *data, uint32_t len)
{
    if ((data == NULL) || (len == 0U)) {
        return;
    }

    st7789_cs_low(dev);
    st7789_dc_data(dev);
    while (len > 0U) {
        uint16_t chunk = (len > 0xFFFFU) ? 0xFFFFU : (uint16_t)len;
        HAL_SPI_Transmit(dev->cfg.hspi, (uint8_t *)data, chunk, ST7789_SPI_TIMEOUT);
        data += chunk;
        len -= chunk;
    }
    st7789_cs_high(dev);
}

static void st7789_write_data_byte(ST7789_HandleTypeDef *dev, uint8_t val)
{
    st7789_write_data(dev, &val, 1U);
}

void ST7789_Reset(ST7789_HandleTypeDef *dev)
{
    if ((dev == NULL) || (dev->cfg.rst_port == NULL)) {
        return;
    }

    HAL_GPIO_WritePin(dev->cfg.rst_port, dev->cfg.rst_pin, GPIO_PIN_RESET);
    HAL_Delay(20U);
    HAL_GPIO_WritePin(dev->cfg.rst_port, dev->cfg.rst_pin, GPIO_PIN_SET);
    HAL_Delay(120U);
}

void ST7789_SetBacklight(ST7789_HandleTypeDef *dev, uint8_t on)
{
    if ((dev == NULL) || (dev->cfg.blk_port == NULL)) {
        return;
    }

    HAL_GPIO_WritePin(dev->cfg.blk_port, dev->cfg.blk_pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void ST7789_InvertColors(ST7789_HandleTypeDef *dev, uint8_t invert)
{
    if (dev == NULL) {
        return;
    }

    st7789_write_cmd(dev, invert ? ST7789_CMD_INVON : ST7789_CMD_INVOFF);
}

void ST7789_SetRotation(ST7789_HandleTypeDef *dev, uint8_t rotation)
{
    if (dev == NULL) {
        return;
    }

    uint8_t madctl = ST7789_MADCTL_RGB;
    uint16_t base_w = (dev->cfg.width != 0U) ? dev->cfg.width : ST7789_WIDTH;
    uint16_t base_h = (dev->cfg.height != 0U) ? dev->cfg.height : ST7789_HEIGHT;

    switch (rotation & 3U) {
        case ST7789_ROTATION_0:
            madctl = ST7789_MADCTL_RGB;
            dev->width = base_w;
            dev->height = base_h;
            dev->x_offset = 0U;
            dev->y_offset = 0U;
            break;

        case ST7789_ROTATION_90:
            madctl = ST7789_MADCTL_MX | ST7789_MADCTL_MV | ST7789_MADCTL_RGB;
            dev->width = base_h;
            dev->height = base_w;
            dev->x_offset = 0U;
            dev->y_offset = 0U;
            break;

        case ST7789_ROTATION_180:
            madctl = ST7789_MADCTL_MX | ST7789_MADCTL_MY | ST7789_MADCTL_RGB;
            dev->width = base_w;
            dev->height = base_h;
            dev->x_offset = 0U;
            dev->y_offset = (uint16_t)(320U - base_h);
            break;

        case ST7789_ROTATION_270:
        default:
            madctl = ST7789_MADCTL_MY | ST7789_MADCTL_MV | ST7789_MADCTL_RGB;
            dev->width = base_h;
            dev->height = base_w;
            dev->x_offset = (uint16_t)(320U - base_h);
            dev->y_offset = 0U;
            break;
    }

    dev->cfg.rotation = rotation & 3U;
    st7789_write_cmd(dev, ST7789_CMD_MADCTL);
    st7789_write_data_byte(dev, madctl);
}

HAL_StatusTypeDef ST7789_Init(ST7789_HandleTypeDef *dev, const ST7789_Config_t *cfg)
{
    if ((dev == NULL) || (cfg == NULL) || (cfg->hspi == NULL) || (cfg->dc_port == NULL)) {
        return HAL_ERROR;
    }

    dev->cfg = *cfg;
    dev->dma_busy = 0U;
    dev->dma_ptr = NULL;
    dev->dma_remaining = 0U;
    dev->tx_cplt_cb = NULL;
    dev->tx_cplt_user_data = NULL;
    if (dev->cfg.width == 0U) {
        dev->cfg.width = ST7789_WIDTH;
    }
    if (dev->cfg.height == 0U) {
        dev->cfg.height = ST7789_HEIGHT;
    }

    st7789_cs_high(dev);
    ST7789_Reset(dev);

    st7789_write_cmd(dev, ST7789_CMD_SWRESET);
    HAL_Delay(150U);

    st7789_write_cmd(dev, ST7789_CMD_SLPOUT);
    HAL_Delay(120U);

    /* 16-bit/pixel (RGB565) */
    st7789_write_cmd(dev, ST7789_CMD_COLMOD);
    st7789_write_data_byte(dev, 0x55U);
    HAL_Delay(10U);

    ST7789_SetRotation(dev, dev->cfg.rotation);

    /* ST7789 IPS panels normally require display inversion ON */
    ST7789_InvertColors(dev, 1U);
    HAL_Delay(10U);

    st7789_write_cmd(dev, ST7789_CMD_NORON);
    HAL_Delay(10U);

    st7789_write_cmd(dev, ST7789_CMD_DISPON);
    HAL_Delay(20U);

    ST7789_SetBacklight(dev, 1U);

    return HAL_OK;
}

void ST7789_SetAddressWindow(ST7789_HandleTypeDef *dev, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint16_t xa = (uint16_t)(x0 + dev->x_offset);
    uint16_t xb = (uint16_t)(x1 + dev->x_offset);
    uint16_t ya = (uint16_t)(y0 + dev->y_offset);
    uint16_t yb = (uint16_t)(y1 + dev->y_offset);

    uint8_t col_data[4] = {
        (uint8_t)(xa >> 8), (uint8_t)(xa & 0xFFU),
        (uint8_t)(xb >> 8), (uint8_t)(xb & 0xFFU)
    };
    uint8_t row_data[4] = {
        (uint8_t)(ya >> 8), (uint8_t)(ya & 0xFFU),
        (uint8_t)(yb >> 8), (uint8_t)(yb & 0xFFU)
    };

    st7789_write_cmd(dev, ST7789_CMD_CASET);
    st7789_write_data(dev, col_data, sizeof(col_data));

    st7789_write_cmd(dev, ST7789_CMD_RASET);
    st7789_write_data(dev, row_data, sizeof(row_data));

    st7789_write_cmd(dev, ST7789_CMD_RAMWR);
}

void ST7789_DrawPixel(ST7789_HandleTypeDef *dev, uint16_t x, uint16_t y, uint16_t color)
{
    if ((dev == NULL) || (x >= dev->width) || (y >= dev->height)) {
        return;
    }

    uint8_t pixel[2] = { (uint8_t)(color >> 8), (uint8_t)(color & 0xFFU) };
    ST7789_SetAddressWindow(dev, x, y, x, y);
    st7789_write_data(dev, pixel, sizeof(pixel));
}

void ST7789_FillRect(ST7789_HandleTypeDef *dev, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if ((dev == NULL) || (w == 0U) || (h == 0U) || (x >= dev->width) || (y >= dev->height)) {
        return;
    }

    if ((x + w) > dev->width) {
        w = (uint16_t)(dev->width - x);
    }
    if ((y + h) > dev->height) {
        h = (uint16_t)(dev->height - y);
    }

    uint8_t buf[ST7789_CHUNK_PIXELS * 2U];
    uint8_t hi = (uint8_t)(color >> 8);
    uint8_t lo = (uint8_t)(color & 0xFFU);

    uint32_t total_pixels = (uint32_t)w * (uint32_t)h;
    uint32_t fill_count = (total_pixels < ST7789_CHUNK_PIXELS) ? total_pixels : ST7789_CHUNK_PIXELS;

    for (uint32_t i = 0U; i < fill_count; i++) {
        buf[2U * i] = hi;
        buf[2U * i + 1U] = lo;
    }

    ST7789_SetAddressWindow(dev, x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));

    st7789_cs_low(dev);
    st7789_dc_data(dev);
    while (total_pixels > 0U) {
        uint32_t chunk_px = (total_pixels > ST7789_CHUNK_PIXELS) ? ST7789_CHUNK_PIXELS : total_pixels;
        HAL_SPI_Transmit(dev->cfg.hspi, buf, (uint16_t)(chunk_px * 2U), ST7789_SPI_TIMEOUT);
        total_pixels -= chunk_px;
    }
    st7789_cs_high(dev);
}

void ST7789_FillScreen(ST7789_HandleTypeDef *dev, uint16_t color)
{
    if (dev == NULL) {
        return;
    }

    ST7789_FillRect(dev, 0U, 0U, dev->width, dev->height, color);
}

void ST7789_DrawImage(ST7789_HandleTypeDef *dev, uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *data)
{
    if ((dev == NULL) || (data == NULL) || (w == 0U) || (h == 0U) || (x >= dev->width) || (y >= dev->height)) {
        return;
    }

    uint8_t buf[ST7789_CHUNK_PIXELS * 2U];
    uint32_t total_pixels = (uint32_t)w * (uint32_t)h;
    uint32_t idx = 0U;

    ST7789_SetAddressWindow(dev, x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));

    st7789_cs_low(dev);
    st7789_dc_data(dev);
    while (idx < total_pixels) {
        uint32_t chunk_px = total_pixels - idx;
        if (chunk_px > ST7789_CHUNK_PIXELS) {
            chunk_px = ST7789_CHUNK_PIXELS;
        }
        for (uint32_t i = 0U; i < chunk_px; i++) {
            uint16_t px = data[idx + i];
            buf[2U * i] = (uint8_t)(px >> 8);
            buf[2U * i + 1U] = (uint8_t)(px & 0xFFU);
        }
        HAL_SPI_Transmit(dev->cfg.hspi, buf, (uint16_t)(chunk_px * 2U), ST7789_SPI_TIMEOUT);
        idx += chunk_px;
    }
    st7789_cs_high(dev);
}

void ST7789_DrawRawBytes(ST7789_HandleTypeDef *dev, uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data, uint32_t len)
{
    if ((dev == NULL) || (data == NULL) || (w == 0U) || (h == 0U) || (len == 0U)) {
        return;
    }

    ST7789_SetAddressWindow(dev, x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));
    st7789_write_data(dev, data, len);
}

uint8_t ST7789_IsBusy(const ST7789_HandleTypeDef *dev)
{
    return (dev != NULL) ? dev->dma_busy : 0U;
}

void ST7789_SetTxCpltCallback(ST7789_HandleTypeDef *dev, ST7789_TxCpltCallback_t cb, void *user_data)
{
    if (dev == NULL) {
        return;
    }

    dev->tx_cplt_cb = cb;
    dev->tx_cplt_user_data = user_data;
}

HAL_StatusTypeDef ST7789_DrawRawBytes_DMA(ST7789_HandleTypeDef *dev, uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data, uint32_t len)
{
    if ((dev == NULL) || (data == NULL) || (w == 0U) || (h == 0U) || (len == 0U)) {
        return HAL_ERROR;
    }
    if (dev->dma_busy != 0U) {
        return HAL_BUSY;
    }

    ST7789_SetAddressWindow(dev, x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));

    uint16_t chunk = (len > 0xFFFFU) ? 0xFFFFU : (uint16_t)len;
    dev->dma_busy = 1U;
    dev->dma_ptr = data + chunk;
    dev->dma_remaining = len - chunk;

    st7789_cs_low(dev);
    st7789_dc_data(dev);

    HAL_StatusTypeDef status = HAL_SPI_Transmit_DMA(dev->cfg.hspi, (uint8_t *)data, chunk);
    if (status != HAL_OK) {
        st7789_cs_high(dev);
        dev->dma_busy = 0U;
        dev->dma_ptr = NULL;
        dev->dma_remaining = 0U;
    }

    return status;
}

void ST7789_TxCpltCallback(ST7789_HandleTypeDef *dev)
{
    if ((dev == NULL) || (dev->dma_busy == 0U)) {
        return;
    }

    if (dev->dma_remaining > 0U) {
        uint16_t chunk = (dev->dma_remaining > 0xFFFFU) ? 0xFFFFU : (uint16_t)dev->dma_remaining;
        const uint8_t *next_ptr = dev->dma_ptr;
        dev->dma_ptr += chunk;
        dev->dma_remaining -= chunk;

        if (HAL_SPI_Transmit_DMA(dev->cfg.hspi, (uint8_t *)next_ptr, chunk) == HAL_OK) {
            return;
        }
    }

    st7789_cs_high(dev);
    dev->dma_busy = 0U;
    dev->dma_ptr = NULL;
    dev->dma_remaining = 0U;

    if (dev->tx_cplt_cb != NULL) {
        dev->tx_cplt_cb(dev->tx_cplt_user_data);
    }
}
