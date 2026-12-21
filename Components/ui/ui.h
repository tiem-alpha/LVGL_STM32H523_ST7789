#ifndef UI_H
#define UI_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>
#include "display_panel.h"

typedef uint32_t (*ui_tick_cb_t)(void);

/* Initializes LVGL, display port, and loads the initial screen */
bool ui_init(display_panel_t *panel, ui_tick_cb_t tick_cb);

/* Runs LVGL periodic timer/render handler */
void ui_process(void);

#ifdef __cplusplus
}
#endif

#endif /* UI_H */
