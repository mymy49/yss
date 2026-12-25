# yss OS (Yi Sun-Sin OS)

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](https://github.com/mymy49/yss/blob/master/LICENSE)
[![API Docs](https://img.shields.io/badge/Docs-Doxygen-blue.svg)](https://mymy49.github.io/yss/)
![Platform](https://img.shields.io/badge/Platform-ARM%20Cortex--M%20%7C%20Cortex--A35-orange.svg)
![Language](https://img.shields.io/badge/Language-C%2B%2B11-brightgreen.svg)

**yss OS** (*Yi Sun-Sin OS*) is a lightweight, modular, object-oriented C++ Real-Time Operating System (RTOS) core developed as a personal hobby project for **ARM Cortex-M** and **ARM Cortex-A (ARMv8-A)** microcontrollers and application processors. Built with practical embedded firmware in mind, it pairs a low-overhead preemptive/cooperative kernel with hardware-independent peripheral driver interfaces, HAL abstractions, USB device classes, and timing utilities.

---

## What is yss OS? (The Story & Philosophy)

The name **yss** stands for the lowercase initials of **General Yi Sun-Sin**, one of history's most celebrated naval commanders.

> *"While watching a historical documentary about General Yi Sun-Sin, I was inspired by how he overcame overwhelming odds and harsh circumstances to achieve brilliant victories. Much like Linux took its name from a person, I decided to name this OS after General Yi Sun-Sin, driven by the vision to build a competitive, world-class RTOS despite realistic development challenges."*

At first, I hesitated to attach General Yi Sun-Sin's name to an OS that was still too rough to be proud of, so I released it simply under the initials **"yss OS"**. It was only after the project grew into something I could confidently share with others that I revealed it was named after General Yi Sun-Sin (**Yi Sun-Sin OS**).

---

## Key Features & Module Overview

### Hybrid Multitasking Kernel (`yss/`)
- **Threads** (`thread::add`, `thread::yield`, `thread::delay`, `thread::delayUs`, `thread::signal`, `thread::waitForSignal`, `thread::resetWaitingSignalPendingFlag`, and OOP `Thread` base class): Preemptive round-robin scheduling powered by `SysTick` & inline-assembly `PendSV` (Cortex-M, including FPU lazy-stacking `S16`–`S31` support) or the ARM Generic Timer (`CNTPS`) & `GIC SGI0` (Cortex-A35).
- **One-Shot Triggers** (`trigger::add`, `trigger::run`, and OOP `Trigger` base class): Lightweight ISR-deferred execution contexts that rebuild their initial stack frame on every invocation, allowing handlers to restart cleanly from the beginning.
- **Idle/Sleep Power Saving & Hardware Delay Queue**: Dedicated per-core idle threads (`__WFI()`) that stop the local scheduler timer whenever no user thread is runnable, paired with an optional `YSS_DELAY_TIMER` sorted hardware delay queue for sleeping `delay()`/`delayUs()` (> 500 us) and `waitForSignal()` timeouts.
- **Multi-Core Support** (`YSS__CORE_COUNT` up to 4 cores, `namespace semaphore`): Cross-core scheduling, mutex, and peripheral hardware semaphore hooks (`semaphore::lockSchedule`, `semaphore::lockMutex`, `semaphore::lockPeripherals`) with zero-overhead single-core stubs.
- **Stack Diagnostics** (`FILL_THREAD_STACK`): Optional `0xAA` stack-fill watermark pattern for stack high-water mark analysis.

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
| Power Consumption | Core stays active while any thread is runnable | Core enters `__WFI()` when all threads wait |
| CPU Load Visibility | Always appears 100% busy | Idle time is measurable |

Key guidelines:
- Worst-case latency is bounded by the longest non-yielding critical section (or the time slice), not by the number of polling threads.
- For battery-powered designs, prefer `thread::delay()`, `waitForSignal()`, or `trigger` instead of tight polling loops.
- Very short microsecond delays (`delayUs()` <= 500 us, or targets without `YSS_DELAY_TIMER`) execute as yielding spin-waits.

### Thread Safety & Synchronization (`yss/Mutex.h`, `yss/yss_Mutex.cpp`)
- **Ticket-Lock `Mutex`** with fair FIFO ordering — most peripheral drivers inherit `Mutex` automatically via `Drv`.
- **Mutex Watchdog & Debug** (`THREAD_WATCHDOG_ENABLE`, `THREAD_WATCHDOG_OVERFLOW_TIME`, `__YSS_MUTEX_DEBUG__`): Detects lock timeouts/deadlocks, invokes weak `mutexWatchdogHandler()`, and optionally captures the current holder's Link Register for debugger inspection.
- **IRQ-Coupled Locking** (`setIrq()`): Masks an associated hardware IRQ line automatically while the mutex is held.
- **Thread Protection** (`thread::protect()` / `thread::unprotect()`): Guards critical sections against external `thread::remove()` calls.

### Multi-Tiered Memory Allocators (`yss/`)
- `hmalloc` & Global C++ `new`/`delete` (`yss/hmalloc.h`, `yss/yss_hmalloc.cpp`): Thread-safe ticket-locked wrapper around the standard system heap (`hmalloc`/`hfree`, `lockHmalloc`/`unlockHmalloc`, `getHeapRemainingCapacity()`), also providing global `operator new`/`new[]`/`delete`/`delete[]` used by kernel thread/trigger stacks and dynamic C++ objects.
- `Malloc` Engine (`yss/malloc.h`, `yss/yss_Malloc.cpp`): Reusable cluster-bitmap pool allocator backend shared by `cmalloc` and `lmalloc`.
- `cmalloc` (`yss/yss_cmalloc.cpp`): Fast Core Coupled Memory (CCM) RAM pool allocator.
- `lmalloc` (`yss/lmalloc.h`, `yss/yss_lmalloc.cpp`): Large external SDRAM pool allocator (`YSS_SDRAM_ADDR`) suited for framebuffers and bulk buffers.

### Object-Oriented Peripheral Driver Interfaces (`drv/`)
Hardware-independent C++ peripheral driver interfaces. Most classes inherit from `Drv` (and therefore `Mutex`, gaining uniform clock/IRQ/reset callbacks and ARMv8-A data cache maintenance helpers `Drv::cleanDCache`, `Drv::invalidateDCache`, `Drv::cleanInvalidateDCache`), while `Clock.h`, `Flash.h`, and `Gpio.h` act as target-specific selector headers (with `Gpio.h` also defining `pin_t` and a fallback stub) and `Hbi` provides a standalone abstract HyperBus interface:

| Category | Driver Interfaces (`drv/`) |
|---|---|
| Core & System | `Drv`, `Clock` (selector), `Nvic`, `Gpio` (selector/`pin_t`), `Exti`, `Flash` (selector), `Crc`, `Crc32`, `Watchdog`, `Rtc` |
| Serial & Bus | `Uart`, `Usart`, `Spi`, `Quadspi`, `I2c`, `Can`, `CanFd`, `Usbd` |
| Audio | `I2s`, `Sai`, `Pdm` |
| Storage & Memory | `Sdmmc`, `Sdram`, `Hbi` (HyperBus), `Pbus` |
| Timing & Motion | `Timer`, `Pwm` (`PwmCh1`–`PwmCh4`), `Capture` (`CaptureCh1`–`CaptureCh4`), `Qencoder` |
| Analog & Graphics | `Adc`, `Dac`, `Dma2d`, `Ltdc` |

### Hardware Abstraction Layer (`hal/`)
Abstract interfaces decoupling middleware and application code from specific board/peripheral implementations:
- **Storage & Memory**: `MassStorage`, `Memory`, `NandFlashMemory`, `QuadspiNandFlashMemory`
- **Networking**: `Ethernet`
- **Input & Actuation**: `PointerDevice`, `ResistiveTouch`, `Pwm` (`PwmCh0`–`PwmCh3`)

### USB Device Protocol Classes (`usb_class/`)
- `UsbClass`: Abstract USB Device protocol base class integrated with `Usbd`.
- `Cdc` & `DualCdc`: Single and dual USB Communication Device Class (virtual COM port) implementations.
- `Audio10`: USB Audio Class 1.0 interface.

### Utilities, FileSystem Interface & Optimized Extensions (`util/`, `yss/`, `std_ext/`, `open_source/`)
- **Timing & Scheduling Utilities** (`util/`): High-resolution `runtime` (`getUsec`, `getMsec`, `getSec`, `start`, `stop`), `ElapsedTime`, `Timeout`, `Period`, `Fifo`, `FunctionQueue`, `TaskManager`, `TouchEventDispatcher`, `tactileSwitch`.
- **Core Geometry, Register Helpers & FileSystem Base** (`yss/`): `Position`, `Size`, `Area`, `FileSystem` abstract base class, `error_t` (100+ strongly typed error codes), `debug_printf`, register bit/field helper macros (`reg.h`), and default CMSIS `SystemInit`/weak MSP hooks (`yss_msp_default.cpp`).
- **ARM Assembly & DMA Memory Extensions** (`std_ext/`): Hand-optimized Cortex-M3/M4/M7 assembly routines (`memcpy`, `memset`, `memsetw`, plus Cortex-M0/M23 support in `memsethw`), DMA-backed yielding memory transfer APIs (`memcpyd`, `memsetd`, `memsethwd`, `memsetwd`), and `atox`.
- **Open-Source Checksums** (`open_source/`): Table-driven CRC-16/CCITT checksum utility (`crc16_ccitt`).

---

## Architecture & Repository Layout

`yss` is structured as a **pure, MCU-agnostic RTOS core library**. Target-specific architecture/register headers (`<drv/mcu.h>`, `<drv/peripherals.h>`), peripheral implementations, startup files, linker scripts, filesystems (e.g., FAT32), and GUI frameworks are decoupled into separate modular repositories (such as `yss-nuvoton`) that include `yss` as a Git submodule.

```text
+---------------------------------------------------------------+
|                  Application / Board Support                  |
|         initializeYss(), initializeBoard(), threads           |
+-----------------------------+---------------------------------+
|   Kernel & Core Services    |    Utilities & USB Classes      |
|        yss/, std_ext/       |    util/, usb_class/, open_src  |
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
| `yss/` | Core OS kernel, scheduler, inline context switching, `Mutex`, `Thread`, `Trigger`, `FileSystem`, allocators, `error.h`, `reg.h`, and default MSP hooks (`yss_msp_default.cpp`) |
| `drv/` | Generic peripheral driver base classes and target selector headers (`Drv`, `Uart`, `Spi`, `I2c`, `Can`, `CanFd`, `Sdmmc`, etc.) |
| `hal/` | Abstract HAL classes (`MassStorage`, `Memory`, `Ethernet`, `PointerDevice`, `ResistiveTouch`, `Pwm`, etc.) |
| `usb_class/` | USB Device class implementations (`UsbClass`, `Cdc`, `DualCdc`, `Audio10`) |
| `util/` | Runtime timers, `ElapsedTime`, `Timeout`, `Period`, `Fifo`, `FunctionQueue`, `TaskManager`, input helpers |
| `std_ext/` | Standard C extensions (`atox`), Cortex-M assembly `memcpy`/`memset` routines, and DMA memory transfer declarations |
| `open_source/` | Third-party open-source helpers (`crc16_ccitt`) |
| `instance/` | Core system driver instances (`instance_nvic.cpp` providing global `nvic` and `flash` instances) |

---

## Companion Repositories (MCU Port & Examples)

Because `yss` is maintained as a portable, MCU-agnostic RTOS core, target-specific hardware support and board examples live in separate repositories that include `yss` as a Git submodule.

### Nuvoton MCU Port: `yss-nuvoton`
**[yss-nuvoton](https://github.com/mymy49/yss-nuvoton)** ([Doxygen API Docs](https://mymy49.github.io/yss-nuvoton/)) is a companion Nuvoton NuMicro target port maintained alongside `yss`:

- **Supported Nuvoton Families**:
  - **M25x** (ARM Cortex-M23, e.g., NuMaker-M251KG — 5 or 8 PDMA channels)
  - **M43x / M46x / M480** (ARM Cortex-M4F — 9 or 16 PDMA channels)
  - **MA35H0** (Dual-core ARM Cortex-A35 / ARMv8-A — 40 PDMA channels, GIC, MMU/cache bring-up)
- **Concrete Peripheral Drivers (`drv/`)**: Implements yss OS base interfaces for `NuvotonClock`, `NuvotonGpio` (with per-family pin-mux maps), `NuvotonDma` (PDMA + dynamic channel allocator + `memdma`), `NuvotonFlash`, `NuvotonCrc`, `NuvotonWdt`, `NuvotonUart`, `NuvotonUuart`, `NuvotonSpi`, `NuvotonUspi`, `NuvotonQuadspi`, `NuvotonI2c`, `NuvotonCanFd`, `NuvotonEmac`, `NuvotonI2sInSpi`, `NuvotonSdh`, `NuvotonHbi` (HyperRAM/HyperBus), `NuvotonEadc`, `NuvotonTmr` (`runtime`/`delay` backends), `NuvotonBpwm`, `NuvotonEpwm`, and USBD, alongside target `<drv/mcu.h>` and `<drv/peripherals.h>`.
- **USB Device Classes (`usb_class/`)**: Ready-to-use Nuvoton USB device drivers (`NuvotonCdc`, `NuvotonDualCdc`, `NuvotonAudio10`).
- **MSP, Startup, Instances & Templates (`msp/`, `core/`, `linker_script/`, `instance/`, `config/`)**: Weak `initializeSystem()` clock/PLL/MMU bring-up routines (`msp_m2xx.cpp`, `msp_m4xx.cpp`, `msp_ma35h0xx.cpp`), AArch64 startup/CRT0 assembly and MA35H0 linker scripts, pre-wired global instances (`instance.h`, selectively enabled via `config.h`), and reference configuration templates (`config_m251.h`, `config_m433.h`, `config_m483.h`).

### Example Project: `NuMaker-M251KG_example`
**[NuMaker-M251KG_example](https://github.com/mymy49/NuMaker-M251KG_example)** ([Doxygen API Docs](https://mymy49.github.io/NuMaker-M251KG_example/)) is a ready-to-build example firmware repository for the Nuvoton **NuMaker-M251KG** (`M251KG6AE`, ARM Cortex-M23) board using Rowley CrossWorks for ARM, pulling in `yss-nuvoton` and the nested `yss` core as Git submodules:

- **`SampleCode/runtime/`**: Demonstrates `initializeYss()` kernel startup, hardware timer binding (`YSS_RUNTIME_TIMER`, `YSS_DELAY_TIMER`), and monotonic millisecond uptime measurement via `runtime::getMsec()` over the SWD debug console (`debug_printf()`).
- **`SampleCode/UART/`**: Demonstrates interrupt-buffered `uart0` ring-buffer echo paired with a non-blocking 20 ms activity LED pulse dispatched through a one-shot `trigger` (`trigger::add`, `trigger::run`).

---

## Development Environment & Supported Targets

### Supported Core Architectures & MCU Families
- **ARM Cortex-M3 / M4 / M7** (`YSS__CORE_CM3_CM4_CM7_H_GENERIC`): Full kernel, FPU lazy stacking, and assembly `std_ext` support — actively supported via external MCU ports (e.g., Nuvoton M43x / M46x / M480) with base driver header compatibility for STM32F1 / F4 / F7 / G4, GD32F1 / F4, Nordic nRF52840, Analog Devices MAX32665, and NXP i.MX RT1011.
- **ARM Cortex-M23** (`YSS__CORE_CM23_H_GENERIC`): Full kernel and Thumb-1 `PendSV` context switching (e.g., Nuvoton M25x / NuMaker-M251KG).
- **ARM Cortex-A35 (ARMv8-A / AArch64)** (`YSS__CORE_CA35_H_GENERIC`): Multi-core scheduler, `CNTPS` & `GIC SGI0`, and 64-byte D-Cache maintenance (e.g., Nuvoton MA35H0).
- **ARM Cortex-M0 / M33** (`YSS__CORE_CM0_H_GENERIC`, `YSS__CORE_CM33_H_GENERIC`): Core `PendSV` context-switching paths are present for target port extensions (e.g., STM32F0, W7500, EFM32PG22).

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

# Companion Nuvoton MCU/MPU port (includes yss as a submodule)
git clone --recursive https://github.com/mymy49/yss-nuvoton.git

# Example: Cloning with Nuvoton NuMaker-M251KG example project
git clone --recursive https://github.com/mymy49/NuMaker-M251KG_example.git
```

### Integrating into a Firmware Project
1. Add both your MCU port root (`-I<path-to-mcu-port>`, supplying `<drv/mcu.h>` and `<drv/peripherals.h>`) and the `yss/` root directory (`-I<path-to-yss>`) to your compiler include paths.
2. Define your target MCU macros in compiler flags (e.g., `-D__M25x_FAMILY -D__M251_SUBFAMILY -D__M251KG6AE__`) so the MCU port's `<drv/mcu.h>` and `<drv/peripherals.h>` select the matching core capability macros and vendor device headers.
3. Provide a project `config.h` (configuring `THREAD_GIVEN_CLOCK`, `MAX_THREAD`, `YSS_RUNTIME_TIMER`, `YSS_DELAY_TIMER`, etc.) alongside your target MCU port sources (`yss-nuvoton`, startup assembly, and linker script).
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

static triggerId_t gTriggerPulse;

void trigger_activityPulse(void)
{
    // Assumes initializeBoard() configured PA1 as a push-pull output
    gpioA.setOutput(1, true);
    thread::delay(20);
    gpioA.setOutput(1, false);
}

void thread_heartbeat(void)
{
    // Assumes initializeBoard() configured PA0 as a push-pull output
    while (1)
    {
        gpioA.setOutput(0, true);
        trigger::run(gTriggerPulse); // Dispatch one-shot trigger (also ISR-safe)
        thread::delay(500);          // Sleep and yield CPU for 500 ms
        gpioA.setOutput(0, false);
        thread::delay(500);
    }
}

int main(void)
{
    initializeYss();
    initializeBoard();

    // Register a one-shot trigger and a persistent worker thread
    gTriggerPulse = trigger::add(trigger_activityPulse, 512);
    thread::add(thread_heartbeat, 512);

    while (1)
    {
        thread::yield();
    }
}
```

---

## Documentation & References

- **yss OS Doxygen API Reference (GitHub Pages)**: [https://mymy49.github.io/yss/](https://mymy49.github.io/yss/)
- **yss-nuvoton MCU Port Repository**: [https://github.com/mymy49/yss-nuvoton](https://github.com/mymy49/yss-nuvoton)
- **yss-nuvoton Doxygen API Reference**: [https://mymy49.github.io/yss-nuvoton/](https://mymy49.github.io/yss-nuvoton/)
- **NuMaker-M251KG Example Repository**: [https://github.com/mymy49/NuMaker-M251KG_example](https://github.com/mymy49/NuMaker-M251KG_example)
- **NuMaker-M251KG Example Doxygen API Reference**: [https://mymy49.github.io/NuMaker-M251KG_example/](https://mymy49.github.io/NuMaker-M251KG_example/)
- **Project Wiki & Guides**: [https://github.com/mymy49/yss/wiki](https://github.com/mymy49/yss/wiki)

---

## License & Author

- **Note**: yss OS is a personal hobby project shared in the hope that it is useful, provided "as is" under the terms of the MIT License.
- **License**: Released under the [MIT License](https://github.com/mymy49/yss/blob/master/LICENSE).
- **Author**: Yoon-Ki Hong (`@author Yoon-Ki Hong`)
