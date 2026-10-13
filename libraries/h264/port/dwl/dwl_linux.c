#include "basetype.h"
#include "dwl.h"
#include "dwl_linux.h"

#define DWL_MPEG2_E         31  /* 1 bit */
#define DWL_VC1_E           29  /* 2 bits */
#define DWL_JPEG_E          28  /* 1 bit */
#define DWL_MPEG4_E         26  /* 2 bits */
#define DWL_H264_E          24  /* 2 bits */
#define DWL_VP6_E           23  /* 1 bit */
#define DWL_PJPEG_E         22  /* 1 bit */
#define DWL_REF_BUFF_E      20  /* 1 bit */

#define DWL_JPEG_EXT_E          31  /* 1 bit */
#define DWL_REF_BUFF_ILACE_E    30  /* 1 bit */
#define DWL_MPEG4_CUSTOM_E      29  /* 1 bit */
#define DWL_REF_BUFF_DOUBLE_E   28  /* 1 bit */
#define DWL_RV_E                26  /* 2 bits */
#define DWL_VP7_E               24  /* 1 bit */
#define DWL_VP8_E               23  /* 1 bit */
#define DWL_AVS_E               22  /* 1 bit */
#define DWL_MVC_E               20  /* 2 bits */
#define DWL_WEBP_E              19  /* 1 bit */
#define DWL_DEC_TILED_L         17  /* 2 bits */
#define DWL_DEC_PIC_W_EXT       14  /* 2 bits */
#define DWL_EC_E                12  /* 2 bits */

#define DWL_CFG_E               24  /* 4 bits */
#define DWL_PP_E                16  /* 1 bit */
#define DWL_PP_IN_TILED_L       14  /* 2 bits */

#define DWL_SORENSONSPARK_E     11  /* 1 bit */

#define DWL_H264_FUSE_E             31 /* 1 bit */
#define DWL_MPEG4_FUSE_E            30 /* 1 bit */
#define DWL_MPEG2_FUSE_E            29 /* 1 bit */
#define DWL_SORENSONSPARK_FUSE_E    28 /* 1 bit */
#define DWL_JPEG_FUSE_E             27 /* 1 bit */
#define DWL_VP6_FUSE_E              26 /* 1 bit */
#define DWL_VC1_FUSE_E              25 /* 1 bit */
#define DWL_PJPEG_FUSE_E            24 /* 1 bit */
#define DWL_CUSTOM_MPEG4_FUSE_E     23 /* 1 bit */
#define DWL_RV_FUSE_E               22 /* 1 bit */
#define DWL_VP7_FUSE_E              21 /* 1 bit */
#define DWL_VP8_FUSE_E              20 /* 1 bit */
#define DWL_AVS_FUSE_E              19 /* 1 bit */
#define DWL_MVC_FUSE_E              18 /* 1 bit */

#define DWL_DEC_MAX_1920_FUSE_E     15 /* 1 bit */
#define DWL_DEC_MAX_1280_FUSE_E     14 /* 1 bit */
#define DWL_DEC_MAX_720_FUSE_E      13 /* 1 bit */
#define DWL_DEC_MAX_352_FUSE_E      12 /* 1 bit */
#define DWL_REF_BUFF_FUSE_E          7 /* 1 bit */


#define DWL_PP_FUSE_E               31  /* 1 bit */
#define DWL_PP_DEINTERLACE_FUSE_E   30  /* 1 bit */
#define DWL_PP_ALPHA_BLEND_FUSE_E   29  /* 1 bit */
#define DWL_PP_MAX_4096_FUSE_E      16  /* 1 bit */
#define DWL_PP_MAX_1920_FUSE_E      15  /* 1 bit */
#define DWL_PP_MAX_1280_FUSE_E      14  /* 1 bit */
#define DWL_PP_MAX_720_FUSE_E       13  /* 1 bit */
#define DWL_PP_MAX_352_FUSE_E       12  /* 1 bit */

#ifdef _DWL_FAKE_HW_TIMEOUT
static void DWLFakeTimeout(u32 * status);
#endif


u32 DWLReadAsicID()
{
    u32 *io = MAP_FAILED;

    DWL_DEBUG("DWLReadAsicID\n");
    io = (u32 *)HX170DEC_IO_BASE;

    return io[0];
}

