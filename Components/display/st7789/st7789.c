/**
 * @file    st7789.c
 * @brief   ST7789 TFT LCD controller driver implementing display.h.
 *
 * Compiled when BOARD_DISPLAY_ST7789 is set to 1 in board_config.h.
 * Communicates exclusively through display_bus.h for full MCU portability.
 *
 * @author  Nguyen Tiem
 * @date    2026
 * @copyright Copyright (c) 2026 Nguyen Tiem. All rights reserved.
 */

#include "board_config.h"

#if defined(BOARD_DISPLAY_ST7789) && (BOARD_DISPLAY_ST7789 == 1)

#include "display.h"
#include "display_bus.h"
#include "log.h"

/* ST7789 commands */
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
#define ST7789_MADCTL_RGB 0x00U

#define ST7789_FILL_CHUNK_PX 240U

static uint16_t s_width = BOARD_LCD_WIDTH;
static uint16_t s_height = BOARD_LCD_HEIGHT;
static uint16_t s_x_offset = 0U;
static uint16_t s_y_offset = 0U;

static display_status_t map_bus_status(display_bus_status_t st)
{
    switch (st) {
        case DISPLAY_BUS_OK:          return DISPLAY_OK;
        case DISPLAY_BUS_BUSY:        return DISPLAY_BUSY;
        case DISPLAY_BUS_INVALID_ARG: return DISPLAY_INVALID_ARG;
        default:                      return DISPLAY_ERR;
    }
}

static display_status_t st7789_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint16_t xa = (uint16_t)(x0 + s_x_offset);
    uint16_t xb = (uint16_t)(x1 + s_x_offset);
    uint16_t ya = (uint16_t)(y0 + s_y_offset);
    uint16_t yb = (uint16_t)(y1 + s_y_offset);

    uint8_t col_data[4] = {
        (uint8_t)(xa >> 8), (uint8_t)(xa & 0xFFU),
        (uint8_t)(xb >> 8), (uint8_t)(xb & 0xFFU)
    };
    uint8_t row_data[4] = {
        (uint8_t)(ya >> 8), (uint8_t)(ya & 0xFFU),
        (uint8_t)(yb >> 8), (uint8_t)(yb & 0xFFU)
    };

    display_bus_status_t st = display_bus_write_command(ST7789_CMD_CASET);
    if (st != DISPLAY_BUS_OK) return map_bus_status(st);
    st = display_bus_write_data(col_data, sizeof(col_data));
    if (st != DISPLAY_BUS_OK) return map_bus_status(st);

    st = display_bus_write_command(ST7789_CMD_RASET);
    if (st != DISPLAY_BUS_OK) return map_bus_status(st);
    st = display_bus_write_data(row_data, sizeof(row_data));
    if (st != DISPLAY_BUS_OK) return map_bus_status(st);

    st = display_bus_write_command(ST7789_CMD_RAMWR);
    return map_bus_status(st);
}

display_status_t display_set_rotation(display_rotation_t rotation)
{
    uint8_t madctl = ST7789_MADCTL_RGB;

    switch (rotation) {
        case DISPLAY_ROTATION_0:
            madctl = ST7789_MADCTL_RGB;
            s_width = BOARD_LCD_WIDTH;
            s_height = BOARD_LCD_HEIGHT;
            s_x_offset = 0U;
            s_y_offset = 0U;
            break;

        case DISPLAY_ROTATION_90:
            madctl = ST7789_MADCTL_MX | ST7789_MADCTL_MV | ST7789_MADCTL_RGB;
            s_width = BOARD_LCD_HEIGHT;
            s_height = BOARD_LCD_WIDTH;
            s_x_offset = 0U;
            s_y_offset = 0U;
            break;

        case DISPLAY_ROTATION_180:
            madctl = ST7789_MADCTL_MX | ST7789_MADCTL_MY | ST7789_MADCTL_RGB;
            s_width = BOARD_LCD_WIDTH;
            s_height = BOARD_LCD_HEIGHT;
            s_x_offset = 0U;
            s_y_offset = (uint16_t)(320U - BOARD_LCD_HEIGHT);
            break;

        case DISPLAY_ROTATION_270:
            madctl = ST7789_MADCTL_MY | ST7789_MADCTL_MV | ST7789_MADCTL_RGB;
            s_width = BOARD_LCD_HEIGHT;
            s_height = BOARD_LCD_WIDTH;
            s_x_offset = (uint16_t)(320U - BOARD_LCD_HEIGHT);
            s_y_offset = 0U;
            break;

        default:
            return DISPLAY_INVALID_ARG;
    }

    display_bus_status_t st = display_bus_write_command(ST7789_CMD_MADCTL);
    if (st != DISPLAY_BUS_OK) return map_bus_status(st);
    return map_bus_status(display_bus_write_data(&madctl, 1U));
}

