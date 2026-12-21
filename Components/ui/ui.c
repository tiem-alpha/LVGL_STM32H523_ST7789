#include "ui.h"
#include "lvgl.h"
#include "lvgl_port_disp.h"
#include "screen_boot.h"
#include "log.h"

bool ui_init(display_panel_t *panel, ui_tick_cb_t tick_cb)
{
    if ((panel == NULL) || (tick_cb == NULL)) {
        return false;
    }

    lv_init();
    lv_tick_set_cb(tick_cb);

    if (lvgl_port_disp_init(panel) == NULL) {
        log_println("[UI] lvgl_port_disp_init failed!");
        return false;
    }

    lv_obj_t *boot_scr = screen_boot_create();
    lv_screen_load(boot_scr);

    log_println("[UI] Boot screen ready.");
    return true;
}

void ui_process(void)
{
    lv_timer_handler();
}
