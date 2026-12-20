#ifndef ST7789_PANEL_H
#define ST7789_PANEL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "display_bus.h"
#include "display_panel.h"

typedef struct {
    display_bus_t *bus;
    uint16_t width;              /* 0 -> defaults to 240 */
    uint16_t height;             /* 0 -> defaults to 240 */
    display_rotation_t rotation;
    bool invert_colors;          /* true for most ST7789 IPS panels */
} st7789_panel_config_t;

typedef struct {
    display_panel_t base;        /* Must be first or referenced via st7789_panel_get_interface() */
    display_bus_t *bus;
    uint16_t base_width;
    uint16_t base_height;
    uint16_t width;
    uint16_t height;
    uint16_t x_offset;
    uint16_t y_offset;
    display_rotation_t rotation;
    bool invert_colors;
} st7789_panel_t;

display_status_t st7789_panel_create(st7789_panel_t *inst, const st7789_panel_config_t *cfg);

static inline display_panel_t *st7789_panel_get_interface(st7789_panel_t *inst)
{
    return (inst != NULL) ? &inst->base : NULL;
}

#ifdef __cplusplus
}
#endif

#endif /* ST7789_PANEL_H */
