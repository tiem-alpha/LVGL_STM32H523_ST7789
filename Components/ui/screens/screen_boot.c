#include "screen_boot.h"
#include "loading_process.h"

lv_obj_t *screen_boot_create(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_t *loading = loading_process_create(scr);
    lv_obj_center(loading);
    return scr;
}
