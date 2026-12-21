# Board Support Package (`Components/bsp`)

> **Author:** Nguyen Tiem  
> **Copyright:** Copyright (c) 2026 Nguyen Tiem. All rights reserved.

The `bsp` component provides a **project-wide Hardware Abstraction Layer**, isolating all STM32 HAL and board-specific dependencies in a single location.

---

## 1. File Structure

| File | Responsibility |
|---|---|
| `board_config.h` | Compile-time board configuration: display driver selection, panel dimensions, rotation, SPI handle, GPIO pin mappings, and `ACTIVE` polarity (`GPIO_PIN_SET` / `GPIO_PIN_RESET`). |
| `bsp_gpio.h` / `bsp_gpio.c` | Logical GPIO control (`BSP_GPIO_ACTIVE` / `BSP_GPIO_INACTIVE`) shared across LCD, LEDs, buttons, relays, etc. |
| `bsp_spi.h` / `bsp_spi.c` | Blocking and DMA SPI transmit APIs indexed by logical channel (`BSP_SPI_LCD`, ...) plus DMA ISR dispatch. |
| `bsp_time.h` / `bsp_time.c` | Millisecond blocking delay (`bsp_delay_ms`) and monotonic system tick (`bsp_get_tick_ms`). |

> Additional peripheral abstractions (`bsp_i2c`, `bsp_uart`, `bsp_wdg`, `bsp_timer`) follow the same pattern and are added only when required by hardware.

---

## 2. Design Rationale

- **Vendor-agnostic public headers:** Upper layers (`display`, sensors, application) only include `bsp_spi.h`, `bsp_gpio.h`, and `bsp_time.h`—never `stm32h5xx_hal.h`.
- **Flash-resident lookup tables:** `bsp_gpio.c` and `bsp_spi.c` use `static const` lookup tables for O(1) mapping with zero runtime RAM configuration overhead.
- **Minimal CubeMX integration:** `Core/Src/main.c` only needs to forward `HAL_SPI_TxCpltCallback()` to `bsp_spi_tx_cplt_isr(hspi)`.

---

## 3. Pros & Cons

### Pros
- Reusable across all board peripherals.
- Easy to port to another MCU or mock on a host PC for unit testing (replace only the `.c` files in `Components/bsp/`).
- Changing pinouts, active polarity, or SPI peripherals only requires editing `board_config.h`.

### Cons
- If multiple peripherals share the same physical SPI bus (e.g., LCD + external Flash on `hspi1`), a bus lock/arbitrator and dynamic baudrate switching will need to be added to `bsp_spi.c`.
