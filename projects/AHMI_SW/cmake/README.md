# AHMI_SW 独立 GCC + CMake 构建

适用目录：`D:\G9005\gc9005\GC9005LIB\projects\AHMI_SW`。

## 编译命令

打开 PowerShell，第一次使用或修改 CMake 配置后执行：

```powershell
cd 'D:\G9005\gc9005\GC9005LIB\projects\AHMI_SW'
cmake --preset xpack
cmake --build --preset xpack
```

`xpack` 使用 `D:\riscv-none-elf-gcc\bin\riscv-none-elf-gcc.exe`（GCC 15.2.0），8 路并行。之后只修改现有 `.c/.cpp/.h` 时执行：

```powershell
cmake --build --preset xpack
```

需要清理并完整重编译时：

```powershell
cmake --build --preset xpack --clean-first
```

需要使用与 Studio 相同的 Nuclei GCC 10.2.0 时：

```powershell
cmake --preset nuclei
cmake --build --preset nuclei
```

## 构建产物

| 方式 | 目录 |
| --- | --- |
| CMake + xPack | `D:\G9005\gc9005\GC9005LIB\projects\AHMI_SW_cmake_build\xpack` |
| CMake + Nuclei | `D:\G9005\gc9005\GC9005LIB\projects\AHMI_SW_cmake_build\nuclei` |
| 原 Studio | `D:\G9005\gc9005\GC9005LIB\projects\AHMI_SW\Debug` |

每个 CMake 输出目录包含：

- `GC9005AHMI.elf`：带调试信息的 ELF。
- `GC9005AHMI.bin`：未经 CRC 封装的原始镜像。
- `cpu1.bin`：按现有 `cpu1_crc_add.cmd` 格式补齐并追加小端 CRC32 的 CPU1 固件。
- `GC9005AHMI.map`、`GC9005AHMI.lst`：链接映射与反汇编。
- `compile_commands.json`：C/C++ 编译命令，保存在输出目录。

查看新固件时间请查看对应 CMake 目录的 `cpu1.bin`。没有输入变化时，增量编译会复用已有产物，文件时间不会变化。

## 新增、删除、重命名源文件与头文件

CMake 使用 Studio 当前 Debug 配置的显式源文件快照，不会把 SDK 中被排除的示例和模板一并编译。

新增、删除或重命名 `.c/.cpp/.S` 后，先在 Studio 刷新项目并编译一次，让 Debug Makefile 更新，再执行：

```powershell
cd 'D:\G9005\gc9005\GC9005LIB\projects\AHMI_SW'
& 'C:\Users\yuyihuang\.local\bin\python3.12.exe' '.\cmake\import_studio.py'
cmake --preset xpack
cmake --build --preset xpack
```

已有搜索目录中的新 `.h` 直接 `#include` 即可；修改 `.h` 会根据依赖自动重新编译。
如果增加新的头文件搜索目录，先更新 Studio 的 Include Paths，再重新导入。
导入脚本只写 `cmake/studio_sources.cmake`，同步源文件和各语言的头文件搜索路径；宏、优化参数、库和链接脚本的变更需要另外同步到 CMake。

## 与 Studio 共存

这套配置只新增 `CMakeLists.txt`、`CMakePresets.json` 和 `cmake/` 下的辅助文件。
原 `.project/.cproject/.settings`、`SConstruct/SConscript`、`rtconfig.py`、`rtconfig.h`、`rtconfig_preinc.h`、CRC CMD、业务代码和 Studio Debug 产物均不由 CMake 改写。
不运行 SCons 导出，也不调用下载脚本。构建目录位于项目外，避免 Studio 将 CMake 编译器探测用的 `.c` 文件加入构建。

使用当前 Studio Debug 的 CPU1 链接脚本：`GC9005LIB\linkscripts\COMMON\gcc_gc9005_flashxip_200pins_DDR_32M.ld`，保留 `--specs=nano.specs --specs=nosys.specs` 与 `-O2`。
GCC 15 的 ISA 参数使用 `rv32imafc_zicsr_zifencei`；Nuclei GCC 使用原 `rv32imafc`，两者均为 `ilp32f/medany`。

GCC 15 的兼容处理仅为 `APP/ahmi/sbm/core/SBM1c1.c` 添加 `-include stdint.h`；原源码不变，其他文件不受此设置影响。
新版 GCC 对旧 FFmpeg 代码的诊断与原链接脚本的 RWX 段警告均保留，没有全局关闭警告。

本次验证范围为编译、链接和固件 CRC 生成；未烧录或验证板上运行。

## 本机依赖

- CMake 3.24 或更新版本（本机 `D:\Program Files\CMake\bin\cmake.exe`）。
- `D:\mingw64\bin\mingw32-make.exe`。
- xPack GCC：`D:\riscv-none-elf-gcc\bin`。
- Nuclei GCC：`D:\RT-ThreadStudio-2\repo\Extract\ToolChain_Support_Packages\NUCLEI\RISC-V-GCC-NUCLEI\2022.05\bin`。
- `C:\SREC\srec_cat.exe` 用于兼容原 CPU1 CRC 格式。
- Python 仅在重新导入 Studio 文件清单时需要；日常构建不需要 Python。

工具路径可以在 `CMakePresets.json` 中调整，CRC 工具和链接脚本可分别用 `GC9005_SREC_CAT`、`GC9005_LINKER_SCRIPT` 覆盖。
