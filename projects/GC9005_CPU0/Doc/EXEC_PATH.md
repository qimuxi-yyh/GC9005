# EXEC_PATH 工具链路径解析机制

## 问题背景

`rtconfig.py` 原本硬编码了工具链路径，存在以下问题：

1. 路径是作者本机的绝对路径，其他人 clone 后路径不同导致编译失败
2. `RTT_EXEC_PATH` 环境变量用 `os.getenv()` 检查，只判断是否存在（非空），不验证路径有效性
3. 环境变量持久化在系统中，上次设置的旧路径（可能已失效）会覆盖 rtconfig.py 中更新的正确路径
4. `building.py` 自动检测依赖 RT-Thread ENV 环境，Nuclei 工具链未在其 SDK 数据库中注册

## 解决方案

`rtconfig.py` 中实现 3 级自动解析，`EXEC_PATH` 初始为空，按优先级查找：

| 优先级 | 来源 | 验证方式 | 说明 |
|--------|------|----------|------|
| 1 | `RTT_EXEC_PATH` 环境变量 | `os.path.isfile(cc)` | RT-Thread Studio 启动构建时自动注入 |
| 2 | `.settings/ilg.gnumcueclipse.managedbuild.cross.riscv.prefs` | `os.path.isfile(cc)` | 读 RT-Thread Studio 项目工具链配置，自动解析 `${toolchain_install_path}` |
| 3 | `building.py` 自动检测 | `--exec-path` 参数 / `env_utility.GetSDKPath()` | SCons 命令行兜底 |

每级都会调用 `_check_exec_path()` 验证编译器二进制文件是否真实存在，不通过则进入下一级。

## 修改的文件

- `GC9005LIB/projects/GC9005_CPU0/rtconfig.py` — 实现新的路径解析逻辑
- `GC9005LIB/rt-thread/tools/eclipse.py:198` — 修复 `HandleToolOption` 不匹配 `assembler.include.paths` 的问题
- `GC9005LIB/rt-thread/tools/eclipse.py:140` — 修复 `IsRttEclipsePathFormat` 不识别 `//${ProjName}` 双斜杠格式的问题

## 使用方式

```bash
# RT-Thread Studio 构建 — 自动解析，无需额外配置
# SCons 命令行 — 自动读取 RT-Thread Studio 的工具链配置
scons

# 如果自动解析失败，手动指定
scons --exec-path=D:\path\to\toolchain\bin

# 或者设置一次系统环境变量
set RTT_EXEC_PATH=D:\path\to\toolchain\bin
```
