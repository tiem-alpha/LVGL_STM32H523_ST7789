#ifndef __ST7789_H
#define __ST7789_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32h5xx_hal.h"
#include <stdint.h>

/* Default panel dimensions */
#define ST7789_WIDTH  240U
#define ST7789_HEIGHT 240U

/* Common RGB565 colors */
#define ST7789_COLOR_BLACK   0x0000U
#define ST7789_COLOR_WHITE   0xFFFFU
#define ST7789_COLOR_RED     0xF800U
#define ST7789_COLOR_GREEN   0x07E0U
#define ST7789_COLOR_BLUE    0x001FU
#define ST7789_COLOR_YELLOW  0xFFE0U
#define ST7789_COLOR_CYAN    0x07FFU
#define ST7789_COLOR_MAGENTA 0xF81FU

/* Rotation values */
#define ST7789_ROTATION_0   0U
#define ST7789_ROTATION_90  1U
#define ST7789_ROTATION_180 2U
#define ST7789_ROTATION_270 3U

typedef struct {
    SPI_HandleTypeDef *hspi;

    GPIO_TypeDef *cs_port;   /* Set to NULL if CS pin is not used */
    uint16_t cs_pin;

    GPIO_TypeDef *dc_port;   /* Required */
    uint16_t dc_pin;

    GPIO_TypeDef *rst_port;  /* Set to NULL if RST pin is tied to MCU reset */
    uint16_t rst_pin;

    GPIO_TypeDef *blk_port;  /* Set to NULL if backlight is not GPIO-controlled */
    uint16_t blk_pin;

    uint16_t width;          /* 0 -> defaults to 240 */
    uint16_t height;         /* 0 -> defaults to 240 */
    uint8_t rotation;        /* ST7789_ROTATION_0 .. ST7789_ROTATION_270 */
} ST7789_Config_t;

typedef void (*ST7789_TxCpltCallback_t)(void *user_data);

typedef struct {
    ST7789_Config_t cfg;
    uint16_t width;
    uint16_t height;
    uint16_t x_offset;
    uint16_t y_offset;

    /* Async DMA state */
    volatile uint8_t dma_busy;
    const uint8_t *dma_ptr;
    uint32_t dma_remaining;
    ST7789_TxCpltCallback_t tx_cplt_cb;
    void *tx_cplt_user_data;
} ST7789_HandleTypeDef;

HAL_StatusTypeDef ST7789_Init(ST7789_HandleTypeDef *dev, const ST7789_Config_t *cfg);
void ST7789_Reset(ST7789_HandleTypeDef *dev);
void ST7789_SetRotation(ST7789_HandleTypeDef *dev, uint8_t rotation);
void ST7789_SetBacklight(ST7789_HandleTypeDef *dev, uint8_t on);
void ST7789_InvertColors(ST7789_HandleTypeDef *dev, uint8_t invert);
void ST7789_SetAddressWindow(ST7789_HandleTypeDef *dev, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);

void ST7789_DrawPixel(ST7789_HandleTypeDef *dev, uint16_t x, uint16_t y, uint16_t color);
void ST7789_FillRect(ST7789_HandleTypeDef *dev, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ST7789_FillScreen(ST7789_HandleTypeDef *dev, uint16_t color);

/* Draws RGB565 pixels (little-endian host order, swapped to big-endian on the fly) */
void ST7789_DrawImage(ST7789_HandleTypeDef *dev, uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *data);

/* Draws pre-swapped RGB565 byte stream directly (blocking) */
void ST7789_DrawRawBytes(ST7789_HandleTypeDef *dev, uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data, uint32_t len);

/* Non-blocking DMA transfer for pre-swapped RGB565 buffer (auto-chunks >65535 bytes) */
HAL_StatusTypeDef ST7789_DrawRawBytes_DMA(ST7789_HandleTypeDef *dev, uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data, uint32_t len);
uint8_t ST7789_IsBusy(const ST7789_HandleTypeDef *dev);
void ST7789_SetTxCpltCallback(ST7789_HandleTypeDef *dev, ST7789_TxCpltCallback_t cb, void *user_data);

/* Call this from HAL_SPI_TxCpltCallback() when hspi matches dev->cfg.hspi */
void ST7789_TxCpltCallback(ST7789_HandleTypeDef *dev);

#ifdef __cplusplus
}
#endif

#endif /* __ST7789_H */
