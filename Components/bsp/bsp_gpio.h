/**
 * @file    bsp_gpio.h
 * @brief   Unified logical GPIO interface (ACTIVE / INACTIVE) for board peripherals.
 *
 * Abstracts physical STM32 GPIO ports, pins, and active polarity (active-high
 * vs active-low) defined in board_config.h. Reusable across LCD, LEDs, buttons,
 * relays, and other board peripherals.
 *
 * @author  Nguyen Tiem
 * @date    2026
 * @copyright Copyright (c) 2026 Nguyen Tiem. All rights reserved.
 */

#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Logical GPIO pin identifiers on the board. */
typedef enum {
    BSP_GPIO_LCD_CS = 0, /**< LCD Chip Select pin. */
    BSP_GPIO_LCD_DC,     /**< LCD Data/Command pin. */
    BSP_GPIO_LCD_RST,    /**< LCD Hardware Reset pin. */
    BSP_GPIO_LCD_BL,     /**< LCD Backlight pin. */
    BSP_GPIO_COUNT       /**< Total number of configured board GPIO pins. */
} bsp_gpio_t;

/** @brief Logical GPIO state (mapped to HIGH/LOW via board_config.h polarity). */
typedef enum {
    BSP_GPIO_INACTIVE = 0, /**< Logical inactive state. */
    BSP_GPIO_ACTIVE = 1    /**< Logical active state. */
} bsp_gpio_state_t;

/**
 * @brief Initialize all configured board GPIO clocks and pins to their safe INACTIVE state.
 */
void bsp_gpio_init(void);

/**
 * @brief Set a board GPIO pin to ACTIVE or INACTIVE logical state.
 * @param pin   Board GPIO identifier.
 * @param state Desired logical state (BSP_GPIO_ACTIVE or BSP_GPIO_INACTIVE).
 */
void bsp_gpio_set(bsp_gpio_t pin, bsp_gpio_state_t state);

/**
 * @brief Read the current logical state of a board GPIO pin.
 * @param pin Board GPIO identifier.
 * @return BSP_GPIO_ACTIVE if pin is at its configured active level, else BSP_GPIO_INACTIVE.
 */
bsp_gpio_state_t bsp_gpio_get(bsp_gpio_t pin);

/**
 * @brief Toggle a board GPIO pin.
 * @param pin Board GPIO identifier.
 */
void bsp_gpio_toggle(bsp_gpio_t pin);

#ifdef __cplusplus
}
#endif

#endif /* BSP_GPIO_H */
