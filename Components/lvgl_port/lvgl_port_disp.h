#ifndef LVGL_PORT_DISP_H
#define LVGL_PORT_DISP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "display_panel.h"
#include "lvgl.h"

/* Creates and binds an LVGL display to any display_panel_t implementation */
lv_display_t *lvgl_port_disp_init(display_panel_t *panel);

#ifdef __cplusplus
}
#endif

#endif /* LVGL_PORT_DISP_H */