void DWLReadAsicConfig(DWLHwConfig_t * pHwCfg)
{
    const u32 *io = MAP_FAILED;
    u32 configReg;
    u32 asicID;

    DWL_DEBUG("DWLReadAsicConfig\n");

    memset(pHwCfg, 0, sizeof(*pHwCfg));
    io = (u32 *)HX170DEC_IO_BASE;
    configReg = io[HX170DEC_SYNTH_CFG];

    //GC9005 support high, but high use more ram space, so add macro to control ram malloc
#if defined(H264_SUPPORT_HIGH)
    pHwCfg->h264Support = 0x03; //(configReg >> DWL_H264_E) & 0x3U;
#elif defined(H264_SUPPORT_MAIN)
    pHwCfg->h264Support = 0x02;
#elif defined(H264_SUPPORT_BASELINE)
    pHwCfg->h264Support = 0x01;
#else
    #error please define H264 support profile
#endif
    /* check jpeg */
    pHwCfg->jpegSupport = (configReg >> DWL_JPEG_E) & 0x01U;
    if(pHwCfg->jpegSupport && ((configReg >> DWL_PJPEG_E) & 0x01U))
        pHwCfg->jpegSupport = JPEG_PROGRESSIVE;
    pHwCfg->mpeg4Support = (configReg >> DWL_MPEG4_E) & 0x3U;
    pHwCfg->vc1Support = (configReg >> DWL_VC1_E) & 0x3U;
    pHwCfg->mpeg2Support = (configReg >> DWL_MPEG2_E) & 0x01U;
    pHwCfg->sorensonSparkSupport = (configReg >> DWL_SORENSONSPARK_E) & 0x01U;
    pHwCfg->refBufSupport = (configReg >> DWL_REF_BUFF_E) & 0x01U;  //is 0
    pHwCfg->vp6Support = (configReg >> DWL_VP6_E) & 0x01U;
#ifdef DEC_X170_APF_DISABLE
    if(DEC_X170_APF_DISABLE)
    {
        pHwCfg->tiledModeSupport = 0;
    }
#endif /* DEC_X170_APF_DISABLE */

    pHwCfg->maxDecPicWidth = configReg & 0x07FFU;

    /* 2nd Config register */
    configReg = io[HX170DEC_SYNTH_CFG_2];

    pHwCfg->customMpeg4Support = (configReg >> DWL_MPEG4_CUSTOM_E) & 0x01U;
    pHwCfg->vp7Support = (configReg >> DWL_VP7_E) & 0x01U;
    pHwCfg->vp8Support = (configReg >> DWL_VP8_E) & 0x01U;
    pHwCfg->avsSupport = (configReg >> DWL_AVS_E) & 0x01U;

    /* JPEG xtensions */
    asicID = DWLReadAsicID();    
    if(((asicID >> 16) >= 0x8190U) ||
       ((asicID >> 16) == 0x6731U) )
        pHwCfg->jpegESupport = (configReg >> DWL_JPEG_EXT_E) & 0x01U;
    else
        pHwCfg->jpegESupport = JPEG_EXT_NOT_SUPPORTED;    
    
    if(((asicID >> 16) >= 0x9170U) ||
       ((asicID >> 16) == 0x6731U) )
        pHwCfg->rvSupport = (configReg >> DWL_RV_E) & 0x03U;
    else
        pHwCfg->rvSupport = RV_NOT_SUPPORTED;

    pHwCfg->mvcSupport = (configReg >> DWL_MVC_E) & 0x03U;

    pHwCfg->webpSupport = (configReg >> DWL_WEBP_E) & 0x01U;
    pHwCfg->tiledModeSupport = (configReg >> DWL_DEC_TILED_L) & 0x03U;
    pHwCfg->maxDecPicWidth += (( configReg >> DWL_DEC_PIC_W_EXT) & 0x03U ) << 11;

    pHwCfg->ecSupport = (configReg >> DWL_EC_E) & 0x03U;

    /* Pp configuration */
    configReg = io[HX170PP_SYNTH_CFG];

    if((configReg >> DWL_PP_E) & 0x01U)
    {
        pHwCfg->ppSupport = 1;
        /* Theoretical max range 0...8191; actual 48...4096 */
        pHwCfg->maxPpOutPicWidth = configReg & 0x1FFFU; 
        /*pHwCfg->ppConfig = (configReg >> DWL_CFG_E) & 0x0FU; */
        pHwCfg->ppConfig = configReg;
    }
    else
    {
        pHwCfg->ppSupport = 0;
        pHwCfg->maxPpOutPicWidth = 0;
        pHwCfg->ppConfig = 0;
    }

    {
        u32 deInterlace;
        u32 alphaBlend;
        u32 deInterlaceFuse;
        u32 alphaBlendFuse;
        DWLHwFuseStatus_t hwFuseSts;

        /* check fuse status */
        DWLReadAsicFuseStatus(&hwFuseSts);

        /* Maximum decoding width supported by the HW */
        if(pHwCfg->maxDecPicWidth > hwFuseSts.maxDecPicWidthFuse)
            pHwCfg->maxDecPicWidth = hwFuseSts.maxDecPicWidthFuse;
        /* Maximum output width of Post-Processor */
        if(pHwCfg->maxPpOutPicWidth > hwFuseSts.maxPpOutPicWidthFuse)
            pHwCfg->maxPpOutPicWidth = hwFuseSts.maxPpOutPicWidthFuse;
        /* h264 */
        if(!hwFuseSts.h264SupportFuse)
            pHwCfg->h264Support = H264_NOT_SUPPORTED;
        /* mpeg-4 */
        if(!hwFuseSts.mpeg4SupportFuse)
            pHwCfg->mpeg4Support = MPEG4_NOT_SUPPORTED;
        /* custom mpeg-4 */
        if(!hwFuseSts.customMpeg4SupportFuse)
            pHwCfg->customMpeg4Support = MPEG4_CUSTOM_NOT_SUPPORTED;
        /* jpeg (baseline && progressive) */
        if(!hwFuseSts.jpegSupportFuse)
            pHwCfg->jpegSupport = JPEG_NOT_SUPPORTED;
        if((pHwCfg->jpegSupport == JPEG_PROGRESSIVE) &&
           !hwFuseSts.jpegProgSupportFuse)
            pHwCfg->jpegSupport = JPEG_BASELINE;
        /* mpeg-2 */
        if(!hwFuseSts.mpeg2SupportFuse)
            pHwCfg->mpeg2Support = MPEG2_NOT_SUPPORTED;
        /* vc-1 */
        if(!hwFuseSts.vc1SupportFuse)
            pHwCfg->vc1Support = VC1_NOT_SUPPORTED;
        /* vp6 */
        if(!hwFuseSts.vp6SupportFuse)
            pHwCfg->vp6Support = VP6_NOT_SUPPORTED;
        /* vp7 */
        if(!hwFuseSts.vp7SupportFuse)
            pHwCfg->vp7Support = VP7_NOT_SUPPORTED;
        /* vp6 */
        if(!hwFuseSts.vp8SupportFuse)
            pHwCfg->vp8Support = VP8_NOT_SUPPORTED;
        /* pp */
        if(!hwFuseSts.ppSupportFuse)
            pHwCfg->ppSupport = PP_NOT_SUPPORTED;
        /* check the pp config vs fuse status */
        if((pHwCfg->ppConfig & 0xFC000000) &&
           ((hwFuseSts.ppConfigFuse & 0xF0000000) >> 5))
        {
            /* config */
            deInterlace = ((pHwCfg->ppConfig & PP_DEINTERLACING) >> 25);
            alphaBlend = ((pHwCfg->ppConfig & PP_ALPHA_BLENDING) >> 24);
            /* fuse */
            deInterlaceFuse =
                (((hwFuseSts.ppConfigFuse >> 5) & PP_DEINTERLACING) >> 25);
            alphaBlendFuse =
                (((hwFuseSts.ppConfigFuse >> 5) & PP_ALPHA_BLENDING) >> 24);

            /* check if */
            if(deInterlace && !deInterlaceFuse)
                pHwCfg->ppConfig &= 0xFD000000;
            if(alphaBlend && !alphaBlendFuse)
                pHwCfg->ppConfig &= 0xFE000000;
        }
        /* sorenson */
        if(!hwFuseSts.sorensonSparkSupportFuse)
            pHwCfg->sorensonSparkSupport = SORENSON_SPARK_NOT_SUPPORTED;

        /* rv */
        if(!hwFuseSts.rvSupportFuse)
            pHwCfg->rvSupport = RV_NOT_SUPPORTED;
        /* avs */
        if(!hwFuseSts.avsSupportFuse)
            pHwCfg->avsSupport = AVS_NOT_SUPPORTED;
        /* mvc */
        if(!hwFuseSts.mvcSupportFuse)
            pHwCfg->mvcSupport = MVC_NOT_SUPPORTED;
    }
}

