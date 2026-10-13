# GC9005 中断处理函数 4字节对齐方案

## 背景

GC9005 MCU 使用 Nuclei n600f RISC-V 内核 (RV32IMAC)，其中 C 扩展支持 2字节压缩指令。中断控制器为 **ECLIC** (Enhanced Core-Local Interrupt Controller)，启动时配置如下：

```asm
// startup_gc9005.S
la t0, vector_base
csrw CSR_MTVT, t0       // MTVT = 向量表基址
```

向量表 `vector_base` 中每个条目是一个 `.word`（4字节），存储中断处理函数的地址：

```asm
DECLARE_INT_HANDLER  TIM5_IRQHandler   ; → .word TIM5_IRQHandler
DECLARE_INT_HANDLER  UART0_IRQHandler  ; → .word UART0_IRQHandler
```

当 ECLIC 响应中断时，硬件从 `MTVT + IRQn * 4` 读取地址并跳转。**硬件要求该地址必须 4字节对齐**。

## 问题

编译后的 map 文件显示，中断处理函数地址均为 **2字节对齐而非4字节对齐**：

```
.text.TIM5_IRQHandler         0x200142fa  → 0x...a % 4 = 2  ❌
.text.DRV_UART1_IRQHandler    0x200154de  → 0x...e % 4 = 2  ❌
.text.SHARE_MEMORY_IRQHandler 0x200156be  → 0x...e % 4 = 2  ❌
```

## 根因分析

### 为什么 `SUBALIGN(4)` 没有生效？

原链接脚本 `gcc_gc9005_flashxip.lds` 中使用了 `SUBALIGN(4)`：

```ld
.text :
{
    SUBALIGN(4);
    *(.text.unlikely .text.unlikely.*)
    *(.text .text.*)
    ...
}
```

同时 `rtconfig.py` 中开启了 `-ffunction-sections`，每个函数编译为独立的 `.text.func_name` 段。

**理论上** `SUBALIGN(4)` 应强制每个输入段 4字节对齐，但 **GNU ld 手册明确指出**：

> `SUBALIGN(subsection_align)` — **Most platforms do not support this feature—it is mainly useful for a.out.**

在 RISC-V ELF 目标平台上，`SUBALIGN` 实际上不生效。输入段保留其自身对齐需求，而 RISC-V C 扩展允许函数以 2字节对齐开头（首个指令可以是 2字节压缩指令）。

### 为什么 RISC-V 函数会 2字节对齐？

- RISC-V 标准指令（无 C 扩展）：指令固定 4字节，函数自然 4字节对齐
- RISC-V 压缩指令（C 扩展，如 RV32IM**A**C）：指令可为 2或 4字节，函数可能 2字节对齐
- GCC 在 `-ffunction-sections` 下生成 `.align 1` (2字节) 对齐的函数段
- 链接器按段自身对齐要求放置，不会强制提升到 4字节

## 解决方案

### 四种方案对比

针对中断处理函数 4字节对齐需求，有四种可行方案。

| 方案 | 原理 | 优点 | 缺点 | 推荐度 |
|------|------|------|------|--------|
| 方案一 | 修改 `__INTERRUPT` 宏加入 `aligned(4)` | 改动最小 | 要求函数已使用 `__INTERRUPT` 宏，当前项目 ISR 函数未使用该宏 | ★★☆ |
| 方案二 | 新定义 `__ISR` 宏，放入独立段 + 链接脚本 | 体系化，不依赖 `__INTERRUPT` | 需要链接脚本配合 | ★★★ |
| 方案三 | 对 ISR 源文件单独加 `-falign-functions=4` | 零代码改动 | 会影响文件中所有函数，不能只针对 ISR；编译参数管理复杂 | ★★☆ |
| 方案四 | 利用已有 `.text.irq` 段，`__VECTOR_ISR` 放入该段 | 复用项目现有架构，语义清晰 | 需要标注 ISR 函数 | ★★★ |

#### 方案一：修改 `__INTERRUPT` 宏

```c
// libraries/NMSIS/Include/nmsis_gcc.h
#ifndef   __INTERRUPT
  #define __INTERRUPT  __attribute__((interrupt, aligned(4)))
#endif
```

**原理**：`__INTERRUPT` 是 NMSIS 标准的中断处理函数属性宏，GCC 的 `interrupt` 属性生成正确的 RISC-V 中断序言/尾声（用 `mret` 替代 `ret`）。在其基础上增加 `aligned(4)` 即可强制 4字节对齐。

**适用条件**：中断函数声明时使用了 `__INTERRUPT` 宏：
```c
__INTERRUPT void TIM5_IRQHandler(void) { ... }
```

**未采用原因**：当前项目的中断处理函数均未使用 `__INTERRUPT` 宏（ECLIC 硬件通过 `JALMNXTI` 指令跳转，不依赖 GCC 的 interrupt ABI），需要改为方案二或四。

---

#### 方案二：ISR 专用段 + 链接脚本

```c
// 公共头文件（如 nmsis_gcc.h）
#define __ISR  __attribute__((section(".text.isr"), aligned(4)))
```

