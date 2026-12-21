#ifndef MAIN_LOADING_PROCESS_H_
#define MAIN_LOADING_PROCESS_H_

#include <stdbool.h>

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Create the four-dot indeterminate loading animation from animation/loading.
 *
 * The returned object is transparent, 96 x 96 pixels, and starts animating
 * immediately.  It can be resized with lv_obj_set_size(); use a square size
 * to preserve the Android drawable's proportions.  Deleting the returned
 * object also stops and releases its animation.
 *
 * Example:
 *   lv_obj_t *loading = loading_process_create(lv_screen_active());
 *   lv_obj_center(loading);
 */
lv_obj_t *loading_process_create(lv_obj_t *parent);

/** Start or stop the animation without changing the object's visibility. */
void loading_process_set_running(lv_obj_t *loading, bool running);

#ifdef __cplusplus
}
#endif

#endif /* MAIN_LOADING_PROCESS_H_ */
