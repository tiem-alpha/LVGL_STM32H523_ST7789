# Firmware Architecture — STM32H523 LVGL

> **Author:** Nguyen Tiem  
> **Copyright:** Copyright (c) 2026 Nguyen Tiem. All rights reserved.

This document describes the layered firmware architecture of the STM32H523 LVGL project, its core design rationale, data flow, trade-offs, and guidelines for extending peripherals and display drivers.

---

## 1. Layered Architecture Overview

```text
┌────────────────────────────────────────────────────────────────────┐
│  Layer 4: Application & UI  (Core/Src/main.c, Components/ui/)      │
│  - Screens, widgets, application logic                             │
└────────────────────────────────┬───────────────────────────────────┘
                                 │  lvgl.h, ui.h
                                 ▼
┌────────────────────────────────────────────────────────────────────┐
│  Layer 3: Graphics Port  (Components/lvgl_port/)                   │
│  - Double partial buffering (RGB565), byte-swap, DMA flush_ready   │
└────────────────────────────────┬───────────────────────────────────┘
                                 │  display.h
                                 ▼
┌────────────────────────────────────────────────────────────────────┐
│  Layer 2: Device Drivers  (Components/display/)                    │
│  - st7789/st7789.c  : LCD controller driver (compile-time macro)   │
│  - display_bus_spi.c: 4-wire SPI LCD bus logic (CS/DC/DMA chunks)  │
└────────────────────────────────┬───────────────────────────────────┘
                                 │  bsp_spi.h, bsp_gpio.h, bsp_time.h
                                 ▼
┌────────────────────────────────────────────────────────────────────┐
│  Layer 1: BSP Abstraction  (Components/bsp/)                       │
│  - board_config.h : Compile-time board config (pins, polarity, SPI)│
│  - bsp_gpio       : Logical ACTIVE / INACTIVE GPIO for peripherals │
│  - bsp_spi        : Blocking & DMA SPI transmit by logical channel │
│  - bsp_time       : Blocking delay & monotonic system tick         │
│  - (Future extensions: bsp_i2c, bsp_uart, bsp_wdg, bsp_timer...)   │
└────────────────────────────────┬───────────────────────────────────┘
                                 │  STM32 HAL (HAL_SPI, HAL_GPIO...)
                                 ▼
┌────────────────────────────────────────────────────────────────────┐
│  Layer 0: MCU Vendor HAL & Hardware  (Drivers/STM32H5xx_HAL, MCU)  │
└────────────────────────────────────────────────────────────────────┘
```

---

## 2. Core Design Principles

1. **Static Interface & Compile-Time Selection (No Runtime Vtables):**
   - Embedded products typically have a fixed hardware configuration (a single display panel and fixed peripheral wiring).
   - Eliminating runtime function-pointer tables (`ops`) and context pointers (`void *ctx`) in favor of compile-time macros in `board_config.h` minimizes RAM/Flash usage and enables compiler inlining.

2. **Unified Project-Wide BSP Abstraction:**
   - `bsp_gpio`, `bsp_spi`, and `bsp_time` (and future `bsp_i2c`, `bsp_uart`, `bsp_wdg`) expose MCU-independent `.h` headers with zero STM32 HAL types.
   - Upper-layer drivers (`display_bus_spi.c`, sensors, LEDs, buttons) call `bsp_*` directly without redundant per-driver wrapper layers.

3. **Logical Polarity Separation (`ACTIVE` / `INACTIVE`):**
   - Drivers operate strictly on logical states (`BSP_GPIO_ACTIVE` / `BSP_GPIO_INACTIVE`).
   - Physical electrical polarity (`GPIO_PIN_SET` for active-high, `GPIO_PIN_RESET` for active-low) is centralized in `board_config.h`.

4. **Portability & Host Unit Testing:**
   - `Components/display/`, `Components/lvgl_port/`, and `Components/ui/` never `#include "stm32h5xx_hal.h"`.
   - Porting to another MCU (ESP32, nRF, STM32F4, etc.) or running host PC unit tests only requires swapping the `.c` implementations under `Components/bsp/`.

---

## 3. Frame Rendering Data Flow (LVGL → DMA → ST7789)

1. LVGL renders a dirty region (up to 40 lines) into `s_draw_buf1`.
2. `lvgl_port_flush_cb()` swaps RGB565 bytes (little-endian to big-endian) and calls `display_draw_region_async()`.
3. `st7789.c` sends `CASET` / `RASET` / `RAMWR` commands via `display_bus_write_command()` (short blocking transfers).
4. `display_bus_spi.c` asserts `CS=ACTIVE`, `DC=ACTIVE`, and starts `bsp_spi_tx_dma(BSP_SPI_LCD, ...)`.
5. The CPU immediately returns to LVGL to render the next region into `s_draw_buf2` in parallel with GPDMA.
6. Upon DMA completion, `HAL_SPI_TxCpltCallback()` → `bsp_spi_tx_cplt_isr()` → `display_bus_spi` (chains remaining chunks if >64 KB, then deasserts `CS=INACTIVE`) → `lv_display_flush_ready()`.

---

## 4. Overall Trade-Offs

| Criterion | Assessment |
|---|---|
| **Performance & Footprint** | High: zero RAM overhead for vtables/config structs; GPDMA overlaps with CPU rendering. |
| **Maintainability** | High: clean layer boundaries with minimal boilerplate. |
| **Extensibility** | Good: new LEDs, buttons, or SPI/I2C/UART sensors plug directly into `Components/bsp/`. |
| **Known Limitations** | Designed for a single display at runtime; sharing one SPI bus across multiple devices will require adding a bus lock/arbitration mechanism in `bsp_spi.c`. |

---

## 5. Component Documentation
- [Components/bsp/README.md](../Components/bsp/README.md)
- [Components/display/README.md](../Components/display/README.md)
- [Components/lvgl_port/README.md](../Components/lvgl_port/README.md)
