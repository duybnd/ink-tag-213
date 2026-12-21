---
name: nrf52811-c-dev
description: Embedded C rules, memory optimization, and configuration standards for the Nordic nRF52811 (192 KB Flash / 24 KB RAM) using nRF Connect SDK (Zephyr) or nRF5 SDK. Use when writing, optimizing, or configuring Kconfig/Devicetree for nRF52811 firmware.
---

# Nordic nRF52811 Embedded C Development

## Execution Rules
- **Do NOT run build or flash commands:** Never execute `west build`, `west flash`, `cmake`, `ninja`, or memory report commands via the terminal tool. The user builds and flashes manually.
- **Static Verification Only:** Rely on careful static code review, Kconfig dependency checking, and Devicetree syntax validation before finishing edits. If a build or memory check is needed, suggest the exact command for the user to run manually.

## Hardware Constraints (192 KB Flash / 24 KB RAM)
- **Strict RAM/Flash Budget:** The nRF52811 has only 24 KB of RAM and 192 KB of Flash (no FPU, no CryptoCell, no USB). Keep thread stacks, buffers, and Kconfig features minimal.
- **No Floating-Point Math:** The Cortex-M4 on nRF52811 lacks a hardware FPU. Avoid `float`/`double` operations; use fixed-point integer math to prevent software-emulated math bloat.
- **Shared Peripheral IDs:** Verify peripheral base addresses in `nrf52811.dtsi`—certain peripherals share IDs and cannot be enabled simultaneously (e.g., `SPIM0`/`TWIM0`/`UARTE0` share resources).

## Kconfig Optimization (`prj.conf`)
Default to minimal-footprint settings for nRF52811:
- Use `CONFIG_SIZE_OPTIMIZATIONS=y` (`-Os`).
- Prefer `CONFIG_MINIMAL_LIBC=y` or `CONFIG_PICOLIBC=y` (`CONFIG_NEWLIB_LIBC=n`).
- Keep logging/console overhead minimal (`CONFIG_LOG=n`, `CONFIG_PRINTK=n`, `CONFIG_SERIAL=n` for release).
- For BLE, keep `CONFIG_BT_MAX_CONN=1`, trim `CONFIG_BT_RX_STACK_SIZE`, and disable unused GATT/SMP features.
- Avoid MCUboot / BLE DFU unless Flash usage stays strictly under ~85 KB per slot.

## C Coding Standards
- **Zero Dynamic Allocation:** Never use `malloc()` or `free()`. Allocate all buffers, `k_msgq`, and `k_mem_slab` statically at compile time.
- **Stack Sizing:** Keep thread stacks small (`512` to `1024` bytes) and use `CONFIG_INIT_STACKS=y` / `CONFIG_THREAD_STACK_INFO=y` when debugging stack usage.
- **EasyDMA Buffers:** Ensure buffers passed to EasyDMA peripherals (`SPIM`, `TWIM`, `UARTE`, `SAADC`) reside in RAM (never `const` Flash variables) and are word-aligned.
- **Error Handling:** Always check return codes (`int err`) and propagate standard `<errno.h>` negative values.
- **Devicetree First:** Retrieve all GPIO and bus instances via `DEVICE_DT_GET` / `GPIO_DT_SPEC_GET` in `boards/<board>.overlay`.
