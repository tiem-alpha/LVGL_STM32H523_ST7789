/**
 * @file    lvgl_port_disp.h
 * @brief   LVGL v9 display port binding to the static display driver API.
 *
 * @author  Nguyen Tiem
 * @date    2026
 * @copyright Copyright (c) 2026 Nguyen Tiem. All rights reserved.
 */

#ifndef LVGL_PORT_DISP_H
#define LVGL_PORT_DISP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

/**
 * @brief Create and configure an LVGL display using double partial buffers and DMA flush.
 * @return Pointer to the created lv_display_t instance, or NULL on failure.
 */
lv_display_t *lvgl_port_disp_init(void);

#ifdef __cplusplus
}
#endif

#endif /* LVGL_PORT_DISP_H */
