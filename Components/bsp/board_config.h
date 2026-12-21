#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lcd_bus_spi.h"
#include "st7789_panel.h"

/* Board-level display hardware constants */
#define BOARD_LCD_WIDTH          240U
#define BOARD_LCD_HEIGHT         240U
#define BOARD_LCD_ROTATION       DISPLAY_ROTATION_0
#define BOARD_LCD_INVERT_COLORS  true
#define BOARD_LCD_SPI_TIMEOUT_MS 100U

/* Returns STM32H523 board pin & SPI configuration for the LCD bus */
lcd_bus_spi_config_t board_get_lcd_bus_config(SPI_HandleTypeDef *hspi);

/* Returns board-specific ST7789 panel configuration */
st7789_panel_config_t board_get_display_panel_config(display_bus_t *bus);

#ifdef __cplusplus
}
#endif

#endif /* BOARD_CONFIG_H */