```ld
/* linkscripts/GC9005/gcc_gc9005_flashxip.lds */
.text :
{
    . = ALIGN(4);
    *(.text.isr)                    /* ISR 函数优先放置 */
    *(.text.unlikely .text.unlikely.*)
    *(.text .text.*)
    *(.gnu.linkonce.t.*)
    ...
}
```

**原理**：通过 `section` 属性将 ISR 函数集中到 `.text.isr` 段，链接脚本中显式放置该段并用 `. = ALIGN(4)` 确保起始对齐，`aligned(4)` 确保每个函数 4字节对齐。

**优点**：不依赖任何现有宏，干净且独立。

---

#### 方案三：`-falign-functions=4` 编译选项

```python
# rtconfig.py — 仅对 drivers/ 目录
# 需修改 SConscript 或 building.py
# 如: env.Append(CCFLAGS=['-falign-functions=4']) for specific files
```

**原理**：GCC 的 `-falign-functions=4` 让编译器在**每个函数**开头生成 `.align 2`（4字节对齐）指令。配合 `-ffunction-sections`，每个函数段都会 4字节对齐。

**缺点**：
- 作用于整个编译单元，无法区分 ISR 和普通函数
- 增加代码体积（每个函数前可能插入对齐 padding）
- 需要在构建系统中管理哪些文件使用该选项

---

#### 方案四（采用）：复用 `.text.irq` 段 ✅

```c
// libraries/NMSIS/Include/nmsis_gcc.h
#define __VECTOR_ISR  __attribute__((section(".text.irq"), aligned(4)))
```

**原理**：项目中已有 `.text.irq` 段（`interrupt_gcc.S` 中 `irq_entry` 使用），且已有 `.align 2` 对齐。将 C 语言 ISR 函数也放入该段，语义统一。

**优点**：
- 复用项目现有架构（assembly 中断入口已在 `.text.irq`）
- 段名语义明确：`.text.irq` = 中断相关代码
- `__VECTOR_ISR` 命名体现"向量表中断处理函数"的用途
- 不影响 HAL 回调函数等普通函数

---

### 实施：方案四细节

#### 核心思路

将中断处理函数放入专用段 `.text.irq`，通过 `__attribute__((aligned(4)))` 强制函数 4字节对齐，并在链接脚本中显式放置该段。

### 修改内容

#### 1. 新增 `__VECTOR_ISR` 宏

**文件**: `libraries/NMSIS/Include/nmsis_gcc.h`

```c
/** \brief Use this attribute to place interrupt handler in .text.irq section
 *         with 4-byte alignment.
 *  \details ECLIC vector mode requires interrupt handler addresses to be
 *           4-byte aligned. */
#ifndef   __VECTOR_ISR
  #define __VECTOR_ISR  __attribute__((section(".text.irq"), aligned(4)))
#endif
```

等价于给函数加上两个 GCC 属性：
- `section(".text.irq")` — 放入专用中断代码段
- `aligned(4)` — 强制函数地址 4字节对齐

#### 2. 修改链接脚本

**文件**: `linkscripts/GC9005/gcc_gc9005_flashxip.lds`

```ld
.text :
{
    /*
     * Place ISR / trap / entry sections first with explicit 4-byte alignment.
     * ECLIC vector mode requires interrupt handler addresses to be 4-byte aligned.
     */
    . = ALIGN(4);
    *(.text.irq)        // ← __VECTOR_ISR 标记的 ISR 函数
    *(.text.trap)       // ← 异常入口 (assembly)
    *(.text.entry)      // ← 中断入口 (assembly)
    *(.text.unlikely .text.unlikely.*)
    *(.text.startup .text.startup.*)
    *(.text .text.*)
    *(.gnu.linkonce.t.*)
    ...
}
```

关键变化：
- 移除了无效的 `SUBALIGN(4)`
- `.text.irq` 放在 `.text.*` 通用段之前，确保 `ALIGN(4)` 后的第一个段正确对齐
- `. = ALIGN(4)` 保证 `.text.irq` 起始地址 4字节对齐
- `aligned(4)` 属性保证段内每个函数 4字节对齐

#### 3. 适配 CSI 框架

**文件**: `libraries/CSI/include/csi_common.h`

```c
// 原:
#define ATTRIBUTE_ISR  __INTERRUPT
// 改:
#define ATTRIBUTE_ISR  __INTERRUPT __VECTOR_ISR
```

CSI 框架在向量模式下使用 `ATTRIBUTE_ISR` 标记 ISR 函数，添加 `__VECTOR_ISR` 使其同时获得对齐和分段属性。

#### 4. ISR 函数标注

对 **67 个** ISR 入口函数添加 `__VECTOR_ISR` 前缀：

```c
// 示例: drivers/drv_uart.c
__VECTOR_ISR static void DRV_UART0_IRQHandler(void)
{
    rt_interrupt_enter();
    // ...
    rt_interrupt_leave();
}

// 示例: drivers/drv_hwtimer.c
__VECTOR_ISR void TIM5_IRQHandler(void)
{
    rt_interrupt_enter();
    // ...
    rt_interrupt_leave();
}
```

