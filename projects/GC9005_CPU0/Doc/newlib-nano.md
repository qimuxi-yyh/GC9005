# newlib-nano 使用说明

## 背景

本项目使用 `--specs=nano.specs` 链接 **newlib-nano**（精简版 C 标准库），而非完整版 newlib。SCons 和 RT-Thread Studio 均已配置为使用 nano。

## nano vs 标准 newlib

| 特性 | 标准 newlib | newlib-nano |
|------|-----------|-------------|
| `.text` 大小差异 | 基准 | 约小 80KB+ |
| `printf`/`scanf` 浮点（`%f`, `%e`, `%g`） | 支持 | **不支持** |
| `printf`/`scanf` 宽字符（`%lc`） | 支持 | **不支持** |
| 文件 I/O 缓冲 | 完整 | 精简 |
| 宽字符/多字节 | 支持 | 不支持 |
| locale | 支持 | 不支持 |
| reentrancy | 完整 `_reent` | `_REENT_SMALL` |

## 本项目保护措施

`rtconfig_preinc.h` 已配置：
```c
#define _REENT_SMALL        // newlib 精简线程安全结构
#define RT_USING_NEWLIBC    // 使用 newlib
```

`rtconfig.py` 链接参数：
```python
LFLAGS = '--specs=nano.specs --specs=nosys.specs ...'
```

## 常见问题

### 浮点 printf 无输出
如果代码中使用了 `%f`/`%e`/`%g` 格式化，需要在链接时追加：
```
-u _printf_float
```
这会强制链接浮点 printf 支持代码（约增加 12KB）。

### Studio 中如何启用/禁用 nano
`.cproject` 中 C++ linker 的 `usenewlibnano` 选项控制。执行 `scons --target=eclipse` 后，`eclipse.py` 会根据 `rtconfig.LFLAGS` 自动同步该选项。

## 参考

- [newlib-nano 官方说明](https://sourceware.org/newlib/)
- `GC9005LIB/rt-thread/components/libc/compilers/newlib/README.md`