void DWLReadAsicFuseStatus(DWLHwFuseStatus_t * pHwFuseSts)
{
    const u32 *io = MAP_FAILED;
    u32 configReg;
    u32 fuseReg;
    u32 fuseRegPp;

    DWL_DEBUG("DWLReadAsicFuseStatus\n");

    memset(pHwFuseSts, 0, sizeof(*pHwFuseSts));
    io = (u32 *)HX170DEC_IO_BASE;

    /* Decoder fuse configuration */
    fuseReg = io[HX170DEC_FUSE_CFG];

    pHwFuseSts->h264SupportFuse = (fuseReg >> DWL_H264_FUSE_E) & 0x01U;
    pHwFuseSts->mpeg4SupportFuse = (fuseReg >> DWL_MPEG4_FUSE_E) & 0x01U;
    pHwFuseSts->mpeg2SupportFuse = (fuseReg >> DWL_MPEG2_FUSE_E) & 0x01U;
    pHwFuseSts->sorensonSparkSupportFuse =
        (fuseReg >> DWL_SORENSONSPARK_FUSE_E) & 0x01U;
    pHwFuseSts->jpegSupportFuse = (fuseReg >> DWL_JPEG_FUSE_E) & 0x01U;
    pHwFuseSts->vp6SupportFuse = (fuseReg >> DWL_VP6_FUSE_E) & 0x01U;
    pHwFuseSts->vc1SupportFuse = (fuseReg >> DWL_VC1_FUSE_E) & 0x01U;
    pHwFuseSts->jpegProgSupportFuse = (fuseReg >> DWL_PJPEG_FUSE_E) & 0x01U;
    pHwFuseSts->rvSupportFuse = (fuseReg >> DWL_RV_FUSE_E) & 0x01U;
    pHwFuseSts->avsSupportFuse = (fuseReg >> DWL_AVS_FUSE_E) & 0x01U;
    pHwFuseSts->vp7SupportFuse = (fuseReg >> DWL_VP7_FUSE_E) & 0x01U;
    pHwFuseSts->vp8SupportFuse = (fuseReg >> DWL_VP8_FUSE_E) & 0x01U;
    pHwFuseSts->customMpeg4SupportFuse = (fuseReg >> DWL_CUSTOM_MPEG4_FUSE_E) & 0x01U;
    pHwFuseSts->mvcSupportFuse = (fuseReg >> DWL_MVC_FUSE_E) & 0x01U;

    /* check max. decoder output width */
    if(fuseReg & 0x10000U)
        pHwFuseSts->maxDecPicWidthFuse = 4096;
    if(fuseReg & 0x8000U)
        pHwFuseSts->maxDecPicWidthFuse = 1920;
    else if(fuseReg & 0x4000U)
        pHwFuseSts->maxDecPicWidthFuse = 1280;
    else if(fuseReg & 0x2000U)
        pHwFuseSts->maxDecPicWidthFuse = 720;
    else if(fuseReg & 0x1000U)
        pHwFuseSts->maxDecPicWidthFuse = 352;

    pHwFuseSts->refBufSupportFuse = (fuseReg >> DWL_REF_BUFF_FUSE_E) & 0x01U;  //is 0

    /* Pp configuration */
    configReg = io[HX170PP_SYNTH_CFG];

    if((configReg >> DWL_PP_E) & 0x01U)
    {
        /* Pp fuse configuration */
        fuseRegPp = io[HX170PP_FUSE_CFG];

        if((fuseRegPp >> DWL_PP_FUSE_E) & 0x01U)
        {
            pHwFuseSts->ppSupportFuse = 1;

            /* check max. pp output width */
            if(fuseRegPp & 0x10000U)
                pHwFuseSts->maxPpOutPicWidthFuse = 4096;
            else if(fuseRegPp & 0x8000U)
                pHwFuseSts->maxPpOutPicWidthFuse = 1920;
            else if(fuseRegPp & 0x4000U)
                pHwFuseSts->maxPpOutPicWidthFuse = 1280;
            else if(fuseRegPp & 0x2000U)
                pHwFuseSts->maxPpOutPicWidthFuse = 720;
            else if(fuseRegPp & 0x1000U)
                pHwFuseSts->maxPpOutPicWidthFuse = 352;

            pHwFuseSts->ppConfigFuse = fuseRegPp;
        }
        else
        {
            pHwFuseSts->ppSupportFuse = 0;
            pHwFuseSts->maxPpOutPicWidthFuse = 0;
            pHwFuseSts->ppConfigFuse = 0;
        }
    }
}

