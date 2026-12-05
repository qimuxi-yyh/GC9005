#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"

#include <rtthread.h>

#ifdef USING_COMMONSRC
extern int Commonsource_main(void);
#endif

int main(void)
{

    rt_kprintf("[TPDBG-1024] enter CPU1 main\r\n");
    rt_kputs("[TPDBG-UART] UART0 TX=PA0 RX=PA1 115200 8N1\r\n");
    /* Compare fixed-text output with formatting before hardware initialization. */
    rt_kputs("[TPDBG-FMT] begin\r\n");
    rt_kprintf("[TPDBG-FMT] int=%u str=%s ptr=%p\r\n",
               123u, "OK", (void *)rt_console_get_device());
    rt_kputs("[TPDBG-FMT] end\r\n");
#ifdef USING_COMMONSRC
    Commonsource_main();
#endif
    rt_thread_delete(rt_thread_self());
    return 0;
}
