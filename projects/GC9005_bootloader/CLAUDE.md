# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

Secondary bootloader for the GC9005 SoC (variant `SOC_GC9005_BOOT`), running on a **Nuclei N600F** 32-bit RISC-V core (RV32IMAC + FPU, 480 MHz). Handles **firmware upgrade (FOTA)** for both itself and the CPU0 application via CAN (UDS), UART, SD card, and USB MSD. Built with SCons using `riscv-nuclei-elf-gcc` 2022.05.

This project uses the **FreeRTOS API** on top of the **RT-Thread v5.0.2** kernel — the application code calls FreeRTOS primitives (`xTaskCreate`, `vTaskStartScheduler`, semaphores, queues) which are translated to RT-Thread by the `FreeRTOS_Wrapper` package. Hardware drivers use the RT-Thread device framework directly.

## Build Commands

Build entry point: `SConstruct` in this directory.

```bash
# From GC9005LIB/projects/GC9005_bootloader/

# Debug build (default, -O2 -g)
scons

# Release build (-O2 -Os)
scons BUILD=release

# Clean
scons -c
```

Outputs: `rtthread.elf`, `rtthread.bin`, `rtthread.map`, `rtt.asm`.

**Toolchain**: `riscv-nuclei-elf-gcc` 2022.05, resolved automatically by `rtconfig.py`:
1. `RTT_EXEC_PATH` environment variable
2. RT-Thread Studio prefs (`.settings/ilg.gnumcueclipse.managedbuild.cross.riscv.prefs`)
3. `--exec-path=` SCons command-line option

Arch flags: `-march=rv32imafc -mabi=ilp32f -mcmodel=medany`.

**Post-build**: `boot_headInfo_add.bat` uses `srec_cat` to prepend a 16-byte header (size + CRC32 + magic `0x48494948` + reserved) to the binary, producing `bootloader.bin` for self-upgrade scenarios.

## Flash / Download

Uses J-Link (cJTAG/SWD). From `download/`:

```bash
JLink.exe -device GC9005_100PIN -si cJTAG -speed 4000 -autoconnect 1 -if swd download.jlink
```

Firmware is loaded to flash at **`0xA0000000`** and execution starts at **`0x00088000`** (TCM init address). This is different from CPU0 which loads to `0xA0100000`.

Serial console: 115200-N-8-1 on UART4. Finsh shell is available for runtime commands.

## Architecture

### Source Tree (this project)

```
GC9005_bootloader/
├── SConstruct / rtconfig.py / rtconfig.h / Kconfig   # Build & config
├── Source/
│   ├── main/                  # main() entry, version info
│   ├── CAN_Diag/              # UDS diagnostics over CAN (ISO 14229/15765)
│   ├── EM/                    # Error Management module
│   ├── Cfg/                   # Configuration management (flash/ROM config block)
│   ├── Upgrade/               # Firmware upgrade engine (core logic)
│   ├── ahmi/                  # Display subsystem, progress bar, param parsing
│   ├── lcd_init/              # LCD panel init (SPI 3-wire)
│   ├── mipi_driver/           # MIPI DSI chip driver
│   ├── SDCard/                # SPI SD card driver
│   ├── Srv_Timer/             # Timer service module
│   ├── csi_hal_driver/        # CSI HAL flash driver
│   ├── mbedtls/               # mbedTLS cryptography
│   └── FreeRTOSConfig/        # FreeRTOS kernel config
├── applications/              # App modules (shared memory, h264, MP4, watchdog)
├── APP/                       # SDIO driver
├── packages/                  # RT-Thread packages (FreeRTOS_Wrapper, etc.)
├── Script/J-Link/             # J-Link debug scripts
└── download/                  # Flash download scripts
```

### Shared Directories (GC9005LIB root)

```
GC9005LIB/
├── board/                     # Board init, interrupt setup, pin mux
├── drivers/                   # RT-Thread device drivers
├── libraries/                 # HAL, middleware, third-party libs
│   ├── GC9005_HAL_Driver/     # Chip-specific register-level HAL
│   ├── GC90xx_HAL_Driver/     # Cross-chip family abstracted HAL
│   ├── NMSIS/                 # Nuclei CMSIS headers + startup code
│   ├── CherryUSB-latest/      # USB stack
│   └── FF13/                  # FatFS
├── linkscripts/GC9005_boot/   # Bootloader linker script (different from CPU0)
└── rt-thread/                 # RT-Thread v5.0.2 kernel
```