i32 DWLMallocRefFrm(const void *instance, u32 size, DWLLinearMem_t * info)
{
#ifdef MEMORY_USAGE_TRACE
    printf("DWLMallocRefFrm\t%8d bytes\n", size);
#endif

    return DWLMallocLinear(instance, size, info);

}

void DWLFreeRefFrm(const void *instance, DWLLinearMem_t * info)
{
    DWLFreeLinear(instance, info);
}

/*------------------------------------------------------------------------------
    Function name   : DWLMallocLinear
    Description     : Allocate a contiguous, linear RAM  memory buffer

    Return type     : i32 - 0 for success or a negative error code

    Argument        : const void * instance - DWL instance
    Argument        : u32 size - size in bytes of the requested memory
    Argument        : void *info - place where the allocated memory buffer
                        parameters are returned
------------------------------------------------------------------------------*/
i32 DWLMallocLinear(const void *instance, u32 size, DWLLinearMem_t * info)
{
    hX170dwl_t *dec_dwl = (hX170dwl_t *) instance;

    assert(dec_dwl != NULL);
    assert(info != NULL);

#ifdef MEMORY_USAGE_TRACE
    printf("DWLMallocLinear\t%8d bytes \n", size);
#endif

    info->size = size;
    info->address = MAP_FAILED;

    info->address = (u32 *)malloc(size);
    if(info->address == NULL)
    {
        DWL_DEBUG("DWLMallocLinear: ERROR! No linear buffer available\n");
        return DWL_ERROR;
    }

#ifdef MEMORY_USAGE_TRACE
    printf("DWLMallocLinear address: 0x%08x\n", (unsigned) info->address);
#endif

    if(info->address == MAP_FAILED)
        return DWL_ERROR;

    return DWL_OK;
}

