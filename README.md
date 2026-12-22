# yss OS (Yi Sun-Sin OS)

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![API Docs](https://img.shields.io/badge/Docs-Doxygen-blue.svg)](https://mymy49.github.io/yss/)
[![Platform](https://img.shields.io/badge/Platform-ARM%20Cortex--M%20%7C%20Cortex--A35-orange.svg)]()
[![Language](https://img.shields.io/badge/Language-C%2B%2B11-brightgreen.svg)]()

**yss OS** (*Yi Sun-Sin OS*) is a lightweight, modular, object-oriented C++ Real-Time Operating System (RTOS) core engineered for **ARM Cortex-M** and **ARM Cortex-A (ARMv8-A)** microcontrollers and application processors. Designed for real-world production firmware, it pairs a low-overhead preemptive/cooperative kernel with hardware-independent peripheral driver interfaces, HAL abstractions, USB device classes, and timing utilities.

---

## What is yss OS? (The Story & Philosophy)

The name **yss** stands for the lowercase initials of **General Yi Sun-Sin**, one of history's most celebrated naval commanders.

> *"While watching a historical documentary about General Yi Sun-Sin, I was inspired by how he overcame overwhelming odds and harsh circumstances to achieve brilliant victories. Much like Linux took its name from a person, I decided to name this OS after General Yi Sun-Sin, driven by the vision to build a competitive, world-class RTOS despite realistic development challenges."*

Initially shared simply as "yss OS", the project earned its full name **Yi Sun-Sin OS** after proven success in practical firmware deployment, demonstrating real-world reliability and performance.

---

## Key Features & Module Overview

### Hybrid Multitasking Kernel (`scheduler/`, `yss/`)
- **Threads** (`thread::add`, `thread::yield`, `thread::delay`, `thread::delayUs`, `thread::signal`, `thread::waitForSignal`): Preemptive round-robin scheduling powered by `SysTick` & `PendSV` (Cortex-M) or the ARM Generic Timer (Cortex-A35).
- **One-Shot Triggers** (`trigger::add`, `trigger::run`): Lightweight ISR-deferred execution contexts that rebuild their initial stack frame on every invocation, allowing handlers to restart cleanly from the beginning.
- **Multi-Core Support** (`YSS__MULTI_CORE`, `YSS__CORE_COUNT`): Cross-core scheduling and allocation lock hooks for dual-core MCUs.
- **Stack Diagnostics** (`FILL_THREAD_STACK`): Optional stack-fill watermark pattern for stack high-water mark analysis.

#### Design Philosophy: Preemptive Time-Slicing & `yield()` Optimization
The yss OS scheduler is fundamentally a **Preemptive Round-Robin** RTOS. A hardware timer enforces strict time-slicing (configured via `THREAD_GIVEN_CLOCK`) so no single thread can monopolize the CPU even during heavy computation.

Despite this preemptive safety net, scheduler selection is intentionally O(1) with a minimal context-switch path (roughly tens to ~150 cycles on Cortex-M4/M7), avoiding complex priority queues and heavy per-thread accounting. Because threads share equal priority, the recommended pattern for optimal latency is cooperative: **call `thread::yield()` immediately whenever a thread has no work to perform**. Threads awakened by `signal()` or `trigger::run()` bypass normal round-robin ordering for rapid dispatch.

```cpp
while (1)
{
    if (canfd0.isNewRxMessage())
        handleMessage();      // Real work: keeps the CPU
    thread::yield();          // Nothing to do: pass CPU on immediately
}
```

| Aspect | Polling + `yield()` | Event-Driven (`signal` / `trigger` / `delay`) |
|---|---|---|
| Implementation | Simple | Requires wake-up signaling |
| Reaction Time (few threads) | Very fast | Comparable |
| Power Consumption | Core stays active while any thread is runnable | Core can sleep when all threads wait |
| CPU Load Visibility | Always appears 100% busy | Idle time is measurable |

Key guidelines:
- Worst-case latency is bounded by the longest non-yielding critical section (or the time slice), not by the number of polling threads.
- For battery-powered designs, prefer `thread::delay()`, `waitForSignal()`, or `trigger` instead of tight polling loops.
- Very short microsecond delays (`delayUs()` <= ~500 us, or targets without `YSS_DELAY_TIMER`) execute as busy-waits.

### Thread Safety & Synchronization (`yss/Mutex.h`, `scheduler/yss_Mutex.cpp`)
- **Ticket-Lock `Mutex`** with fair FIFO ordering — every peripheral driver inherits `Mutex` automatically via `Drv`.
- **Mutex Watchdog** (`THREAD_WATCHDOG_ENABLE`): Detects lock timeouts/deadlocks and invokes `mutexWatchdogHandler()`.
- **IRQ-Coupled Locking** (`setIrq()`): Masks an associated hardware IRQ line automatically while the mutex is held.
- **Thread Protection** (`thread::protect()` / `thread::unprotect()`): Guards critical sections against external `thread::remove()` calls.

### Multi-Tiered Memory Allocators (`yss/`)
- `malloc` / `yss_Malloc.cpp`: General-purpose SRAM heap allocator.
- `cmalloc` (`yss_cmalloc.cpp`): Fast Core Coupled Memory (CCM) allocator.
- `hmalloc` (`yss_hmalloc.cpp`): High-speed internal SRAM allocator used by kernel thread/trigger stacks (with multi-core lock hooks).
- `lmalloc` (`yss_lmalloc.cpp`): Large external memory pool allocator (SDRAM / HyperRAM) suited for framebuffers and bulk buffers.

### Object-Oriented Peripheral Driver Base Interfaces (`drv/`)
Hardware-independent C++ base classes inheriting from `Drv` (and therefore `Mutex`), including ARMv8-A data cache maintenance helpers (`Drv::cleanDCache`, `Drv::invalidateDCache`, `Drv::cleanInvalidateDCache`):

| Category | Driver Interfaces (`drv/`) |
|---|---|
| Core & System | `Drv`, `Clock`, `Nvic`, `Gpio`, `Exti`, `Flash`, `Crc`, `Crc32`, `Watchdog`, `Rtc` |
| Serial & Bus | `Uart`, `Usart`, `Spi`, `Quadspi`, `I2c`, `Can`, `CanFd`, `Usbd` |
| Audio | `I2s`, `Sai`, `Pdm` |
| Storage & Memory | `Sdmmc`, `Sdram`, `Hbi` (HyperBus), `Pbus` |
| Timing & Motion | `Timer`, `Pwm` (`PwmCh1`–`PwmCh4`), `Capture` (`CaptureCh1`–`CaptureCh4`), `Qencoder` |
| Analog & Graphics | `Adc`, `Dac`, `Dma2d`, `Ltdc` |

### Hardware Abstraction Layer (`hal/`)
Abstract interfaces decoupling middleware and application code from specific board/peripheral implementations:
- **Storage & Memory**: `MassStorage`, `Memory`, `NandFlashMemory`, `QuadspiNandFlashMemory`
- **Networking**: `Ethernet`
- **Input & Actuation**: `PointerDevice`, `ResistiveTouch`, `Pwm`

### USB Device Protocol Classes (`usb_class/`)
- `UsbClass`: Abstract USB Device protocol base class integrated with `Usbd`.
- `Cdc` & `DualCdc`: Single and dual USB Communication Device Class (virtual COM port) implementations.
- `Audio10`: USB Audio Class 1.0 interface.

### Utilities, FileSystem Interface & Optimized Extensions (`util/`, `yss/`, `std_ext/`, `open_source/`)
- **Timing & Scheduling Utilities** (`util/`): High-resolution `runtime` (`getUsec`, `getMsec`, `getSec`), `ElapsedTime`, `Timeout`, `Period`, `Fifo`, `FunctionQueue`, `TaskManager`, `TouchEventDispatcher`, `tactileSwitch`.
- **Core Geometry & FileSystem Base** (`yss/`): `Position`, `Size`, `Area`, `FileSystem` abstract base class, `error_t` (100+ strongly typed error codes), `debug_printf`.
- **ARM Assembly Memory Routines** (`std_ext/`): Hand-optimized Cortex-M/A assembly implementations of `memcpy`, `memset`, `memsethw`, `memsetw`, plus `atox`.
- **Open-Source Checksums** (`open_source/`): CRC-16 utility (`crc16`).

---

## Architecture & Repository Layout

`yss` is structured as a **pure, MCU-agnostic RTOS core library**. Target-specific architecture/register headers (`<drv/mcu.h>`, `<drv/peripherals.h>`), peripheral implementations, startup files, linker scripts, filesystems (e.g., FAT32), and GUI frameworks are decoupled into separate modular repositories (such as `yss-nuvoton`) that include `yss` as a Git submodule.

```text
+---------------------------------------------------------------+
|                  Application / Board Support                  |
|         initializeYss(), initializeBoard(), threads           |
+-----------------------------+---------------------------------+
|   Kernel & Core Services    |    Utilities & USB Classes      |
|  yss/, scheduler/, std_ext/ |    util/, usb_class/, open_src  |
+-----------------------------+---------------------------------+
|                Hardware Abstraction Layer (hal/)              |
|    MassStorage, Memory, NandFlash, Ethernet, PointerDevice    |
+---------------------------------------------------------------+
|               Generic Peripheral Drivers (drv/)               |
|     Drv (Mutex + Clock/IRQ/Reset/Cache) -> Uart, Spi, ...     |
+---------------------------------------------------------------+
|        External MCU Port Submodules (e.g., yss-nuvoton)       |
|   drv/mcu.h, drv/peripherals.h, Vendor Drivers, Startup, LD   |
+---------------------------------------------------------------+
```

| Directory / File | Description |
|---|---|
| `yss.h` | Top-level umbrella header for yss OS kernel and driver APIs |
| `yss/` | Core OS headers & initialization (`Mutex`, `Thread`, `Trigger`, `FileSystem`, allocators, `error.h`) |
| `scheduler/` | Multitasking scheduler, `Thread`, `Trigger`, and `Mutex` implementations |
| `drv/` | Generic peripheral driver base classes (`Drv`, `Uart`, `Spi`, `I2c`, `Can`, `Sdmmc`, etc.) |
| `hal/` | Abstract HAL classes (`MassStorage`, `Memory`, `Ethernet`, `PointerDevice`, `ResistiveTouch`, etc.) |
| `usb_class/` | USB Device class implementations (`UsbClass`, `Cdc`, `DualCdc`, `Audio10`) |
| `util/` | Runtime timers, `ElapsedTime`, `Timeout`, `Period`, `Fifo`, `FunctionQueue`, `TaskManager`, input helpers |
| `std_ext/` | Standard C extensions and ARM assembly `memcpy` / `memset` routines |
| `open_source/` | Third-party open-source helpers (`crc16`) |
| `instance/` | Core system driver instances (`instance_nvic.cpp`) |

---

## Development Environment & Supported Targets

### Supported Architectures & MCU Families
- **ARM Cortex-M0 / M23**: STM32F0, W7500, Nuvoton M25x (e.g., NuMaker-M251KG)
- **ARM Cortex-M3 / M4 / M7 / M33**: STM32F1 / F4 / F7 / G4 / L1, GD32F1 / F4, Nuvoton M43x / M46x / M480, Nordic nRF52840, Analog Devices MAX32665 / MAX32672, Silicon Labs EFM32PG22 / EFR32BG22, NXP i.MX RT1011
- **ARM Cortex-A35 (ARMv8-A)**: Nuvoton MA35H0 (dual-core, GIC, D-Cache maintenance)

### Toolchain & IDE
- **Compiler Toolchain**: ARM GNU Toolchain (`arm-none-eabi-g++` for Cortex-M, `aarch64-none-elf-g++` for Cortex-A35) with C++11 or later.
- **Primary IDE**: [Rowley CrossWorks for ARM](https://www.rowley.co.uk/arm/index.htm) on Ubuntu Linux.
- **Dependencies**: Vendor CMSIS / device register headers and an MCU port package (such as [yss-nuvoton](https://github.com/mymy49/yss-nuvoton)).

### Verified Hardware & Example Platforms
| Board / System | MCU | Verified Features |
|---|---|---|
| **NuMaker-M251KG** | Nuvoton M251 (Cortex-M23) | Runtime timers, UART, SPI, TFT-LCD, MutexWatchdog |
| **GM100** | Nuvoton M4xx (Cortex-M4) | QSPI LCD, I2C Touch, FRAM, CAN-FD, HyperRAM, SDMMC |
| **MA35H0** | Nuvoton MA35H0 (Cortex-A35) | AArch64 scheduler, GIC, D-Cache maintenance, QSPI, UART |
| **nRF52840-DK** | Nordic nRF52840 (Cortex-M4) | GPIO, UART, high-rate Timers |

---

## Installation & Build

### Cloning
Clone `yss` directly or via a parent MCU port / example repository using `--recursive`:

```bash
# Standalone core repository
git clone --recursive https://github.com/mymy49/yss.git

# Example: Cloning with Nuvoton NuMaker-M251KG example project
git clone --recursive https://github.com/mymy49/NuMaker-M251KG_example.git
```

### Integrating into a Firmware Project
1. Add both your MCU port root (`-I<path-to-mcu-port>`, supplying `<drv/mcu.h>` and `<drv/peripherals.h>`) and the `yss/` root directory (`-I<path-to-yss>`) to your compiler include paths.
2. Define your target MCU macro in compiler flags (e.g., `-D__M25x_FAMILY -D__M251KG6AE__`) so the MCU port's `<drv/mcu.h>` and `<drv/peripherals.h>` select the matching core capability macros and vendor device headers.
3. Provide a project `config.h` (configuring `THREAD_GIVEN_CLOCK`, `MAX_THREAD`, `YSS_RUNTIME_TIMER`, etc.) alongside your target MCU port sources (`yss-nuvoton`, startup assembly, and linker script).
4. Build and flash using your IDE (Rowley CrossWorks for ARM) or your target CMake / Makefile + debugger (SWD / Nu-Link / J-Link / OpenOCD).

---

## Quick Start Example

### 1. Minimal Runtime Tracking Example (NuMaker-M251KG)
```cpp
#include <yss.h>
#include <bsp.h>
#include <yss/debug.h>
#include <util/runtime.h>

int main(void)
{
    // 1. Initialize the yss OS kernel and system timers
    initializeYss();

    // 2. Initialize board-specific peripherals
    initializeBoard();

    // 3. Query monotonic millisecond uptime continuously
    while (1)
    {
        debug_printf("%d\r", (uint32_t)runtime::getMsec());
    }
}
```

### 2. Multitasking with Threads & One-Shot Triggers
```cpp
#include <yss.h>
#include <bsp.h>

static triggerId_t gTriggerBlink;

void thread_heartbeat(void)
{
    while (1)
    {
        gpioA.setOutput(0, true);
        thread::delay(500);          // Sleep and yield CPU for 500 ms
        gpioA.setOutput(0, false);
        thread::delay(500);
    }
}

void trigger_activityPulse(void)
{
    gpioA.setOutput(1, true);
    thread::delay(20);
    gpioA.setOutput(1, false);
}

int main(void)
{
    initializeYss();
    initializeBoard();

    // Register a persistent worker thread and an ISR-triggerable one-shot handler
    thread::add(thread_heartbeat, 512);
    gTriggerBlink = trigger::add(trigger_activityPulse, 512);

    while (1)
    {
        thread::yield();
    }
}
```

---

## Documentation & References

- **Doxygen API Reference (GitHub Pages)**: [https://mymy49.github.io/yss/](https://mymy49.github.io/yss/)
- **Project Wiki & Guides**: [https://github.com/mymy49/yss/wiki](https://github.com/mymy49/yss/wiki)
- **Nuvoton MCU Port**: [https://github.com/mymy49/yss-nuvoton](https://github.com/mymy49/yss-nuvoton)

---

## License & Author

- **License**: Released under the [MIT License](LICENSE).
- **Author**: Yoon-Ki Hong (`@author Yoon-Ki Hong`)
