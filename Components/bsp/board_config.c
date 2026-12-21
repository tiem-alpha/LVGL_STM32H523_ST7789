#include "board_config.h"
#include "main.h"

lcd_bus_spi_config_t board_get_lcd_bus_config(SPI_HandleTypeDef *hspi)
{
    lcd_bus_spi_config_t cfg = {
        .hspi       = hspi,
        .cs_port    = LCD_CS_GPIO_Port,
        .cs_pin     = LCD_CS_Pin,
        .dc_port    = LCD_DC_GPIO_Port,
        .dc_pin     = LCD_DC_Pin,
        .rst_port   = LCD_RST_GPIO_Port,
        .rst_pin    = LCD_RST_Pin,
        .blk_port   = LCD_BL_GPIO_Port,
        .blk_pin    = LCD_BL_Pin,
        .timeout_ms = BOARD_LCD_SPI_TIMEOUT_MS,
    };
    return cfg;
}

st7789_panel_config_t board_get_display_panel_config(display_bus_t *bus)
{
    st7789_panel_config_t cfg = {
        .bus           = bus,
        .width         = BOARD_LCD_WIDTH,
        .height        = BOARD_LCD_HEIGHT,
        .rotation      = BOARD_LCD_ROTATION,
        .invert_colors = BOARD_LCD_INVERT_COLORS,
    };
    return cfg;
}