void DWLFreeLinear(const void *instance, DWLLinearMem_t * info)
{
    hX170dwl_t *dec_dwl = (hX170dwl_t *) instance;

    assert(dec_dwl != NULL);
    assert(info != NULL);

    free(info->address);
}

/*------------------------------------------------------------------------------
    Function name   : DWLWriteReg
    Description     : Write a value to a hardware IO register

    Return type     : void

    Argument        : const void * instance - DWL instance
    Argument        : u32 offset - byte offset of the register to be written
    Argument        : u32 value - value to be written out
------------------------------------------------------------------------------*/
void DWLWriteReg(const void *instance, u32 offset, u32 value)
{
    hX170dwl_t *dec_dwl = (hX170dwl_t *) instance;

    DWL_DEBUG("DWL: Write reg %d at offset 0x%02X --> %08X\n", offset / 4,
              offset, value);

#ifdef INTERNAL_TEST
    u32 swreg = offset / 4;
    u32 tmp_val = ((*(dec_dwl->pRegBase + 3)) >> 27) & 0x01;
    u32 tmp_val2 = (*(dec_dwl->pRegBase + 3)) >> 28;
#if 0
    if(swreg == 5)
    {
        /* check if RLC mode -> swreg12 contains base address */
        if(tmp_val)
        {
            fprintf(dec_dwl->regDump,
                    "-\nW STREAM START BIT: N.A. (RLC MODE ENABLED)\n");
        }
        else
        {
            fprintf(dec_dwl->regDump, "-\nW STREAM START BIT: %u\n",
                    (*(dec_dwl->pRegBase + swreg)) >> 26);
        }
    }
#endif
    if(swreg == 12)
    {
        /* check if RLC mode -> swreg12 contains base address */
        if(tmp_val)
        {
            fprintf(dec_dwl->regDump,
                    "-\nW STREAM START ADDRESS: N.A. (RLC MODE ENABLED)\n");
        }
        else
        {
            fprintf(dec_dwl->regDump, "-\nW STREAM START ADDRESS: %u\n",
                    value);
        }
    }
    else if(swreg == 27)
    {
        /* check if vp8/webp mode */
        if(tmp_val2 != 10)
        {
            fprintf(dec_dwl->regDump,
                    "W CTRL STREAM START ADDRESS: N.A. (VP8 MODE DISABLED)\n");
        }
        else
        {
            fprintf(dec_dwl->regDump, "W CTRL STREAM START ADDRESS: %u\n",
                    value);
        }
    }
#endif

#ifdef _DWL_DEBUG
    printf("write:%d:0x%08x:0x%08x\n", offset / 4, offset, value);
#endif

    assert((dec_dwl->clientType != DWL_CLIENT_TYPE_PP &&
            offset < HX170PP_REG_START) ||
           (dec_dwl->clientType == DWL_CLIENT_TYPE_PP &&
            offset >= HX170PP_REG_START));

    assert(dec_dwl != NULL);
    assert(offset < dec_dwl->regSize);

    offset = offset / 4;

#ifdef _DWL_HW_PERFORMANCE
    if(offset == HX170DEC_REG_START / 4 && value & DWL_HW_ENABLE_BIT)
    {
        DwlDecoderEnable();
    }
    if(offset == HX170PP_REG_START / 4 && value & DWL_HW_ENABLE_BIT)
    {
        DwlPpEnable();
    }
#endif

#ifdef _DWL_FAKE_HW_TIMEOUT
    /* Compensate for hacking the timeout bit in the read */
    if(offset == HX170DEC_REG_START / 4 && value &        DWL_HW_TIMEOUT_BIT)
        *(dec_dwl->pRegBase + offset) = value & ~DWL_HW_TIMEOUT_BIT;
    else
        *(dec_dwl->pRegBase + offset) = value;
#else
    *(dec_dwl->pRegBase + offset) = value;
#endif
}

