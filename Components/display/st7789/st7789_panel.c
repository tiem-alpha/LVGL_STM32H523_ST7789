#include "st7789_panel.h"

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

#define ST7789_DEFAULT_WIDTH  240U
#define ST7789_DEFAULT_HEIGHT 240U
#define ST7789_FILL_CHUNK_PX  240U

static display_status_t map_bus_status(display_bus_status_t st)
{
    switch (st) {
        case DISPLAY_BUS_OK:          return DISPLAY_OK;
        case DISPLAY_BUS_BUSY:        return DISPLAY_BUSY;
        case DISPLAY_BUS_INVALID_ARG: return DISPLAY_INVALID_ARG;
        default:                      return DISPLAY_ERR;
    }
}

static display_status_t st7789_set_window(st7789_panel_t *dev, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint16_t xa = (uint16_t)(x0 + dev->x_offset);
    uint16_t xb = (uint16_t)(x1 + dev->x_offset);
    uint16_t ya = (uint16_t)(y0 + dev->y_offset);
    uint16_t yb = (uint16_t)(y1 + dev->y_offset);

    uint8_t col_data[4] = {
        (uint8_t)(xa >> 8), (uint8_t)(xa & 0xFFU),
        (uint8_t)(xb >> 8), (uint8_t)(xb & 0xFFU)
    };
    uint8_t row_data[4] = {
        (uint8_t)(ya >> 8), (uint8_t)(ya & 0xFFU),
        (uint8_t)(yb >> 8), (uint8_t)(yb & 0xFFU)
    };

    display_bus_status_t st = display_bus_write_command(dev->bus, ST7789_CMD_CASET);
    if (st != DISPLAY_BUS_OK) return map_bus_status(st);
    st = display_bus_write_data(dev->bus, col_data, sizeof(col_data));
    if (st != DISPLAY_BUS_OK) return map_bus_status(st);

    st = display_bus_write_command(dev->bus, ST7789_CMD_RASET);
    if (st != DISPLAY_BUS_OK) return map_bus_status(st);
    st = display_bus_write_data(dev->bus, row_data, sizeof(row_data));
    if (st != DISPLAY_BUS_OK) return map_bus_status(st);

    st = display_bus_write_command(dev->bus, ST7789_CMD_RAMWR);
    return map_bus_status(st);
}

static display_status_t st7789_set_rotation(display_panel_t *panel, display_rotation_t rotation)
{
    st7789_panel_t *dev = (st7789_panel_t *)panel->ctx;
    uint8_t madctl = ST7789_MADCTL_RGB;

    switch (rotation) {
        case DISPLAY_ROTATION_0:
            madctl = ST7789_MADCTL_RGB;
            dev->width = dev->base_width;
            dev->height = dev->base_height;
            dev->x_offset = 0U;
            dev->y_offset = 0U;
            break;

        case DISPLAY_ROTATION_90:
            madctl = ST7789_MADCTL_MX | ST7789_MADCTL_MV | ST7789_MADCTL_RGB;
            dev->width = dev->base_height;
            dev->height = dev->base_width;
            dev->x_offset = 0U;
            dev->y_offset = 0U;
            break;

        case DISPLAY_ROTATION_180:
            madctl = ST7789_MADCTL_MX | ST7789_MADCTL_MY | ST7789_MADCTL_RGB;
            dev->width = dev->base_width;
            dev->height = dev->base_height;
            dev->x_offset = 0U;
            dev->y_offset = (uint16_t)(320U - dev->base_height);
            break;

        case DISPLAY_ROTATION_270:
            madctl = ST7789_MADCTL_MY | ST7789_MADCTL_MV | ST7789_MADCTL_RGB;
            dev->width = dev->base_height;
            dev->height = dev->base_width;
            dev->x_offset = (uint16_t)(320U - dev->base_height);
            dev->y_offset = 0U;
            break;

        default:
            return DISPLAY_INVALID_ARG;
    }

    dev->rotation = rotation;
    display_bus_status_t st = display_bus_write_command(dev->bus, ST7789_CMD_MADCTL);
    if (st != DISPLAY_BUS_OK) return map_bus_status(st);
    return map_bus_status(display_bus_write_data(dev->bus, &madctl, 1U));
}

