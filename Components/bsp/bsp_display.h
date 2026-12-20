#ifndef BSP_DISPLAY_H
#define BSP_DISPLAY_H

#ifdef __cplusplus
extern "C" {
#endif

#include "display_panel.h"
#include "stm32h5xx_hal.h"

/* Initializes STM32H523 display bus (SPI1 + GPDMA) and ST7789 240x240 panel */
display_panel_t *bsp_display_init(SPI_HandleTypeDef *hspi);

/* Forward HAL_SPI_TxCpltCallback() here */
void bsp_display_spi_tx_cplt_isr(SPI_HandleTypeDef *hspi);

#ifdef __cplusplus
}
#endif

#endif /* BSP_DISPLAY_H */
