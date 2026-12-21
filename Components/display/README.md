# Display Component (`Components/display`)

> **Author:** Nguyen Tiem  
> **Copyright:** Copyright (c) 2026 Nguyen Tiem. All rights reserved.

The `display` component provides an **MCU-independent display driver layer** built around a **static interface** optimized for embedded systems with a single fixed display at runtime.

---

## 1. Internal Architecture

```text
Upper Layers (main.c / lvgl_port_disp.c)
        │  #include "display.h"
        ▼
┌───────────────────────────────────────────────────────┐
│  st7789/st7789.c  (selected via BOARD_DISPLAY_* macro)│
└───────────────────────────────────────────────────────┘
        │  #include "display_bus.h"
        ▼
┌───────────────────────────────────────────────────────┐
│  display_bus_spi.c  (CS/DC/RST/BL + DMA chunking)     │
└───────────────────────────────────────────────────────┘
        │  #include "bsp_spi.h", "bsp_gpio.h", "bsp_time.h"
        ▼
┌───────────────────────────────────────────────────────┐
│  Components/bsp/  (or host PC mocks for unit tests)   │
└───────────────────────────────────────────────────────┘
```

### File Structure
| File | Responsibility |
|---|---|
| `display.h` | High-level display API for application & LVGL (`display_init`, `display_draw_region_async`, `display_fill_rect`, ...). |
| `display_bus.h` | Bus transport API for display controller drivers (`write_command`, `write_data`, `transfer`, ...). |
| `display_bus_spi.c` | Portable 4-wire SPI LCD bus logic (CS/DC control and automatic >64 KB DMA chunking) built directly on `bsp_*`. |
| `st7789/st7789.c` | ST7789 TFT controller driver (RGB565), enabled via `#define BOARD_DISPLAY_ST7789 1`. |

---

## 2. Pros & Cons

### Pros
- **Minimal indirection:** Calls `bsp_spi`, `bsp_gpio`, and `bsp_time` directly with no extra per-driver port shim.
- **Low RAM/Flash footprint:** No runtime vtables or dynamic instance structs.
- **Easy to extend:** Adding another controller (e.g., ILI9341, SSD1306) or another bus (e.g., 8080 parallel, I2C) requires zero changes to upper layers.

### Cons
- Supports only a single display instance at runtime.
- Switching display controllers requires updating `board_config.h` and recompiling.
