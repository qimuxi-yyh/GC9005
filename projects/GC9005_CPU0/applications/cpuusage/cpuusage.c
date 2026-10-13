/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-05-10     huyt       the first version
 */
#include <rthw.h>

#define DBG_TAG "CPU"
#define DBG_LVL DBG_LOG
#include <rtdbg.h>

#ifdef CONFIG_USER_CPUUSAGE_ENABLE

#define CPU_USAGE_CALC_TICK    1000  // 计算周期
#define CPU_USAGE_LOOP        10

static rt_uint8_t  cpu_usage_major = 0, cpu_usage_minor= 0;
static rt_uint32_t total_count = 0;
void cpu_usage_get(rt_uint8_t *major, rt_uint8_t *minor)
{
    RT_ASSERT(major != RT_NULL);
    RT_ASSERT(minor != RT_NULL);

    *major = cpu_usage_major;
    *minor = cpu_usage_minor;
}
static void cpu_usage_idle_hook(void)
{
    rt_tick_t tick;
    rt_uint32_t count;
    volatile rt_uint32_t loop;

    if (total_count == 0) {
        /* get total count */
        rt_enter_critical();
        tick = rt_tick_get();
        while (rt_tick_get() - tick < CPU_USAGE_CALC_TICK) {
            total_count ++;
            loop = 0;
            while (loop < CPU_USAGE_LOOP) loop ++;
        }
        rt_exit_critical();
    }

    count = 0;
    /* get CPU usage */
    tick = rt_tick_get();
    while (rt_tick_get() - tick < CPU_USAGE_CALC_TICK) {
        count ++;
        loop  = 0;
    while (loop < CPU_USAGE_LOOP) loop ++;
    }

    /* calculate major and minor */
    if (count < total_count) {
        count = total_count - count;
        cpu_usage_major = (count * 100) / total_count;
        cpu_usage_minor = ((count * 100) % total_count) * 100 / total_count;
        rt_kprintf("cpu usage: %d.%d%%\n", cpu_usage_major, cpu_usage_minor);
    } else {
        total_count = count;

        /* no CPU usage */
        cpu_usage_major = 0;
        cpu_usage_minor = 0;
    }
}

int cpu_usage(int argc, char *argv[])
{
    if(argc > 1)
    {
        if(rt_strcmp(argv[1], "open") == 0)
        {
            rt_thread_idle_sethook(cpu_usage_idle_hook);
        } else if(rt_strcmp(argv[1], "close") == 0){
            rt_thread_idle_delhook(cpu_usage_idle_hook);
        }
    }
    else if(argc == 1)
    {
        rt_uint8_t major, minor;
        // 获取 CPU 利用率
        cpu_usage_get(&major, &minor);

        LOG_I("cpu usage: %d.%d%%\n", major, minor);
    }
    return 0;
}
MSH_CMD_EXPORT(cpu_usage, cpu usage ctrl);


#ifdef CONFIG_ALLOC_HOOK_TRACE

static volatile char test_name[RT_NAME_MAX] = {"main"};

#if(defined CPUUSAGE_USE_GPIO_SINGLE && CPUUSAGE_USE_GPIO_SINGLE == 1U)
static void cpu_usage_scheduler_hook(struct rt_thread *from, struct rt_thread *to)
{
    uint32_t length = rt_strlen((char *)test_name);

    *((volatile unsigned int *)(CPUUSAGE_THREAD_SWITCH_SINGLE_PIN_ADDR)) = \
            (*((volatile unsigned int *)(CPUUSAGE_THREAD_SWITCH_SINGLE_PIN_ADDR)) & 0x1) ^ 1;
    length = (length > RT_NAME_MAX ? RT_NAME_MAX : length);
    if(rt_memcmp(to->name, (const char *)test_name, length) == 0)
    {
        *((volatile unsigned int *)(CPUUSAGE_DST_THREAD_SWITCH_SINGLE_PIN_ADDR)) = 1;
    }
    else if(rt_memcmp(from->name, (const char *)test_name, length) == 0)
    {
        *((volatile unsigned int *)(CPUUSAGE_DST_THREAD_SWITCH_SINGLE_PIN_ADDR)) = 0;
    }
}
#endif /* USE_GPIO_SINGLE */

int setname(int argc, char *argv[])
{
    uint32_t length = rt_strlen(argv[1]);
    length = (length > RT_NAME_MAX ? RT_NAME_MAX : length);
    rt_memset((char *)test_name, 0, RT_NAME_MAX);
    rt_strncpy((char *)test_name, argv[1], length);
    LOG_I("setname:%s", test_name);
    return 0;
}
MSH_CMD_EXPORT(setname, set name);

