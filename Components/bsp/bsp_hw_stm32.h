/**
 * @file    bsp_hw_stm32.h
 * @brief   STM32H523-specific hardware pinout, SPI peripheral, and polarity mappings.
 *
 * Private to the STM32 BSP implementation (bsp_gpio.c, bsp_spi.c, stm32h5xx_hal_msp.c).
 * Must never be included by MCU-independent upper layers (display, lvgl_port, ui).
 *
 * @author  Nguyen Tiem
 * @date    2026
 * @copyright Copyright (c) 2026 Nguyen Tiem. All rights reserved.
 */

#ifndef BSP_HW_STM32_H
#define BSP_HW_STM32_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

extern SPI_HandleTypeDef hspi1;

/** @name LCD SPI Bus Configuration & Pin Mapping
 *  @{ */
#define BOARD_LCD_SPI               (&hspi1)                /**< STM32 HAL SPI handle. */
#define BOARD_LCD_SPI_INSTANCE      SPI1                    /**< Hardware SPI peripheral instance. */
#define BOARD_LCD_SPI_PRESCALER     SPI_BAUDRATEPRESCALER_4 /**< SPI clock prescaler. */
#define BOARD_LCD_SPI_TIMEOUT_MS    100U                    /**< Blocking SPI transmit timeout (ms). */
#define BOARD_LCD_SPI_SCK_PORT      GPIOA                   /**< SPI SCK GPIO port. */
#define BOARD_LCD_SPI_SCK_PIN       GPIO_PIN_5              /**< SPI SCK GPIO pin. */
#define BOARD_LCD_SPI_MISO_PORT     GPIOA                   /**< SPI MISO GPIO port. */
#define BOARD_LCD_SPI_MISO_PIN      GPIO_PIN_6              /**< SPI MISO GPIO pin. */
#define BOARD_LCD_SPI_MOSI_PORT     GPIOA                   /**< SPI MOSI GPIO port. */
#define BOARD_LCD_SPI_MOSI_PIN      GPIO_PIN_7              /**< SPI MOSI GPIO pin. */
#define BOARD_LCD_SPI_AF            GPIO_AF5_SPI1           /**< SPI Alternate Function mapping. */
/** @} */

/** @name GPIO Pin Mapping & Active Polarity (GPIO_PIN_SET = Active-High, GPIO_PIN_RESET = Active-Low)
 *  @{ */
#define BOARD_LCD_CS_PORT           LCD_CS_GPIO_Port   /**< Chip Select GPIO port. */
#define BOARD_LCD_CS_PIN            LCD_CS_Pin         /**< Chip Select GPIO pin. */
#define BOARD_LCD_CS_ACTIVE         GPIO_PIN_RESET     /**< CS active-low (LOW = selected). */

#define BOARD_LCD_DC_PORT           LCD_DC_GPIO_Port   /**< Data/Command GPIO port. */
#define BOARD_LCD_DC_PIN            LCD_DC_Pin         /**< Data/Command GPIO pin. */
#define BOARD_LCD_DC_ACTIVE         GPIO_PIN_SET       /**< DC active-high (HIGH = Data, LOW = Command). */

#define BOARD_LCD_RST_PORT          LCD_RST_GPIO_Port  /**< Hardware Reset GPIO port. */
#define BOARD_LCD_RST_PIN           LCD_RST_Pin        /**< Hardware Reset GPIO pin. */
#define BOARD_LCD_RST_ACTIVE        GPIO_PIN_RESET     /**< RST active-low (LOW = reset asserted). */

#define BOARD_LCD_BL_PORT           LCD_BL_GPIO_Port   /**< Backlight GPIO port. */
#define BOARD_LCD_BL_PIN            LCD_BL_Pin         /**< Backlight GPIO pin. */
#define BOARD_LCD_BL_ACTIVE         GPIO_PIN_SET       /**< BL active-high (HIGH = backlight on). */
/** @} */

#ifdef __cplusplus
}
#endif

#endif /* BSP_HW_STM32_H */
