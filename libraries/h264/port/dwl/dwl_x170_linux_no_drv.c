#include "basetype.h"
#include "dwl.h"
#include "dwl_linux.h"
#include <pthread.h>

#ifdef USE_EFENCE
#include "efence.h"
#endif

#define X170_SEM_KEY 0x8070

/*------------------------------------------------------------------------------
    Function name   : DWLInit
    Description     : Initialize a DWL instance

    Return type     : const void * - pointer to a DWL instance

    Argument        : DWLInitParam_t * param - initialization params
------------------------------------------------------------------------------*/
const void *DWLInit(DWLInitParam_t * param)
{
    hX170dwl_t *dec_dwl;
    unsigned long base;
    static u8 flag = 0;

    assert(param != NULL);

    dec_dwl = (hX170dwl_t *) malloc(sizeof(hX170dwl_t));
    if(dec_dwl == NULL)
    {
        DWL_DEBUG("Init: failed to allocate an instance\n");
        return NULL;
    }

    if(0 == flag)
    {
        flag = 1;
    }

    dec_dwl->clientType = param->clientType;

    switch (dec_dwl->clientType)
    {
    case DWL_CLIENT_TYPE_H264_DEC:
    case DWL_CLIENT_TYPE_MPEG4_DEC:
    case DWL_CLIENT_TYPE_JPEG_DEC:
    case DWL_CLIENT_TYPE_PP:
    case DWL_CLIENT_TYPE_VC1_DEC:
    case DWL_CLIENT_TYPE_MPEG2_DEC:
    case DWL_CLIENT_TYPE_VP6_DEC:
    case DWL_CLIENT_TYPE_VP8_DEC:
    case DWL_CLIENT_TYPE_RV_DEC:
    case DWL_CLIENT_TYPE_AVS_DEC:
        break;
    default:
//        DWL_DEBUG("DWL: Unknown client type no. %d\n", dec_dwl->clientType);
        goto err;
    }

    dec_dwl->fd = -1;
    dec_dwl->fd_mem = -1;
    dec_dwl->fd_memalloc = -1;
    dec_dwl->pRegBase = MAP_FAILED;
    dec_dwl->sigio_needed = 0;

    base = HX170DEC_IO_BASE;
    dec_dwl->regSize = ((100+1) * 4);
    dec_dwl->fd = -1;

    /* map the hw registers to user space */
    dec_dwl->pRegBase = (u32 *)base;

    if(dec_dwl->pRegBase == MAP_FAILED)
    {
//        DWL_DEBUG("DWL: Failed to mmap regs\n");
        goto err;
    }

//    DWL_DEBUG("DWL: regs size %d bytes, virt %08x\n", dec_dwl->regSize,
//              (u32) dec_dwl->pRegBase);

    return dec_dwl;

  err:
    DWLRelease(dec_dwl);
    return NULL;
}

/*------------------------------------------------------------------------------
    Function name   : DWLRelease
    Description     : Release a DWl instance

    Return type     : i32 - 0 for success or a negative error code

    Argument        : const void * instance - instance to be released
------------------------------------------------------------------------------*/
i32 DWLRelease(const void *instance)
{
    hX170dwl_t *dec_dwl = (hX170dwl_t *) instance;

    assert(dec_dwl != NULL);

    if(dec_dwl == NULL)
        return DWL_ERROR;

    dec_dwl->pRegBase = MAP_FAILED;

#ifdef INTERNAL_TEST
//    dec_dwl->regDump = NULL;
#endif

    free(dec_dwl);

    return (DWL_OK);
}

/*------------------------------------------------------------------------------
    Function name   : DWLWaitDecHwReady
    Description     : Wait until hardware has stopped running.
                      Used for synchronizing software runs with the hardware.
                      The wait can succeed or timeout.

    Return type     : i32 - one of the values DWL_HW_WAIT_OK
                                              DWL_HW_WAIT_TIMEOUT

    Argument        : const void * instance - DWL instance
                      u32 timeout - timeout period for the wait specified in
                                milliseconds; 0 will perform a poll of the
                                hardware status and -1 means an infinit wait
------------------------------------------------------------------------------*/
i32 DWLWaitDecHwReady(const void *instance, u32 timeout)
{
    return DWLWaitPpHwReady(instance, timeout);
}

/*------------------------------------------------------------------------------
    Function name   : DWLWaitHwReady
    Description     : Wait until hardware has stopped running.
                      Used for synchronizing software runs with the hardware.
                      The wait can succeed or timeout.

    Return type     : i32 - one of the values DWL_HW_WAIT_OK
                                              DWL_HW_WAIT_TIMEOUT

    Argument        : const void * instance - DWL instance
                      u32 timeout - timeout period for the wait specified in
                                milliseconds; 0 will perform a poll of the
                                hardware status and -1 means an infinit wait
------------------------------------------------------------------------------*/
i32 DWLWaitPpHwReady(const void *instance, u32 timeout)
{
    hX170dwl_t *dec_dwl = (hX170dwl_t *) instance;
    volatile u32 irq_stats;

    u32 irqRegOffset;

    assert(dec_dwl != NULL);

    if(dec_dwl->clientType == DWL_CLIENT_TYPE_PP)
        irqRegOffset = HX170PP_REG_START;   /* pp ctrl reg offset */
    else
        irqRegOffset = HX170DEC_REG_START;  /* decoder ctrl reg offset */

    /* wait for decoder */
#ifdef _READ_DEBUG_REGS
    (void) DWLReadReg(dec_dwl, 40 * 4);
    (void) DWLReadReg(dec_dwl, 41 * 4);
#endif
    irq_stats = DWLReadReg(dec_dwl, irqRegOffset);
    irq_stats = (irq_stats >> 12) & 0xFF;

    if(irq_stats != 0)
    {
        return DWL_HW_WAIT_OK;
    }
    else if(timeout)
    {
        struct timespec polling_time;
        struct timespec remaining_time;
        u32 sleep_time = 0;
        int forever = 0;
        int loop = 1;
        i32 ret = DWL_HW_WAIT_TIMEOUT;
        int sleep_interrupted = 0;
        int sleep_error = 0;
        int sleep_ret = 0;
        int polling_interval = 1;   /* 1ms polling interval */

        do
        {
#ifdef _READ_DEBUG_REGS
            (void) DWLReadReg(dec_dwl, 40 * 4);
            (void) DWLReadReg(dec_dwl, 41 * 4);
            (void) DWLReadReg(dec_dwl, 42 * 4);
            (void) DWLReadReg(dec_dwl, 43 * 4);
#endif

            irq_stats = DWLReadReg(dec_dwl, irqRegOffset);
            irq_stats = (irq_stats >> 12) & 0xFF;

            if(irq_stats != 0)
            {
                ret = DWL_HW_WAIT_OK;
                loop = 0;   /* end the polling loop */
            }
            DWL_DEBUG("Loop for HW timeout. Total sleep: %dms\n", sleep_time);
            rt_thread_mdelay(2);
        }
        while(loop);

        return ret;
    }
    else
    {
        return DWL_HW_WAIT_TIMEOUT;
    }
}

/*------------------------------------------------------------------------------
    Function name   : DWLReserveHw
    Description     :
    Return type     : i32
    Argument        : const void *instance
------------------------------------------------------------------------------*/
i32 DWLReserveHw(const void *instance)
{
    i32 ret;
    hX170dwl_t *dec_dwl = (hX170dwl_t *) instance;

    return DWL_OK;
}