struct __mem_debug_node
{
    void *ptr;
    void *func;
    rt_uint32_t line;
    rt_size_t size;
};
#define TEST_MEM_ARR_SIZE   1024
struct __mem_ctrl
{
    struct __mem_debug_node mem_head[TEST_MEM_ARR_SIZE];
    rt_uint16_t index;
    rt_uint16_t index_last_free;
}mem_ctrl;

void mem_alloc_hook_trace(void **ptr, rt_size_t size, char *func, unsigned int line)
{
    if(*ptr != RT_NULL)
    {
        if(mem_ctrl.mem_head[mem_ctrl.index].ptr != NULL)
        {
            rt_uint16_t index = mem_ctrl.index_last_free;
            for (int i = 0; i < TEST_MEM_ARR_SIZE; ++i) {
                if(index >= TEST_MEM_ARR_SIZE)
                    index = 0;
                if(mem_ctrl.mem_head[index].ptr == NULL)
                {
                    mem_ctrl.index = index;
                    mem_ctrl.mem_head[mem_ctrl.index].ptr = *ptr;
                    mem_ctrl.mem_head[mem_ctrl.index].size = size;
                    mem_ctrl.mem_head[mem_ctrl.index].func = func;
                    mem_ctrl.mem_head[mem_ctrl.index].line = line;
                    goto __exit;
                }
                index++;
            }
            LOG_E("list full count: %d", size);
            rt_kprintf("malloc list:");
            for (int i = 0; i < TEST_MEM_ARR_SIZE; ++i)
            {
                rt_kprintf("list[%d] p:%p size:%d func:%p line:%d.\n", i,
                        mem_ctrl.mem_head[i].ptr,
                        mem_ctrl.mem_head[i].size,
                        mem_ctrl.mem_head[i].func,
                        mem_ctrl.mem_head[i].line);
            }
        } else {
            mem_ctrl.mem_head[mem_ctrl.index].ptr = *ptr;
            mem_ctrl.mem_head[mem_ctrl.index].size = size;
            mem_ctrl.mem_head[mem_ctrl.index].func = func;
            mem_ctrl.mem_head[mem_ctrl.index].line = line;
        }
        __exit:
        mem_ctrl.index++;
        if(mem_ctrl.index >= TEST_MEM_ARR_SIZE)
            mem_ctrl.index = 0;

//        rt_kprintf("mp:%p s:%d.\n", *ptr, size);
    } else {
        LOG_E("malloc ptr:%p size:%d, failed.", *ptr, size);
        rt_kprintf("malloc list:");
        for (int i = 0; i < TEST_MEM_ARR_SIZE; ++i)
        {
            rt_kprintf("list[%d] p:%p size:%d func:%p line:%d.\n", i,
                    mem_ctrl.mem_head[i].ptr,
                    mem_ctrl.mem_head[i].size,
                    mem_ctrl.mem_head[i].func,
                    mem_ctrl.mem_head[i].line);
        }
    }
}
void mem_alloc_hook(void **ptr, rt_size_t size)
{
    mem_alloc_hook_trace(ptr, size, 0, 0);
}

void mem_free_hook(void **ptr)
{
    for (int i = 0; i < TEST_MEM_ARR_SIZE; ++i)
    {
        if(mem_ctrl.mem_head[i].ptr == *ptr)
        {
            mem_ctrl.mem_head[i].ptr = RT_NULL;
            mem_ctrl.mem_head[i].size = 0;
            mem_ctrl.mem_head[i].func = RT_NULL;
            mem_ctrl.mem_head[i].line = 0;
            mem_ctrl.index_last_free = i;
            break;
        }
    }
}

int mem_debug(int argc, char *argv[])
{
    if(argc > 1 && *(argv[1]) == '0')
    {
        rt_malloc_sethook(RT_NULL);
        rt_free_sethook(RT_NULL);
    } else {
        rt_malloc_sethook(mem_alloc_hook);
        rt_free_sethook(mem_free_hook);
    }
}
MSH_CMD_EXPORT(mem_debug, mem alloc debug);

static int mem_debug_init(void)
{
    rt_memset(&mem_ctrl, 0, sizeof(struct __mem_ctrl));
}
INIT_APP_EXPORT(mem_debug_init);

#endif /* CONFIG_ALLOC_HOOK_TRACE */

#endif /* CONFIG_USER_CPUUSAGE_ENABLE */
