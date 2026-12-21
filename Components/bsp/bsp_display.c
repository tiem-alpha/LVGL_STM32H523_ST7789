#include "bsp_display.h"
#include "board_config.h"
#include "lcd_bus_spi.h"
#include "st7789_panel.h"
#include "log.h"

static lcd_bus_spi_t s_lcd_bus;
static st7789_panel_t s_panel;

display_panel_t *bsp_display_init(SPI_HandleTypeDef *hspi)
{
    if (hspi == NULL) {
        return NULL;
    }

    lcd_bus_spi_config_t bus_cfg = board_get_lcd_bus_config(hspi);
    if (lcd_bus_spi_init(&s_lcd_bus, &bus_cfg) != DISPLAY_BUS_OK) {
        log_println("[BSP] lcd_bus_spi_init failed");
        return NULL;
    }

    display_bus_t *bus = lcd_bus_spi_get_interface(&s_lcd_bus);
    st7789_panel_config_t panel_cfg = board_get_display_panel_config(bus);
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
    lcd_bus_spi_tx_cplt_isr(&s_lcd_bus, hspi);
}
