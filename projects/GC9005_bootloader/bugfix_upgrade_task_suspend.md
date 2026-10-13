# UpgradeMainTask 冷启动无法调度问题 — 完整分析过程

## 1. 现象

- **冷启动（长时间断电后首次上电）**：`UpgradeMainTask` 创建后始终处于 `suspend` 状态，永远不被调度执行，CPU 整体使用率仅 1%
- **热启动（连续断电上电）**：任务正常执行，CPU 使用率 10%
- 串口可见 `"start upgrade"`（`UPG_Main_vInit` 被调用），但看不到 `" upgrade task"`（任务入口第一行）
- `list_thread` 输出对比：

```
# 不运行（冷启动）
UpgradeMainTask    7  suspend 0x0000007c 0x00002000    01%   OK      0x204bc940      0

# 正常运行（热启动）
UpgradeMainTask    7  suspend 0x000000dc 0x00002000    05%   EINTRPT 0x204bc940      1
```

- 状态 `suspend` 且 `error = OK`，堆栈仅用 0x7C（124 字节 = 仅初始上下文帧），说明任务从未执行过一行代码

## 2. 排除的方向

### 2.1 调度器是否已启动？

开局检查 `startup_gc9005_bootloader.S:493`：
```asm
#ifdef SYSTEM_RTTHREAD
    call entry          // → rtthread_startup() → 启动调度器
#else
    call main           // 直接调用 main，调度器未启动
#endif
```

`SYSTEM_RTTHREAD` 在 `gc90xx_cpu_core.h:44` 定义，且 startup.S 第 28 行 `#include "gc90xx_cpu_core.h"` 引用了它。调度器在 `main()` 执行前已启动。**排除。**

### 2.2 内存分配失败？

`configMINIMAL_STACK_SIZE * 8 = 256 * 8 * 4 = 8192 字节`，总堆 `16KB`。如果分配失败，`xTaskCreate` 返回 `pdFALSE`，但 `UPG_Main_vInit` 的 if 检查没有日志。**可能但不是主因**（加日志后确认 xTaskCreate 返回 pdPASS）。

### 2.3 任务被高优先级任务抢占？

`CanRxTask`/`UartRxTask` 是 FreeRTOS 优先级 4（RT-Thread 优先级 0），但它们在 `UpgradeMainTask` 运行后才被创建。冷启动时 `list_thread` 看不到这些任务。**排除。**

### 2.4 HardwareInit 干扰？

将 `SoftwareInit()` 移到 `HardwareInit()` 之前调用，问题仍然存在。**排除。**

## 3. 定位关键路径

在 `rt_thread_startup` 中添加日志后，捕获到关键信息：

```
startup fail: rt_thread_resume returned -255, stat=0x4
rt_thread_startup failed: -255
```

- `stat = 0x4` = `RT_THREAD_SUSPEND` — 状态正确
- 返回值 `-255` = `-RT_ERROR`

## 4. 深入 `rt_thread_resume` 失败点

调用链：

```
rt_thread_startup (thread.c:382)
  → rt_sched_thread_startup    // 设置 stat = RT_THREAD_SUSPEND
  → rt_thread_resume           // thread.c:1000
      → rt_sched_lock
      → rt_sched_thread_ready  // scheduler_comm.c:103
          → rt_sched_thread_is_suspended(stat=0x4) → TRUE ✓
          → sched_flag_ttmr_set == 1  ← 问题在这里！
          → rt_sched_thread_timer_stop
              → rt_timer_stop(从未激活的定时器)
              → 返回 -RT_ERROR(-255)
      → 返回 -255，线程永远留在 suspend 队列
```

`rt_sched_thread_ready` 的逻辑（`scheduler_comm.c:103-145`）：

```c
rt_err_t rt_sched_thread_ready(struct rt_thread *thread)
{
    if (!rt_sched_thread_is_suspended(thread))
    {
        error = -RT_EINVAL;   // stat 不是 SUSPEND
    }
    else
    {
        if (RT_SCHED_CTX(thread).sched_flag_ttmr_set)  // 定时器标志位
        {
            error = rt_sched_thread_timer_stop(thread); // → -RT_ERROR
        }
        else
        {
            error = RT_EOK;
        }

        if (!error)
        {
            rt_list_remove(&RT_THREAD_LIST_NODE(thread));
            rt_sched_insert_thread(thread);  // 从未执行到这里
        }
    }
    return error;
}
```

