#include "loading_process.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>

/* Values copied from ic_process.xml and ani_process[2-9].xml. */
#define LOADING_SIZE_PX             96
#define LOADING_PERIOD_MS           983
#define LOADING_DOT_DIAMETER_RATIO  (18.0f / 96.0f)
#define LOADING_OUTER_RADIUS_RATIO  (35.0f / 96.0f)
#define LOADING_INNER_RADIUS_RATIO  (15.0f / 96.0f)
#define LOADING_CONTRACT_FRACTION   0.5086f
#define LOADING_PI                  3.14159265358979323846f

#define LOADING_GREEN 0x00FF00
#define LOADING_BLUE  0x0000FF

/* Android's pathInterpolator(x1, y1, x2, y2), evaluated for x in [0, 1]. */
static float loading_cubic_bezier(float x, float x1, float y1, float x2, float y2)
{
    float t = x;

    /* Solve Bx(t) = x.  The short bisection is stable on ESP32 and only runs
     * when LVGL refreshes the animation. */
    float low = 0.0f;
    float high = 1.0f;
    for(uint8_t i = 0; i < 12; ++i) {
        t = (low + high) * 0.5f;
        const float inv_t = 1.0f - t;
        const float bx = 3.0f * inv_t * inv_t * t * x1 +
                         3.0f * inv_t * t * t * x2 + t * t * t;
        if(bx < x) low = t;
        else high = t;
    }

    const float inv_t = 1.0f - t;
    return 3.0f * inv_t * inv_t * t * y1 +
           3.0f * inv_t * t * t * y2 + t * t * t;
}

static float loading_radius(float phase, float outer_radius, float inner_radius)
{
    if(phase <= LOADING_CONTRACT_FRACTION) {
        const float local_phase = phase / LOADING_CONTRACT_FRACTION;
        const float eased = loading_cubic_bezier(local_phase, 0.33f, 0.0f, 0.30f, 1.0f);
        return outer_radius + (inner_radius - outer_radius) * eased;
    }

    const float local_phase = (phase - LOADING_CONTRACT_FRACTION) /
                              (1.0f - LOADING_CONTRACT_FRACTION);
    const float eased = loading_cubic_bezier(local_phase, 0.34f, 0.0f, 0.31f, 0.97f);
    return inner_radius + (outer_radius - inner_radius) * eased;
}

static void loading_set_dot_position(lv_obj_t *dot, float center_x, float center_y,
                                     float radius, float base_angle, float rotation,
                                     lv_coord_t dot_size)
{
    const float angle = base_angle + rotation;
    const lv_coord_t x = (lv_coord_t)lroundf(center_x + cosf(angle) * radius - dot_size / 2.0f);
    const lv_coord_t y = (lv_coord_t)lroundf(center_y + sinf(angle) * radius - dot_size / 2.0f);
    lv_obj_set_pos(dot, x, y);
}

static void loading_update(lv_obj_t *loading, int32_t value)
{
    if(loading == NULL || !lv_obj_is_valid(loading)) return;

    const lv_coord_t width = lv_obj_get_width(loading);
    const lv_coord_t height = lv_obj_get_height(loading);
    const lv_coord_t min_side = LV_MIN(width, height);
    const lv_coord_t dot_size = (lv_coord_t)LV_MAX(1, lroundf(min_side * LOADING_DOT_DIAMETER_RATIO));
    const float phase = (float)value / 1000.0f;
    const float radius = loading_radius(phase, min_side * LOADING_OUTER_RADIUS_RATIO,
                                        min_side * LOADING_INNER_RADIUS_RATIO);
    const float rotation = phase * 2.0f * LOADING_PI;
    const float center_x = width * 0.5f;
    const float center_y = height * 0.5f;

    /* Initial order and colors exactly follow ic_process.xml: top, left,
     * bottom, right = green, green, blue, green. */
    static const float base_angles[] = {
        -LOADING_PI * 0.5f, LOADING_PI, LOADING_PI * 0.5f, 0.0f,
    };

    for(uint32_t i = 0; i < 4; ++i) {
        lv_obj_t *dot = lv_obj_get_child(loading, i);
        if(dot != NULL) {
            lv_obj_set_size(dot, dot_size, dot_size);
            loading_set_dot_position(dot, center_x, center_y, radius,
                                     base_angles[i], rotation, dot_size);
        }
    }
}

static void loading_anim_cb(void *var, int32_t value)
{
    loading_update((lv_obj_t *)var, value);
}

static void loading_resize_cb(lv_event_t *event)
{
    loading_update(lv_event_get_target(event), 0);
}

lv_obj_t *loading_process_create(lv_obj_t *parent)
{
    if(parent == NULL) parent = lv_screen_active();

    lv_obj_t *loading = lv_obj_create(parent);
    if(loading == NULL) return NULL;

    lv_obj_set_size(loading, LOADING_SIZE_PX, LOADING_SIZE_PX);
    lv_obj_set_style_bg_opa(loading, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(loading, 0, 0);
    lv_obj_set_style_pad_all(loading, 0, 0);
    lv_obj_clear_flag(loading, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(loading, LV_SCROLLBAR_MODE_OFF);

    const uint32_t colors[] = {LOADING_GREEN, LOADING_GREEN, LOADING_BLUE, LOADING_GREEN};
    for(uint32_t i = 0; i < 4; ++i) {
        lv_obj_t *dot = lv_obj_create(loading);
        if(dot == NULL) {
            lv_obj_delete(loading);
            return NULL;
        }
        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(dot, lv_color_hex(colors[i]), 0);
        lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(dot, 0, 0);
        lv_obj_clear_flag(dot, LV_OBJ_FLAG_SCROLLABLE);
    }

    lv_obj_add_event_cb(loading, loading_resize_cb, LV_EVENT_SIZE_CHANGED, NULL);
    loading_update(loading, 0);
    loading_process_set_running(loading, true);
    return loading;
}

void loading_process_set_running(lv_obj_t *loading, bool running)
{
    if(loading == NULL || !lv_obj_is_valid(loading)) return;

    lv_anim_delete(loading, loading_anim_cb);
    if(!running) return;

    lv_anim_t animation;
    lv_anim_init(&animation);
    lv_anim_set_var(&animation, loading);
    lv_anim_set_values(&animation, 0, 1000);
    lv_anim_set_duration(&animation, LOADING_PERIOD_MS);
    lv_anim_set_repeat_count(&animation, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&animation, lv_anim_path_linear);
    lv_anim_set_exec_cb(&animation, loading_anim_cb);
    lv_anim_start(&animation);
}
