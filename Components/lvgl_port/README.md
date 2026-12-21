# LVGL Display Port (`Components/lvgl_port`)

> **Author:** Nguyen Tiem  
> **Copyright:** Copyright (c) 2026 Nguyen Tiem. All rights reserved.

The `lvgl_port` component binds **LVGL v9** to the static display driver API (`display.h`) using **double partial buffering** and **asynchronous SPI DMA flushing**.

---

## 1. File Structure

| File | Responsibility |
|---|---|
| `lvgl_port_disp.h` | Declares `lvgl_port_disp_init()`. |
| `lvgl_port_disp.c` | Allocates dual RGB565 partial draw buffers, implements `flush_cb`, and notifies `lv_display_flush_ready()` on DMA completion. |

---

## 2. Execution Flow (Double Buffer + Async DMA)

```text
LVGL renders into s_draw_buf1
        │
        ▼  invokes lvgl_port_flush_cb()
1. Swap RGB565 bytes (little-endian → big-endian for SPI TFT)
2. Call display_draw_region_async() → starts SPI GPDMA
        │
        ├──► (In parallel) CPU returns to LVGL to render into s_draw_buf2
        │
        ▼  DMA complete ISR (HAL_SPI_TxCpltCallback)
3. bsp_spi → display_bus_spi → lvgl_port_tx_cplt_cb() → lv_display_flush_ready(disp)
```

### Draw Buffer RAM Budget
- Buffer size per buffer: `BOARD_LCD_WIDTH × LVGL_PORT_DISP_BUF_LINES × 2 bytes`
- Default (`240 × 40 × 2`):
  - `s_draw_buf1`: **19,200 bytes** (~18.75 KB)
  - `s_draw_buf2`: **19,200 bytes** (~18.75 KB)
  - Total: **38,400 bytes** (~37.5 KB SRAM) — a balanced trade-off between SRAM usage and frame rate on STM32H523 (272 KB SRAM).

---

## 3. Design Rationale

1. **Direct `BOARD_LCD_WIDTH` sizing:** Prevents buffer width mismatches between `board_config.h` and `lvgl_port_disp.c`.
2. **Direct static `display_*()` calls:** Avoids pointer indirection inside the hot `flush_cb` path.
3. **Partial Double Buffering (`LV_DISPLAY_RENDER_MODE_PARTIAL`):** Full-screen double buffering at 240×240 RGB565 would consume 230.4 KB (~85% of total SRAM), whereas 40-line partial buffers enable full CPU/DMA overlap while leaving ample SRAM for application logic.

---

## 4. Pros & Cons

### Pros
- **High throughput:** CPU rendering overlaps with GPDMA SPI transmission.
- **Controller- and bus-agnostic:** Switching panels or buses requires no edits to `lvgl_port_disp.c`.
- **Tunable RAM footprint:** Override `LVGL_PORT_DISP_BUF_LINES` (e.g., 20, 40, 60) as needed.

### Cons
- **CPU overhead for `lv_draw_sw_rgb565_swap()`:** Required for 8-bit SPI TFT panels (can be compiled out if moving to a 16-bit 8080 parallel bus).
- **Static startup rotation:** Rotation is configured at boot via `BOARD_LCD_ROTATION` rather than dynamically through LVGL rotation callbacks.