/*------------------------------------------------------------------------------
    Function name   : DWLReadReg
    Description     : Read the value of a hardware IO register

    Return type     : u32 - the value stored in the register

    Argument        : const void * instance - DWL instance
    Argument        : u32 offset - byte offset of the register to be read
------------------------------------------------------------------------------*/
u32 DWLReadReg(const void *instance, u32 offset)
{
    hX170dwl_t *dec_dwl = (hX170dwl_t *) instance;
    u32 val;

    assert((dec_dwl->clientType != DWL_CLIENT_TYPE_PP &&
            offset < HX170PP_REG_START) ||
           (dec_dwl->clientType == DWL_CLIENT_TYPE_PP &&
            offset >= HX170PP_REG_START) || (offset == 0) ||
           (offset == HX170PP_SYNTH_CFG));

    assert(dec_dwl != NULL);
    assert(offset < dec_dwl->regSize);

    offset = offset / 4;
    val = *(dec_dwl->pRegBase + offset);

    DWL_DEBUG("DWL: Read reg %d at offset 0x%02X --> %08X\n", offset,
              offset * 4, val);
#ifdef INTERNAL_TEST
    {
        if(offset == 1)
        {
            /* write out the interrupt status bit */
            u32 tmp_val = (val >> 12) & 0xFF;

            if(tmp_val & 0x01)
            {
                fprintf(dec_dwl->regDump,
                        "R INTERRUPT STATUS: PICTURE DECODED\n");
            }
            else if(tmp_val & 0x04)
            {
                fprintf(dec_dwl->regDump,
                        "R INTERRUPT STATUS: BUFFER EMPTY\n");
            }
            else if(tmp_val & 0x08)
            {
                fprintf(dec_dwl->regDump,
                        "R INTERRUPT STATUS: ASO DETECTED\n");
            }
            else if(tmp_val & 0x10)
            {
                fprintf(dec_dwl->regDump,
                        "R INTERRUPT STATUS: ERROR DETECTED\n");
            }
            else if(tmp_val & 0x20)
            {
                fprintf(dec_dwl->regDump,
                        "R INTERRUPT STATUS: SLICE DECODED\n");
            }
            else if(tmp_val & 0x40)
            {
                fprintf(dec_dwl->regDump,
                        "R INTERRUPT STATUS: TIMEOUT\n");
            }
            /*else
             * {
             * fprintf(dec_dwl->regDump, "R SWREG%d:                     %08X\n", offset, val);
             * } */
        }
        else if(offset == 12)
        {
            u32 tmp_val = *(dec_dwl->pRegBase + 1);
            /* check if ASO detected */
            if((tmp_val >> 12) & 0xFF & 0x8)
            {
                fprintf(dec_dwl->regDump,
                        "R STREAM END ADDRESS: N.A. (ASO DETECTED)\n");
            }
            /* check if error detected */
            else if((tmp_val >> 12) & 0xFF & 0x10)
            {
                fprintf(dec_dwl->regDump,
                        "R STREAM END ADDRESS: N.A. (ERROR DETECTED)\n");
            }
            /* check if slice detected */
            else if((tmp_val >> 12) & 0xFF & 0x20)
            {
                fprintf(dec_dwl->regDump,
                        "R STREAM END ADDRESS: N.A. (SLICE DECODED)\n");
            }
            /* check if timeout detected */    
            else if ((tmp_val >> 12) & 0xFF & 0x40)
            {
                fprintf(dec_dwl->regDump,
                        "R STREAM END ADDRESS: N.A. (TIMEOUT DETECTED)\n");
            }
            else
            {
                u32 tmp_val2 = ((*(dec_dwl->pRegBase + 3)) >> 27) & 0x01;
                /* check if RLC mode -> swreg12 contains base address */
                if(tmp_val2)
                {
                     fprintf(dec_dwl->regDump,
                             "R STREAM END ADDRESS: N.A. (RLC MODE ENABLED)\n");
                }
                else
                {
                    fprintf(dec_dwl->regDump,
                             "R STREAM END ADDRESS: %u\n", val);
                }
            }
        }
        else if (offset == 27)
        {
            u32 tmp_val = *(dec_dwl->pRegBase + 1);
            /* check if ASO detected */
            if((tmp_val >> 12) & 0xFF & 0x8)
            {
                fprintf(dec_dwl->regDump,
                        "R CTRL STREAM END ADDRESS: N.A. (ASO DETECTED)\n");
            }
            /* check if error detected */
            else if((tmp_val >> 12) & 0xFF & 0x10)
            {
                fprintf(dec_dwl->regDump,
                        "R CTRL STREAM END ADDRESS: N.A. (ERROR DETECTED)\n");
            }
            /* check if slice detected */
            else if((tmp_val >> 12) & 0xFF & 0x20)
            {
                fprintf(dec_dwl->regDump,
                        "R STREAM END ADDRESS: N.A. (SLICE DECODED)\n");
            }
            /* check if timeout detected */    
            else if ((tmp_val >> 12) & 0xFF & 0x40)
            {
                fprintf(dec_dwl->regDump,
                        "R CTRL STREAM END ADDRESS: N.A. (TIMEOUT DETECTED)\n");
            } 
            else
            {
                u32 tmp_val2 = (*(dec_dwl->pRegBase + 3)) >> 28;
                /* check if multistream mode with vp8/webp */
                if(tmp_val2 != 10)
                {
                    fprintf(dec_dwl->regDump,
                            "R CTRL STREAM END ADDRESS: N.A. (VP8 MODE DISABLED)\n");
                }
                else
                {
                    fprintf(dec_dwl->regDump,
                            "R CTRL STREAM END ADDRESS: %u\n", val);
                }
            }
        }
        else if(offset == 52 || offset == 53 || offset == 56)
        {
            u32 tmp_val2 = *(dec_dwl->pRegBase + 51) & 0x80000000;
            /* refbuff enabled */
            if (tmp_val2)
            {
                if(offset == 52)
                {
                    fprintf(dec_dwl->regDump,
                         "R REFERENCE BUFFER HIT SUM: %u\n",(val >> 16) & 0xFFFF);
                    fprintf(dec_dwl->regDump,
                            "R REFERENCE BUFFER INTRA SUM: %u\n", val & 0xFFFF);
                }
                else if(offset == 53)
                {
                    fprintf(dec_dwl->regDump,
                            "R REFERENCE BUFFER Y_MV SUM: %u\n", val & 0x3FFFFF);
                }
                else if(offset == 56)
                {
                    u32 tmp_val = *(dec_dwl->pRegBase + 1);
                    fprintf(dec_dwl->regDump,
                            "R REFERENCE BUFFER TOP SUM: %u\n", (val >> 16) & 0xFFFF);
                    fprintf(dec_dwl->regDump,
                            "R REFERENCE BUFFER BOTTOM SUM: %u\n", val & 0xFFFF);
                    #if 0
                    /* repeat the start address for JPEG slice mode */
                    if((tmp_val >> 12) & 0xFF & 0x20)
                    {
                       u32 tmp_val3 = (*(dec_dwl->pRegBase + 12)) >> 2;
                       fprintf(dec_dwl->regDump,
                               "-\nW STREAM START ADDRESS: %u\n", tmp_val3);
                    }
                    #endif
                }
            }
            /* refbuff disabled */
            else
            {
                if(offset == 52)
                {
                    fprintf(dec_dwl->regDump,
                            "R REFERENCE BUFFER HIT SUM: N.A.\n");
                    fprintf(dec_dwl->regDump,
                           "R REFERENCE BUFFER INTRA SUM: N.A.\n");
                }
                else if(offset == 53)
                {
                    fprintf(dec_dwl->regDump,
                            "R REFERENCE BUFFER Y_MV SUM: N.A.\n");
                }
                else if(offset == 56)
                {
                    u32 tmp_val = *(dec_dwl->pRegBase + 1);
                    fprintf(dec_dwl->regDump,
                            "R REFERENCE BUFFER TOP SUM: N.A.\n");
                    fprintf(dec_dwl->regDump,
                            "R REFERENCE BUFFER BOTTOM SUM: N.A.\n");
                    #if 0
                    /* repeat the start address for JPEG slice mode */
                    if((tmp_val >> 12) & 0xFF & 0x20)
                    {
                        u32 tmp_val3 = (*(dec_dwl->pRegBase + 12)) >> 2;
                        fprintf(dec_dwl->regDump,
                                "-\nW STREAM START ADDRESS: %u\n", tmp_val3);
                    }
                    #endif
                }
            }
        }
        else if(offset == 60)
        {
            u32 tmp_val = (val >> 12) & 0x01;
            if(tmp_val)
            {
                fprintf(dec_dwl->regDump,
                        "R PP INTERRUPT STATUS: PICTURE PROCESSED\n");
            }
        }
//        fflush(dec_dwl->regDump);
    }
#endif

#ifdef _DWL_FAKE_HW_TIMEOUT
    if(offset == HX170DEC_REG_START / 4)
    {
        DWLFakeTimeout(&val);
    }
#endif
    return val;
}