## 5. 根因

### 5.1 `sched_flag_ttmr_set` 是未初始化的位域

`rtsched.h:57`（`RT_USING_SCHED_THREAD_CTX` 路径）：

```c
struct rt_sched_thread_ctx {
    rt_uint8_t  stat;
    rt_uint8_t  sched_flag_locked:1;
    rt_uint8_t  sched_flag_ttmr_set:1;   // 1 位位域
    ...
};
```

### 5.2 `rt_sched_thread_init_ctx` 未清零位域

`scheduler_comm.c:19-31`：

```c
void rt_sched_thread_init_ctx(struct rt_thread *thread, ...)
{
    RT_SCHED_CTX(thread).stat = RT_THREAD_INIT;  // 只初始化了 stat！
    // sched_flag_ttmr_set 未初始化！
    rt_sched_thread_init_priv(thread, tick, priority);
}
```

### 5.3 FreeRTOS_Wrapper 的 TCB 分配未清零

`tasks.c:141`：

```c
pxNewTCB = (TCB_t *) RT_KERNEL_MALLOC(sizeof(TCB_t));  // 裸 malloc，不保证清零
```

而 RT-Thread 内核自身的 `rt_thread_create` 使用 `rt_object_allocate`：

```c
// object.c:460-468
object = (struct rt_object *)RT_KERNEL_MALLOC(information->object_size);
rt_memset(object, 0x0, information->object_size);  // 清零！
```

### 5.4 冷/热启动差异

- **冷启动**：RAM 上电后随机值，`sched_flag_ttmr_set` 随机为 1 → 触发 bug
- **热启动**：RAM 电荷未完全泄放，残留上次正常运行的零值 → 碰巧正常

## 6. 修复方案

### 最终方案（推荐）：修复 FreeRTOS_Wrapper

`libraries/FreeRTOS_Wrapper-latest/FreeRTOS/tasks.c:144`：

```c
pxNewTCB = ( TCB_t * ) RT_KERNEL_MALLOC( sizeof( TCB_t ) );
if ( pxNewTCB != NULL )
{
    rt_memset(pxNewTCB, 0x0, sizeof(TCB_t));  // 新增：清零 TCB
    stack_start = RT_KERNEL_MALLOC( usStackDepth * sizeof( StackType_t ) );
    ...
```

- 不修改 RT-Thread 内核
- 与内核自身 `rt_object_allocate` 的做法一致
- 一举清零所有位域（`sched_flag_locked`、`sched_flag_ttmr_set` 等），防止未来类似问题

### 备选方案（未采用）：修复 RT-Thread 内核

在 `rt_sched_thread_init_ctx` 中显式清零位域：

```c
RT_SCHED_CTX(thread).sched_flag_locked   = 0;
RT_SCHED_CTX(thread).sched_flag_ttmr_set = 0;
```

不采用原因：修改内核会增加与上游的差异，且内核 `rt_thread_create` 路径已经通过 `rt_object_allocate` 清零了内存，内核自身没有问题。

## 7. 涉及文件

| 文件 | 角色 |
|------|------|
| `libraries/FreeRTOS_Wrapper-latest/FreeRTOS/tasks.c` | **修复位置** — `xTaskCreate` 加 `rt_memset` |
| `rt-thread/src/scheduler_comm.c` | `rt_sched_thread_init_ctx` 位域未初始化（内核设计假设调用方已清零） |
| `rt-thread/include/rtsched.h` | `sched_flag_ttmr_set` 位域定义 |
| `rt-thread/src/object.c` | `rt_object_allocate` 参考实现（有 `rt_memset`） |
| `Source/Upgrade/core/upgrade_c1.c` | `UpgradeMain_Task` 定义、`UPG_Main_vInit` 任务创建 |
| `Source/main/main.c` | 启动流程 `HardwareInit` → `SoftwareInit` → `vTaskStartScheduler` |
| `libraries/NMSIS/Device/GC9005/Source/gcc/startup_gc9005_bootloader.S` | 启动汇编，`SYSTEM_RTTHREAD` 路径确认 |