static display_status_t st7789_sleep(display_panel_t *panel, bool enter)
{
    st7789_panel_t *dev = (st7789_panel_t *)panel->ctx;
    if (enter) {
        display_bus_set_backlight(dev->bus, false);
        display_bus_status_t st = display_bus_write_command(dev->bus, ST7789_CMD_DISPOFF);
        if (st != DISPLAY_BUS_OK) return map_bus_status(st);
        st = display_bus_write_command(dev->bus, ST7789_CMD_SLPIN);
        display_bus_delay_ms(dev->bus, 120U);
        return map_bus_status(st);
    }

    display_bus_status_t st = display_bus_write_command(dev->bus, ST7789_CMD_SLPOUT);
    if (st != DISPLAY_BUS_OK) return map_bus_status(st);
    display_bus_delay_ms(dev->bus, 120U);
    st = display_bus_write_command(dev->bus, ST7789_CMD_DISPON);
    if (st != DISPLAY_BUS_OK) return map_bus_status(st);
    display_bus_delay_ms(dev->bus, 20U);
    display_bus_set_backlight(dev->bus, true);
    return DISPLAY_OK;
}

static display_status_t st7789_set_backlight(display_panel_t *panel, bool on)
{
    st7789_panel_t *dev = (st7789_panel_t *)panel->ctx;
    display_bus_set_backlight(dev->bus, on);
    return DISPLAY_OK;
}

static display_status_t st7789_invert_colors(display_panel_t *panel, bool invert)
{
    st7789_panel_t *dev = (st7789_panel_t *)panel->ctx;
    dev->invert_colors = invert;
    return map_bus_status(display_bus_write_command(dev->bus, invert ? ST7789_CMD_INVON : ST7789_CMD_INVOFF));
}

static display_status_t st7789_init(display_panel_t *panel)
{
    st7789_panel_t *dev = (st7789_panel_t *)panel->ctx;
    uint8_t colmod = 0x55U; /* RGB565 */

    /* Hardware reset */
    display_bus_set_reset(dev->bus, true);
    display_bus_delay_ms(dev->bus, 20U);
    display_bus_set_reset(dev->bus, false);
    display_bus_delay_ms(dev->bus, 120U);

    display_bus_write_command(dev->bus, ST7789_CMD_SWRESET);
    display_bus_delay_ms(dev->bus, 150U);

    display_bus_write_command(dev->bus, ST7789_CMD_SLPOUT);
    display_bus_delay_ms(dev->bus, 120U);

    display_bus_write_command(dev->bus, ST7789_CMD_COLMOD);
    display_bus_write_data(dev->bus, &colmod, 1U);
    display_bus_delay_ms(dev->bus, 10U);

    st7789_set_rotation(panel, dev->rotation);
    st7789_invert_colors(panel, dev->invert_colors);
    display_bus_delay_ms(dev->bus, 10U);

    display_bus_write_command(dev->bus, ST7789_CMD_NORON);
    display_bus_delay_ms(dev->bus, 10U);

    display_bus_write_command(dev->bus, ST7789_CMD_DISPON);
    display_bus_delay_ms(dev->bus, 20U);

    display_bus_set_backlight(dev->bus, true);
    return DISPLAY_OK;
}

static display_status_t st7789_fill_rect(display_panel_t *panel, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565)
{
    st7789_panel_t *dev = (st7789_panel_t *)panel->ctx;
    if ((w == 0U) || (h == 0U) || (x >= dev->width) || (y >= dev->height)) {
        return DISPLAY_INVALID_ARG;
    }

    if ((x + w) > dev->width)  w = (uint16_t)(dev->width - x);
    if ((y + h) > dev->height) h = (uint16_t)(dev->height - y);

    uint8_t buf[ST7789_FILL_CHUNK_PX * 2U];
    uint8_t hi = (uint8_t)(rgb565 >> 8);
    uint8_t lo = (uint8_t)(rgb565 & 0xFFU);

    uint32_t total_px = (uint32_t)w * (uint32_t)h;
    uint32_t fill_px = (total_px < ST7789_FILL_CHUNK_PX) ? total_px : ST7789_FILL_CHUNK_PX;
    for (uint32_t i = 0U; i < fill_px; i++) {
        buf[2U * i]      = hi;
        buf[2U * i + 1U] = lo;
    }

    display_status_t st = st7789_set_window(dev, x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));
    if (st != DISPLAY_OK) return st;

    while (total_px > 0U) {
        uint32_t chunk_px = (total_px > ST7789_FILL_CHUNK_PX) ? ST7789_FILL_CHUNK_PX : total_px;
        display_bus_status_t bst = display_bus_write_data(dev->bus, buf, chunk_px * 2U);
        if (bst != DISPLAY_BUS_OK) return map_bus_status(bst);
        total_px -= chunk_px;
    }

    return DISPLAY_OK;
}

