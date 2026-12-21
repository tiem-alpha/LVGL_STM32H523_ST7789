#ifndef LCD_BUS_SPI_H
#define LCD_BUS_SPI_H

#ifdef __cplusplus
extern "C" {
#endif

#include "display_bus.h"
#include "stm32h5xx_hal.h"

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
    uint32_t timeout_ms;
} lcd_bus_spi_config_t;

typedef struct {
    display_bus_t base;
    lcd_bus_spi_config_t cfg;
    volatile bool dma_busy;
    const uint8_t *dma_ptr;
    size_t dma_remaining;
    display_bus_tx_cplt_cb_t tx_cplt_cb;
    void *tx_cplt_user_data;
} lcd_bus_spi_t;

display_bus_status_t lcd_bus_spi_init(lcd_bus_spi_t *inst, const lcd_bus_spi_config_t *cfg);
void lcd_bus_spi_tx_cplt_isr(lcd_bus_spi_t *inst, SPI_HandleTypeDef *hspi);

static inline display_bus_t *lcd_bus_spi_get_interface(lcd_bus_spi_t *inst)
{
    return (inst != NULL) ? &inst->base : NULL;
}

#ifdef __cplusplus
}
#endif

#endif /* LCD_BUS_SPI_H */
