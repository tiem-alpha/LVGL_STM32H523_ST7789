#ifndef DISPLAY_BUS_H
#define DISPLAY_BUS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    DISPLAY_BUS_OK = 0,
    DISPLAY_BUS_ERR = -1,
    DISPLAY_BUS_BUSY = -2,
    DISPLAY_BUS_INVALID_ARG = -3,
} display_bus_status_t;

typedef void (*display_bus_tx_cplt_cb_t)(void *user_data);

typedef struct display_bus display_bus_t;

typedef struct {
    display_bus_status_t (*write_cmd)(display_bus_t *bus, uint8_t cmd);
    display_bus_status_t (*write_data)(display_bus_t *bus, const uint8_t *data, size_t len);
    display_bus_status_t (*write_data_async)(display_bus_t *bus, const uint8_t *data, size_t len);
    bool (*is_busy)(const display_bus_t *bus);
    void (*set_tx_cplt_cb)(display_bus_t *bus, display_bus_tx_cplt_cb_t cb, void *user_data);
    void (*set_reset)(display_bus_t *bus, bool active);
    void (*set_backlight)(display_bus_t *bus, bool on);
    void (*delay_ms)(display_bus_t *bus, uint32_t ms);
} display_bus_ops_t;

struct display_bus {
    const display_bus_ops_t *ops;
    void *ctx;
};

static inline display_bus_status_t display_bus_write_cmd(display_bus_t *bus, uint8_t cmd)
{
    if ((bus == NULL) || (bus->ops == NULL) || (bus->ops->write_cmd == NULL)) {
        return DISPLAY_BUS_INVALID_ARG;
    }
    return bus->ops->write_cmd(bus, cmd);
}

static inline display_bus_status_t display_bus_write_data(display_bus_t *bus, const uint8_t *data, size_t len)
{
    if ((bus == NULL) || (bus->ops == NULL) || (bus->ops->write_data == NULL)) {
        return DISPLAY_BUS_INVALID_ARG;
    }
    return bus->ops->write_data(bus, data, len);
}

static inline display_bus_status_t display_bus_write_data_async(display_bus_t *bus, const uint8_t *data, size_t len)
{
    if ((bus == NULL) || (bus->ops == NULL) || (bus->ops->write_data_async == NULL)) {
        return DISPLAY_BUS_INVALID_ARG;
    }
    return bus->ops->write_data_async(bus, data, len);
}

static inline bool display_bus_is_busy(const display_bus_t *bus)
{
    if ((bus == NULL) || (bus->ops == NULL) || (bus->ops->is_busy == NULL)) {
        return false;
    }
    return bus->ops->is_busy(bus);
}

static inline void display_bus_set_tx_cplt_cb(display_bus_t *bus, display_bus_tx_cplt_cb_t cb, void *user_data)
{
    if ((bus != NULL) && (bus->ops != NULL) && (bus->ops->set_tx_cplt_cb != NULL)) {
        bus->ops->set_tx_cplt_cb(bus, cb, user_data);
    }
}

static inline void display_bus_set_reset(display_bus_t *bus, bool active)
{
    if ((bus != NULL) && (bus->ops != NULL) && (bus->ops->set_reset != NULL)) {
        bus->ops->set_reset(bus, active);
    }
}

static inline void display_bus_set_backlight(display_bus_t *bus, bool on)
{
    if ((bus != NULL) && (bus->ops != NULL) && (bus->ops->set_backlight != NULL)) {
        bus->ops->set_backlight(bus, on);
    }
}

static inline void display_bus_delay_ms(display_bus_t *bus, uint32_t ms)
{
    if ((bus != NULL) && (bus->ops != NULL) && (bus->ops->delay_ms != NULL)) {
        bus->ops->delay_ms(bus, ms);
    }
}

#ifdef __cplusplus
}
#endif

#endif /* DISPLAY_BUS_H */