/*------------------------------------------------------------------------------
    Function name   : DWLEnableHW
    Description     : Enable hw by writing to register
    Return type     : void
    Argument        : const void * instance - DWL instance
    Argument        : u32 offset - byte offset of the register to be written
    Argument        : u32 value - value to be written out
------------------------------------------------------------------------------*/
void DWLEnableHW(const void *instance, u32 offset, u32 value)
{
    hX170dwl_t *dec_dwl = (hX170dwl_t *) instance;

    DWLWriteReg(dec_dwl, offset, value);
    DWL_DEBUG("DWLEnableHW (by previous DWLWriteReg)\n");
}

/*------------------------------------------------------------------------------
    Function name   : DWLDisableHW
    Description     : Disable hw by writing to register
    Return type     : void
    Argument        : const void * instance - DWL instance
    Argument        : u32 offset - byte offset of the register to be written
    Argument        : u32 value - value to be written out
------------------------------------------------------------------------------*/
void DWLDisableHW(const void *instance, u32 offset, u32 value)
{
    hX170dwl_t *dec_dwl = (hX170dwl_t *) instance;

    DWLWriteReg(dec_dwl, offset, value);
    DWL_DEBUG("DWLDisableHW (by previous DWLWriteReg)\n");
}

/*------------------------------------------------------------------------------
    Function name   : DWLWaitHwReady
    Description     : Wait until hardware has stopped running.
                      Used for synchronizing software runs with the hardware.
                      The wait could succed, timeout, or fail with an error.

    Return type     : i32 - one of the values DWL_HW_WAIT_OK
                                              DWL_HW_WAIT_TIMEOUT
                                              DWL_HW_WAIT_ERROR

    Argument        : const void * instance - DWL instance
------------------------------------------------------------------------------*/
i32 DWLWaitHwReady(const void *instance, u32 timeout)
{
    const hX170dwl_t *dec_dwl = (hX170dwl_t *) instance;

    i32 ret;

    assert(dec_dwl);

    switch (dec_dwl->clientType)
    {
        case DWL_CLIENT_TYPE_H264_DEC:
        case DWL_CLIENT_TYPE_MPEG4_DEC:
        case DWL_CLIENT_TYPE_JPEG_DEC:
        case DWL_CLIENT_TYPE_VC1_DEC:
        case DWL_CLIENT_TYPE_MPEG2_DEC:
        case DWL_CLIENT_TYPE_RV_DEC:
        case DWL_CLIENT_TYPE_VP6_DEC:
        case DWL_CLIENT_TYPE_VP8_DEC:
        case DWL_CLIENT_TYPE_AVS_DEC:
        {
            ret = DWLWaitDecHwReady(dec_dwl, timeout);
            break;
        }
        case DWL_CLIENT_TYPE_PP:
        {
            ret = DWLWaitPpHwReady(dec_dwl, timeout);
            break;
        }
        default:
        {
            assert(0);  /* should not happen */
            ret = DWL_HW_WAIT_ERROR;
        }
    }

    return ret;
}

