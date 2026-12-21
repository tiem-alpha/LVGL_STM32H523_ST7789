#ifndef UI_SCREEN_BOOT_H
#define UI_SCREEN_BOOT_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

/* Creates and returns the boot/loading screen */
lv_obj_t *screen_boot_create(void);

#ifdef __cplusplus
}
#endif

#endif /* UI_SCREEN_BOOT_H */
