# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

GC9005 BSP board-level firmware for the GC9005 SoC (CPU0). Runs **RT-Thread v5.0.2** RTOS on a **Nuclei N600F** 32-bit RISC-V core (RV32IMAC + single-precision FPU, 480 MHz). Built with SCons using the `riscv-nuclei-elf-gcc` 2022.05 toolchain.

## Build Commands

Build entry point is `GC9005LIB/projects/GC9005_CPU0/SConstruct`. Run from that directory:

```bash
# Debug build (default, -O2 -g)
scons

# Release build (-O2 -Os)
scons BUILD=release

# Clean
scons -c
```

Outputs: `rtthread.elf`, `rtthread.bin`, `rtthread.map`, `rtt.asm` (disassembly).

**Toolchain**: `riscv-nuclei-elf-gcc` 2022.05. The path is resolved automatically by `rtconfig.py`:
  1. `RTT_EXEC_PATH` environment variable (RT-Thread Studio sets this automatically)
  2. RT-Thread Studio's project toolchain setting (`.settings/ilg.gnumcueclipse.managedbuild.cross.riscv.prefs`)
  3. `--exec-path=` SCons command-line option

If none of these work, set `RTT_EXEC_PATH` to your toolchain's `bin` directory.

## Flash / Download

Uses J-Link. From `GC9005LIB/projects/GC9005_CPU0/download/`:

```bash
JLink.exe -device GC9005_100PIN -si cJTAG -speed 4000 -autoconnect 1 -if swd download.jlink
```

The J-Link script loads `cpu0.bin` to address `0xA0100000` and starts execution at `0x00088000`.

Serial console: 115200-N-8-1. Finsh/MSH shell is available for runtime commands (`ps`, `free`, etc.).

## Architecture

### Directory Layout

```
GC9005LIB/                    # Main source tree
├── board/                    # Board init, interrupt setup, pin mux config
├── drivers/                  # RT-Thread device drivers (UART, SPI, I2C, CAN, SDIO, ETH, etc.)
├── libraries/                # HAL drivers, middleware, third-party libs
│   ├── GC9005_HAL_Driver/    # Chip-specific HAL (register-level)
│   ├── GC90xx_HAL_Driver/    # Cross-chip family HAL (abstracted API)
│   ├── NMSIS/                # Nuclei CMSIS-compatible headers + precompiled libs
│   └── *-latest/             # CherryUSB, cJSON, Mongoose, etc.
├── linkscripts/GC9005/       # GCC linker scripts (8MB–64MB DDR, debug variants)
├── projects/GC9005_CPU0/     # Project config: SConstruct, rtconfig.py/h, Kconfig
│   ├── applications/         # Application code (main, customer app, WDT, RTC, etc.)
│   └── packages/             # RT-Thread online packages (cloned separately)
└── rt-thread/                # RT-Thread RTOS kernel + components
```

### Two-Tier HAL

- **GC9005_HAL_Driver** (`libraries/GC9005_HAL_Driver/`): Register-level HAL specific to the GC9005 SoC. The main header `gc9005.h` defines all peripheral registers.
- **GC90xx_HAL_Driver** (`libraries/GC90xx_HAL_Driver/`): Abstracted HAL intended to be shared across the GC90xx chip family. RT-Thread device drivers call into this layer.

Device drivers in `drivers/` implement the RT-Thread device framework (serial, SPI, I2C, etc.) on top of the GC90xx HAL.

### Configuration System

Kconfig-based, processed by Kconfiglib. The top-level menu is at `projects/GC9005_CPU0/Kconfig`, which sources Kconfig files from RT-Thread kernel, board, libraries, BSP_Config (peripheral configs), and applications.

- `.config` — saved Kconfig state
- `rtconfig.h` — generated C header with all `#define` settings
- `rtconfig_preinc.h` — pre-include file with core defines (`CHIP_GC9005`, `CACHE_LINE_SIZE=64`, `__IDE_RV_CORE=n600f`)

The module enable/disable header is `drivers/gc90xx_hal_conf.h` (`HAL_UART_MODULE_ENABLED`, `HAL_GPIO_MODULE_ENABLED`, etc.).

### Linker Script Selection

The active linker script is `linkscripts/GC9005/gcc_gc9005_flashxip.lds`. The build copies the appropriate DDR size variant to this name based on the `SOC_GC9005_DDR_*` config (current: 16 MB → `gcc_ddr_16MB.lds`). Special `.initstage1` / `.initstage2` linker sections exist for early-init code that must run before DRAM is available.

### SConscript Pattern

Every directory uses the RT-Thread `DefineGroup()` pattern:

```python
from building import *
cwd = GetCurrentDir()
src = Glob('*.c')
CPPPATH = [cwd]
group = DefineGroup('GroupName', src, depend=['RT_USING_FEATURE'], CPPPATH=CPPPATH)
Return('group')
```

Conditional compilation is driven by Kconfig defines: `depend=['CONFIG_FEATURE']` in SConscript, `#ifdef CONFIG_FEATURE` in C.

### Multi-Core

This project targets **CPU0** only. Inter-core communication with CPU1 goes through shared memory (`applications/ShMemInteraction/`). The SoC has shared RAM at `0xA0100000` (where the CPU0 firmware binary is loaded).

### Key Application Modules

All in `applications/` and enabled via Kconfig:
- **DDR Size Verify** — validates DDR at boot
- **Customer App** — customer-specific code (`CONFIG_USER_CUSTOMER_APP_ENABLE`)
- **Watchdog** — CPU0 WDT init and feeding
- **RTC Calibrate** — calibration via hardware timer5
- **Shared Memory** — inter-core handshake, Miracast wireless display
- **WLAN** — auto-start AP/STA mode with aic8800d40/aic8800m40/fsc/hugeic chipsets

## Important Notes

- **First clone:** `packages/` directory contains RT-Thread online packages fetched from remote git servers. These are not in the main repo and must be re-added via RT-Thread Settings if missing.
- **RT-Thread Studio** resets the project name to "project" in `.project`. The workaround involves modifying `rt-thread/tools/building.py` (see project README).
- **Do NOT modify files under `Debug/`**. The `Debug/` directory contains auto-generated makefiles (`subdir.mk`, `makefile`, `sources.mk`) that are regenerated by RT-Thread Studio on each build. Fix the source of truth instead: `.cproject` for Eclipse/CDT build settings, or `eclipse.py` / `rtconfig.py` / `SConscript` for build path generation.
- **MSH shell** is available over UART at 115200 baud for runtime debugging.