/*------------------------------------------------------------------------------
    Function name   : DWLmalloc
    Description     : Allocate a memory block. Same functionality as
                      the ANSI C malloc()

    Return type     : void pointer to the allocated space, or NULL if there
                      is insufficient memory available

    Argument        : u32 n - Bytes to allocate
------------------------------------------------------------------------------*/
void *DWLmalloc(u32 n)
{
#ifdef MEMORY_USAGE_TRACE
//    printf("DWLmalloc\t%8d bytes\n", n);
#endif
    return malloc( (size_t)n );
}

/*------------------------------------------------------------------------------
    Function name   : DWLfree
    Description     : Deallocates or frees a memory block. Same functionality as
                      the ANSI C free()

    Return type     : void

    Argument        : void *p - Previously allocated memory block to be freed
------------------------------------------------------------------------------*/
void DWLfree(void *p)
{
    if(p != NULL)
    {
        free(p);
    }
}

/*------------------------------------------------------------------------------
    Function name   : DWLcalloc
    Description     : Allocates an array in memory with elements initialized
                      to 0. Same functionality as the ANSI C calloc()

    Return type     : void pointer to the allocated space, or NULL if there
                      is insufficient memory available

    Argument        : u32 n - Number of elements
    Argument        : u32 s - Length in bytes of each element.
------------------------------------------------------------------------------*/
void *DWLcalloc(u32 n, u32 s)
{
#ifdef MEMORY_USAGE_TRACE
//    printf("DWLcalloc\t%8d bytes\n", n * s);
#endif
    return calloc( (size_t)n, (size_t)s );
}

/*------------------------------------------------------------------------------
    Function name   : DWLmemcpy
    Description     : Copies characters between buffers. Same functionality as
                      the ANSI C memcpy()

    Return type     : The value of destination d

    Argument        : void *d - Destination buffer
    Argument        : const void *s - Buffer to copy from
    Argument        : u32 n - Number of bytes to copy
------------------------------------------------------------------------------*/
void *DWLmemcpy(void *d, const void *s, u32 n)
{
    return memcpy( d, s, (size_t)n );
}

/*------------------------------------------------------------------------------
    Function name   : DWLmemset
    Description     : Sets buffers to a specified character. Same functionality
                      as the ANSI C memset()

    Return type     : The value of destination d

    Argument        : void *d - Pointer to destination
    Argument        : i32 c - Character to set
    Argument        : u32 n - Number of characters
------------------------------------------------------------------------------*/
void *DWLmemset(void *d, i32 c, u32 n)
{
    return memset( d, (int)c, (size_t)n );
}

/*------------------------------------------------------------------------------
    Function name   : DWLReleaseHw
    Description     :
    Return type     : void
    Argument        : const void *instance
------------------------------------------------------------------------------*/
void DWLReleaseHw(const void *instance)
{
    i32 ret;
    hX170dwl_t *dec_dwl = (hX170dwl_t *)instance;

    /* dec_dwl->clientType -- identifies the client type */
}

/*------------------------------------------------------------------------------
    Function name   : DWLFakeTimeout
    Description     : Testing help function that changes HW stream errors info
                        HW timeouts. You can check how the SW behaves or not.
    Return type     : void
    Argument        : void
------------------------------------------------------------------------------*/
#ifdef _DWL_FAKE_HW_TIMEOUT
void DWLFakeTimeout(u32 * status)
{

    if((*status) & DWL_STREAM_ERROR_BIT)
    {
        *status &= ~DWL_STREAM_ERROR_BIT;
        *status |= DWL_HW_TIMEOUT_BIT;
//        printf("\nDWL: Change stream error to hw timeout\n");
    }
}
#endif
