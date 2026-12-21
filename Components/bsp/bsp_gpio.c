/**
 * @file    bsp_gpio.c
 * @brief   STM32 HAL implementation of the unified logical GPIO interface.
 *
 * Maps each bsp_gpio_t enum to its STM32 GPIO port, pin, and active polarity
 * configured in board_config.h.
 *
 * @author  Nguyen Tiem
 * @date    2026
 * @copyright Copyright (c) 2026 Nguyen Tiem. All rights reserved.
 */

#include "bsp_gpio.h"
#include "bsp_hw_stm32.h"

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
    GPIO_PinState active_level;
} bsp_gpio_map_t;

static const bsp_gpio_map_t s_gpio_map[BSP_GPIO_COUNT] = {
    [BSP_GPIO_LCD_CS]  = { BOARD_LCD_CS_PORT,  BOARD_LCD_CS_PIN,  BOARD_LCD_CS_ACTIVE  },
    [BSP_GPIO_LCD_DC]  = { BOARD_LCD_DC_PORT,  BOARD_LCD_DC_PIN,  BOARD_LCD_DC_ACTIVE  },
    [BSP_GPIO_LCD_RST] = { BOARD_LCD_RST_PORT, BOARD_LCD_RST_PIN, BOARD_LCD_RST_ACTIVE },
    [BSP_GPIO_LCD_BL]  = { BOARD_LCD_BL_PORT,  BOARD_LCD_BL_PIN,  BOARD_LCD_BL_ACTIVE  },
};

static void enable_gpio_port_clock(const GPIO_TypeDef *port)
{
    if (port == GPIOA)      { __HAL_RCC_GPIOA_CLK_ENABLE(); }
    else if (port == GPIOB) { __HAL_RCC_GPIOB_CLK_ENABLE(); }
    else if (port == GPIOC) { __HAL_RCC_GPIOC_CLK_ENABLE(); }
    else if (port == GPIOD) { __HAL_RCC_GPIOD_CLK_ENABLE(); }
    else if (port == GPIOH) { __HAL_RCC_GPIOH_CLK_ENABLE(); }
}

void bsp_gpio_init(void)
{
    GPIO_InitTypeDef init = {0};
    init.Mode  = GPIO_MODE_OUTPUT_PP;
    init.Pull  = GPIO_NOPULL;
    init.Speed = GPIO_SPEED_FREQ_HIGH;

    for (uint32_t i = 0U; i < (uint32_t)BSP_GPIO_COUNT; i++) {
        enable_gpio_port_clock(s_gpio_map[i].port);
        bsp_gpio_set((bsp_gpio_t)i, BSP_GPIO_INACTIVE);
        init.Pin = s_gpio_map[i].pin;
        HAL_GPIO_Init(s_gpio_map[i].port, &init);
    }
}

void bsp_gpio_set(bsp_gpio_t pin, bsp_gpio_state_t state)
{
    if (pin >= BSP_GPIO_COUNT) {
        return;
    }

    const bsp_gpio_map_t *m = &s_gpio_map[pin];
    GPIO_PinState hw_level;
    if (state == BSP_GPIO_ACTIVE) {
        hw_level = m->active_level;
    } else {
        hw_level = (m->active_level == GPIO_PIN_SET) ? GPIO_PIN_RESET : GPIO_PIN_SET;
    }

    HAL_GPIO_WritePin(m->port, m->pin, hw_level);
}

bsp_gpio_state_t bsp_gpio_get(bsp_gpio_t pin)
{
    if (pin >= BSP_GPIO_COUNT) {
        return BSP_GPIO_INACTIVE;
    }

    const bsp_gpio_map_t *m = &s_gpio_map[pin];
    GPIO_PinState hw_level = HAL_GPIO_ReadPin(m->port, m->pin);
    return (hw_level == m->active_level) ? BSP_GPIO_ACTIVE : BSP_GPIO_INACTIVE;
}

void bsp_gpio_toggle(bsp_gpio_t pin)
{
    if (pin >= BSP_GPIO_COUNT) {
        return;
    }

    HAL_GPIO_TogglePin(s_gpio_map[pin].port, s_gpio_map[pin].pin);
}
