#include "lvgl_port_disp.h"
#include "log.h"

#ifndef LVGL_PORT_DISP_BUF_LINES
#define LVGL_PORT_DISP_BUF_LINES 40U
#endif

#ifndef LVGL_PORT_DISP_MAX_HOR_RES
#define LVGL_PORT_DISP_MAX_HOR_RES 240U
#endif

/* Double buffers in RGB565 (2 bytes per pixel), aligned for LVGL draw buffer */
LV_ATTRIBUTE_MEM_ALIGN static uint8_t s_draw_buf1[LVGL_PORT_DISP_MAX_HOR_RES * LVGL_PORT_DISP_BUF_LINES * 2U];
LV_ATTRIBUTE_MEM_ALIGN static uint8_t s_draw_buf2[LVGL_PORT_DISP_MAX_HOR_RES * LVGL_PORT_DISP_BUF_LINES * 2U];

static void lvgl_port_tx_cplt_cb(void *user_data)
{
    lv_display_t *disp = (lv_display_t *)user_data;
    if (disp != NULL) {
        lv_display_flush_ready(disp);
    }
}

static void lvgl_port_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    display_panel_t *panel = (display_panel_t *)lv_display_get_user_data(disp);
    if (panel == NULL) {
        lv_display_flush_ready(disp);
        return;
    }

    uint16_t w = (uint16_t)(area->x2 - area->x1 + 1);
    uint16_t h = (uint16_t)(area->y2 - area->y1 + 1);
    uint32_t px_cnt = (uint32_t)w * (uint32_t)h;

    /* Swap RGB565 to big-endian for SPI TFT panels */
    lv_draw_sw_rgb565_swap(px_map, px_cnt);

    display_status_t st = display_panel_draw_region_async(
        panel,
        (uint16_t)area->x1,
        (uint16_t)area->y1,
        w,
        h,
        px_map,
        (size_t)px_cnt * 2U
    );

    if (st != DISPLAY_OK) {
        log_println("[LVGL] draw_region_async failed!");
        lv_display_flush_ready(disp);
    }
}

lv_display_t *lvgl_port_disp_init(display_panel_t *panel)
{
    if (panel == NULL) {
        return NULL;
    }

    uint16_t width = display_panel_get_width(panel);
    uint16_t height = display_panel_get_height(panel);
    if ((width == 0U) || (height == 0U)) {
        return NULL;
    }

    lv_display_t *disp = lv_display_create((int32_t)width, (int32_t)height);
    if (disp == NULL) {
        return NULL;
    }

    lv_display_set_user_data(disp, panel);
    lv_display_set_buffers(disp, s_draw_buf1, s_draw_buf2, sizeof(s_draw_buf1), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, lvgl_port_flush_cb);

    display_panel_set_tx_cplt_cb(panel, lvgl_port_tx_cplt_cb, disp);

    log_print("[LVGL] Display port ready: ");
    log_print_u32_dec(width);
    log_print("x");
    log_print_u32_dec(height);
    log_println("");

    return disp;
}