static display_status_t st7789_draw_region(display_panel_t *panel, uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data, size_t len)
{
    st7789_panel_t *dev = (st7789_panel_t *)panel->ctx;
    if ((data == NULL) || (w == 0U) || (h == 0U) || (len == 0U)) {
        return DISPLAY_INVALID_ARG;
    }

    display_status_t st = st7789_set_window(dev, x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));
    if (st != DISPLAY_OK) return st;

    return map_bus_status(display_bus_write_data(dev->bus, data, len));
}

static display_status_t st7789_draw_region_async(display_panel_t *panel, uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data, size_t len)
{
    st7789_panel_t *dev = (st7789_panel_t *)panel->ctx;
    if ((data == NULL) || (w == 0U) || (h == 0U) || (len == 0U)) {
        return DISPLAY_INVALID_ARG;
    }
    if (display_bus_is_busy(dev->bus)) {
        return DISPLAY_BUSY;
    }

    display_status_t st = st7789_set_window(dev, x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));
    if (st != DISPLAY_OK) return st;

    return map_bus_status(display_bus_transfer(dev->bus, data, len));
}

static bool st7789_is_busy(const display_panel_t *panel)
{
    const st7789_panel_t *dev = (const st7789_panel_t *)panel->ctx;
    return display_bus_is_busy(dev->bus);
}

static void st7789_set_tx_cplt_cb(display_panel_t *panel, display_tx_cplt_cb_t cb, void *user_data)
{
    st7789_panel_t *dev = (st7789_panel_t *)panel->ctx;
    display_bus_set_tx_cplt_cb(dev->bus, cb, user_data);
}

static uint16_t st7789_get_width(const display_panel_t *panel)
{
    const st7789_panel_t *dev = (const st7789_panel_t *)panel->ctx;
    return dev->width;
}

static uint16_t st7789_get_height(const display_panel_t *panel)
{
    const st7789_panel_t *dev = (const st7789_panel_t *)panel->ctx;
    return dev->height;
}

static const display_panel_ops_t s_st7789_ops = {
    .init              = st7789_init,
    .draw_region       = st7789_draw_region,
    .draw_region_async = st7789_draw_region_async,
    .set_rotation      = st7789_set_rotation,
    .sleep             = st7789_sleep,
    .set_backlight     = st7789_set_backlight,
    .invert_colors     = st7789_invert_colors,
    .fill_rect         = st7789_fill_rect,
    .is_busy           = st7789_is_busy,
    .set_tx_cplt_cb    = st7789_set_tx_cplt_cb,
    .get_width         = st7789_get_width,
    .get_height        = st7789_get_height,
};

display_status_t st7789_panel_create(st7789_panel_t *inst, const st7789_panel_config_t *cfg)
{
    if ((inst == NULL) || (cfg == NULL) || (cfg->bus == NULL)) {
        return DISPLAY_INVALID_ARG;
    }

    inst->base.ops      = &s_st7789_ops;
    inst->base.ctx      = inst;
    inst->bus           = cfg->bus;
    inst->base_width    = (cfg->width != 0U) ? cfg->width : ST7789_DEFAULT_WIDTH;
    inst->base_height   = (cfg->height != 0U) ? cfg->height : ST7789_DEFAULT_HEIGHT;
    inst->width         = inst->base_width;
    inst->height        = inst->base_height;
    inst->x_offset      = 0U;
    inst->y_offset      = 0U;
    inst->rotation      = cfg->rotation;
    inst->invert_colors = cfg->invert_colors;

    return DISPLAY_OK;
}