**注意**：HAL 级回调函数（如 `HAL_ADC_IRQHandler(ADC_HandleTypeDef* hadc)`）不需要标记，它们是普通函数，由 ISR 入口函数调用，不直接出现在向量表中。

### 修改文件清单

| 类别 | 文件 | 变更 |
|------|------|------|
| 宏定义 | `libraries/NMSIS/Include/nmsis_gcc.h` | 新增 `__VECTOR_ISR` |
| 链接脚本 | `linkscripts/GC9005/gcc_gc9005_flashxip.lds` | 显式放置 `.text.irq` |
| CSI 适配 | `libraries/CSI/include/csi_common.h` | `ATTRIBUTE_ISR` 增加 `__VECTOR_ISR` |
| ISR 代码 | `board/gc9005_interrupt.c` | 1 个函数 |
| ISR 代码 | `drivers/drv_adc.c` | 2 个函数 |
| ISR 代码 | `drivers/drv_audio.c` | 1 个函数 |
| ISR 代码 | `drivers/drv_can.c` | 2 个函数 |
| ISR 代码 | `drivers/drv_canfd.c` | 2 个函数 |
| ISR 代码 | `drivers/drv_dma.c` | 1 个函数 |
| ISR 代码 | `drivers/drv_eth.c` | 1 个函数 |
| ISR 代码 | `drivers/drv_hwtimer.c` | 8 个函数 |
| ISR 代码 | `drivers/drv_i2c.c` | 4 个函数 |
| ISR 代码 | `drivers/drv_pin.c` | 4 个函数 |
| ISR 代码 | `drivers/drv_pwm.c` | 8 个函数 |
| ISR 代码 | `drivers/drv_rtc.c` | 1 个函数 |
| ISR 代码 | `drivers/drv_sdio.c` | 1 个函数 |
| ISR 代码 | `drivers/drv_spi.c` | 5 个函数 |
| ISR 代码 | `drivers/drv_uart.c` | 8 个函数 |
| ISR 代码 | `drivers/drv_watchdog.c` | 1 个函数 |
| ISR 代码 | `applications/CustomerApp/app_can.c` | 1 个函数 |
| ISR 代码 | `applications/Watchdog/wdg.c` | 2 个函数 |
| ISR 代码 | `libraries/CSI/csi_gpio.c` | 2 个函数 |
| ISR 代码 | `libraries/CSI/csi_gpio_pin.c` | 2 个函数 |
| ISR 代码 | `libraries/CSI/csi_qspi.c` | 2 个函数 |
| ISR 代码 | `libraries/CSI/csi_spi.c` | 3 个函数 |
| ISR 代码 | `libraries/Sample/sample_*.c` | 6 个函数 |
| ISR 代码 | `rt-thread/libcpu/risc-v/nuclei/cpuport.c` | 1 个函数 |

### Assembly 中断处理

以下 assembly 文件的中断入口已有显式对齐，无需修改：

| 文件 | 符号 | 对齐 |
|------|------|------|
| `interrupt_gcc.S` | `irq_entry` | `.align 2` (4字节) |
| `interrupt_gcc.S` | `exc_entry` | `.align 6` (64字节, MTVEC 要求) |
| `context_gcc.S` | `eclic_msip_handler` | `.align 2` (4字节) |

## 验证方法

```bash
# 清理并重新编译
scons -c
scons

# 检查 map 文件中 ISR 函数地址（应全部 4字节对齐）
grep "\.text\.irq" Debug/GC9005LIB.map

# 或用 objdump 检查特定函数
riscv-nuclei-elf-objdump -t rtthread.elf | grep IRQHandler
```

预期结果：所有 ISR 函数地址末位为 `0`、`4`、`8`、`c`。

## 新增 ISR 函数规范

未来新增中断处理函数时，遵循以下模板：

```c
#include <board.h>  // 已包含 nmsis_gcc.h → __VECTOR_ISR 可见

// 中断入口函数（直接出现在向量表中）
__VECTOR_ISR static void DRV_NEW_PERIPH_IRQHandler(void)
{
    rt_interrupt_enter();
    // 中断处理逻辑
    rt_interrupt_leave();
}

// HAL 回调函数（由入口函数或 HAL 调用，不直接出现在向量表中）
// 不需要 __VECTOR_ISR
void HAL_NEW_PERIPH_IRQHandler(NEWPERIPH_HandleTypeDef *hperiph)
{
    // 中断状态处理
}
```

## 相关文件索引

- ECLIC 硬件定义: `libraries/NMSIS/Include/core_feature_eclic.h`
- 编译器属性: `libraries/NMSIS/Include/nmsis_gcc.h`
- 向量表启动: `libraries/NMSIS/Device/GC9005/Source/gcc/startup_gc9005.S`
- 中断入口 (assembly): `rt-thread/libcpu/risc-v/nuclei/interrupt_gcc.S`
- 链接脚本: `linkscripts/GC9005/gcc_gc9005_flashxip.lds`
- 构建配置: `rtconfig.py`
