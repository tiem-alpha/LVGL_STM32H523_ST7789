#ifndef DISPLAY_PANEL_H
#define DISPLAY_PANEL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    DISPLAY_OK = 0,
    DISPLAY_ERR = -1,
    DISPLAY_BUSY = -2,
    DISPLAY_INVALID_ARG = -3,
} display_status_t;

typedef enum {
    DISPLAY_ROTATION_0 = 0,
    DISPLAY_ROTATION_90 = 1,
    DISPLAY_ROTATION_180 = 2,
    DISPLAY_ROTATION_270 = 3,
} display_rotation_t;

typedef void (*display_tx_cplt_cb_t)(void *user_data);

typedef struct display_panel display_panel_t;

typedef struct {
    display_status_t (*init)(display_panel_t *panel);
    display_status_t (*draw_region)(display_panel_t *panel, uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data, size_t len);
    display_status_t (*draw_region_async)(display_panel_t *panel, uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data, size_t len);
    display_status_t (*set_rotation)(display_panel_t *panel, display_rotation_t rotation);
    display_status_t (*sleep)(display_panel_t *panel, bool enter);
    display_status_t (*set_backlight)(display_panel_t *panel, bool on);
    display_status_t (*invert_colors)(display_panel_t *panel, bool invert);
    display_status_t (*fill_rect)(display_panel_t *panel, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565);
    bool (*is_busy)(const display_panel_t *panel);
    void (*set_tx_cplt_cb)(display_panel_t *panel, display_tx_cplt_cb_t cb, void *user_data);
    uint16_t (*get_width)(const display_panel_t *panel);
    uint16_t (*get_height)(const display_panel_t *panel);
} display_panel_ops_t;

struct display_panel {
    const display_panel_ops_t *ops;
    void *ctx;
};

static inline display_status_t display_panel_init(display_panel_t *panel)
{
    if ((panel == NULL) || (panel->ops == NULL) || (panel->ops->init == NULL)) {
        return DISPLAY_INVALID_ARG;
    }
    return panel->ops->init(panel);
}

static inline display_status_t display_panel_draw_region(display_panel_t *panel, uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data, size_t len)
{
    if ((panel == NULL) || (panel->ops == NULL) || (panel->ops->draw_region == NULL)) {
        return DISPLAY_INVALID_ARG;
    }
    return panel->ops->draw_region(panel, x, y, w, h, data, len);
}

static inline display_status_t display_panel_draw_region_async(display_panel_t *panel, uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data, size_t len)
{
    if ((panel == NULL) || (panel->ops == NULL) || (panel->ops->draw_region_async == NULL)) {
        return DISPLAY_INVALID_ARG;
    }
    return panel->ops->draw_region_async(panel, x, y, w, h, data, len);
}

static inline display_status_t display_panel_set_rotation(display_panel_t *panel, display_rotation_t rotation)
{
    if ((panel == NULL) || (panel->ops == NULL) || (panel->ops->set_rotation == NULL)) {
        return DISPLAY_INVALID_ARG;
    }
    return panel->ops->set_rotation(panel, rotation);
}

static inline display_status_t display_panel_sleep(display_panel_t *panel, bool enter)
{
    if ((panel == NULL) || (panel->ops == NULL) || (panel->ops->sleep == NULL)) {
        return DISPLAY_INVALID_ARG;
    }
    return panel->ops->sleep(panel, enter);
}

static inline display_status_t display_panel_set_backlight(display_panel_t *panel, bool on)
{
    if ((panel == NULL) || (panel->ops == NULL) || (panel->ops->set_backlight == NULL)) {
        return DISPLAY_INVALID_ARG;
    }
    return panel->ops->set_backlight(panel, on);
}

static inline display_status_t display_panel_invert_colors(display_panel_t *panel, bool invert)
{
    if ((panel == NULL) || (panel->ops == NULL) || (panel->ops->invert_colors == NULL)) {
        return DISPLAY_INVALID_ARG;
    }
    return panel->ops->invert_colors(panel, invert);
}

static inline display_status_t display_panel_fill_rect(display_panel_t *panel, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565)
{
    if ((panel == NULL) || (panel->ops == NULL) || (panel->ops->fill_rect == NULL)) {
        return DISPLAY_INVALID_ARG;
    }
    return panel->ops->fill_rect(panel, x, y, w, h, rgb565);
}

static inline bool display_panel_is_busy(const display_panel_t *panel)
{
    if ((panel == NULL) || (panel->ops == NULL) || (panel->ops->is_busy == NULL)) {
        return false;
    }
    return panel->ops->is_busy(panel);
}

static inline void display_panel_set_tx_cplt_cb(display_panel_t *panel, display_tx_cplt_cb_t cb, void *user_data)
{
    if ((panel != NULL) && (panel->ops != NULL) && (panel->ops->set_tx_cplt_cb != NULL)) {
        panel->ops->set_tx_cplt_cb(panel, cb, user_data);
    }
}

static inline uint16_t display_panel_get_width(const display_panel_t *panel)
{
    if ((panel == NULL) || (panel->ops == NULL) || (panel->ops->get_width == NULL)) {
        return 0U;
    }
    return panel->ops->get_width(panel);
}

static inline uint16_t display_panel_get_height(const display_panel_t *panel)
{
    if ((panel == NULL) || (panel->ops == NULL) || (panel->ops->get_height == NULL)) {
        return 0U;
    }
    return panel->ops->get_height(panel);
}

#ifdef __cplusplus
}
#endif

#endif /* DISPLAY_PANEL_H */
