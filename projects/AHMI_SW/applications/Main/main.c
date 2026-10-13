#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"

#ifdef USING_COMMONSRC
extern int Commonsource_main(void);
#endif

int main(void)
{
#ifdef USING_COMMONSRC
    Commonsource_main();
#endif
    rt_thread_delete(rt_thread_self());
    return 0;
}