display_status_t display_sleep(bool enter)
{
    if (enter) {
        display_bus_set_backlight(false);
        display_bus_status_t st = display_bus_write_command(ST7789_CMD_DISPOFF);
        if (st != DISPLAY_BUS_OK) return map_bus_status(st);
        st = display_bus_write_command(ST7789_CMD_SLPIN);
        display_bus_delay_ms(120U);
        return map_bus_status(st);
    }

    display_bus_status_t st = display_bus_write_command(ST7789_CMD_SLPOUT);
    if (st != DISPLAY_BUS_OK) return map_bus_status(st);
    display_bus_delay_ms(120U);
    st = display_bus_write_command(ST7789_CMD_DISPON);
    if (st != DISPLAY_BUS_OK) return map_bus_status(st);
    display_bus_delay_ms(20U);
    display_bus_set_backlight(true);
    return DISPLAY_OK;
}

display_status_t display_set_backlight(bool on)
{
    display_bus_set_backlight(on);
    return DISPLAY_OK;
}

display_status_t display_invert_colors(bool invert)
{
    return map_bus_status(display_bus_write_command(invert ? ST7789_CMD_INVON : ST7789_CMD_INVOFF));
}

display_status_t display_init(void)
{
    if (display_bus_init() != DISPLAY_BUS_OK) {
        return DISPLAY_ERR;
    }

    uint8_t colmod = 0x55U; /* RGB565 */

    /* Hardware reset */
    display_bus_set_reset(true);
    display_bus_delay_ms(20U);
    display_bus_set_reset(false);
    display_bus_delay_ms(120U);

    display_bus_write_command(ST7789_CMD_SWRESET);
    display_bus_delay_ms(150U);

    display_bus_write_command(ST7789_CMD_SLPOUT);
    display_bus_delay_ms(120U);

    display_bus_write_command(ST7789_CMD_COLMOD);
    display_bus_write_data(&colmod, 1U);
    display_bus_delay_ms(10U);

    display_set_rotation(BOARD_LCD_ROTATION);
    display_invert_colors(BOARD_LCD_INVERT_COLORS);
    display_bus_delay_ms(10U);

    display_bus_write_command(ST7789_CMD_NORON);
    display_bus_delay_ms(10U);

    display_bus_write_command(ST7789_CMD_DISPON);
    display_bus_delay_ms(20U);

    display_bus_set_backlight(true);
    log_println("[DISP] ST7789 initialized");
    return DISPLAY_OK;
}

display_status_t display_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565)
{
    if ((w == 0U) || (h == 0U) || (x >= s_width) || (y >= s_height)) {
        return DISPLAY_INVALID_ARG;
    }

    if ((x + w) > s_width)  w = (uint16_t)(s_width - x);
    if ((y + h) > s_height) h = (uint16_t)(s_height - y);

    uint8_t buf[ST7789_FILL_CHUNK_PX * 2U];
    uint8_t hi = (uint8_t)(rgb565 >> 8);
    uint8_t lo = (uint8_t)(rgb565 & 0xFFU);

    uint32_t total_px = (uint32_t)w * (uint32_t)h;
    uint32_t fill_px = (total_px < ST7789_FILL_CHUNK_PX) ? total_px : ST7789_FILL_CHUNK_PX;
    for (uint32_t i = 0U; i < fill_px; i++) {
        buf[2U * i]      = hi;
        buf[2U * i + 1U] = lo;
    }

    display_status_t st = st7789_set_window(x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));
    if (st != DISPLAY_OK) return st;

    while (total_px > 0U) {
        uint32_t chunk_px = (total_px > ST7789_FILL_CHUNK_PX) ? ST7789_FILL_CHUNK_PX : total_px;
        display_bus_status_t bst = display_bus_write_data(buf, chunk_px * 2U);
        if (bst != DISPLAY_BUS_OK) return map_bus_status(bst);
        total_px -= chunk_px;
    }

    return DISPLAY_OK;
}

display_status_t display_draw_region(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data, size_t len)
{
    if ((data == NULL) || (w == 0U) || (h == 0U) || (len == 0U)) {
        return DISPLAY_INVALID_ARG;
    }

    display_status_t st = st7789_set_window(x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));
    if (st != DISPLAY_OK) return st;

    return map_bus_status(display_bus_write_data(data, len));
}

display_status_t display_draw_region_async(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data, size_t len)
{
    if ((data == NULL) || (w == 0U) || (h == 0U) || (len == 0U)) {
        return DISPLAY_INVALID_ARG;
    }
    if (display_bus_is_busy()) {
        return DISPLAY_BUSY;
    }

    display_status_t st = st7789_set_window(x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));
    if (st != DISPLAY_OK) return st;

    return map_bus_status(display_bus_transfer(data, len));
}

bool display_is_busy(void)
{
    return display_bus_is_busy();
}

void display_set_tx_cplt_cb(display_tx_cplt_cb_t cb, void *user_data)
{
    display_bus_set_tx_cplt_cb(cb, user_data);
}

uint16_t display_get_width(void)
{
    return s_width;
}

uint16_t display_get_height(void)
{
    return s_height;
}

#endif /* BOARD_DISPLAY_ST7789 */