### Boot Sequence

1. **Reset** → `startup_gc9005_bootloader.S`
2. **Stage 1** (`.initstage1` at `0x00080004`, TCM) — minimal flash/power init
3. **Stage 2** (`.initstage2` at `0x00080800`, TCM) — DDR init, copy code from flash to ILM/DDR
4. **C runtime** — BSS zeroing, data section copy
5. **`main()`** in `Source/main/main.c`:
   - CPU1 init, flash init, config load (flash or ROM defaults)
   - LCD/display init (parameters from product.bin at `0xA0070000 + 0xF000`)
   - A/B partition init
   - `UPG_Main_vInit()` — upgrade state machine
   - `vTaskStartScheduler()` — starts the diagnostic/upgrade task

### Module Layering Pattern

Most modules follow a three-layer structure:
- `core/` — Implementation + type definitions (e.g., `upgrade_c1.c`, `cfg_c1.c`, `em_c1.c`)
- `adapt/` — Platform adaptation headers (`upgrade_ci.h`, `cfg_ci.h`)
- Top-level interface headers — `upgrade_c1.h`, `cfg_c1.h`

### UDS Diagnostic Stack (CAN)

Implements **ISO 14229 (UDS)** over **ISO 15765** (CAN transport). Key SIDs:
- Session: 0x10, 0x3E (tester present), S3 timeout
- Security: 0x27 (seed & key access)
- Data: 0x22 (read DID), 0x2E (write DID)
- Programming: 0x31 (routine control), 0x34 (request download), 0x36 (transfer data), 0x37 (exit transfer)
- Control: 0x11 (ECU reset), 0x14 (clear DTC), 0x28 (comm control), 0x85 (DTC setting)

Entry point: `DiagComMainTask` in `Source/CAN_Diag/DiagPlatform.c`.

### Upgrade Channels

| Channel | Transport | Entry Module |
|---------|-----------|--------------|
| CAN (UDS) | ISO 15765 | Passive download via 0x34/0x36/0x37 |
| UART | Serial | Passive upgrade protocol |
| SD Card | SPI + FAT | File-based upgrade |
| USB MSD | USB Host | File-based upgrade |

Upgrade targets: CPU0.bin, CPU1.bin, bootloader.bin (self-upgrade), texture data, product.bin, calibration data, HW config, WLAN firmware.

### Key Differences from GC9005_CPU0

- **Linker script**: `linkscripts/GC9005_boot/gcc_gc9005_flashxip_boot.ld` (448 KB flash, special TCM stages) vs. CPU0's `linkscripts/GC9005/gcc_gc9005_flashxip.lds` (DDR-based)
- **Startup**: `startup_gc9005_bootloader.S` vs. CPU0's `startup_gc9005.S`
- **API layer**: Application code uses FreeRTOS API (wrapped to RT-Thread); CPU0 uses RT-Thread API directly
- **Flash base**: `0xA0000000` (bootloader) vs. `0xA0100000` (CPU0 app)

## Configuration System

Kconfig-based (top-level `Kconfig` in this directory). Sources Kconfig files from RT-Thread, board, libraries, and Source modules.
- `.config` — saved Kconfig state
- `rtconfig.h` — generated C `#define` header
- `rtconfig_preinc.h` — pre-include: `CHIP_GC9005`, `SOC_GC9005_BOOT`, `CHIP_100PINS`, `SOC_GC9005_DDR_16MB`, `CACHE_LINE_SIZE=64`, `__IDE_RV_CORE=n600f`

Conditional compilation: `depend=['CONFIG_FEATURE']` in SConscript/SCons, `#ifdef CONFIG_FEATURE` in C.

## Important Notes

- **Do NOT modify files under `Debug/`**. Those are auto-generated by RT-Thread Studio. Fix the source of truth instead (`.cproject`, SConscript, or `rtconfig.py`).
- **`packages/`** contains RT-Thread online packages from remote git servers. These may need to be re-fetched via RT-Thread Settings if missing.
- **Sibling projects** (`GC9005_CPU0`, `AHMI_SW`) share the same `GC9005LIB/` root (board, drivers, libraries, rt-thread). Changes to shared code affect all projects.
- This project defines `SOC_GC9005_BOOT` (not `CHIP_GC9005` alone). Some code paths are gated on this define to differentiate bootloader behavior from the runtime CPU0 application.
