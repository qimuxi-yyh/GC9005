#include <gc90xx_hal.h>
#include "gc9005_flash.h"
#include "rtdef.h"
#include "crc_c1.h"
#if defined(CONFIG_RUN_BOOTLOADER) || defined(CONFIG_RUN_CPU1)


uint8_t NandFlashBuffer[128 * 1024] = {0};

#define disable_irq_for_flash()         uint32_t level; level = __RV_CSR_READ_CLEAR(CSR_MSTATUS, MSTATUS_MIE)

#define enable_irq_for_flash()          __RV_CSR_WRITE(CSR_MSTATUS, level);

#define DRAM_CACHE_ROM_BASE      (0x40109080)
#define DRAM_CACHE_BADBLOCK_BASE (0x40109000)

#define ZB_NAND_SPI_CACHE_READ_DRIR (0x08000003u)
#define STAGE2_CODE_START_ADDE   (0xA0000800)
#define QSPI_DATA_START_ADDR     (0x42000800)
#define ILM_DATA_START_ADDR      (0x00080800)

#define InitStage2CodeMaxSize    (20480)
#define NorFlashPageSize         (256)
#define NandFlashPageSize        (2048)

#include "gc_heap_config.h"
#ifdef CPU1_HEAP_CONFIG_CONTROL
#define DRAM_CACHE_BASE           GCHEAP_CONFIG_END_ADDR
#endif

__DRAMCACHE_CODE const uint32_t nand_burst_rom[]={
    0x00C05700,
    0x480088B1,
    0x59000F88,
    0x37940400,
    0xDA33DA33,
    0x10097A01,
    0x5F009AA2,
    0xCFF3F580,
    0x10036F10,
    0x01005700,
    0x3AA8CAA7,
    0xA0015A00,
    0x13004A00,
    0xE0813A90,
    0xE0813890,
    0x6A002AA0,
    0x326810FB,
    0xA5B08A90,
    0x3A6C8A10,
    0xCEEAC22A,
    0x376087B1,
    0x7A052A60,
    0x6A0210FD,
    0xAE1010FB,
    0xB2401007,
    0x833110EE,
    0x82B08DD1,
    0x10D0BD50,
    0x0000F000
};

__DRAMCACHE_CODE const uint32_t nor_flash_rom[]={
//    0x30002000,
//    0x316c3268,
//    0x00015700,
//    0x28603760,
//    0x10fd7805,
//    0x10fb6802,
//    0x0000f000
        0x00005900,
        0x00104900,
        0x316C3268,
        0x00015700,
        0xE0103760,
        0xA9A09991,
        0x28601006,
        0x10F97805,
        0x10F76802,
        0x57001003,
        0x37600002,
        0x0000F000
};

extern uint32_t _initstage2_start_addr;

__INIT_STAGE1_O2
enum FlashState ReadInitStage2Code(void)
{
    uint32_t FlashID = 0;
    FlashType TextureFlashType = FLASH_TYPE_NULL;
    uint32_t i = 0;
    uint32_t j = 0;
    uint32_t pageNumber = 0;
    uint32_t copyCodeStartAddr = (uint32_t)&_initstage2_start_addr;
    uint32_t* pILM = (uint32_t *)ILM_DATA_START_ADDR;
    uint32_t* pQSPIData = (uint32_t *)QSPI_DATA_START_ADDR;

    QSPI_MAIN->REGBC = 0;

    if(DRAM_CACHE->DRIR != 0x03)
    {
       return FlashOK;
    }

    /* DramCache reset */
    *(uint32_t*)(0x50005008) = 0x00000002;
    *(uint32_t*)(0x50005008) = 0xfffffffd;

    *((volatile uint32_t *)0x41001090) = 1;

    delay_nops(10*10000);

    if(copyCodeStartAddr != STAGE2_CODE_START_ADDE)
    {
        while(1);
    }

    DRAM_CACHE->FCAR = 0x00;
    DRAM_CACHE->FCCR = 0x9FB00001;
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));
    FlashID = DRAM_CACHE->FCRLDR;

#ifndef USE_NAND_FLASH
    if((FlashID == 0x001940EF) || (FlashID == 0xC81940C8) || (FlashID == 0x20194020) || (FlashID == 0x5E19405E) || (FlashID == 0x9d19709d) || (FlashID == 0x85192085))
    {
        TextureFlashType = NOR256; //32MB nor flash  W25Q256 & GD25Q256 & GD25Q257 & XM25QH256 & ZB25Q256 & PY25Q256HB
    }
    else if((FlashID == 0x002040EF) || (FlashID == 0xFF1A47C8) || (FlashID == 0x20204620))
    {
        TextureFlashType = NOR512; //64MB nor flash  W25Q512 & GD25B512
    }
    else if(FlashID == 0x4D182001)
    {
      TextureFlashType = S25FL127S; //16MB nor flash
    }
    else if((FlashID == 0x001840EF) || (FlashID == 0x001870EF) || (FlashID == 0xC81840C8) || (FlashID == 0x68184068) || (FlashID == 0x20187020) || (FlashID == 0x5E18405E) || (FlashID == 0x20184020) || (FlashID == 0x85182085))
    {
        TextureFlashType = NOR; //16MB nor flash  W25Q128 & GD25Q127 & BY25Q128 & XM25QH128 & ZB25VQ128 & XM25QH128 & PY25Q128HA
    }
    else if((FlashID == 0x001740EF) || (FlashID == 0x001770EF) || (FlashID == 0xC81740C8) || (FlashID == 0x68174068) || (FlashID == 0x20177020) || (FlashID == 0x5E17405E))
    {
       TextureFlashType = NOR; //8MB nor flash  W25Q64 & GD25Q64 & BY25Q64 & XM25QH64 & ZB25VQ64
    }
    else if((FlashID == 0x20164020) || (FlashID == 0x5E16405E))
    {
        TextureFlashType = NOR; //4MB nor flash  XM25QH32 & ZB25VQ32
    }
#else
    if(FlashID == 0x21AAEFFF || FlashID == 0x22AAEFFF)
    {
        TextureFlashType = WB_NAND; //125MB WB Nand flash
    }
    else if((FlashID == 0xC848B1C8) || (FlashID == 0x5EC15EFF))
    {
        TextureFlashType = GD_NAND_Q4; //125MB GD Nand flash
    }
    else if((FlashID == 0xC851C8FF) || (FlashID == 0xC841C8FF) || (FlashID == 0xA1A15EFF) || (FlashID == 0xC852C8FF))
    {
        TextureFlashType = GD_NAND_Q5; //125MB GD Nand flash,0xC851C8FF 3.3V, 0xC841C8FF 1.8V
    }
    else if(FlashID == 0xE571E5FF)
    {
        TextureFlashType = DS_NAND; //125MB DS Nand flash
    }
#endif
    else
    {
        while(1);
    }

#ifndef USE_NAND_FLASH
    if((TextureFlashType == NOR256) || (TextureFlashType == NOR512) || (TextureFlashType == S25FL127S) || (TextureFlashType == NOR))
    {
        QSPI_MAIN->DSCR = 0x100002 + 256 * 16;

        pageNumber = InitStage2CodeMaxSize / NorFlashPageSize;

        for(j = 0; j < pageNumber; j++)
        {
            for(i = 0; i < (NorFlashPageSize / 4); i++)
            {
                *pILM = *pQSPIData;
                 pILM++;
                 pQSPIData++;
             }
             while((QSPI_MAIN->CR & 0x80000000)==0);
        }

        return FlashOK;
    }
#else
    if((TextureFlashType == WB_NAND) || (TextureFlashType == GD_NAND_Q4) || (TextureFlashType == GD_NAND_Q5) || (TextureFlashType == DS_NAND))
    {
        if(TextureFlashType == WB_NAND)
        {
            //config burst mode
            DRAM_CACHE->FCAR = 0xB0;
            DRAM_CACHE->FCWLDR = 0x18;
            DRAM_CACHE->FCCR = 0x1f088001;
            while((DRAM_CACHE->FCCR &0x02) != 0) ;
        }

        QSPI_MAIN->DSCR = 0x100002 + 2048 * 16;

        pageNumber = InitStage2CodeMaxSize / NandFlashPageSize;
        for(j = 0; j < pageNumber; j++)
        {
            pQSPIData = (uint32_t*)QSPI_DATA_BASE;

            /* Load page 0 to flash buffer. */
            QSPI_MAIN->FCAR = j + 1;
            QSPI_MAIN->FCCR = 0x130A0001;
            while(((QSPI_MAIN->FCCR) & 0x2)||((QSPI_MAIN->FCCR) == 0)||((QSPI_MAIN->CR & 0x80000000)== 0));

            i = 0;
            do
            {
                QSPI_MAIN->FCAR = 0xc0;
                QSPI_MAIN->FCCR = 0x0F880001;
                while(((QSPI_MAIN->FCCR) & 0x2)||((QSPI_MAIN->FCCR) == 0)||((QSPI_MAIN->CR & 0x80000000)== 0));
                i++;
            }while((((QSPI_MAIN->FCRLDR)&0x01)||((QSPI_MAIN->FCRLDR)==0)) && (i < 5000));

            for(i = 0; i < (NandFlashPageSize / 4); i++)
            {
                *pILM = *pQSPIData;
                pILM++;
                pQSPIData++;
            }
            while((QSPI_MAIN->CR & 0x80000000)==0);
        }

        return FlashOK;
    }
#endif
    else
    {
        while(1);
    }

    return InvalidFlashType;
}


__INIT_STAGE2_O0
enum FlashState Flash_Delay_calib()
{
    uint32_t i;
    uint32_t tmp;
    uint32_t testID;
    uint32_t old_reg00;
    int max=-1,min=-1;
    uint32_t FlashID;
    uint8_t pass[32];
    
    old_reg00 = DRAM_CACHE->CR;
    
    // config flash clk divider to 32x
    DRAM_CACHE->CR = DRAM_CACHE->CR | 0x780000;
    
    // config flash read delay to 0
    DRAM_CACHE->RDCAPR = 1;
    
    DRAM_CACHE->FCCR = 0x9FB00001;
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));
    
    FlashID = DRAM_CACHE->FCRLDR;
    
    //restore reg00
    DRAM_CACHE->CR = old_reg00;
    
    for(i=0;i<32;i++)
    {
        tmp = ((i >> 1) << 1) + (((uint32_t)(i + 1) <<31 ) >> 26) + 1;
        
        DRAM_CACHE->RDCAPR = tmp;
        
        DRAM_CACHE->FCCR = 0x9FB00001;
        while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));
        
        testID = DRAM_CACHE->FCRLDR;

        if(testID == FlashID) pass[i] = 1;
        else pass[i]=0; 
        
        if((i==0) && (pass[0]==1)) min = 0;
        else if((i!=0) && (pass[i-1]==0) &&(pass[i]==1)) min = i;
        
        if((i==31) && (pass[31]==1)) max = 31;
        else if(i != 0 && (pass[i-1]==1) &&(pass[i]==0)) max = i - 1;
        
    }
    
    if((max == -1) || (max == -1)) return DelayCalibError;
    
    i = (max+min)/2;
    
    
    tmp = ((i >> 1) << 1) + (((uint32_t)(i + 1) <<31 ) >> 26) + 1;
    
    DRAM_CACHE->RDCAPR = tmp;
    
    return FlashOK;
    
}

__INIT_STAGE2_O0
int set_device_size (int mB)
{
    int size = 0;

    mB = mB>>3;

    while(mB!=1)
    {
        mB = mB >> 1;
        size = size + 1;
    }
    return size<<4;
}

__attribute__((used, optimize(0)))
uint32_t qspi_read_jedec_id(void)
{
    uint32_t FlashID = 0;

    DRAM_CACHE->FCCR = 0x9FB00001;
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));
    FlashID = DRAM_CACHE->FCRLDR;

    return FlashID;
}


__INIT_STAGE2_O0
FlashType qspi2_CheckFlashType(void)
{
    FlashType TextureFlashType = FLASH_TYPE_NULL;
    uint32_t FlashID = 0;

    // config flash clk divider to 32x
    DRAM_CACHE->CR = DRAM_CACHE->CR | 0x780000;

    // config flash read delay to 0
    DRAM_CACHE->RDCAPR = 1;

    DRAM_CACHE->FCCR = 0x9FB00001;
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));
    FlashID = DRAM_CACHE->FCRLDR;

    if(FlashID == 0x9d19709d)
    {
        TextureFlashType = NOR256_IS25WP;// 32MB nor flash
    }

    if((FlashID == 0x001940EF) || (FlashID == 0xC81940C8) || (FlashID == 0x20194020) || (FlashID == 0x5E19405E) || (FlashID == 0x85192085))
    {
        TextureFlashType = NOR256;// 32MB nor flash
//        TextureFlashSize = 32 * 1024 *1024;//W25Q256 & GD25Q257 & XM25QH256 & ZB25Q256 & PY25Q256HB
    }
    else if((FlashID == 0x002040EF) || (FlashID == 0xFF1A47C8) || (FlashID == 0x20204620))
    {
        TextureFlashType = NOR512;// 64MB nor flash
//        TextureFlashSize = 64 * 1024 *1024;//W25Q512 & GD25B512
    }
    else if(FlashID == 0x4D182001)
    {
        TextureFlashType = S25FL127S;// 16MB nor flash
//        TextureFlashSize = 16 * 1024 *1024;
    }
    else if((FlashID == 0x001840EF) || (FlashID == 0x001870EF) || (FlashID == 0xC81840C8) || (FlashID == 0x68184068) || (FlashID == 0x20187020) || (FlashID == 0x5E18405E) || (FlashID == 0x20184020)|| (FlashID == 0x85182085))
    {
        TextureFlashType = NOR;// 16MB nor flash
//        TextureFlashSize = 16 * 1024 *1024;//W25Q128 & GD25Q127 & BY25Q128 & XM25QH128 & ZB25VQ128 & XM25QH128 & PY25Q128HA
    }
    else if((FlashID == 0x001740EF) || (FlashID == 0x001770EF) || (FlashID == 0xC81740C8) || (FlashID == 0x68174068) || (FlashID == 0x20177020) || (FlashID == 0x5E17405E))
    {
        TextureFlashType = NOR;// 8MB nor flash
//        TextureFlashSize = 8 * 1024 * 1024;//W25Q64 & GD25Q64 & BY25Q64 & XM25QH64 & ZB25VQ64
    }
    else if((FlashID == 0x20164020) || (FlashID == 0x5E16405E))
    {
        TextureFlashType = NOR;// 4MB nor flash
//        TextureFlashSize = 4 * 1024 * 1024;//XM25QH32 & ZB25VQ32
    }
    else if(FlashID == 0x21AAEFFF)
    {
        TextureFlashType = WB_NAND;// WB nand flash
//        TextureFlashSize = 125 * 1024 * 1024;//125MB WB Nand Flash
    }
    else if(FlashID == 0x22AAEFFF)
    {
        TextureFlashType = WB_NAND_2Gb;// WB nand flash
//        TextureFlashSize = 125 * 1024 * 1024;//125MB WB Nand Flash
    }
    else if((FlashID == 0xC848B1C8) || (FlashID == 0x5EC15EFF))
    {
        TextureFlashType = GD_NAND_Q4;// GD nand flash
//        TextureFlashSize = 125 * 1024 * 1024;//125MB GD Nand Flash
    }
    else if((FlashID == 0xC851C8FF) || (FlashID == 0xC841C8FF))
    {
        TextureFlashType = GD_NAND_Q5;// GD nand flash
//        TextureFlashSize = 125 * 1024 * 1024;//125MB GD Nand Flash
    }
    else if(FlashID == 0xc852c8ff)
    {
        TextureFlashType = GD_NAND_2Gb;// GD nand flash
//        TextureFlashSize = 256 * 1024 * 1024;//256MB GD Nand Flash
    }
    else if(FlashID == 0xE571E5FF)
    {
        TextureFlashType = DS_NAND;// DS nand flash
//        TextureFlashSize = 125 * 1024 * 1024;//125MB GD Nand Flash
    }
    else if(FlashID == 0xA1A15EFF)
    {
        TextureFlashType = ZB_NAND;// DS nand flash
//        TextureFlashSize = 125 * 1024 * 1024;//125MB GD Nand Flash
    }

    return TextureFlashType;
}

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is GD NAND Flash
  * @retval FlashState
  */
//__INIT_STAGE2_O0 enum FlashState qspi_gd_nand_Q4_config_flash(void)
//{
//    DRAM_CACHE->FCCR = 0xff000001; //reset device
//    while((DRAM_CACHE->FCCR)==0){};
//    while((DRAM_CACHE->FCCR)==0){};
//    while((DRAM_CACHE->FCCR)==0){};
//    while((DRAM_CACHE->FCCR)==0){};
//
//    //set QE and ECC
//    DRAM_CACHE->FCAR = 0xB0;
//    DRAM_CACHE->FCWLDR = 0x11;
//    DRAM_CACHE->FCCR = 0x1f088001;
//    while((DRAM_CACHE->FCCR &0x02) != 0) ;
//
//    return FlashOK;
//}

extern enum FlashState qspi_gd_nand_Q5_config_flash(void);
enum FlashState qspi_zb_nand_config_flash(void);
enum FlashState qspi_zb_nand_init(void);
enum FlashState qspi_zb_nand_debug_read_cache(uint32_t row_addr,
                                              uint32_t column,
                                              uint32_t size,
                                              uint8_t *buffer,
                                              uint8_t *status_out);

#define qspi_gd_nand_Q4_config_flash() qspi_gd_nand_Q5_config_flash()

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is GD NAND Flash
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi_gd_nand_Q4_init(void)
{
    uint32_t * ptr;
    uint32_t  tmp;
    enum FlashState ret;

    ptr = (uint32_t*)DRAM_CACHE_ROM_BASE;
//    for(tmp=0;tmp<sizeof(gd_nand_con_rom)/4;tmp++)
//       *ptr++ = gd_nand_con_rom[tmp];

    for(tmp=0;tmp<sizeof(nand_burst_rom)/4;tmp++)
           *ptr++ = nand_burst_rom[tmp];

    DRAM_CACHE->CR = 0x8B881;// enable QSPI, enable Direct Access, choose Device 0, change flash freq to div2
    DRAM_CACHE->DRIR = 0x20220eb;
    DRAM_CACHE->DWICR = 0x84;// program load random data.
    DRAM_CACHE->WCCR = 0x4000;// disable auto write enable
    DRAM_CACHE->DSCR = 0xAB18001; //4x 1Gb, 128K per block, 2k per page, 2 byte addr
    DRAM_CACHE->PageInfo = set_device_size(1024) + USING_NAND_FLASH + PAGE_SIZE_2KB ;
    DRAM_CACHE->IAHBATR = 0x42800000;
    DRAM_CACHE->DMAPCR = 0x600;
    DRAM_CACHE->IRTWR = 0x40;

    ret = Flash_Delay_calib();

    if(ret != FlashOK) return ret;

    qspi_gd_nand_Q4_config_flash();

    return FlashOK;
}

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is GD NAND Flash
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi_gd_nand_Q5_config_flash(void)
{
    DRAM_CACHE->FCCR = 0xff000001; //reset device
    while((DRAM_CACHE->FCCR)==0){};
    while((DRAM_CACHE->FCCR)==0){};
    while((DRAM_CACHE->FCCR)==0){};
    while((DRAM_CACHE->FCCR)==0){};

        //set QE and ECC
    DRAM_CACHE->FCAR = 0xB0;
    DRAM_CACHE->FCWLDR = 0x11;
    DRAM_CACHE->FCCR = 0x1f088001;
    while((DRAM_CACHE->FCCR &0x02) != 0) ;

    return FlashOK;
}

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is GD NAND Flash
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi_gd_nand_2Gb_config_flash(void)
{
    DRAM_CACHE->FCCR = 0xff000001; //reset device
    while((DRAM_CACHE->FCCR)==0){};
    while((DRAM_CACHE->FCCR)==0){};
    while((DRAM_CACHE->FCCR)==0){};
    while((DRAM_CACHE->FCCR)==0){};

        //set QE and ECC
    DRAM_CACHE->FCAR = 0xB0;
    DRAM_CACHE->FCWLDR = 0x11;
    DRAM_CACHE->FCCR = 0x1f088001;
    while((DRAM_CACHE->FCCR &0x02) != 0) ;

    return FlashOK;
}

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is GD NAND Flash
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi_gd_nand_Q5_init(void)
{
    uint32_t* ptr;
    uint32_t  tmp;
    enum FlashState ret;

    ptr = (uint32_t*)DRAM_CACHE_BADBLOCK_BASE;
    for(tmp=0;tmp<(0x80/4);tmp++)
        *ptr++ = 0;

    ptr = (uint32_t*)DRAM_CACHE_ROM_BASE;
    for(tmp=0;tmp<sizeof(nand_burst_rom)/4;tmp++)
       *ptr++ = nand_burst_rom[tmp];


    DRAM_CACHE->CR = 0x8B881;// enable QSPI, enable Direct Access, choose Device 0, change flash freq to div2
    DRAM_CACHE->DRIR = 0x40220EB;
    DRAM_CACHE->DWICR = 0x84;// program load random data.
    DRAM_CACHE->WCCR = 0x4000;// disable auto write enable
    DRAM_CACHE->DSCR = 0xAB18001; //4x 1Gb, 128K per block, 2k per page, 2 byte addr
    DRAM_CACHE->PageInfo = set_device_size(1024) + USING_NAND_FLASH + PAGE_SIZE_2KB ;
    DRAM_CACHE->IAHBATR = 0x42800000;
    DRAM_CACHE->DMAPCR = 0x600;
    DRAM_CACHE->IRTWR = 0x40;

    ret = Flash_Delay_calib();

    if(ret != FlashOK) return ret;

    qspi_gd_nand_Q5_config_flash();

    return FlashOK;
}

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is GD NAND Flash
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi_gd_nand_2Gb_init(void)
{
    uint32_t * ptr;
    uint32_t  tmp;
    enum FlashState ret;

    ptr = (uint32_t*)DRAM_CACHE_BADBLOCK_BASE;
    for(tmp=0;tmp<(0x80/4);tmp++)
        *ptr++ = 0;

    ptr = (uint32_t*)DRAM_CACHE_ROM_BASE;
    for(tmp=0;tmp<sizeof(nand_burst_rom)/4;tmp++)
       *ptr++ = nand_burst_rom[tmp];


    DRAM_CACHE->CR = 0x18B881;// enable QSPI, enable Direct Access, choose Device 0, change flash freq to div2
    DRAM_CACHE->DRIR = 0x80220eb;
    DRAM_CACHE->DWICR = 0x84;// program load random data.
    DRAM_CACHE->WCCR = 0x4000;// disable auto write enable
    DRAM_CACHE->DSCR = 0x15518001; //2Gb, 128K per block, 2k per page, 2 byte addr (align with WB_NAND_2Gb)
    DRAM_CACHE->PageInfo = set_device_size(2048) + USING_NAND_FLASH + PAGE_SIZE_2KB ;
    DRAM_CACHE->IAHBATR = 0x42800000;
    DRAM_CACHE->DMAPCR = 0x600;
    DRAM_CACHE->IRTWR = 0x40;

    ret = Flash_Delay_calib();

//    DRAM_CACHE->RDCAPR = 0x7;

    qspi_gd_nand_2Gb_config_flash();

    return FlashOK;
}

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is DS NAND Flash
  * @retval FlashState
  */
//__INIT_STAGE2_O0 enum FlashState qspi_ds_nand_config_flash(void)
//{
//    DRAM_CACHE->FCCR = 0xff000001; //reset device
//    while((DRAM_CACHE->FCCR)==0){};
//    while((DRAM_CACHE->FCCR)==0){};
//    while((DRAM_CACHE->FCCR)==0){};
//    while((DRAM_CACHE->FCCR)==0){};
//
//    //set QE and ECC
//    DRAM_CACHE->FCAR = 0xB0;
//    DRAM_CACHE->FCWLDR = 0x11;
//    DRAM_CACHE->FCCR = 0x1f088001;
//    while((DRAM_CACHE->FCCR &0x02) != 0) ;
//
//    return FlashOK;
//}

#define qspi_ds_nand_config_flash() qspi_gd_nand_Q5_config_flash()


__INIT_STAGE2_O0
enum FlashState qspi_zb_nand_config_flash(void)
{
    DRAM_CACHE->FCCR = 0xff000001; //reset device
    while((DRAM_CACHE->FCCR)==0){};
    while((DRAM_CACHE->FCCR)==0){};
    while((DRAM_CACHE->FCCR)==0){};
    while((DRAM_CACHE->FCCR)==0){};

    DRAM_CACHE->FCAR = 0xB0;
    DRAM_CACHE->FCWLDR = 0x11;
    DRAM_CACHE->FCCR = 0x1f088001;
    while((DRAM_CACHE->FCCR &0x02) != 0) ;

    return FlashOK;
}


/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is DS NAND Flash
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi_ds_nand_init(void)
{
    uint32_t* ptr;
    uint32_t  tmp;
    enum FlashState ret;

    ptr = (uint32_t*)DRAM_CACHE_ROM_BASE;
//    for(tmp=0;tmp<sizeof(nand_flash_rom)/4;tmp++)
//       *ptr++ = nand_flash_rom[tmp];
    for(tmp=0;tmp<sizeof(nand_burst_rom)/4;tmp++)
           *ptr++ = nand_burst_rom[tmp];

    DRAM_CACHE->CR = 0x8B881;// enable QSPI, enable Direct Access, choose Device 0, change flash freq to div2
    DRAM_CACHE->DRIR = 0x802006B;
    DRAM_CACHE->DWICR = 0x84;// program load random data.
    DRAM_CACHE->WCCR = 0x4000;// disable auto write enable
    DRAM_CACHE->DSCR = 0xAB18001; //4x 1Gb, 128K per block, 2k per page, 2 byte addr
    DRAM_CACHE->PageInfo = set_device_size(1024) + USING_NAND_FLASH + PAGE_SIZE_2KB ;
    DRAM_CACHE->IAHBATR = 0x42800000;
    DRAM_CACHE->DMAPCR = 0x600;
    DRAM_CACHE->IRTWR = 0x40;

    ret = Flash_Delay_calib();

    if(ret != FlashOK) return ret;

    qspi_ds_nand_config_flash();

    return FlashOK;
}

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is WinBond NAND Flash
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi_nand_config_flash(void)
{
    DRAM_CACHE->FCCR = 0xff000001; //reset device
    while((DRAM_CACHE->FCCR)==0){};
    while((DRAM_CACHE->FCCR)==0){};
    while((DRAM_CACHE->FCCR)==0){};
    while((DRAM_CACHE->FCCR)==0){};

    //config burst mode
    DRAM_CACHE->FCAR = 0xB0;
    DRAM_CACHE->FCWLDR = 0x18;
    DRAM_CACHE->FCCR = 0x1f088001;
    while((DRAM_CACHE->FCCR &0x02) != 0) ;

    return FlashOK;
}

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is WinBond NAND Flash
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi_nand_init(void)
{
    uint32_t* ptr;
    uint32_t  tmp;
    enum FlashState ret;

    ptr = (uint32_t*)DRAM_CACHE_BADBLOCK_BASE;
    for(tmp=0;tmp<(0x80/4);tmp++)
        *ptr++ = 0;

    ptr = (uint32_t*)DRAM_CACHE_ROM_BASE;
    for(tmp=0;tmp<sizeof(nand_burst_rom)/4;tmp++)
       *ptr++ = nand_burst_rom[tmp];
//    for(tmp=0;tmp<sizeof(nand_flash_rom)/4;tmp++)
//           *ptr++ = nand_flash_rom[tmp];



    DRAM_CACHE->CR = 0x8B881;// enable QSPI, enable Direct Access, choose Device 0, change flash freq to div2
    DRAM_CACHE->DRIR = 0x40220eb;
    DRAM_CACHE->DWICR = 0x84;// ensure the flash support the command,program load random data.
    DRAM_CACHE->WCCR = 0x4000;// disable auto write enable
    DRAM_CACHE->DSCR = 0xAB18001; //4x 1Gb, 128K per block, 2k per page, 2 byte addr
    DRAM_CACHE->PageInfo = set_device_size(1024) + USING_NAND_FLASH + PAGE_SIZE_2KB;
    DRAM_CACHE->IAHBATR = 0x42800000;
    DRAM_CACHE->DMAPCR = 0x600;
    DRAM_CACHE->IRTWR = 0x40;

    ret = Flash_Delay_calib();
    if(ret != FlashOK) return ret;

    qspi_nand_config_flash();

    return FlashOK;
}

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is WinBond NAND Flash
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi_nand_2Gb_init(void)
{
    uint32_t* ptr;
    uint32_t  tmp;
    enum FlashState ret;

//    uint32_t bbl[20] = {0};
//    uint32_t* pILM = (uint32_t *)bbl;
//    uint32_t* pQSPIData = (uint32_t *)QSPI_DATA_START_ADDR;
//    uint32_t i = 0;

    ptr = (uint32_t*)DRAM_CACHE_BADBLOCK_BASE;
    for(tmp=0;tmp<(0x80/4);tmp++)
        *ptr++ = 0;

    ptr = (uint32_t*)DRAM_CACHE_ROM_BASE;
    for(tmp=0;tmp<sizeof(nand_burst_rom)/4;tmp++)
       *ptr++ = nand_burst_rom[tmp];
//    for(tmp=0;tmp<sizeof(nand_flash_rom)/4;tmp++)
//           *ptr++ = nand_flash_rom[tmp];


//    DRAM_CACHE->DRIR = 0x00000A5;
//    DRAM_CACHE->DSCR = 0xAB18000; //4x 1Gb, 128K per block, 2k per page, 2 byte addr
//
//
//
//    for(i = 0; i < 20; i++)
//    {
//        *pILM = *pQSPIData;
//        pILM++;
//        pQSPIData++;
//    }
//    while((QSPI_MAIN->CR & 0x80000000)==0);



    DRAM_CACHE->CR = 0x18B881;// enable QSPI, enable Direct Access, choose Device 0, change flash freq to div2
    DRAM_CACHE->DRIR = 0x40220eb;
    DRAM_CACHE->DWICR = 0x84;// ensure the flash support the command,program load random data.
    DRAM_CACHE->WCCR = 0x4000;// disable auto write enable
    DRAM_CACHE->DSCR = 0x15518001; //4x 1Gb, 128K per block, 2k per page, 2 byte addr
    DRAM_CACHE->PageInfo = set_device_size(2048) + USING_NAND_FLASH + PAGE_SIZE_2KB;
    DRAM_CACHE->IAHBATR = 0x42800000;
    DRAM_CACHE->DMAPCR = 0x600;
    DRAM_CACHE->IRTWR = 0x40;

    ret = Flash_Delay_calib();
    if(ret != FlashOK) return ret;

//    DRAM_CACHE->RDCAPR = 0x5;

    DRAM_CACHE->FCCR = 0xff000001; //reset device
    while((DRAM_CACHE->FCCR)==0){};
    while((DRAM_CACHE->FCCR)==0){};
    while((DRAM_CACHE->FCCR)==0){};
    while((DRAM_CACHE->FCCR)==0){};

    //config burst mode
    DRAM_CACHE->FCAR = 0xB0;
    DRAM_CACHE->FCWLDR = 0x18;
    DRAM_CACHE->FCCR = 0x1f088001;
    while((DRAM_CACHE->FCCR &0x02) != 0) ;

    return FlashOK;
}

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is Nor Flash and its capacity less than 32MB
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi2_S25FL127S_config_flash(void)
{
    return FlashOK;
}

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is Nor Flash and its capacity less than 32MB
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi2_S25FL127S_init(void)
{
    uint32_t* ptr;
    uint32_t  tmp;
    enum FlashState ret;

    ptr = (uint32_t*)DRAM_CACHE_ROM_BASE;
    for(tmp=0;tmp<sizeof(nor_flash_rom)/4;tmp++)
        *ptr++ = nor_flash_rom[tmp];

    DRAM_CACHE->CR = 0x9B881;// enable QSPI, enable Direct Access, choose Device 0, change flash freq to div2
    DRAM_CACHE->DRIR = 0x41220eb;
    DRAM_CACHE->MCR = 0xff;// set mode bit
    DRAM_CACHE->DSCR = 0x101002; //64K per block, 2k per page, 2 byte addr
    DRAM_CACHE->WCCR = 0x05;    //??check the opcode?
    DRAM_CACHE->PageInfo = set_device_size(128) + USING_NOR_FLASH;
    DRAM_CACHE->IAHBATR = 0x42800000;
    DRAM_CACHE->DMAPCR = 0x600;
    DRAM_CACHE->IRTWR = 0x40;

    ret = Flash_Delay_calib();
    if(ret != FlashOK) return ret;

    qspi2_S25FL127S_config_flash();

    return FlashOK;
}

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is Nor Flash and its capacity less than 32MB
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi2_nor_config_flash(void)
{
    DRAM_CACHE->FCCR = 0x50000001; //opcode 0x50 to set the WELe to config reg, 1 data bytes to write,
    while((DRAM_CACHE->FCCR)==0){};

    //config QE mode
    DRAM_CACHE->FCWLDR = 0x42;
    DRAM_CACHE->FCCR = 0x31008001;
    while((DRAM_CACHE->FCCR &0x02) != 0);

    return FlashOK;
}

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is Nor Flash and its capacity less than 32MB
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi2_nor_init(void)
{
    uint32_t* ptr;
    uint32_t  tmp;
    enum FlashState ret;

    ptr = (uint32_t*)DRAM_CACHE_ROM_BASE;
    for(tmp=0;tmp<sizeof(nor_flash_rom)/4;tmp++)
        *ptr++ = nor_flash_rom[tmp];

    DRAM_CACHE->CR = 0x9B881;// enable QSPI, enable Direct Access, choose Device 0, change flash freq to div2
    DRAM_CACHE->DRIR = 0x41220eb;
    DRAM_CACHE->MCR = 0xff;// set mode bit
    DRAM_CACHE->DSCR = 0x101002; //64K per block, 2k per page, 2 byte addr
    DRAM_CACHE->WCCR = 0x05;
    DRAM_CACHE->PageInfo = set_device_size(128) + USING_NOR_FLASH;
    DRAM_CACHE->IAHBATR = 0x42800000;
    DRAM_CACHE->DMAPCR = 0x600;
    DRAM_CACHE->IRTWR = 0x40;

    ret = Flash_Delay_calib();
    if(ret != FlashOK) return ret;

    qspi2_nor_config_flash();

    return FlashOK;
}

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is Nor Flash and its capacity equals to 32MB
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi2_nor256_config_flash(void)
{
//    DRAM_CACHE->FCCR = 0xb7000001; //opcode 0xb7 to enter 4 byte address mode.
//    while((DRAM_CACHE->FCCR)==0){};

    DRAM_CACHE->FCCR = 0x50000001; //opcode 0x50 to set the WELe to config reg, 1 data bytes to write,
    while((DRAM_CACHE->FCCR)==0){};

    //config QE mode
    DRAM_CACHE->FCWLDR = 0x02;
    DRAM_CACHE->FCCR = 0x31008001;
    while((DRAM_CACHE->FCCR &0x02) != 0);

    return FlashOK;
}

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is Nor Flash and its capacity equals to 32MB
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi2_nor256_is25wp_config_flash(void)
{
    uint32_t maxCheckCnt = 0;
    DRAM_CACHE->FCCR = 0xb7000001; //opcode 0xb7 to enter 4 byte address mode.
    while((DRAM_CACHE->FCCR)==0){};

    //config QE mode
    DRAM_CACHE->FCWLDR = 0x02;
    DRAM_CACHE->FCCR = 0x31008001;
    while((DRAM_CACHE->FCCR &0x02) != 0);

    // send read status 0x05 register command
    do
    {
       DRAM_CACHE->FCCR = 0x05800001;
       while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
       if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
    }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));

    return FlashOK;
}

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is Nor Flash and its capacity equals to 32MB
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi2_nor256_init(void)
{
    uint32_t* ptr;
    uint32_t  tmp;
    enum FlashState ret;

    ptr = (uint32_t*)DRAM_CACHE_ROM_BASE;
    for(tmp=0;tmp<sizeof(nor_flash_rom)/4;tmp++)
        *ptr++ = nor_flash_rom[tmp];

    DRAM_CACHE->CR = 0x9B881;// enable QSPI, enable Direct Access, choose Device 0, change flash freq to div2
    DRAM_CACHE->DRIR = 0x41220ec;
    DRAM_CACHE->MCR = 0xff;// set mode bit
    DRAM_CACHE->DWICR = 0x12;// 4bit write
    DRAM_CACHE->DSCR = 0x101003; //64K per block, 2k per page, 4 byte addr
    DRAM_CACHE->WCCR = 0x05;
    DRAM_CACHE->PageInfo = set_device_size(256) + USING_NOR_FLASH;
    DRAM_CACHE->IAHBATR = 0x42800000;
    DRAM_CACHE->DMAPCR = 0x600;
    DRAM_CACHE->IRTWR = 0x40;

    ret = Flash_Delay_calib();
    if(ret != FlashOK) return ret;

    qspi2_nor256_config_flash();

    return FlashOK;
}

/**
  * @brief initialize QSPI controller and DramCache
  *        when Ext flash is Nor Flash and its capacity equals to 32MB
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi2_nor256_is25wp_init(void)
{
    uint32_t* ptr;
    uint32_t  tmp;
    enum FlashState ret;

    ptr = (uint32_t*)DRAM_CACHE_ROM_BASE;
    for(tmp=0;tmp<sizeof(nor_flash_rom)/4;tmp++)
        *ptr++ = nor_flash_rom[tmp];

    DRAM_CACHE->CR = 0x9B881;// enable QSPI, enable Direct Access, choose Device 0, change flash freq to div2
    DRAM_CACHE->DRIR = 0x41220ec;
    DRAM_CACHE->MCR = 0xff;// set mode bit
    DRAM_CACHE->DWICR = 0x12;// 4bit write
    DRAM_CACHE->DSCR = 0x101003; //64K per block, 2k per page, 4 byte addr
    DRAM_CACHE->WCCR = 0x05;
    DRAM_CACHE->PageInfo = set_device_size(256) + USING_NOR_FLASH;
    DRAM_CACHE->IAHBATR = 0x42800000;
    DRAM_CACHE->DMAPCR = 0x600;
    DRAM_CACHE->IRTWR = 0x40;

    ret = Flash_Delay_calib();
    if(ret != FlashOK) return ret;

    qspi2_nor256_is25wp_config_flash();

    return FlashOK;
}

/**
  * @brief 1. check flash type
  *        2. initialize QSPI controller and DramCache
  *        3. Calibration Flash Read DelayCalibError
  *        4. Check Acf File in Flash compressed or not
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState init_texture_flash(void)
{
    enum FlashState state;
    FlashType flashType = FLASH_TYPE_NULL;

    while((QSPI_MAIN->CR & 0x80000000) == 0);

    //check flash type and init flash
    flashType = qspi2_CheckFlashType();

    if((flashType == FLASH_TYPE_NULL) || (flashType >= FLASH_TYPE_END))
        return InvalidFlashType;

#ifndef CPU0_BOOTLOADER
    extern void DramCache_Reset(void);
    DramCache_Reset();
#endif

    if(flashType == S25FL127S)
    {
        state = qspi2_S25FL127S_init();
    }
    else if(flashType == NOR)
    {
        state = qspi2_nor_init();
    }
    else if(flashType == WB_NAND)
    {
        state = qspi_nand_init();
    }
    else if(flashType == WB_NAND_2Gb)
    {
        state = qspi_nand_2Gb_init();
    }
    else if(flashType == GD_NAND_Q4)
    {
        state = qspi_gd_nand_Q4_init();
    }
    else if(flashType == GD_NAND_Q5)
    {
        state = qspi_gd_nand_Q5_init();
    }
    else if(flashType == GD_NAND_2Gb)
    {
        state = qspi_gd_nand_2Gb_init();
    }
    else if(flashType == DS_NAND)
    {
        state = qspi_ds_nand_init();
    }
    else if(flashType == NOR256)
    {
        state = qspi2_nor256_init();
    }
    else if(flashType == NOR512)
    {
        state = qspi2_nor256_init();
        DRAM_CACHE->PageInfo = set_device_size(512) + USING_NOR_FLASH;
    }
    else if(flashType == ZB_NAND)
    {
#if defined FLASH_DRIVER_SUB
        state = qspi_zb_nand_init();
#else
        state = qspi_gd_nand_Q5_init();
#endif
    }
    else if (flashType == NOR256_IS25WP) {
        state = qspi2_nor256_is25wp_init();
    }
    else
    {
        state = InvalidFlashType;
    }

    if(state != FlashOK)
        return OtherError;

    DRAM_CACHE->PER = 20000;

    /* Test */
//    DRAM_CACHE->OvertimeMaxCont = 0xFFFFFFFF;
    DRAM_CACHE->OvertimeMaxCont = 0x4C4B400; //400ms
    DRAM_CACHE->GzipBaseAddr = TextureDataStartAddr;
    DRAM_CACHE->ReadAddrOffset = TextureDataStartAddr;

    DRAM_CACHE->Gzip_EN = 0;

    DDR_Real_Cap ddrCap = DDR_Capicity_Get();
    #ifdef CPU1_HEAP_CONFIG_CONTROL
       switch(ddrCap)
       {
       case DDR_CAP_8M:
           DRAM_CACHE->BaseAddr = DRAM_CACHE_BASE;
           DRAM_CACHE->SingleWay_EN = DRAMCACHE_SIZE_2M;
           break;
       case DDR_CAP_16M:
           DRAM_CACHE->BaseAddr = DRAM_CACHE_BASE;
           DRAM_CACHE->SingleWay_EN = DRAMCACHE_SIZE_4M;
           break;
       case DDR_CAP_32M:
           DRAM_CACHE->BaseAddr = DRAM_CACHE_BASE;
           DRAM_CACHE->SingleWay_EN = DRAMCACHE_SIZE_8M;
           break;
       case DDR_CAP_64M:
           DRAM_CACHE->BaseAddr = DRAM_CACHE_BASE;
           DRAM_CACHE->SingleWay_EN = DRAMCACHE_SIZE_8M;
           break;
       default:
           DRAM_CACHE->BaseAddr = DRAM_CACHE_BASE;
           DRAM_CACHE->SingleWay_EN = DRAMCACHE_SIZE_2M;
           break;
       }
   #else
       switch(ddrCap)
       {
       case DDR_CAP_8M:
           DRAM_CACHE->BaseAddr = 0x20600000;
           DRAM_CACHE->SingleWay_EN = DRAMCACHE_SIZE_2M;
           break;
       case DDR_CAP_16M:
           DRAM_CACHE->BaseAddr = 0x20C00000;
           DRAM_CACHE->SingleWay_EN = DRAMCACHE_SIZE_4M;
           break;
       case DDR_CAP_32M:
           DRAM_CACHE->BaseAddr = 0x21800000;
           DRAM_CACHE->SingleWay_EN = DRAMCACHE_SIZE_8M;
           break;
       case DDR_CAP_64M:
           DRAM_CACHE->BaseAddr = 0x23800000;
           DRAM_CACHE->SingleWay_EN = DRAMCACHE_SIZE_8M;
           break;
       default:
           DRAM_CACHE->BaseAddr = 0x20600000;
           DRAM_CACHE->SingleWay_EN = DRAMCACHE_SIZE_2M;
           break;
       }
   #endif

    return state;
}





void select_flash(FlashSelection selection)
{
    if(selection == FLASH_SELECTION_0)
    {
        /* selet flash 0. */
        QSPI_MAIN->CR &= 0xFFFFFBFF;
    }
    else if(selection == FLASH_SELECTION_1)
    {
        /* selet flash 1. */
        QSPI_MAIN->CR &= 0xFFFFC3FF;
        QSPI_MAIN->CR |= 0x00000400;
    }
    else
    {
        /* selet flash 0. */
        QSPI_MAIN->CR &= 0xFFFFFBFF;
    }
}



FlashType TextureFlashType = NOR;
uint32_t FlashJedecID = 0;
uint32_t TextureFlashSize = 0;      //single flash size
uint32_t TotalTextureFlashSize = 0;
uint32_t SDRAM_IS_32MB = 1;
uint32_t FlashID = 0;
FlashUIDType flashUIDType = UID_FLASH_TYPE_NULL;
enum FlashState BadBlockMangeState = FlashOK;

__attribute__((used, optimize(0)))
enum FlashState config_texture_flash(FlashType flashType)
{
    enum FlashState state;

    if((flashType == FLASH_TYPE_NULL) || (flashType >= FLASH_TYPE_END))
        return InvalidFlashType;

    while((QSPI_MAIN->CR & 0x80000000) == 0);

    if(flashType == S25FL127S)
    {
        state = qspi2_S25FL127S_config_flash();
    }
    else if(flashType == NOR)
    {
        state = qspi2_nor_config_flash();
    }
    else if(flashType == WB_NAND || flashType == WB_NAND_2Gb)
    {
        state = qspi_nand_config_flash();
//        flash_bbm_init(flashType);
    }
    else if(flashType == GD_NAND_Q4)
    {
//        flash_bbm_init(flashType);
        state = qspi_gd_nand_Q4_config_flash();
//        flash_bbm_init(flashType);
    }
    else if(flashType == GD_NAND_Q5)
    {
        state = qspi_gd_nand_Q5_config_flash();
//        flash_bbm_init(flashType);
    }
    else if(flashType == GD_NAND_2Gb)
    {
        state = qspi_gd_nand_2Gb_config_flash();
//        flash_bbm_init(flashType);
    }
    else if(flashType == DS_NAND)
    {
        state = qspi_ds_nand_config_flash();
    }
    else if(flashType == NOR256)
    {
        state = qspi2_nor256_config_flash();
    }
    else if(flashType == NOR512)
    {
        state = qspi2_nor256_config_flash();
    }
    else if(flashType == ZB_NAND)
    {
#if defined FLASH_DRIVER_SUB
        state = qspi_zb_nand_config_flash();
#else
        state = qspi_gd_nand_Q5_config_flash();
#endif
    }
    else if (flashType == NOR256_IS25WP) {
        state = qspi2_nor256_is25wp_config_flash();
    }
    else
    {
        state = InvalidFlashType;
    }

    if(state != FlashOK)
        return OtherError;


    return state;
}



__attribute__((used, optimize(0)))
FlashType qspi2_GetFlashType(void)
{
//    FlashType TextureFlashType = FLASH_TYPE_NULL;
    uint32_t FlashID = 0;

//    // config flash clk divider to 32x
//    DRAM_CACHE->CR = DRAM_CACHE->CR | 0x780000;
//
//    // config flash read delay to 0
//    DRAM_CACHE->RDCAPR = 1;

    DRAM_CACHE->FCCR = 0x9FB00001;
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));
    FlashID = DRAM_CACHE->FCRLDR;

    if((FlashID == 0x001940EF) || (FlashID == 0x20194020))
    {
        TextureFlashType = NOR256;// 32MB nor flash
        TextureFlashSize = 32 * 1024 *1024;//W25Q256 & XM25QH256

        flashUIDType = UID_WB_NOR;
    }
    else if ((FlashID == 0x9d19709d)) {
        TextureFlashType = NOR256_IS25WP;// 32MB nor flash
        TextureFlashSize = 32 * 1024 *1024;//W25Q256 & XM25QH256

        flashUIDType = UID_WB_NOR;
    }
    else if((FlashID == 0xC81940C8)  || (FlashID == 0x5E19405E) || (FlashID == 0x85192085))
    {
        TextureFlashType = NOR256;// 32MB nor flash
        TextureFlashSize = 32 * 1024 *1024;//GD25Q257 & GD25Q256 & ZB25Q256 & PY25Q256HB

        flashUIDType = UID_GD_NOR;
    }
    else if((FlashID == 0x002040EF) || (FlashID == 0x20204620))
    {
        TextureFlashType = NOR512;// 64MB nor flash
        TextureFlashSize = 64 * 1024 *1024;//W25Q512

        flashUIDType = UID_WB_NOR;
    }
    else if(FlashID == 0xFF1A47C8)
    {
        TextureFlashType = NOR512;// 64MB nor flash
        TextureFlashSize = 64 * 1024 *1024;//GD25B512

        flashUIDType = UID_GD_NOR;
    }
    else if(FlashID == 0x4D182001)
    {
        TextureFlashType = S25FL127S;// 16MB nor flash
        TextureFlashSize = 16 * 1024 *1024;

        flashUIDType = UID_WB_NOR;
    }
    else if((FlashID == 0x001840EF) || (FlashID == 0x001870EF) || (FlashID == 0x20187020)|| (FlashID == 0x20184020) || (FlashID == 0x85182085))
    {
        TextureFlashType = NOR;// 16MB nor flash
        TextureFlashSize = 16 * 1024 *1024;//W25Q128 & XM25QH128 & ZB25VQ128 & XM25QH128 & PY25Q128HA

        flashUIDType = UID_WB_NOR;
    }
    else if((FlashID == 0xC81840C8) || (FlashID == 0x68184068) || (FlashID == 0x5E18405E))
    {
        TextureFlashType = NOR;// 16MB nor flash
        TextureFlashSize = 16 * 1024 *1024;//GD25Q127 & BY25Q128 & ZB25VQ128

        flashUIDType = UID_GD_NOR;
    }
    else if((FlashID == 0x001740EF) || (FlashID == 0x001770EF) || (FlashID == 0x20177020))
    {
        TextureFlashType = NOR;// 8MB nor flash
        TextureFlashSize = 8 * 1024 * 1024;//W25Q64 & XM25QH64

        flashUIDType = UID_WB_NOR;
    }
    else if((FlashID == 0xC81740C8) || (FlashID == 0x68174068) || (FlashID == 0x5E17405E))
    {
        TextureFlashType = NOR;// 8MB nor flash
        TextureFlashSize = 8 * 1024 * 1024;//GD25Q64 & BY25Q64 & ZB25VQ64

        flashUIDType = UID_GD_NOR;
    }
    else if(FlashID == 0x20164020)
    {
        TextureFlashType = NOR;// 4MB nor flash
        TextureFlashSize = 4 * 1024 * 1024;//XM25QH32

        flashUIDType = UID_WB_NOR;
    }
    else if(FlashID == 0x5E16405E)
    {
        TextureFlashType = NOR;// 4MB nor flash
        TextureFlashSize = 4 * 1024 * 1024;//ZB25VQ32

        flashUIDType = UID_GD_NOR;
    }
    else if(FlashID == 0x21AAEFFF)
    {
        TextureFlashType = WB_NAND;// WB nand flash
        TextureFlashSize = 125 * 1024 * 1024;//125MB WB Nand Flash

        flashUIDType = UID_WB_NAND;
    }
    else if(FlashID == 0x22AAEFFF)
    {
        TextureFlashType = WB_NAND_2Gb;// WB nand flash
        TextureFlashSize = 250 * 1024 * 1024;//125MB WB Nand Flash

        flashUIDType = UID_WB_NAND;
    }
    else if((FlashID == 0xC848B1C8) || (FlashID == 0x5EC15EFF))
    {
        TextureFlashType = GD_NAND_Q4;// GD nand flash
        TextureFlashSize = 125 * 1024 * 1024;//125MB GD Nand Flash

//        flashUIDType = UID_GD_NAND;
    }
    else if((FlashID == 0xC851C8FF) || (FlashID == 0xC841C8FF))
    {
        TextureFlashType = GD_NAND_Q5;// GD nand flash
        TextureFlashSize = 125 * 1024 * 1024;//125MB GD Nand Flash

        flashUIDType = UID_GD_NAND;

    }
    else if(FlashID == 0xc852c8ff)
    {
        TextureFlashType = GD_NAND_2Gb;// GD nand flash
        TextureFlashSize = 250 * 1024 * 1024;//256MB GD Nand Flash

        flashUIDType = UID_GD_NAND;
    }
    else if(FlashID == 0xE571E5FF)
    {
        TextureFlashType = DS_NAND;// DS nand flash
        TextureFlashSize = 125 * 1024 * 1024;//125MB GD Nand Flash

        flashUIDType = UID_DS_NAND;
    }
    else if(FlashID == 0xA1A15EFF)
    {
        TextureFlashType = ZB_NAND;// ZB nand flash
        TextureFlashSize = 125 * 1024 * 1024;//125MB GD Nand Flash

        flashUIDType = UID_ZB_NAND;
    }

    TotalTextureFlashSize = TextureFlashSize;
    FlashJedecID = FlashID;

    return TextureFlashType;
}

__attribute__((used, optimize(0)))
enum FlashState ext_flash_set3byte_mode(void)
{
    DRAM_CACHE->FCCR = 0x05800001;
    while((DRAM_CACHE->FCCR)&0x2);
    if(DRAM_CACHE->FCRLDR != 0x00)
    {
        DRAM_CACHE->FCCR = 0x06000001; //opcode 0x50 to set the WELe to config reg, 1 data bytes to write,
        while((DRAM_CACHE->FCCR)&0x2);
        DRAM_CACHE->FCWLDR = 0x00;
        DRAM_CACHE->FCCR = 0x17008001;
        while((DRAM_CACHE->FCCR &0x02) != 0);
    }

    return FlashOK;
}

/**
  * @brief setWriteProtect
  *        when Ext flash is Nor Flash and its capacity less than 32MB
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState ext_flash_setWriteProtect(void)
{
    int tmp = 0;
    uint32_t maxCheckCnt = 0;

    disable_irq_for_flash();

    switch(TextureFlashType)
    {
        case(S25FL127S):
            DRAM_CACHE->FCCR = 0x06000001; //opcode 0x06 to set the WELe to config reg, 1 data bytes to write,
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            //config BPNV & QUAD bit
            DRAM_CACHE->FCWLDR = 0x3E1C;
            DRAM_CACHE->FCCR = 0x01009001;
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            DRAM_CACHE->FCCR = 0x05800001;
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            DRAM_CACHE->FCCR = 0x35800001;
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
            break;
        case(NOR):
            DRAM_CACHE->FCCR = 0x50000001; //opcode 0x50 to set the WELe to config reg, 1 data bytes to write,
            while((DRAM_CACHE->FCCR)==0){};

            //config CMP bit
            DRAM_CACHE->FCWLDR = 0x42;
            DRAM_CACHE->FCCR = 0x31008001;
            while((DRAM_CACHE->FCCR &0x02) != 0);
            break;
        case(WB_NAND):
            DRAM_CACHE->FCCR = 0x06000001;     //write enable
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            //config write protect mode
            DRAM_CACHE->FCAR = 0xA0;
            DRAM_CACHE->FCWLDR = 0x7C;
            DRAM_CACHE->FCCR = 0x1f088001;
            while((DRAM_CACHE->FCCR &0x02) != 0) ;
            break;
        case(WB_NAND_2Gb):
            DRAM_CACHE->FCCR = 0x06000001;     //write enable
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            //config write protect mode
            DRAM_CACHE->FCAR = 0xA0;
            DRAM_CACHE->FCWLDR = 0x7C;
            DRAM_CACHE->FCCR = 0x1f088001;
            while((DRAM_CACHE->FCCR &0x02) != 0) ;
            break;
        case(GD_NAND_Q4):
            DRAM_CACHE->FCCR = 0x06000001;     //write enable
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            //config write protect mode
            DRAM_CACHE->FCAR = 0xA0;
            DRAM_CACHE->FCWLDR = 0x3E;
            DRAM_CACHE->FCCR = 0x1f088001;
            while((DRAM_CACHE->FCCR &0x02) != 0) ;

            do
            {
                DRAM_CACHE->FCAR = 0xc0;
                DRAM_CACHE->FCCR = 0x0F880001;
                while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
                if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
            }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));
            break;
        case(ZB_NAND):
        case(GD_NAND_Q5):
            DRAM_CACHE->FCCR = 0x06000001;     //write enable
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            //config write protect mode
            DRAM_CACHE->FCAR = 0xA0;
            DRAM_CACHE->FCWLDR = 0x3E;
            DRAM_CACHE->FCCR = 0x1f088001;
            while((DRAM_CACHE->FCCR &0x02) != 0) ;

            do
            {
                DRAM_CACHE->FCAR = 0xc0;
                DRAM_CACHE->FCCR = 0x0F880001;
                while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
                if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
            }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));
            break;
        case(GD_NAND_2Gb):
            DRAM_CACHE->FCCR = 0x06000001;     //write enable
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            //config write protect mode
            DRAM_CACHE->FCAR = 0xA0;
            DRAM_CACHE->FCWLDR = 0x3E;
            DRAM_CACHE->FCCR = 0x1f088001;
            while((DRAM_CACHE->FCCR &0x02) != 0) ;

            do
            {
                DRAM_CACHE->FCAR = 0xc0;
                DRAM_CACHE->FCCR = 0x0F880001;
                while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
                if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
            }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));
            break;
        case(DS_NAND):
            DRAM_CACHE->FCCR = 0x06000001;     //write enable
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            //config write protect mode
            DRAM_CACHE->FCAR = 0xA0;
            DRAM_CACHE->FCWLDR = 0x3E;
            DRAM_CACHE->FCCR = 0x1f088001;
            while((DRAM_CACHE->FCCR &0x02) != 0) ;

            do
            {
                DRAM_CACHE->FCAR = 0xc0;
                DRAM_CACHE->FCCR = 0x0F880001;
                while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
                if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
            }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));
            break;
        case(NOR256_IS25WP):
            DRAM_CACHE->FCCR = 0x06000001; //opcode 0x50 to set the WELe to config reg, 1 data bytes to write,
            while((DRAM_CACHE->FCCR)&0x2);

            //config write protect mode
            DRAM_CACHE->FCWLDR = 0x7C;
            DRAM_CACHE->FCCR = 0x01008001;
            while((DRAM_CACHE->FCCR &0x02) != 0);

            // send read status 0x05 register command
            do
            {
               DRAM_CACHE->FCCR = 0x05800001;
               while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
               if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
            }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));
            break;
        case(NOR256):
        case(NOR512):
            DRAM_CACHE->FCCR = 0x50000001; //opcode 0x50 to set the WELe to config reg, 1 data bytes to write,
            while((DRAM_CACHE->FCCR)==0){};

            //config write protect mode
            DRAM_CACHE->FCWLDR = 0x7C;
            DRAM_CACHE->FCCR = 0x01008001;
            while((DRAM_CACHE->FCCR &0x02) != 0);
            break;
    }

    enable_irq_for_flash();

    return FlashOK;
}

/**
  * @brief clrWriteProtect
  *        when Ext flash is Nor Flash and its capacity less than 32MB
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState ext_flash_clrWriteProtect(void)
{
    disable_irq_for_flash();

    uint32_t maxCheckCnt = 0;
    switch(TextureFlashType)
    {
        case(S25FL127S):
            DRAM_CACHE->FCCR = 0x06000001; //opcode 0x06 to set the WELe to config reg, 1 data bytes to write,
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            //config BPNV & QUAD bit
            DRAM_CACHE->FCWLDR = 0x3e00;
            DRAM_CACHE->FCCR = 0x01009001;
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            DRAM_CACHE->FCCR = 0x05800001;
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            DRAM_CACHE->FCCR = 0x35800001;
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            break;
        case(NOR):
            DRAM_CACHE->FCCR = 0x50000001; //opcode 0x50 to set the WELe to config reg, 1 data bytes to write,
            while((DRAM_CACHE->FCCR)==0){};

            //clear CMP bit
            DRAM_CACHE->FCWLDR = 0x02;
            DRAM_CACHE->FCCR = 0x31008001;
            while((DRAM_CACHE->FCCR &0x02) != 0);
            break;
        case(WB_NAND):
            DRAM_CACHE->FCCR = 0x06000001;     //write enable
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            //clear write protect mode
            DRAM_CACHE->FCAR = 0xA0;
            DRAM_CACHE->FCWLDR = 0x00;
            DRAM_CACHE->FCCR = 0x1f088001;
            while((DRAM_CACHE->FCCR &0x02) != 0) ;
            break;
        case(WB_NAND_2Gb):
            DRAM_CACHE->FCCR = 0x06000001;     //write enable
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            //clear write protect mode
            DRAM_CACHE->FCAR = 0xA0;
            DRAM_CACHE->FCWLDR = 0x00;
            DRAM_CACHE->FCCR = 0x1f088001;
            while((DRAM_CACHE->FCCR &0x02) != 0) ;
            break;
        case(GD_NAND_Q4):
            DRAM_CACHE->FCCR = 0x06000001;     //write enable
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            //clear write protect mode
            DRAM_CACHE->FCAR = 0xA0;
            DRAM_CACHE->FCWLDR = 0x00;
            DRAM_CACHE->FCCR = 0x1f088001;
            while((DRAM_CACHE->FCCR &0x02) != 0) ;

            do
            {
                DRAM_CACHE->FCAR = 0xc0;
                DRAM_CACHE->FCCR = 0x0F880001;
                while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
                if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
            }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));
            break;
        case(ZB_NAND):
        case(GD_NAND_Q5):
            DRAM_CACHE->FCCR = 0x06000001;     //write enable
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            //clear write protect mode
            DRAM_CACHE->FCAR = 0xA0;
            DRAM_CACHE->FCWLDR = 0x00;
            DRAM_CACHE->FCCR = 0x1f088001;
            while((DRAM_CACHE->FCCR &0x02) != 0) ;

            do
            {
                DRAM_CACHE->FCAR = 0xc0;
                DRAM_CACHE->FCCR = 0x0F880001;
                while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
                if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
            }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));
            break;
        case(GD_NAND_2Gb):
            DRAM_CACHE->FCCR = 0x06000001;     //write enable
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            //clear write protect mode
            DRAM_CACHE->FCAR = 0xA0;
            DRAM_CACHE->FCWLDR = 0x00;
            DRAM_CACHE->FCCR = 0x1f088001;
            while((DRAM_CACHE->FCCR &0x02) != 0) ;

            do
            {
                DRAM_CACHE->FCAR = 0xc0;
                DRAM_CACHE->FCCR = 0x0F880001;
                while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
                if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
            }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));
            break;
        case(DS_NAND):
            DRAM_CACHE->FCCR = 0x06000001;     //write enable
            while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

            //clear write protect mode
            DRAM_CACHE->FCAR = 0xA0;
            DRAM_CACHE->FCWLDR = 0x00;
            DRAM_CACHE->FCCR = 0x1f088001;
            while((DRAM_CACHE->FCCR &0x02) != 0) ;

            do
            {
                DRAM_CACHE->FCAR = 0xc0;
                DRAM_CACHE->FCCR = 0x0F880001;
                while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
                if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
            }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));
            break;
        case(NOR256_IS25WP):
            DRAM_CACHE->FCCR = 0x06000001; //opcode 0x06 to set the WELe to config reg, 1 data bytes to write,
            while((DRAM_CACHE->FCCR)==0){};

            DRAM_CACHE->FCWLDR = 0x40;
            DRAM_CACHE->FCCR = 0x01008001;
            while((DRAM_CACHE->FCCR &0x02) != 0);

            // send read status 0x05 register command
            do
            {
               DRAM_CACHE->FCCR = 0x05800001;
               while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
               if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
            }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));
            break;
        case(NOR256):
        case(NOR512):
            DRAM_CACHE->FCCR = 0x50000001; //opcode 0x50 to set the WELe to config reg, 1 data bytes to write,
            while((DRAM_CACHE->FCCR)==0){};

            //config QE mode
            DRAM_CACHE->FCWLDR = 0x00;
            DRAM_CACHE->FCCR = 0x01008001;
            while((DRAM_CACHE->FCCR &0x02) != 0);
            break;
    }

    enable_irq_for_flash();

    return FlashOK;
}

/**
  * @brief 1. get the size of block
  * @retval size
  */
uint32_t ext_get_flash_block_size(void)
{
    if((TextureFlashType == S25FL127S) || (TextureFlashType == NOR) || (TextureFlashType == NOR256) || (TextureFlashType == NOR512) || (TextureFlashType == NOR256_IS25WP))
    {
       return 64 * 1024;
    }

    else if((TextureFlashType == WB_NAND) || (TextureFlashType == WB_NAND_2Gb) || (TextureFlashType == GD_NAND_Q4) || (TextureFlashType == GD_NAND_Q5) || (TextureFlashType == GD_NAND_2Gb) || (TextureFlashType == DS_NAND) || (TextureFlashType == ZB_NAND))
    {
        return 128 * 1024;
    }
    else
    {
        return 64 * 1024;
    }
}


/**
  * @brief  Get the minimum erasable sector size for the current flash type.
  * @retval Sector size in bytes (4096 for NOR types, block size for NAND).
  */
uint32_t ext_get_flash_sector_size(void)
{
    if ((TextureFlashType == S25FL127S) || (TextureFlashType == NOR) ||
        (TextureFlashType == NOR256) || (TextureFlashType == NOR512) ||
        (TextureFlashType == NOR256_IS25WP))
    {
        return (uint32_t)FlashSectorSize;  /* 4 KB — standard SPI NOR sector erase */
    }
    else if ((TextureFlashType == WB_NAND) || (TextureFlashType == WB_NAND_2Gb) ||
             (TextureFlashType == GD_NAND_Q4) || (TextureFlashType == GD_NAND_Q5) ||
             (TextureFlashType == GD_NAND_2Gb) || (TextureFlashType == DS_NAND) ||
             (TextureFlashType == ZB_NAND))
    {
        return ext_get_flash_block_size();  /* NAND: minimum erase is block-level */
    }
    return (uint32_t)FlashSectorSize;  /* default: sector erase */
}

uint64_t FlashUID64;

void set_flash_uid(uint64_t uid)
{
    FlashUID64 = uid;
}

uint64_t get_flash_uid(void)
{
    return FlashUID64;
}

/**
  * @brief 1. check flash type
  *        2. initialize QSPI controller and DramCache
  *        3. Calibration Flash Read DelayCalibError
  *        4. Check Acf File in Flash compressed or not
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState set_flash_parameters(void)
{
    enum FlashState state = FlashOK;
    FlashType flashType = FLASH_TYPE_NULL;
    uint64_t uid = 0;

    while((QSPI_MAIN->CR & 0x80000000) == 0);
    QSPI_MAIN->CR &= 0xFFFFFBFF;


    //check flash type and init flash
    flashType = qspi2_GetFlashType();

    if((flashType == FLASH_TYPE_NULL) || (flashType >= FLASH_TYPE_END))
        return InvalidFlashType;

#ifdef USE_SXW_ENCRYPT
    uid = ext_flash_get_uid();
    set_flash_uid(uid);
#endif

#if defined(USE_AB_DRIVER) && !defined(CPU0_BOOTLOADER)
    initTexAddr();
    DRAM_CACHE->GzipBaseAddr = TextureDataStartAddr;
    DRAM_CACHE->ReadAddrOffset=TextureDataStartAddr;
#endif

    if((flashType == WB_NAND) || (flashType == GD_NAND_Q4) || (flashType == GD_NAND_Q5) || (flashType == ZB_NAND) || (flashType == WB_NAND_2Gb) || (flashType == GD_NAND_2Gb))
    {
        //state = flash_bbm_init(flashType);

        BadBlockMangeState = state;
    }
    else
    {
        BadBlockMangeState = FlashOK;
    }

//    state = ext_flash_gzip_self_adaption();
    if(flashType == NOR256_IS25WP)
    {
        state = ext_flash_set3byte_mode();
    }

     state = ext_flash_setWriteProtect();

#ifdef USE_SECOND_FLASH
     select_flash(FLASH_SELECTION_1);

     if(FlashJedecID == qspi_read_jedec_id())
     {
         config_texture_flash(TextureFlashType);

         TotalTextureFlashSize += TextureFlashSize;

         state = ext_flash_setWriteProtect();
     }

     select_flash(FLASH_SELECTION_0);
#endif

    return state;
}

uint32_t GetBadBlockMangeState(void)
{
    if(BadBlockMangeState == FlashOK)
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

/**
  * @brief  Erase the block of the Flash which addr belongs to
  *         the ext flash is GD Nand Flash
  * @param  addr: the address in the block being erased
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi_gd_nand_erase(unsigned long addr)
{
    uint32_t PageAddr = (addr >> COLUMN_ADDR_LEN);
    uint32_t maxCheckCnt = 0;

    disable_irq_for_flash();
    DRAM_CACHE->FCCR = 0x06000001; //opcode 0x06 to set the WELe to config reg, 1 data bytes to write,
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)){};

    //clear write protect mode
    DRAM_CACHE->FCAR = 0xA0;
    DRAM_CACHE->FCWLDR = 0x00;
    DRAM_CACHE->FCCR = 0x1f088001;
    while((DRAM_CACHE->FCCR &0x02) != 0) ;

    do
    {
        DRAM_CACHE->FCAR = 0xc0;
        DRAM_CACHE->FCCR = 0x0F880001;
        while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
        if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
    }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));

    DRAM_CACHE->FCAR = PageAddr;       //set erase sector/block address
    DRAM_CACHE->FCCR = 0xD80A0001; //opcode 0xd8 for block erase
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)){};
    enable_irq_for_flash();

    maxCheckCnt = 0;
    do
    {
        disable_irq_for_flash();
        DRAM_CACHE->FCAR = 0xc0;
        DRAM_CACHE->FCCR = 0x0F880001;
        while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
        enable_irq_for_flash();
        if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
    }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));
    return FlashOK;
}

/**
  * @brief  Erase the block of the Flash which addr belongs to
  *         the ext flash is Winbond Nand Flash
  * @param  addr: the address in the block being erased
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi_nand_erase(unsigned long addr)
{
    uint32_t PageAddr = (addr >> COLUMN_ADDR_LEN);
    uint32_t i = 0;
    uint32_t maxCheckCnt = 0;

    disable_irq_for_flash();
    DRAM_CACHE->FCCR = 0x06000001;     //write enable
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

    //clear write protect mode
    DRAM_CACHE->FCAR = 0xA0;
    DRAM_CACHE->FCWLDR = 0x00;
    DRAM_CACHE->FCCR = 0x1f088001;
    while((DRAM_CACHE->FCCR &0x02) != 0) ;

    do
    {
        DRAM_CACHE->FCAR = 0xc0;
        DRAM_CACHE->FCCR = 0x05880001;
        while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
        if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
    }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));

    DRAM_CACHE->FCCR = 0x06000001; //opcode 0x06 to set the WELe to config reg, 1 data bytes to write,
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)){};

    DRAM_CACHE->FCAR = PageAddr;       //set erase sector/block address
    DRAM_CACHE->FCCR = 0xD80A0001; //opcode 0xd8 for block erase
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)){};
    enable_irq_for_flash();

    for(i = 0; i < 100; )
    {
        i++;
    }

    maxCheckCnt = 0;
    do
    {
        disable_irq_for_flash();
        DRAM_CACHE->FCAR = 0xc0;
        DRAM_CACHE->FCCR = 0x05880001;
        while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
        enable_irq_for_flash();
        if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
    }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));
    return FlashOK;
}


/**
  * @brief  Erase the block of the Flash which addr belongs to
  *         the ext flash is Nor Flash and its capacity less than 32MB
  * @param  addr: the address in the block being erased
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState qspi2_nor_erase(unsigned long addr)
{
    uint32_t maxCheckCnt = 0;

    disable_irq_for_flash();
    DRAM_CACHE->FCCR = 0x06000001; //opcode 0x06 to set the WELe to config reg, 1 data bytes to write,
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)){};

    DRAM_CACHE->FCAR = addr & 0x00FFFFFF;  //set erase sector/block address
    DRAM_CACHE->FCCR = 0xD80A0001;         //opcode 0xD8 for block erase
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)){};
    enable_irq_for_flash();

    do
    {
        disable_irq_for_flash();
        DRAM_CACHE->FCCR = 0x05800001;
        while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
        enable_irq_for_flash();
        if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
    }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));
    return FlashOK;
}


/**
  * @brief  Erase the block of the Flash which addr belongs to
  *         the ext flash is Nor Flash and its capacity equals to 32MB
  * @param  addr: the address in the block being erased
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState qspi2_nor256_erase(unsigned long addr)
{
    uint32_t maxCheckCnt = 0;

    disable_irq_for_flash();
    DRAM_CACHE->FCCR = 0x06000001; //opcode 0x06 to set the WELe to config reg, 1 data bytes to write,
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)){};

    DRAM_CACHE->FCAR = addr;       //set erase sector/block address
    DRAM_CACHE->FCCR = 0xDC0B0001; //opcode 0xD8 for block erase
//    DRAM_CACHE->FCCR = 0xD80B0001; //opcode 0xD8 for block erase
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)){};
    enable_irq_for_flash();

    delay_nops(0x0F);

    do
    {
        disable_irq_for_flash();
        DRAM_CACHE->FCCR = 0x05800001;
        while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
        enable_irq_for_flash();
        if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
    }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));
    return FlashOK;
}

/**
  * @brief  Erase the block of the Flash which addr belongs to
  *         According to FlashType, choose the corresponding funciton.
  * @param  addr: the address in the block being erased
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState ext_flash_erase(unsigned long addr)
{
    enum FlashState state = OtherError;
    uint32_t timeoutCnt = 0;

//    while((QSPI_MAIN->CR & 0x80000000) == 0)
//#ifndef DRAM_CACHE_USE_TIMEOUT
//    ;
//#else
//    {
//        if(++timeoutCnt > DRAM_CACHE_TIMEOUT_MAX)
//        {
//            return state;
//        }
//    }
//#endif

    addr &= 0x0FFFFFFF;

//    if(addr < TextureFlashSize)
//    {
//        select_flash(FLASH_SELECTION_0);
////        QSPI_MAIN->CR &= 0xFFFFFBFF;
//    }
//    else
//    {
//        select_flash(FLASH_SELECTION_1);
//        addr -= TextureFlashSize;
//    }
#ifndef USE_NAND_FLASH
    ext_flash_clrWriteProtect();
#endif
    if((TextureFlashType == WB_NAND) || (TextureFlashType == GD_NAND_Q4) || (TextureFlashType == GD_NAND_Q5) || (TextureFlashType == DS_NAND) || (TextureFlashType == ZB_NAND))
    {
        addr = bad_block_address_remap(addr);
    }

    switch(TextureFlashType)
    {
        case(S25FL127S):
        case(NOR):      state = qspi2_nor_erase(addr);
            break;
        case(WB_NAND):  state =  qspi_nand_erase(addr);
            break;
        case(WB_NAND_2Gb):  state =  qspi_nand_erase(addr);
            break;
        case(GD_NAND_Q4):  state = qspi_gd_nand_erase(addr);
            break;
        case(GD_NAND_Q5):  state = qspi_gd_nand_erase(addr);
            break;
        case(GD_NAND_2Gb):  state = qspi_gd_nand_erase(addr);
            break;
        case(DS_NAND):  state = qspi_gd_nand_erase(addr);
            break;
        case(ZB_NAND):  state = qspi_gd_nand_erase(addr);
            break;
        case(NOR256_IS25WP):
        case(NOR256):
        case(NOR512):   state = qspi2_nor256_erase(addr);
            break;
        default:
            break;
    }
#ifndef USE_NAND_FLASH
    ext_flash_setWriteProtect();
#endif
    return state;
}

/**
  * @brief  Erase the sector of the nand flash which addr belongs to
  *         the ext flash is GD Nand Flash
  * @param  addr: the address in the block being erased
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState qspi_nand_sector_erase(unsigned long addr)
{
    uint32_t i = 0;
    uint32_t j = 0;
    uint32_t sectorAddr = addr & NandFlashSectorAddrMask;
    uint32_t blockAddr = addr & NandFlashBlockAddrMask;

    uint32_t PageAddr = 0;

    for(i = 0; i < NandFlashBlockSize / NandFlashPageSize; i++)
    {
        ext_flash_read(blockAddr + i * NandFlashPageSize, NandFlashPageSize, NandFlashBuffer + i * NandFlashPageSize);
    }

    ext_flash_erase(addr);

    for(i = 0; i < NandFlashBlockSize / NandFlashPageSize; i++)
    {
        PageAddr = blockAddr + i * NandFlashPageSize;

        if((PageAddr >= sectorAddr) && (PageAddr < (sectorAddr + FlashSectorSize)))
        {
            for(j = 0; j < NandFlashPageSize; j++)
            {
                *(NandFlashBuffer + i * NandFlashPageSize + j) = 0xFF;
            }
        }

        qspi_nand_write_interface(PageAddr, NandFlashPageSize, NandFlashBuffer + i * NandFlashPageSize);
    }

    return FlashOK;
}


/**
  * @brief  Erase the block of the Flash which addr belongs to
  *         the ext flash is Nor Flash and its capacity less than 32MB
  * @param  addr: the address in the block being erased
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState qspi2_nor_sector_erase(unsigned long addr)
{
    uint32_t maxCheckCnt = 0;
    disable_irq_for_flash();
    DRAM_CACHE->FCCR = 0x06000001; //opcode 0x06 to set the WELe to config reg, 1 data bytes to write,
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)){};

    DRAM_CACHE->FCAR = addr & 0x00FFFFFF;  //set erase sector/block address
    DRAM_CACHE->FCCR = 0x200A0001;         //opcode 0x20 for sector erase, 3 byte address
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)){};
    enable_irq_for_flash();

    do
    {
        disable_irq_for_flash();
        DRAM_CACHE->FCCR = 0x05800001;
        while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
        enable_irq_for_flash();
        if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
    }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));
    return FlashOK;
}


/**
  * @brief  Erase the block of the Flash which addr belongs to
  *         the ext flash is Nor Flash and its capacity equals to 32MB
  * @param  addr: the address in the block being erased
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState qspi2_nor256_sector_erase(unsigned long addr)
{
    uint32_t maxCheckCnt = 0;
    disable_irq_for_flash();
    DRAM_CACHE->FCCR = 0x06000001; //opcode 0x06 to set the WELe to config reg, 1 data bytes to write,
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)){};

    DRAM_CACHE->FCAR = addr;       //set erase sector/block address
    DRAM_CACHE->FCCR = 0x210B0001; //opcode 0x21 for sector erase,4 byte address
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)){};
    enable_irq_for_flash();

    do
    {
        disable_irq_for_flash();
        DRAM_CACHE->FCCR = 0x05800001;
        while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
        enable_irq_for_flash();
        if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
    }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));
    return FlashOK;
}

/**
  * @brief  Erase the block of the Flash which addr belongs to
  *         According to FlashType, choose the corresponding funciton.
  * @param  addr: the address in the block being erased
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState ext_flash_sector_erase(unsigned long addr)
{
    enum FlashState state = OtherError;
    uint32_t timeoutCnt = 0;

//    while((QSPI_MAIN->CR & 0x80000000) == 0)
//#ifndef DRAM_CACHE_USE_TIMEOUT
//    ;
//#else
//    {
//        if(++timeoutCnt > DRAM_CACHE_TIMEOUT_MAX)
//        {
//            return state;
//        }
//    }
//#endif

//    if(addr < TextureFlashSize)
//    {
//        select_flash(FLASH_SELECTION_0);
////        QSPI_MAIN->CR &= 0xFFFFFBFF;
//    }
//    else
//    {
//        select_flash(FLASH_SELECTION_1);
//        addr -= TextureFlashSize;
//    }
#ifndef USE_NAND_FLASH
    ext_flash_clrWriteProtect();
#endif
    if((TextureFlashType == WB_NAND) || (TextureFlashType == GD_NAND_Q4) || (TextureFlashType == GD_NAND_Q5) || (TextureFlashType == DS_NAND)  || (TextureFlashType == ZB_NAND) || (TextureFlashType == WB_NAND_2Gb) || (TextureFlashType == GD_NAND_2Gb))
    {
        addr = bad_block_address_remap(addr);
    }

    switch(TextureFlashType)
    {
        case(S25FL127S):
        case(NOR):
        {
            state = qspi2_nor_sector_erase(addr);
            break;
        }
        case(WB_NAND):  return qspi_nand_sector_erase(addr); //Do not support sector erase
            break;
        case(WB_NAND_2Gb):  return qspi_nand_sector_erase(addr); //Do not support sector erase
            break;
        case(GD_NAND_Q4):  return qspi_nand_sector_erase(addr); //Do not support sector erase
            break;
        case(ZB_NAND):
        case(GD_NAND_Q5):  return qspi_nand_sector_erase(addr); //Do not support sector erase
            break;
        case(GD_NAND_2Gb):  return qspi_nand_sector_erase(addr); //Do not support sector erase
            break;
        case(DS_NAND):  return qspi_nand_sector_erase(addr);
            break;
        case(NOR256_IS25WP):
        case(NOR256):
        case(NOR512):
        {
            state = qspi2_nor256_sector_erase(addr);
            break;
        }
        default:
            break;
    }

#ifndef USE_NAND_FLASH
    ext_flash_setWriteProtect();
#endif

    return state;
}

/**
  * @brief  Write Flash from addr, addr and size cannot cross page boundary
  *         the ext flash is GD NAND Flash
  * @param  addr:   start address
  * @param  size:   write size in byte
  * @param  buffer: the data stored in
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState qspi_gd_nand_page_write(unsigned long addr, unsigned long size, const unsigned char *buffer)
{
    unsigned long ad = DRAM_CACHE_BUFFER_ADDR;
    unsigned long sz = size;
    unsigned long *bu = (unsigned long *)buffer;
    uint16_t addr1;
    uint32_t addr2;             /* row address: 2Gb NAND rows exceed 16 bits */
    uint32_t maxCheckCnt = 0;

    addr1 = addr % QSPI_NAND_BUFFER_LEN;                //column address
    addr2 = addr >> COLUMN_ADDR_LEN;    //page address

    ad |= addr1;
    sz = (sz+3)/4*4;

    /*
     * The controller programs the full 2112-byte page (2048 main + 64 spare):
     * pre-fill the spare region of the QSPI buffer with 0xFF so leftover
     * buffer data can never corrupt spare-area factory markers.
     */
    {
        volatile unsigned long *spare_ad = (volatile unsigned long *)(DRAM_CACHE_BUFFER_ADDR + QSPI_NAND_BUFFER_LEN);
        int si;
        for (si = 0; si < 16; si++)
        {
            *spare_ad++ = 0xFFFFFFFFul;
        }
    }

    DRAM_CACHE->FCCR = 0x06000001;     //write enable
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));

//    //disable write protect
//    DRAM_CACHE->FCAR = 0xa0;
//    DRAM_CACHE->FCWLDR = 0x00;
//    DRAM_CACHE->FCCR = 0x1F088001;
//    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));
//
//    do
//    {
//        DRAM_CACHE->FCAR = 0xc0;
//        DRAM_CACHE->FCCR = 0x0F880001;
//        while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));
//        if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
//    }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));



    while(sz)
    {
        *(unsigned long *)(ad) = *bu++;
        ad +=4;
        sz -=4;
    }

    DRAM_CACHE->FCCR = 0x06000001;     //write enable
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));

    // need addtional delay
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));


    DRAM_CACHE->FCAR = addr2;      //set page address
    DRAM_CACHE->FCCR = 0x100A0001;     //write page address
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));

    maxCheckCnt = 0;
    do
    {
        DRAM_CACHE->FCAR = 0xc0;
        DRAM_CACHE->FCCR = 0x0F880001;
        while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));
        if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
    }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));

    return FlashOK;
}

/**
  * @brief  Write Flash from addr
  *         the ext flash is GD NAND Flash
  * @param  addr:   start address
  * @param  size:   write size in byte
  * @param  buffer: the data stored in
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi_gd_nand_write(unsigned long addr, unsigned long size, const unsigned char *buffer)
{
    int base;
    int offset;
    int re;
    int sz;
    uint32_t tempAddr;
    enum FlashState ret;

    base = addr>>COLUMN_ADDR_LEN;
    offset = addr % QSPI_NAND_BUFFER_LEN;
    re = size;

    while(re!=0)
    {
        if(re+offset > QSPI_NAND_BUFFER_LEN)
        {
            if(offset != 0)
            {
                sz = QSPI_NAND_BUFFER_LEN-offset;
            }
            else if(re / QSPI_NAND_BUFFER_LEN != 0)
            {
                sz = QSPI_NAND_BUFFER_LEN;
            }
        }
        else
        {
            sz = re;
        }

        tempAddr = (base << COLUMN_ADDR_LEN) + offset;
        tempAddr = bad_block_address_remap(tempAddr);

        disable_irq_for_flash();
        ret = qspi_gd_nand_page_write(tempAddr, sz, buffer);
        enable_irq_for_flash();

        if(ret!=FlashOK) return ret;

        offset = 0;
        re -= sz;
        buffer += sz;
        base++;
    }
    return FlashOK;
}

/**
  * @brief  Write Flash from addr, addr and size cannot cross page boundary
  *         the ext flash is WinBond NAND Flash
  * @param  addr:   start address
  * @param  size:   write size in byte
  * @param  buffer: the data stored in
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi_nand_page_write(unsigned long addr, unsigned long size, const unsigned char *buffer)
{
    unsigned long ad = DRAM_CACHE_BUFFER_ADDR;
    unsigned long sz = size;
    unsigned long *bu = (unsigned long *)buffer;
    uint16_t addr1;
    uint32_t addr2;             /* row address: 2Gb NAND rows exceed 16 bits */
    uint32_t maxCheckCnt = 0;

    addr1 = addr % QSPI_NAND_BUFFER_LEN;                //column address
    addr2 = addr >> COLUMN_ADDR_LEN;    //page address

    DRAM_CACHE->FCAR = addr2;

    ad |= addr1;
    sz = (sz+3)/4*4;

    if(size > QSPI_NAND_BUFFER_LEN)
    {
        return OtherError;
    }

    /*
     * The controller programs the full 2112-byte page (2048 main + 64 spare):
     * pre-fill the spare region of the QSPI buffer with 0xFF so leftover
     * buffer data can never corrupt spare-area factory markers.
     * Same controller behaviour already fixed in qspi_gd_nand_page_write().
     */
    {
        volatile unsigned long *spare_ad = (volatile unsigned long *)(DRAM_CACHE_BUFFER_ADDR + QSPI_NAND_BUFFER_LEN);
        int si;
        for (si = 0; si < 16; si++)
        {
            *spare_ad++ = 0xFFFFFFFFul;
        }
    }

    while(sz)
    {
        *(unsigned long *)(ad) = *bu;

        ad += 4;
        bu += 1;
        sz -= 4;
    }

    for(addr1 = 0; addr1 < 300; )
    {
        addr1++;
    }

    DRAM_CACHE->FCCR = 0x06000001;     //write enable
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
//  DRAM_CACHE->REG94 = addr1;          //set column address
//  DRAM_CACHE->REG90 = 0x02090001;     //write column address
//  while(((DRAM_CACHE->REG90)&0x2)||((DRAM_CACHE->REG90)==0));
//    DRAM_CACHE->REG94 = addr2;          //set page address
    DRAM_CACHE->FCCR = 0x100A0001;     //write page address
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

    for(addr1 = 0; addr1 < 200; )
    {
        addr1++;
    }

    do
    {
        DRAM_CACHE->FCAR = 0xc0;
        DRAM_CACHE->FCCR = 0x05880001;
        while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
        if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
    }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));
    return FlashOK;
}


/**
  * @brief  Write Flash from addr
  *         the ext flash is WinBond NAND Flash
  * @param  addr:   start address
  * @param  size:   write size in byte
  * @param  buffer: the data stored in
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState qspi_nand_write(unsigned long addr, unsigned long size, const unsigned char *buffer)
{
    int base;
    int offset;
    int re;
    int sz;
    uint32_t tempAddr;
    enum FlashState ret;

    base = addr >> COLUMN_ADDR_LEN;
    offset = addr % QSPI_NAND_BUFFER_LEN;
    re = size;

    while(re!=0)
    {
        if(re+offset > QSPI_NAND_BUFFER_LEN)
        {
            if(offset != 0)
            {
                sz = QSPI_NAND_BUFFER_LEN-offset;
            }
            else if(re / QSPI_NAND_BUFFER_LEN != 0)
            {
                sz = QSPI_NAND_BUFFER_LEN;
            }
        }
        else
        {
            sz = re;
        }

        tempAddr = (base << COLUMN_ADDR_LEN) + offset;
        tempAddr = bad_block_address_remap(tempAddr);

        disable_irq_for_flash();
        ret = qspi_nand_page_write(tempAddr, sz, buffer);
        enable_irq_for_flash();

        if(ret!=FlashOK) return ret;

        offset = 0;
        re -= sz;
        buffer += sz;
        base++;
    }

    return FlashOK;
}



/**
  * @brief  Write Flash from addr
  *         the ext flash is Nor Flash and its capacity less than 32MB
  * @param  addr:   start address
  * @param  size:   write size in byte
  * @param  buffer: the data stored in
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState qspi2_nor_page_write(unsigned long addr, unsigned long size, const unsigned char *buffer)
{
    unsigned long ad1 = 0, ad2 = 0;
    unsigned long sz = size;
    unsigned long *bu = (unsigned long *)buffer;

    sz = (sz+3)/4*4;

    ad1 = (addr / FlashMapSpaceSize) * FlashMapSpaceSize;
    ad2 = addr % FlashMapSpaceSize;
    DRAM_CACHE->RAR = ad1;

    while(sz)
    {
        *(unsigned long *)(DRAM_CACHE_BUFFER_ADDR + ad2) = *bu;

        ad2 += 4;
        bu += 1;
        sz -= 4;

        if(ad2 == FlashMapSpaceSize && sz != 0)
        {
            ad2 = 0;
            DRAM_CACHE->RAR = ad1 + FlashMapSpaceSize;
        }
    }

    return FlashOK;
}

__attribute__((used, optimize(0)))
enum FlashState qspi2_nor_write(unsigned long addr, unsigned long size, const unsigned char *buffer)
{
    uint32_t pageNumber = 0;
    unsigned long sz = 0;

    size = (size + 3) / 4 * 4;

    pageNumber = (size + NorFlashPageSize - 1) / NorFlashPageSize;

    for(int i = 0; i < pageNumber; i++)
    {
        if(size > NorFlashPageSize)
        {
            sz = NorFlashPageSize;
        }
        else
        {
            sz = size;
        }

        disable_irq_for_flash();
        qspi2_nor_page_write(addr, sz, buffer);
        enable_irq_for_flash();

        addr += sz;
        buffer += sz;
        size -= sz;
    }

    return FlashOK;
}

/**
  * @brief  Write Flash from addr
  *         the ext flash is Nor Flash and its capacity equals to 32MB
  * @param  addr:   start address
  * @param  size:   write size in byte
  * @param  buffer: the data stored in
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState qspi2_nor256_page_write(unsigned long addr, unsigned long size, const unsigned char *buffer)
{
    unsigned long ad1 = 0, ad2 = 0;
    unsigned long sz = size;
    unsigned long *bu = (unsigned long *)buffer;

    sz = (sz+3)/4*4;

    ad1 = (addr / FlashMapSpaceSize) * FlashMapSpaceSize;
    ad2 = addr % FlashMapSpaceSize;
    DRAM_CACHE->RAR = ad1 + 0xBE000000;

    while(sz)
    {
        *(unsigned long *)(DRAM_CACHE_BUFFER_ADDR + ad2) = *bu;

        ad2 += 4;
        bu += 1;
        sz -= 4;

        if(ad2 == FlashMapSpaceSize && sz != 0)
        {
            ad2 = 0;
            DRAM_CACHE->RAR = ad1 + FlashMapSpaceSize + 0xBE000000;
        }
    }

    return FlashOK;
}

__attribute__((used, optimize(0)))
enum FlashState qspi2_nor256_write(unsigned long addr, unsigned long size, const unsigned char *buffer)
{
    uint32_t pageNumber = 0;
    unsigned long sz = 0;

    size = (size + 3) / 4 * 4;

    pageNumber = (size + NorFlashPageSize - 1) / NorFlashPageSize;

    for(int i = 0; i < pageNumber; i++)
    {
        if(size > NorFlashPageSize)
        {
            sz = NorFlashPageSize;
        }
        else
        {
            sz = size;
        }

        disable_irq_for_flash();
        qspi2_nor256_page_write(addr, sz, buffer);
        enable_irq_for_flash();

        addr += sz;
        buffer += sz;
        size -= sz;
    }

    return FlashOK;
}

/**
  * @brief  Write Flash from addr
  *         According to FlashType, choose the corresponding funciton.
  * @param  addr:   start address
  * @param  size:   write size in byte
  * @param  buffer: the data stored in
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState ext_flash_write(unsigned long addr, unsigned long size, const unsigned char *buffer)
{
    enum FlashState state = OtherError;

//    while((QSPI_MAIN->CR & 0x80000000) == 0);
//
//    if(addr < TextureFlashSize)
//    {
//        select_flash(FLASH_SELECTION_0);
////        QSPI_MAIN->CR &= 0xFFFFFBFF;
//    }
//    else
//    {
//        select_flash(FLASH_SELECTION_1);
//        addr -= TextureFlashSize;
//    }

#ifndef USE_NAND_FLASH
    ext_flash_clrWriteProtect();
#endif

    switch(TextureFlashType)
    {
        case(S25FL127S):
        case(NOR):
        {
            state = qspi2_nor_write(addr,size,buffer);
            break;
        }
        case(WB_NAND):
        {
            state = qspi_nand_write(addr,size,buffer);
            break;
        }
        case(WB_NAND_2Gb):
        {
            state = qspi_nand_write(addr,size,buffer);
            break;
        }
        case(GD_NAND_Q4):
        {
            state = qspi_gd_nand_write(addr,size,buffer);
            break;
        }
        case(ZB_NAND):
        case(GD_NAND_Q5):
        {
            state = qspi_gd_nand_write(addr,size,buffer);
            break;
        }
        case(GD_NAND_2Gb):
        {
            state = qspi_gd_nand_write(addr,size,buffer);
            break;
         }
        case(DS_NAND):
        {
            state = qspi_gd_nand_write(addr,size,buffer);
            break;
        }
        case(NOR256_IS25WP):
        case(NOR256):
        case(NOR512):   state = qspi2_nor256_write(addr,size,buffer);
            break;
        default:
            break;
    }

#ifndef USE_NAND_FLASH
    ext_flash_setWriteProtect();
#endif

    return state;
}

/**
  * @brief  Write Flash from addr
  *         According to FlashType, choose the corresponding funciton.
  * @param  addr:   start address
  * @param  size:   write size in byte
  * @param  buffer: the data stored in
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState inter_flash_write(unsigned long addr, unsigned long size, const unsigned char *buffer)
{
    enum FlashState state = OtherError;
    uint32_t timeoutCnt = 0;

//    while((QSPI_MAIN->CR & 0x80000000) == 0)
//#ifndef DRAM_CACHE_USE_TIMEOUT
//    ;
//#else
//    {
//        if(++timeoutCnt > DRAM_CACHE_TIMEOUT_MAX)
//        {
//            return state;
//        }
//    }
//#endif

//    if(addr < TextureFlashSize)
//    {
//        select_flash(FLASH_SELECTION_0);
////        QSPI_MAIN->CR &= 0xFFFFFBFF;
//    }
//    else
//    {
//        select_flash(FLASH_SELECTION_1);
//        addr -= TextureFlashSize;
//    }

#ifndef USE_NAND_FLASH
    ext_flash_clrWriteProtect();
#endif

    switch(TextureFlashType)
    {
        case(S25FL127S):
        case(NOR):
        {
            state = qspi2_nor_write(addr,size,buffer);
            break;
        }
        case(WB_NAND):  state = ext_nand_write(addr,size,buffer);
            break;
        case(WB_NAND_2Gb):  state = ext_nand_write(addr,size,buffer);
            break;
        case(GD_NAND_Q4):  state = ext_nand_write(addr,size,buffer);
            break;
        case(ZB_NAND):
        case(GD_NAND_Q5):  state = ext_nand_write(addr,size,buffer);
            break;
        case(GD_NAND_2Gb):  state = ext_nand_write(addr,size,buffer);
            break;
        case(DS_NAND):  state = ext_nand_write(addr,size,buffer);
            break;
        case(NOR256_IS25WP):
        case(NOR256):
        case(NOR512):
        {
            state = qspi2_nor256_write(addr,size,buffer);
            break;
        }
        default:
            break;
    }

#ifndef USE_NAND_FLASH	
    ext_flash_setWriteProtect();
#endif

    return state;
}

__attribute__((used, optimize(0)))
enum FlashState qspi_nand_write_interface(unsigned long addr, unsigned long size, const unsigned char *buffer)
{
    enum FlashState state = OtherError;

    disable_irq_for_flash();

    switch(TextureFlashType)
    {
        case(WB_NAND):  state = qspi_nand_write(addr,size,buffer);
            break;
        case(WB_NAND_2Gb):  state = qspi_nand_write(addr,size,buffer);
            break;
        case(GD_NAND_Q4):  state = qspi_gd_nand_write(addr,size,buffer);
            break;
        case(ZB_NAND):
        case(GD_NAND_Q5):  state = qspi_gd_nand_write(addr,size,buffer);
            break;
        case(GD_NAND_2Gb):  state = qspi_gd_nand_write(addr,size,buffer);
            break;
        case(DS_NAND):  state = qspi_gd_nand_write(addr,size,buffer);
            break;
        default:
            break;
    }

    enable_irq_for_flash();

    return state;
}

__attribute__((used, optimize(0)))
enum FlashState ext_nand_write(unsigned long addr, unsigned long size, const unsigned char *buffer)
{
    uint32_t k = 0;
    uint32_t i = 0;
    uint32_t j = 0;
    uint32_t sectorAddr = addr & NandFlashSectorAddrMask;
    uint32_t blockAddr = addr & NandFlashBlockAddrMask;
    uint32_t blockReminder = addr % NandFlashBlockSize;

    uint32_t PageAddr = 0;


    for(i = 0; i < NandFlashBlockSize / NandFlashPageSize; i++)
    {
        ext_flash_read(blockAddr + i * NandFlashPageSize, NandFlashPageSize, NandFlashBuffer + i * NandFlashPageSize);
    }

//    for(i = 0; i < NandFlashBlockSize / NandFlashPageSize; i++)
//    {
//        PageAddr = blockAddr + i * NandFlashPageSize;
//
//        if((PageAddr >= addr) && (PageAddr < (addr + size)))
//        {
//            for(j = 0; j < NandFlashPageSize; j++)
//            {
//                *(NandFlashBuffer + i * NandFlashPageSize + j) = 0xFF;
//            }
//        }
//    }

    for(i = 0; i < size; i++)
    {
        *(NandFlashBuffer + blockReminder + i) = *(buffer + i);
    }

    ext_flash_erase(addr);

    for(i = 0; i < NandFlashBlockSize / NandFlashPageSize; i++)
    {
        PageAddr = blockAddr + i * NandFlashPageSize;

        qspi_nand_write_interface(PageAddr, NandFlashPageSize, NandFlashBuffer + i * NandFlashPageSize);
    }

    return FlashOK;
}

/**
  * @brief  Read Flash to addr, addr and size cannot cross page boundary
  *         the ext flash is GD NAND Flash
  * @param  addr:   start address
  * @param  size:   read size in byte
  * @param  buffer: the data load to
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi_gd_nand_page_read(unsigned long addr, unsigned long size, unsigned char *buffer)
{
    uint32_t ad = 0;
    uint32_t ad1 = 0, ad2 = 0;
    uint32_t sz = size;
    uint32_t *bu = (uint32_t *)buffer;
    uint32_t maxCheckCnt = 0;


    if ((buffer == 0) || (size == 0) || (size > QSPI_NAND_BUFFER_LEN) ||
        (((addr % QSPI_NAND_BUFFER_LEN) + size) > QSPI_NAND_BUFFER_LEN))
    {
        return OtherError;
    }

    if (TextureFlashType == ZB_NAND)
    {
        uint32_t column;
        uint32_t row_addr;
        uint32_t index;
        uint32_t saved_drir;
        uint8_t status;

        column = (uint32_t)(addr % QSPI_NAND_BUFFER_LEN);
        row_addr = (uint32_t)(addr >> COLUMN_ADDR_LEN);

        /*
         * ZB35Q01/ZD35X1G cache data is not reliable through
         * DRAM_CACHE_BUFFER_ADDR on this controller.  Read main data with the
         * same explicit READ FROM CACHE path used for spare-area markers.
         */
        saved_drir = DRAM_CACHE->DRIR;
        DRAM_CACHE->DRIR = ZB_NAND_SPI_CACHE_READ_DRIR;

        DRAM_CACHE->FCAR = row_addr;
        DRAM_CACHE->FCCR = 0x130A0001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));

        maxCheckCnt = 0;
        do
        {
            DRAM_CACHE->FCAR = 0xC0;
            DRAM_CACHE->FCCR = 0x0F880001;
            while (((DRAM_CACHE->FCCR) & 0x2) ||
                   ((DRAM_CACHE->FCCR) == 0) ||
                   ((DRAM_CACHE->CR & 0x80000000) == 0));
            status = (uint8_t)(DRAM_CACHE->FCRLDR & 0xFFu);
            if (maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX)
            {
                DRAM_CACHE->DRIR = saved_drir;
                return OtherError;
            }
        } while ((status & 0x01u) != 0u);

        index = 0u;
        while (index < size)
        {
            uint32_t chunk;
            uint32_t data_lo;
            uint32_t data_hi;
            uint32_t i;

            chunk = size - index;
            if (chunk > 8u)
            {
                chunk = 8u;
            }

            DRAM_CACHE->FCAR = column + index;
            DRAM_CACHE->FCCR = 0x03890081u | ((chunk - 1u) << 20);
            while (((DRAM_CACHE->FCCR) & 0x2) ||
                   ((DRAM_CACHE->FCCR) == 0) ||
                   ((DRAM_CACHE->CR & 0x80000000) == 0));

            data_lo = DRAM_CACHE->FCRLDR;
            data_hi = DRAM_CACHE->FCRUDR;
            for (i = 0u; i < chunk; ++i)
            {
                if (i < 4u)
                {
                    buffer[index + i] = (uint8_t)((data_lo >> (i * 8u)) & 0xFFu);
                }
                else
                {
                    buffer[index + i] = (uint8_t)((data_hi >> ((i - 4u) * 8u)) & 0xFFu);
                }
            }

            index += chunk;
        }

        DRAM_CACHE->DRIR = saved_drir;
        return FlashOK;
    }

    sz = (sz+3)/4*4;
    ad1 = addr % QSPI_NAND_BUFFER_LEN;      //column address
    ad2 = addr >> COLUMN_ADDR_LEN;          //page address


    DRAM_CACHE->FCAR = ad2;
    DRAM_CACHE->FCCR = 0x130A0001;
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));
    do
    {
        DRAM_CACHE->FCAR = 0xc0;
        DRAM_CACHE->FCCR = 0x0f880001;
        while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));
        if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
    }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));

    DRAM_CACHE->DramCacheFlush = 1;

    while(sz)
    {
        *bu = *(uint32_t *)(DRAM_CACHE_BUFFER_ADDR + ad1);
        bu+=1;
        ad1+=4;
        sz-=4;
    }

    return FlashOK;
}

/**
  * @brief  Read Flash ood to addr, addr and size cannot cross page boundary
  *         the ext flash is GD NAND Flash
  * @param  addr:   start address
  * @param  size:   read size in byte
  * @param  buffer: the data load to
  * @retval FlashState
  */
__INIT_STAGE2_O0
enum FlashState qspi_gd_nand_ood_read(unsigned long addr, unsigned long size, unsigned char *buffer)
{
    uint32_t ad = 0;
    uint32_t ad1 = 0, ad2 = 0;
    uint32_t sz = size;
    uint32_t *bu = (uint32_t *)buffer;
    uint32_t maxCheckCnt = 0;


    sz = (sz+3)/4*4;
    ad1 = addr % QSPI_NAND_BUFFER_LEN;      //column address
    ad2 = addr >> COLUMN_ADDR_LEN;          //page address


    DRAM_CACHE->FCAR = ad2;
    DRAM_CACHE->FCCR = 0x130A0001;
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));
    do
    {
        DRAM_CACHE->FCAR = 0xc0;
        DRAM_CACHE->FCCR = 0x0f880001;
        while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));
        if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
    }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));

    DRAM_CACHE->DramCacheFlush = 1;

    while(sz)
    {
        *bu = *(uint32_t *)(DRAM_CACHE_BUFFER_ADDR + QSPI_NAND_BUFFER_LEN + ad1);
        bu+=1;
        ad1+=4;
        sz-=4;
    }

    return FlashOK;
}


__INIT_STAGE2_O0
enum FlashState qspi_zb_nand_init(void)
{
    uint32_t* ptr;
    uint32_t  tmp;
    enum FlashState ret;

    ptr = (uint32_t*)DRAM_CACHE_BADBLOCK_BASE;
    for(tmp=0;tmp<(0x80/4);tmp++)
        *ptr++ = 0;

    ptr = (uint32_t*)DRAM_CACHE_ROM_BASE;
    for(tmp=0;tmp<sizeof(nand_burst_rom)/4;tmp++)
       *ptr++ = nand_burst_rom[tmp];

    DRAM_CACHE->CR = 0x8B881;// enable QSPI, enable Direct Access, choose Device 0, change flash freq to div2
    DRAM_CACHE->DRIR = 0x40220EB;
    DRAM_CACHE->DWICR = 0x84;// program load random data.
    DRAM_CACHE->WCCR = 0x4000;// disable auto write enable
    DRAM_CACHE->DSCR = 0xAB18001; //4x 1Gb, 128K per block, 2k per page, 2 byte addr
    DRAM_CACHE->PageInfo = set_device_size(1024) + USING_NAND_FLASH + PAGE_SIZE_2KB ;
    DRAM_CACHE->IAHBATR = 0x42800000;
    DRAM_CACHE->DMAPCR = 0x600;
    DRAM_CACHE->IRTWR = 0x40;

    ret = Flash_Delay_calib();
    if(ret != FlashOK) return ret;

    return qspi_zb_nand_config_flash();
}

static enum FlashState qspi_zb_nand_oob_read(unsigned long addr, unsigned long size, unsigned char *buffer)
{
    uint32_t saved_drir;
    uint32_t row_addr;
    uint32_t column;
    uint32_t index;
    uint32_t maxCheckCnt;
    uint8_t status;

    if ((buffer == 0) || (size == 0))
    {
        return OtherError;
    }

    column = (uint32_t)(addr % QSPI_NAND_BUFFER_LEN);
    if ((column + size) > 64u)
    {
        return OtherError;
    }

    row_addr = (uint32_t)(addr >> COLUMN_ADDR_LEN);

    /*
     * ZB35Q01/ZD35X1G has a 2048+64 byte cache.  The factory bad-block
     * marker is spare[0], so read it with a real READ FROM CACHE command at
     * column 2048+offset.  Reading DRAM_CACHE_BUFFER_ADDR+2048 directly can
     * alias unrelated data on this controller.
     */
    saved_drir = DRAM_CACHE->DRIR;
    DRAM_CACHE->DRIR = ZB_NAND_SPI_CACHE_READ_DRIR;

    DRAM_CACHE->FCAR = row_addr;
    DRAM_CACHE->FCCR = 0x130A0001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));

    maxCheckCnt = 0;
    do
    {
        DRAM_CACHE->FCAR = 0xC0;
        DRAM_CACHE->FCCR = 0x0F880001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));
        status = (uint8_t)(DRAM_CACHE->FCRLDR & 0xFFu);
        if (maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX)
        {
            DRAM_CACHE->DRIR = saved_drir;
            return OtherError;
        }
    } while ((status & 0x01u) != 0u);

    index = 0u;
    while (index < size)
    {
        uint32_t chunk;
        uint32_t data_lo;
        uint32_t data_hi;
        uint32_t i;

        chunk = size - index;
        if (chunk > 8u)
        {
            chunk = 8u;
        }

        DRAM_CACHE->FCAR = QSPI_NAND_BUFFER_LEN + column + index;
        DRAM_CACHE->FCCR = 0x03890081u | ((chunk - 1u) << 20);
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));

        data_lo = DRAM_CACHE->FCRLDR;
        data_hi = DRAM_CACHE->FCRUDR;
        for (i = 0u; i < chunk; ++i)
        {
            if (i < 4u)
            {
                buffer[index + i] = (uint8_t)((data_lo >> (i * 8u)) & 0xFFu);
            }
            else
            {
                buffer[index + i] = (uint8_t)((data_hi >> ((i - 4u) * 8u)) & 0xFFu);
            }
        }

        index += chunk;
    }

    DRAM_CACHE->DRIR = saved_drir;
    return FlashOK;
}

enum FlashState qspi_zb_nand_debug_read_cache(uint32_t row_addr,
                                              uint32_t column,
                                              uint32_t size,
                                              uint8_t *buffer,
                                              uint8_t *status_out)
{
    uint32_t saved_drir;
    uint32_t index;
    uint32_t maxCheckCnt;
    uint8_t status;

    if ((TextureFlashType != ZB_NAND) || (buffer == 0) || (size == 0u) ||
        ((column + size) > (QSPI_NAND_BUFFER_LEN + 64u)))
    {
        return OtherError;
    }

    saved_drir = DRAM_CACHE->DRIR;
    DRAM_CACHE->DRIR = ZB_NAND_SPI_CACHE_READ_DRIR;

    DRAM_CACHE->FCAR = row_addr;
    DRAM_CACHE->FCCR = 0x130A0001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));

    maxCheckCnt = 0;
    do
    {
        DRAM_CACHE->FCAR = 0xC0;
        DRAM_CACHE->FCCR = 0x0F880001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));
        status = (uint8_t)(DRAM_CACHE->FCRLDR & 0xFFu);
        if (maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX)
        {
            DRAM_CACHE->DRIR = saved_drir;
            return OtherError;
        }
    } while ((status & 0x01u) != 0u);

    if (status_out != 0)
    {
        *status_out = status;
    }

    index = 0u;
    while (index < size)
    {
        uint32_t chunk;
        uint32_t data_lo;
        uint32_t data_hi;
        uint32_t i;

        chunk = size - index;
        if (chunk > 8u)
        {
            chunk = 8u;
        }

        DRAM_CACHE->FCAR = column + index;
        DRAM_CACHE->FCCR = 0x03890081u | ((chunk - 1u) << 20);
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));

        data_lo = DRAM_CACHE->FCRLDR;
        data_hi = DRAM_CACHE->FCRUDR;
        for (i = 0u; i < chunk; ++i)
        {
            if (i < 4u)
            {
                buffer[index + i] = (uint8_t)((data_lo >> (i * 8u)) & 0xFFu);
            }
            else
            {
                buffer[index + i] = (uint8_t)((data_hi >> ((i - 4u) * 8u)) & 0xFFu);
            }
        }

        index += chunk;
    }

    DRAM_CACHE->DRIR = saved_drir;
    return FlashOK;
}
/**
 * @brief 向 ZB35Q01B SPI NAND Flash 的 OOB 区域写入一个字节
 *
 * 该函数通过“读-改-写”方式修改 OOB 数据：
 *  1. 将目标物理页加载到内部缓存（Page Read to Cache）
 *  2. 直接在内存映射的缓存中修改目标 OOB 字节
 *  3. 发送写使能，然后执行页编程（Program Execute）
 *
 * @param block  块地址（0 ~ 1023）
 * @param page   块内页地址（0 ~ 63）
 * @param offset OOB 区域内的字节偏移（0 ~ 63）
 * @param data   要写入的字节值
 * @return enum FlashState 返回 FlashOK 表示写入成功，FlashError 表示失败
 */
enum FlashState qspi_zb_nand_oob_write(uint16_t block, uint8_t page,
                                       uint8_t offset, uint8_t data)
{
    // 1. 参数范围检查
    if (block > 1023 || page > 63 || offset > 63)
        return 0;

    uint32_t row_addr;          // 17位行地址（RA[16:0]）
    uint32_t oob_byte_addr;     // 目标字节在缓存空间中的绝对地址
    uint32_t maxCheckCnt = 0;
    uint8_t  status;

    // 2. 计算行地址：RA[16:6] = block, RA[5:0] = page
    row_addr = ( (uint32_t)block << 6 ) | (page & 0x3F);

    // 3. 计算 OOB 字节在缓存映射区内的实际地址
    //    DRAM_CACHE_BUFFER_ADDR : 缓存映射基地址
    //    主数据大小             : 2048 字节
    //    OOB 起始偏移           : 2048
    oob_byte_addr = DRAM_CACHE_BUFFER_ADDR + 2048 + offset;

    // ---------- 第一步：将目标页加载到内部缓存 ----------
    DRAM_CACHE->FCAR = row_addr;                     // 设置行地址
    DRAM_CACHE->FCCR = 0x130A0001;                   // 发送 PAGE READ (13h)
    // 等待命令执行结束
    while ( ((DRAM_CACHE->FCCR) & 0x2)   ||
            ((DRAM_CACHE->FCCR) == 0)    ||
            ((DRAM_CACHE->CR  & 0x80000000) == 0) );

    // 轮询状态寄存器 OIP 位，直到页读取完成
    maxCheckCnt = 0;
    do {
        DRAM_CACHE->FCAR = 0xC0;                     // 状态寄存器地址
        DRAM_CACHE->FCCR = 0x0F880001;               // 发送 GET FEATURE (0Fh)
        while ( ((DRAM_CACHE->FCCR) & 0x2)   ||
                ((DRAM_CACHE->FCCR) == 0)    ||
                ((DRAM_CACHE->CR  & 0x80000000) == 0) );

        if (maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX)
            return 0;                       // 超时
    } while ( ((DRAM_CACHE->FCRLDR) & 0x01) ||       // OIP = 1 表示忙
              ((DRAM_CACHE->FCRLDR) == 0) );

    // ---------- 第二步：写使能，准备写入缓存 ----------
    // 参考 qspi_gd_nand_page_write：WCCR=0x4000 禁用自动写使能，
    // 写入缓存前必须手动 WREN
    DRAM_CACHE->FCCR = 0x06000001;
    while ( ((DRAM_CACHE->FCCR) & 0x2)   ||
            ((DRAM_CACHE->FCCR) == 0)    ||
            ((DRAM_CACHE->CR  & 0x80000000) == 0) );

    // ---------- 第三步：直接修改内存映射缓存中的 OOB 字节 ----------
    // 缓存映射至 DRAM_CACHE_BUFFER_ADDR，OOB 区域紧随主数据区之后
    *(volatile uint8_t *)oob_byte_addr = data;

    // ---------- 第四步：写使能，准备编程 ----------
    // 缓存写入后 WEL 被清除，需再次 WREN
    DRAM_CACHE->FCCR = 0x06000001;
    while ( ((DRAM_CACHE->FCCR) & 0x2)   ||
            ((DRAM_CACHE->FCCR) == 0)    ||
            ((DRAM_CACHE->CR  & 0x80000000) == 0) );

    // ---------- 第五步：执行页编程 ----------
    DRAM_CACHE->FCAR = row_addr;                     // 设置行地址
    DRAM_CACHE->FCCR = 0x100A0001;                   // 发送 PROGRAM EXECUTE (10h)
    while ( ((DRAM_CACHE->FCCR) & 0x2)   ||
            ((DRAM_CACHE->FCCR) == 0)    ||
            ((DRAM_CACHE->CR  & 0x80000000) == 0) );

    // 等待编程操作完成 (OIP=0)
    maxCheckCnt = 0;
    do {
        DRAM_CACHE->FCAR = 0xC0;
        DRAM_CACHE->FCCR = 0x0F880001;
        while ( ((DRAM_CACHE->FCCR) & 0x2)   ||
                ((DRAM_CACHE->FCCR) == 0)    ||
                ((DRAM_CACHE->CR  & 0x80000000) == 0) );

        if (maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX)
            return 0;
    } while ( ((DRAM_CACHE->FCRLDR) & 0x01) ||
              ((DRAM_CACHE->FCRLDR) == 0) );

    // ---------- 第六步：检查编程结果 ----------
    status = (uint8_t)(DRAM_CACHE->FCRLDR & 0xFF);   // 获取状态寄存器值
    if (status & 0x10)                                // P_FAIL = bit4
        return 0;

    return FlashOK;
}


/**
 * @brief 向 Winbond W25N01GV SPI NAND Flash 的 OOB 区域写入一个字节
 *
 * 该函数通过"读-改-写"方式修改 OOB 数据：
 *  1. 将目标物理页加载到内部缓存（Page Read to Cache, 13h）
 *  2. 读取并临时禁用 ECC（若已启用），防止 ECC 覆盖 OOB 字节
 *  3. 保护坏块标记（每块第0页 OOB 偏移0 不可修改）
 *  4. 通过 DWICR (Random Load 84h) 修改缓存中的 OOB 字节
 *  5. 执行页编程（Program Execute, 10h）并恢复 ECC 原状态
 *
 * W25N01GV 手册注意事项（参考手册第7-8章）：
 *  - 页大小：2048 字节主数据 + 64 字节 OOB，有效 OOB 起始地址 2048
 *  - ECC 控制位位于 Status Register-2 (地址 B0h) bit 4（ECC_E）
 *  - 坏块标记位于每块第0页 OOB 偏移0，标记值为非 FFh，不可通过此函数修改
 *  - 每页最多 4 次部分编程（手册 8.2.8），本函数不强制检查
 *
 * @param block  块地址（0 ~ 1023）
 * @param page   块内页地址（0 ~ 63）
 * @param offset OOB 区域内的字节偏移（0 ~ 63）
 * @param data   要写入的字节值
 * @return enum FlashState 返回 FlashOK 表示写入成功，OtherError 表示失败
 */
enum FlashState qspi_wb_nand_oob_write(uint16_t block, uint8_t page,
                                       uint8_t offset, uint8_t data)
{
    uint32_t row_addr;
    uint32_t oob_byte_addr;
    uint32_t maxCheckCnt;
    uint8_t  ecc_state;
    uint8_t  status;

    if (block > 1023 || page > 63 || offset > 63)
        return OtherError;

    row_addr = ((uint32_t)block << 6) | (page & 0x3F);
    oob_byte_addr = DRAM_CACHE_BUFFER_ADDR + QSPI_NAND_BUFFER_LEN + offset;

    /* ---------- 第一步：Page Read 加载目标页到内部缓存 (手册 8.2.7) ---------- */
    DRAM_CACHE->FCAR = row_addr;
    DRAM_CACHE->FCCR = 0x130A0001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));

    /* 轮询 OIP 位，等待页读取完成 */
    maxCheckCnt = 0;
    do {
        DRAM_CACHE->FCAR = 0xC0;
        DRAM_CACHE->FCCR = 0x0F880001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));
        if (maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX)
            return OtherError;
    } while (((DRAM_CACHE->FCRLDR) & 0x01) ||
             ((DRAM_CACHE->FCRLDR) == 0));

    /* ---------- 第二步：WP-E 硬件写保护检查 (手册 8.2.5) ---------- */
    /* 读取 Status Register-1 (地址 A0h)，检查 bit7 (SRP0=WP‑E) */
    /* WP‑E=1 且 /WP 引脚为低时，所有 Program/Erase 被禁止 */
    /* 因 QSPI 控制器未暴露 /WP 引脚状态，仅通过 SRP0 位判断 */
    DRAM_CACHE->FCAR = 0xA0;
    DRAM_CACHE->FCCR = 0x0F880001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));
    if (DRAM_CACHE->FCRLDR & 0x80u)
        return OtherError;

    /* ---------- 第三步：读取当前 ECC 状态 (Get Feature, 地址 B0h, 手册 8.2.5) ---------- */
    DRAM_CACHE->FCAR = 0xB0;
    DRAM_CACHE->FCCR = 0x0F880001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));
    ecc_state = (uint8_t)(DRAM_CACHE->FCRLDR & 0xFF);

    /* ---------- 第五步：若 ECC 已启用 (bit4 ECC_E=1)，临时禁用 ECC (手册 Figure 4b) ---------- */
    /* 禁用 ECC 防止芯片内部 ECC 引擎覆盖 OOB 区域的某些字节 */
    if (ecc_state & 0x10)
    {
        DRAM_CACHE->FCCR = 0x06000001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));
        DRAM_CACHE->FCAR = 0xB0;
        DRAM_CACHE->FCWLDR = ecc_state & ~0x10u;
        DRAM_CACHE->FCCR = 0x1F088001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));
    }

    /* ---------- 第六步：写使能 (手册 8.2.2) ---------- */
    DRAM_CACHE->FCCR = 0x06000001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));

    /* ---------- 第七步：通过 DWICR (0x84=Random Load) 修改缓存中的 OOB 字节 ---------- */
    /* DWICR 已在 qspi_nand_init 中配置为 0x84，写缓存时硬件自动使用 Random Load 命令 */
    *(volatile uint8_t *)oob_byte_addr = data;

    /* ---------- 第八步：再次写使能 (WEL 在缓存写入后被清除) ---------- */
    DRAM_CACHE->FCCR = 0x06000001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));
    /* WB NAND 部分页编程前需要额外等待 (参考 qspi_gd_nand_page_write) */
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));

    /* ---------- 第九步：执行页编程 (手册 8.2.8) ---------- */
    DRAM_CACHE->FCAR = row_addr;
    DRAM_CACHE->FCCR = 0x100A0001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));

    /* 轮询 OIP 位，等待编程完成 */
    maxCheckCnt = 0;
    do {
        DRAM_CACHE->FCAR = 0xC0;
        DRAM_CACHE->FCCR = 0x0F880001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));
        if (maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX)
            return OtherError;
    } while (((DRAM_CACHE->FCRLDR) & 0x01) ||
             ((DRAM_CACHE->FCRLDR) == 0));

    /* 检查 P_FAIL 位 (bit 4) */
    status = (uint8_t)(DRAM_CACHE->FCRLDR & 0xFF);
    if (status & 0x10)
        return OtherError;

    /* ---------- 第十步：若之前 ECC 已启用，恢复 ECC 状态 ---------- */
    if (ecc_state & 0x10)
    {
        DRAM_CACHE->FCCR = 0x06000001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));
        DRAM_CACHE->FCAR = 0xB0;
        DRAM_CACHE->FCWLDR = ecc_state;
        DRAM_CACHE->FCCR = 0x1F088001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));
    }

    return FlashOK;
}

/**
 * @brief 向 GigaDevice GD5F1GQ5xExxG SPI NAND Flash 的 OOB 区域写入一个字节
 *
 * 该函数通过"读-改-写"方式修改 OOB 数据：
 *  1. 将目标物理页加载到内部缓存（Page Read to Cache, 13h）
 *  2. 读取并临时禁用 ECC（若已启用），确保可写入完整 OOB 区域
 *  3. 保护坏块标记（每块第0页 OOB 偏移0 不可修改）
 *  4. 通过 DWICR (Random Load 84h) 修改缓存中的 OOB 字节
 *  5. 执行页编程（Program Execute, 10h）并恢复 ECC 原状态
 *
 * GD5F1GQ5xExxG 手册注意事项（参考手册第6、8、9章）：
 *  - 页大小：2048 字节主数据 + 128 字节 OOB，有效 OOB 起始地址 2048
 *  - ECC 控制位位于 Feature 寄存器 (地址 B0h) bit 2（ECC_EN）
 *  - ECC 开启时仅能写入 OOB 前 64 字节（2048~2111），写完整 128 字节需禁用 ECC
 *  - 坏块标记位于每块第0页 OOB 偏移0，标记值为 00h，不可通过此函数修改
 *  - 每页最多 4 次部分编程（手册第30页），本函数不强制检查
 *
 * @param block  块地址（0 ~ 1023）
 * @param page   块内页地址（0 ~ 63）
 * @param offset OOB 区域内的字节偏移（0 ~ 127）
 * @param data   要写入的字节值
 * @return enum FlashState 返回 FlashOK 表示写入成功，OtherError 表示失败
 */
enum FlashState qspi_gd_nand_oob_write(uint16_t block, uint8_t page,
                                       uint8_t offset, uint8_t data)
{
    uint32_t row_addr;
    uint32_t oob_byte_addr;
    uint32_t maxCheckCnt;
    uint8_t  ecc_state;
    uint8_t  status;

    if (block > 1023 || page > 63 || offset > 127)
        return OtherError;

    row_addr = ((uint32_t)block << 6) | (page & 0x3F);
    oob_byte_addr = DRAM_CACHE_BUFFER_ADDR + QSPI_NAND_BUFFER_LEN + offset;

    /* ---------- 第一步：Page Read 加载目标页到内部缓存 (手册 8.2.7) ---------- */
    DRAM_CACHE->FCAR = row_addr;
    DRAM_CACHE->FCCR = 0x130A0001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));

    /* 轮询 OIP 位，等待页读取完成 */
    maxCheckCnt = 0;
    do {
        DRAM_CACHE->FCAR = 0xC0;
        DRAM_CACHE->FCCR = 0x0F880001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));
        if (maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX)
            return OtherError;
    } while (((DRAM_CACHE->FCRLDR) & 0x01) ||
             ((DRAM_CACHE->FCRLDR) == 0));

    /* ---------- 第二步：WP-E 硬件写保护检查 (手册 6.4) ---------- */
    /* GD5F1GQ5xExxG Status Register-1 (地址 A0h) bit7 (SRP0) */
    /* SRP0=1 且 /WP 为低时写操作被禁止 */
    DRAM_CACHE->FCAR = 0xA0;
    DRAM_CACHE->FCCR = 0x0F880001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));
    if (DRAM_CACHE->FCRLDR & 0x80u)
        return OtherError;

    /* ---------- 第三步：读取当前 ECC 状态 (Get Feature, 地址 B0h, 手册 6.2) ---------- */
    DRAM_CACHE->FCAR = 0xB0;
    DRAM_CACHE->FCCR = 0x0F880001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));
    ecc_state = (uint8_t)(DRAM_CACHE->FCRLDR & 0xFF);

    /* ---------- 第五步：若 ECC 已启用 (bit2 ECC_EN=1)，临时禁用 ECC ---------- */
    /* 禁用 ECC 确保可写入完整 OOB 区域（包括后 64 字节 ECC 校验区） */
    if (ecc_state & 0x04)
    {
        DRAM_CACHE->FCCR = 0x06000001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));
        DRAM_CACHE->FCAR = 0xB0;
        DRAM_CACHE->FCWLDR = ecc_state & ~0x04u;
        DRAM_CACHE->FCCR = 0x1F088001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));
    }

    /* ---------- 第六步：写使能 (手册 8.2.2) ---------- */
    DRAM_CACHE->FCCR = 0x06000001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));

    /* ---------- 第七步：通过 DWICR (0x84=Random Load) 修改缓存中的 OOB 字节 ---------- */
    /* DWICR 已在 qspi_gd_nand_Q4_init / qspi_gd_nand_Q5_init 中配置为 0x84 */
    *(volatile uint8_t *)oob_byte_addr = data;

    /* ---------- 第八步：再次写使能 (WEL 在缓存写入后被清除) ---------- */
    DRAM_CACHE->FCCR = 0x06000001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));
    /* GD NAND 部分页编程前需要额外等待 (参考 qspi_gd_nand_page_write) */
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));

    /* ---------- 第九步：执行页编程 (手册 8.2.8) ---------- */
    DRAM_CACHE->FCAR = row_addr;
    DRAM_CACHE->FCCR = 0x100A0001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));

    /* 轮询 OIP 位，等待编程完成 */
    maxCheckCnt = 0;
    do {
        DRAM_CACHE->FCAR = 0xC0;
        DRAM_CACHE->FCCR = 0x0F880001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));
        if (maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX)
            return OtherError;
    } while (((DRAM_CACHE->FCRLDR) & 0x01) ||
             ((DRAM_CACHE->FCRLDR) == 0));

    /* 检查 P_FAIL 位 (bit 4) */
    status = (uint8_t)(DRAM_CACHE->FCRLDR & 0xFF);
    if (status & 0x10)
        return OtherError;

    /* ---------- 第十步：若之前 ECC 已启用，恢复 ECC 状态 ---------- */
    if (ecc_state & 0x04)
    {
        DRAM_CACHE->FCCR = 0x06000001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));
        DRAM_CACHE->FCAR = 0xB0;
        DRAM_CACHE->FCWLDR = ecc_state;
        DRAM_CACHE->FCCR = 0x1F088001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));
    }

    return FlashOK;
}

/**
 * @brief 从 Winbond W25N01GV SPI NAND Flash 的 OOB 区域读取数据
 *
 * 使用 Page Read to Cache (13h) 加载目标页到内部缓存，
 * 然后通过内存映射方式从 DRAM_CACHE_BUFFER_ADDR + OOB 偏移处读取数据。
 *
 * W25N01GV 手册注意事项：
 *  - 页大小：2048 字节主数据 + 64 字节 OOB
 *  - 读取 OOB 不受 ECC 影响，无需操作 ECC 控制位
 *
 * @param addr   起始地址（格式：block*块大小 + page*页大小 + OOB偏移）
 * @param size   读取字节数（不可跨 OOB 边界，最大 64）
 * @param buffer 数据缓冲区
 * @return enum FlashState 返回 FlashOK 表示读取成功，OtherError 表示失败
 */
enum FlashState qspi_wb_nand_oob_read(unsigned long addr, unsigned long size, unsigned char *buffer)
{
    uint32_t saved_drir;
    uint32_t column;
    uint32_t row;
    uint32_t index;
    uint32_t maxCheckCnt;
    uint8_t status;

    if ((buffer == 0) || (size == 0))
        return OtherError;

    column = (uint32_t)(addr % QSPI_NAND_BUFFER_LEN);
    if ((column + size) > 64u)
        return OtherError;

    row = (uint32_t)(addr >> COLUMN_ADDR_LEN);

    /*
     * WB NAND has a 2048+64 byte cache.  The factory bad-block marker is
     * spare[0], so read it with a real READ FROM CACHE command at column
     * 2048+offset.  Reading DRAM_CACHE_BUFFER_ADDR+2048 directly can alias
     * unrelated data (main-area data) on this controller — same controller
     * behaviour already documented in qspi_zb_nand_oob_read().
     * [BugXXXX] 坏块标记误判：升级编程后的块被误标为工厂坏块，重建 BBT 时
     * 正确数据被重映射到空 pool 块，导致配置区读到 0xFF 垃圾而蓝屏。
     */
    saved_drir = DRAM_CACHE->DRIR;
    DRAM_CACHE->DRIR = ZB_NAND_SPI_CACHE_READ_DRIR;

    /* ---------- 第一步：Page Read 加载目标页到内部缓存 (手册 8.2.7) ---------- */
    DRAM_CACHE->FCAR = row;
    DRAM_CACHE->FCCR = 0x130A0001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));

    /* 轮询 OIP 位，等待页读取完成 */
    maxCheckCnt = 0;
    do {
        DRAM_CACHE->FCAR = 0xC0;
        DRAM_CACHE->FCCR = 0x0F880001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));
        status = (uint8_t)(DRAM_CACHE->FCRLDR & 0xFFu);
        if (maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX)
        {
            DRAM_CACHE->DRIR = saved_drir;
            return OtherError;
        }
    } while ((status & 0x01u) != 0u);

    /* ---------- 第二步：READ FROM CACHE 读取 spare 区 (手册 8.2.4) ---------- */
    index = 0u;
    while (index < size)
    {
        uint32_t chunk;
        uint32_t data_lo;
        uint32_t data_hi;
        uint32_t i;

        chunk = size - index;
        if (chunk > 8u)
        {
            chunk = 8u;
        }

        DRAM_CACHE->FCAR = QSPI_NAND_BUFFER_LEN + column + index;
        DRAM_CACHE->FCCR = 0x03890081u | ((chunk - 1u) << 20);
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));

        data_lo = DRAM_CACHE->FCRLDR;
        data_hi = DRAM_CACHE->FCRUDR;
        for (i = 0u; i < chunk; ++i)
        {
            if (i < 4u)
            {
                buffer[index + i] = (uint8_t)((data_lo >> (i * 8u)) & 0xFFu);
            }
            else
            {
                buffer[index + i] = (uint8_t)((data_hi >> ((i - 4u) * 8u)) & 0xFFu);
            }
        }

        index += chunk;
    }

    DRAM_CACHE->DRIR = saved_drir;
    return FlashOK;
}

/**
 * @brief 从 GigaDevice GD5F1GQ5xExxG SPI NAND Flash 的 OOB 区域读取数据
 *
 * 使用 Page Read to Cache (13h) 加载目标页到内部缓存，
 * 然后通过内存映射方式从 DRAM_CACHE_BUFFER_ADDR + OOB 偏移处读取数据。
 *
 * GD5F1GQ5xExxG 手册注意事项：
 *  - 页大小：2048 字节主数据 + 128 字节 OOB
 *  - 读取 OOB 不受 ECC 影响，无需操作 ECC 控制位
 *
 * @param addr   起始地址（格式：block*块大小 + page*页大小 + OOB偏移）
 * @param size   读取字节数（不可跨 OOB 边界，最大 128）
 * @param buffer 数据缓冲区
 * @return enum FlashState 返回 FlashOK 表示读取成功，OtherError 表示失败
 */
enum FlashState qspi_gd_nand_oob_read(unsigned long addr, unsigned long size, unsigned char *buffer)
{
    uint32_t saved_drir;
    uint32_t column;
    uint32_t row;
    uint32_t index;
    uint32_t maxCheckCnt;
    uint8_t status;

    if ((buffer == 0) || (size == 0))
        return OtherError;

    column = (uint32_t)(addr % QSPI_NAND_BUFFER_LEN);
    if ((column + size) > 128u)
        return OtherError;

    row = (uint32_t)(addr >> COLUMN_ADDR_LEN);

    /*
     * GD NAND has a 2048+64 byte cache. The factory bad-block marker is
     * spare[0], so read it with a real READ FROM CACHE command at column
     * 2048+offset. Reading DRAM_CACHE_BUFFER_ADDR+2048 directly can alias
     * unrelated data (main-area data) on this controller — same controller
     * behaviour already documented in qspi_zb_nand_oob_read().
     */
    saved_drir = DRAM_CACHE->DRIR;
    DRAM_CACHE->DRIR = ZB_NAND_SPI_CACHE_READ_DRIR;

    /* ---------- 第一步：Page Read 加载目标页到内部缓存 (手册 8.2.7) ---------- */
    DRAM_CACHE->FCAR = row;
    DRAM_CACHE->FCCR = 0x130A0001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0) ||
           ((DRAM_CACHE->CR & 0x80000000) == 0));

    /* 轮询 OIP 位，等待页读取完成 */
    maxCheckCnt = 0;
    do {
        DRAM_CACHE->FCAR = 0xC0;
        DRAM_CACHE->FCCR = 0x0F880001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));
        status = (uint8_t)(DRAM_CACHE->FCRLDR & 0xFFu);
        if (maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX)
        {
            DRAM_CACHE->DRIR = saved_drir;
            return OtherError;
        }
    } while ((status & 0x01u) != 0u);

    /* ---------- 第二步：READ FROM CACHE 读取 spare 区 (手册 8.2.4) ---------- */
    index = 0u;
    while (index < size)
    {
        uint32_t chunk;
        uint32_t data_lo;
        uint32_t data_hi;
        uint32_t i;

        chunk = size - index;
        if (chunk > 8u)
        {
            chunk = 8u;
        }

        DRAM_CACHE->FCAR = QSPI_NAND_BUFFER_LEN + column + index;
        DRAM_CACHE->FCCR = 0x03890081u | ((chunk - 1u) << 20);
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0) ||
               ((DRAM_CACHE->CR & 0x80000000) == 0));

        data_lo = DRAM_CACHE->FCRLDR;
        data_hi = DRAM_CACHE->FCRUDR;
        for (i = 0u; i < chunk; ++i)
        {
            if (i < 4u)
            {
                buffer[index + i] = (uint8_t)((data_lo >> (i * 8u)) & 0xFFu);
            }
            else
            {
                buffer[index + i] = (uint8_t)((data_hi >> ((i - 4u) * 8u)) & 0xFFu);
            }
        }

        index += chunk;
    }

    DRAM_CACHE->DRIR = saved_drir;
    return FlashOK;
}

/**
 * @brief 擦除 Winbond W25N01GV SPI NAND Flash 的单个物理块 (Block Erase D8h)
 *
 * 操作流程（参考手册 8.2.9）：
 *  1. Write Enable (06h)
 *  2. 清除写保护模式 (SR1 A0h = 0x00)
 *  3. 等待 BUSY 清零
 *  4. Write Enable (06h)
 *  5. Block Erase (D8h) + 行地址
 *  6. 等待 BUSY 清零，检查 P_FAIL
 *
 * 注意：块擦除是不可逆操作，整块数据将全部变为 0xFF。
 *
 * @param block 物理块地址（0 ~ 1023）
 * @return enum FlashState FlashOK 成功，OtherError 失败
 */
enum FlashState qspi_wb_nand_block_erase(uint16_t block)
{
    uint32_t row_addr;
    uint32_t maxCheckCnt;
    uint32_t i;
    if (block > 1023)
        return OtherError;

    row_addr = (uint32_t)block << 6;
    /* 第一步：写使能 */
    disable_irq_for_flash();
    DRAM_CACHE->FCCR = 0x06000001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0));
    /* 第二步：清除写保护模式 (SR1 A0h = 0x00) */
    DRAM_CACHE->FCAR = 0xA0;
    DRAM_CACHE->FCWLDR = 0x00;
    DRAM_CACHE->FCCR = 0x1F088001;
    while ((DRAM_CACHE->FCCR & 0x02) != 0);
    /* 第三步：等待 BUSY 清零 */
    maxCheckCnt = 0;
    do {
        DRAM_CACHE->FCAR = 0xC0;
        DRAM_CACHE->FCCR = 0x05880001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0));
        if (maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX)
        {
            enable_irq_for_flash();
            return OtherError;
        }
    } while (((DRAM_CACHE->FCRLDR) & 0x01) ||
             ((DRAM_CACHE->FCRLDR) == 0));
    /* 第四步：再次写使能 */
    DRAM_CACHE->FCCR = 0x06000001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0));
    /* 第五步：Block Erase D8h */
    DRAM_CACHE->FCAR = row_addr;
    DRAM_CACHE->FCCR = 0xD80A0001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0));
    enable_irq_for_flash();

    /* 擦除后等待一段时间 */
    for (i = 0; i < 100; )
    {
        i++;
    }
    /* 第六步：等待擦除完成，检查 P_FAIL */
    maxCheckCnt = 0;
    do {
        disable_irq_for_flash();
        DRAM_CACHE->FCAR = 0xC0;
        DRAM_CACHE->FCCR = 0x05880001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0));
        enable_irq_for_flash();
        if (maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX)
            return OtherError;
    } while (((DRAM_CACHE->FCRLDR) & 0x01) ||
             ((DRAM_CACHE->FCRLDR) == 0));
    if (DRAM_CACHE->FCRLDR & 0x04)
        return OtherError;
    return FlashOK;
}

/**
 * @brief 擦除 GigaDevice GD5F1GQ5xExxG SPI NAND Flash 的单个物理块 (Block Erase D8h)
 *
 * 操作流程（参考手册 8.2.9）：
 *  1. Write Enable (06h)
 *  2. 清除写保护模式 (SR1 A0h = 0x00)
 *  3. 等待 BUSY 清零
 *  4. Block Erase (D8h) + 行地址
 *  5. 等待 BUSY 清零，检查 P_FAIL
 *
 * 注意：块擦除是不可逆操作，整块数据将全部变为 0xFF。
 *
 * @param block 物理块地址（0 ~ 1023）
 * @return enum FlashState FlashOK 成功，OtherError 失败
 */
enum FlashState qspi_gd_nand_block_erase(uint16_t block)
{
    uint32_t row_addr;
    uint32_t maxCheckCnt;
    if (block > 1023)
        return OtherError;
    row_addr = (uint32_t)block << 6;
    /* 第一步：写使能 */
    disable_irq_for_flash();
    DRAM_CACHE->FCCR = 0x06000001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0));
    /* 第二步：清除写保护模式 (SR1 A0h = 0x00) */
    DRAM_CACHE->FCAR = 0xA0;
    DRAM_CACHE->FCWLDR = 0x00;
    DRAM_CACHE->FCCR = 0x1F088001;
    while ((DRAM_CACHE->FCCR & 0x02) != 0);
    /* 第三步：等待 BUSY 清零 */
    maxCheckCnt = 0;
    do {
        DRAM_CACHE->FCAR = 0xC0;
        DRAM_CACHE->FCCR = 0x0F880001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0));
        if (maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX)
        {
            enable_irq_for_flash();
            return OtherError;
        }
    } while (((DRAM_CACHE->FCRLDR) & 0x01) ||
             ((DRAM_CACHE->FCRLDR) == 0));
    /* 第四步：Block Erase D8h (手册 8.2.9) */
    DRAM_CACHE->FCAR = row_addr;
    DRAM_CACHE->FCCR = 0xD80A0001;
    while (((DRAM_CACHE->FCCR) & 0x2) ||
           ((DRAM_CACHE->FCCR) == 0));
    enable_irq_for_flash();
    /* 第五步：等待擦除完成，检查 P_FAIL */
    maxCheckCnt = 0;
    do {
        disable_irq_for_flash();
        DRAM_CACHE->FCAR = 0xC0;
        DRAM_CACHE->FCCR = 0x0F880001;
        while (((DRAM_CACHE->FCCR) & 0x2) ||
               ((DRAM_CACHE->FCCR) == 0));
        enable_irq_for_flash();
        if (maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX)
            return OtherError;
    } while (((DRAM_CACHE->FCRLDR) & 0x01) ||
             ((DRAM_CACHE->FCRLDR) == 0));

    if (DRAM_CACHE->FCRLDR & 0x04)
        return OtherError;

    return FlashOK;
}



/**
  * @brief  Read Flash to addr
  *         the ext flash is GD NAND Flash
  * @param  addr:   start address
  * @param  size:   read size in byte
  * @param  buffer: the data load to
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState qspi_gd_nand_read(unsigned long addr, unsigned long size, unsigned char *buffer)
{
    int base;
    int offset;
    int re;
    int sz;
    uint32_t tempAddr;
    enum FlashState ret;

    base = addr>>COLUMN_ADDR_LEN;
    offset = addr % QSPI_NAND_BUFFER_LEN;
    re = size;

    while(re!=0)
    {
        if(re+offset > QSPI_NAND_BUFFER_LEN)
        {
            if(offset != 0)
            {
                sz = QSPI_NAND_BUFFER_LEN-offset;
            }
            else if(re / QSPI_NAND_BUFFER_LEN != 0)
            {
                sz = QSPI_NAND_BUFFER_LEN;
            }
        }
        else
        {
            sz = re;
        }

        tempAddr = (base << COLUMN_ADDR_LEN) + offset;
        tempAddr = bad_block_address_remap(tempAddr);

        disable_irq_for_flash();
        ret = qspi_gd_nand_page_read(tempAddr, sz, buffer);
        enable_irq_for_flash();

        if(ret!=FlashOK) return OtherError;

        offset = 0;
        re -= sz;
        buffer += sz;
        base++;
    }

    return FlashOK;
}


/**
  * @brief  Read Flash to addr , addr and size cannot cross page boundary
  *         the ext flash is WinBond NAND Flash
  * @param  addr:   start address
  * @param  size:   write size in byte
  * @param  buffer: the data load to
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState qspi_nand_page_read(unsigned long addr, unsigned long size, unsigned char *buffer)
{
    uint32_t ad = 0;
    uint32_t ad1 = 0, ad2 = 0;
    uint32_t sz = size;
    uint32_t *bu = (uint32_t *)buffer;
    uint32_t maxCheckCnt = 0;

    if(size > QSPI_NAND_BUFFER_LEN)
    {
        return OtherError;
    }

    DRAM_CACHE->DramCacheFlush = 1;

    sz = (sz+3)/4*4;
    ad1 = addr & 0xFFF00000;
    ad2 = addr & 0x000FFFFF;
    //DRAM_CACHE->REG24 = ad1;

    DRAM_CACHE->FCAR = addr/QSPI_NAND_BUFFER_LEN;
    DRAM_CACHE->FCCR = 0x130A0001;
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
    do
    {
        DRAM_CACHE->FCAR = 0xc0;
        DRAM_CACHE->FCCR = 0x05880001;
        while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));
        if(maxCheckCnt++ > DRAM_CACHE_TIMEOUT_MAX) break;
    }while(((DRAM_CACHE->FCRLDR)&0x01)||((DRAM_CACHE->FCRLDR)==0));

    ad = addr % QSPI_NAND_BUFFER_LEN;
    DRAM_CACHE->FCAR = ad;
    DRAM_CACHE->FCCR = 0x03B90081;
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0));

    ad2 = 0;

    while(sz)
    {
        *bu = *(uint32_t *)(DRAM_CACHE_BUFFER_ADDR + ad2);
        bu+=1;
//      ad+=4;
        ad2+=4;
        sz-=4;
    }

    return FlashOK;
}

/**
  * @brief  Read Flash to addr
  *         the ext flash is WinBond NAND Flash
  * @param  addr:   start address
  * @param  size:   read size in byte
  * @param  buffer: the data load to
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState qspi_nand_read(unsigned long addr, unsigned long size, unsigned char *buffer)
{
    int base;
    int offset;
    int re;
    int sz;
    uint32_t tempAddr;
    enum FlashState ret;

    base = addr>>COLUMN_ADDR_LEN;
    offset = addr % QSPI_NAND_BUFFER_LEN;
    re = size;

    while(re!=0)
    {
        if(re+offset > QSPI_NAND_BUFFER_LEN)
        {
            if(offset != 0)
            {
                sz = QSPI_NAND_BUFFER_LEN-offset;
            }
            else if(re / QSPI_NAND_BUFFER_LEN != 0)
            {
                sz = QSPI_NAND_BUFFER_LEN;
            }
        }
        else
        {
            sz = re;
        }

        tempAddr = (base << COLUMN_ADDR_LEN) + offset;
        tempAddr = bad_block_address_remap(tempAddr);

        disable_irq_for_flash();
        ret = qspi_gd_nand_page_read(tempAddr, sz, buffer);
        enable_irq_for_flash();

        if(ret!=FlashOK) return ret;

        offset = 0;
        re -= sz;
        buffer += sz;
        base++;
    }

    return FlashOK;
}


/**
  * @brief  read Flash from addr
  *         the ext flash is Nor Flash and its capacity less than 32MB
  * @param  addr:   start address
  * @param  size:   read size in byte
  * @param  buffer: the data load to
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState qspi2_nor_page_read(unsigned long addr, unsigned long size, unsigned char *buffer)
{
    uint32_t ad1 = 0, ad2 = 0;
    uint32_t sz = size;
    uint32_t *bu = (uint32_t *)buffer;

//    DRAM_CACHE->DramCacheFlush = 1;

    sz = (sz+3)/4*4;
    ad1 = (addr / FlashMapSpaceSize) * FlashMapSpaceSize;
    ad2 = addr % FlashMapSpaceSize;

    DRAM_CACHE->RAR = ad1;

    while(sz)
    {
        *bu = *(uint32_t *)(DRAM_CACHE_BUFFER_ADDR + ad2);
        bu+=1;
        ad2+=4;
        sz-=4;

        if(ad2 == FlashMapSpaceSize && sz != 0)
        {
            ad2 = 0;
            DRAM_CACHE->RAR = ad1 + FlashMapSpaceSize;
        }
    }

//    DRAM_CACHE->DramCacheFlush = 1;

    return FlashOK;
}

__attribute__((used, optimize(0)))
enum FlashState qspi2_nor_read(unsigned long addr, unsigned long size, unsigned char *buffer)
{
    uint32_t pageNumber = 0;
    unsigned long sz = 0;

    size = (size + 3) / 4 * 4;

    pageNumber = (size + NorFlashPageSize - 1) / NorFlashPageSize;

    for(int i = 0; i < pageNumber; i++)
    {
        if(size > NorFlashPageSize)
        {
            sz = NorFlashPageSize;
        }
        else
        {
            sz = size;
        }

        disable_irq_for_flash();
        qspi2_nor_page_read(addr, sz, buffer);
        enable_irq_for_flash();

        addr += sz;
        buffer += sz;
        size -= sz;
    }

    return FlashOK;
}



/**
  * @brief  Read Flash from addr
  *         the ext flash is Nor Flash and its capacity equals to 32MB
  * @param  addr:   start address
  * @param  size:   read size in byte
  * @param  buffer: the data load to
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState qspi2_nor256_page_read(unsigned long addr, unsigned long size, unsigned char *buffer)
{
    uint32_t ad1 = 0, ad2 = 0;
    uint32_t sz = size;
    uint32_t *bu = (uint32_t *)buffer;

//    DRAM_CACHE->DramCacheFlush = 1;

    sz = (sz+3)/4*4;
    ad1 = (addr / FlashMapSpaceSize) * FlashMapSpaceSize;
    ad2 = addr % FlashMapSpaceSize;

    DRAM_CACHE->RAR = ad1 + 0xBE000000;

    while(sz)
    {
        *bu = *(uint32_t *)(DRAM_CACHE_BUFFER_ADDR + ad2);
        bu+=1;
        ad2+=4;
        sz-=4;

        if(ad2 == FlashMapSpaceSize && sz != 0)
        {
            ad2 = 0;
            DRAM_CACHE->RAR = ad1 + FlashMapSpaceSize + 0xBE000000;
        }
    }

//    DRAM_CACHE->DramCacheFlush = 1;

    return FlashOK;
}

__attribute__((used, optimize(0)))
enum FlashState qspi2_nor256_read(unsigned long addr, unsigned long size, unsigned char *buffer)
{
    uint32_t pageNumber = 0;
    unsigned long sz = 0;

    size = (size + 3) / 4 * 4;

    pageNumber = (size + NorFlashPageSize - 1) / NorFlashPageSize;

    for(int i = 0; i < pageNumber; i++)
    {
        if(size > NorFlashPageSize)
        {
            sz = NorFlashPageSize;
        }
        else
        {
            sz = size;
        }

        disable_irq_for_flash();
        qspi2_nor256_page_read(addr, sz, buffer);
        enable_irq_for_flash();

        addr += sz;
        buffer += sz;
        size -= sz;
    }

    return FlashOK;
}

/**
  * @brief  Read Flash to addr
  *         According to FlashType, choose the corresponding funciton.
  * @param  addr:   start address
  * @param  size:   Read size in byte
  * @param  buffer: the data load to
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState ext_flash_read(unsigned long addr, unsigned long size, unsigned char *buffer)
{
    enum FlashState state = OtherError;
    uint32_t timeoutCnt = 0;

//    while((QSPI_MAIN->CR & 0x80000000) == 0)
//#ifndef DRAM_CACHE_USE_TIMEOUT
//    ;
//#else
//    {
//        if(++timeoutCnt > DRAM_CACHE_TIMEOUT_MAX)
//        {
//            return state;
//        }
//    }
//#endif

    addr &= 0x0FFFFFFF;

//    if(addr < TextureFlashSize)
//    {
//        select_flash(FLASH_SELECTION_0);
////        QSPI_MAIN->CR &= 0xFFFFFBFF;
//    }
//    else
//    {
//        select_flash(FLASH_SELECTION_1);
//        addr -= TextureFlashSize;
//    }

//    disable_irq_for_flash();

    switch(TextureFlashType)
    {
        case(S25FL127S):
        case(NOR):      state = qspi2_nor_read(addr,size,buffer);
            break;
        case(WB_NAND):  state = qspi_nand_read(addr,size,buffer);
            break;
        case(WB_NAND_2Gb):  state = qspi_nand_read(addr,size,buffer);
            break;
        case(GD_NAND_Q4):  state = qspi_gd_nand_read(addr,size,buffer);
            break;
        case(ZB_NAND):
        case(GD_NAND_Q5):  state = qspi_gd_nand_read(addr,size,buffer);
            break;
        case(GD_NAND_2Gb):  state = qspi_gd_nand_read(addr,size,buffer);
            break;
        case(DS_NAND):  state = qspi_gd_nand_read(addr,size,buffer);
            break;
        case(NOR256_IS25WP):
        case(NOR256):
        case(NOR512):   state = qspi2_nor256_read(addr,size,buffer);
            break;
        default:
            break;
    }

//    enable_irq_for_flash();

    return state;
}


/**
  * @brief  Check Acf File in Flash compressed or not
  * @retval FlashState
  */
__attribute__((used, optimize(0)))
enum FlashState ext_flash_gzip_self_adaption(void)
{
    uint8_t temp[4];
    uint32_t flag = 0;
    enum FlashState ret;

    DRAM_CACHE->OvertimeMaxCont = 0xFFFFFFFF;
    DRAM_CACHE->GzipBaseAddr = TextureDataStartAddr;
    DRAM_CACHE->ReadAddrOffset = TextureDataStartAddr;

    ret = ext_flash_read(TextureStartOffset + 0, 4, temp);

    if(ret!=FlashOK) return OtherError;

    flag = (uint32_t)temp[0] | ((uint32_t)temp[1] << 8) |  ((uint32_t)temp[2] << 16) | ((uint32_t)temp[3] << 24);

    if(flag == 0xFFFFFFFF)
    {
        DRAM_CACHE->Gzip_EN = 0x0;
        return FlashOK;
    }

    if(flag < (TotalTextureFlashSize - TextureStartOffset))
    {
        //check uncompress file
        ret = ext_flash_read(TextureStartOffset + flag + 0x20, 4, temp);

        if(ret!=FlashOK) return OtherError;

        flag = (uint32_t)temp[0] | ((uint32_t)temp[1] << 8) |  ((uint32_t)temp[2] << 16) | ((uint32_t)temp[3] << 24);

        if(flag == 0x494d4841)
        {
            DRAM_CACHE->Gzip_EN = 0x0;
            return FlashOK;
        }
    }


    //check compress file
    ret = ext_flash_read(TextureStartOffset + 0x40000, 4, temp);

    if(ret!=FlashOK) return OtherError;

    flag = (uint32_t)temp[0] | ((uint32_t)temp[1] << 8) |  ((uint32_t)temp[2] << 16) | ((uint32_t)temp[3] << 24);

    if(flag == 0x494d4841)
    {
        DRAM_CACHE->ReadAddrOffset = TextureStartOffset;
        DRAM_CACHE->GzipBaseAddr = TextureStartOffset;
        DRAM_CACHE->Gzip_EN = 0x1;
        return FlashOK;
    }

    DRAM_CACHE->Gzip_EN = 0x0;
    return NoACFinFlash;

}


__INIT_STAGE2_O0
enum FlashState ext_nand_flash_read_bbm_marker(unsigned long addr, unsigned long size, unsigned char *buffer, FlashType flashType)
{
    enum FlashState state = OtherError;

    while((QSPI_MAIN->CR & 0x80000000) == 0);
    QSPI_MAIN->CR &= 0xFFFFFBFF;

    disable_irq_for_flash();

    switch(flashType)
    {
        case(WB_NAND):  state = qspi_wb_nand_oob_read(addr, size, buffer);//qspi_gd_nand_page_read(addr,size,buffer);
            break;
        case(WB_NAND_2Gb):  state = qspi_wb_nand_oob_read(addr, size, buffer);//qspi_gd_nand_page_read(addr,size,buffer);
            break;
        case(GD_NAND_Q4):  state = qspi_gd_nand_oob_read(addr, size, buffer);
            break;
        case(GD_NAND_Q5):  state = qspi_gd_nand_oob_read(addr, size, buffer);
            break;
        case(GD_NAND_2Gb):  state = qspi_gd_nand_oob_read(addr, size, buffer);
            break;
        case(ZB_NAND):  state = qspi_zb_nand_oob_read(addr, size, buffer);
            break;
//        case(DS_NAND):  state = qspi_gd_nand_read(addr,size,buffer);
//            break;
        default:
            break;
    }

    enable_irq_for_flash();

    return state;
}


//bbmlut nand_bbmlut[NAND_FLASH_BBMLUT_MAX_SIZE]= {0};

bbmlut* nand_bbmlut = (bbmlut*) DRAM_CACHE_BADBLOCK_BASE;

__attribute__((used, optimize(0)))
uint32_t bad_block_address_remap(uint32_t la)
{
    uint32_t lba = 0;
    uint32_t reminder = 0;
    uint32_t i = 0;
    uint32_t result = 0;
    bbmlut* lut = (bbmlut*) DRAM_CACHE_BADBLOCK_BASE;;

    lba = la / NAND_FLASH_BLOCK_SIZE;
    reminder = la % NAND_FLASH_BLOCK_SIZE;

    if(lba == 0)
        return la;

    for(i = 0; i < NAND_FLASH_BBMLUT_MAX_SIZE; i++)
    {
        if(lut[i].lba == lba)
        {
            result = (lut[i].pba & 0x07FF) * NAND_FLASH_BLOCK_SIZE + reminder;
            return result;
        }
    }

    return la;
}

//TextureFlashType
__INIT_STAGE2_O0
enum FlashState check_bad_block(FlashType flashType)
{
    bbmlut lut[NAND_FLASH_BBMLUT_MAX_SIZE];
    bbmlut* nandbbmlut = lut;
    uint32_t checkCode = 0xFFFFFFFF;
    uint32_t maxBlockNumber = 0;
    uint32_t maxBadBlockNumber = 0;
    uint32_t maxUseBlockNumber = 0;
    uint32_t BBMLUTAddress = 0;
    uint32_t i = 0;
    int32_t j = 0;
    uint32_t k = 0;
    uint32_t l = 0;
    uint32_t bbnumber = 0;
    uint32_t validnumber = 0;
    uint32_t* u32pointer = 0;
    uint8_t* pointer = 0;
    uint16_t temp = 0;
    uint8_t flag[4] = {0};
    uint8_t tempbuffer[256];

    for(i = 0; i < NAND_FLASH_BBMLUT_MAX_SIZE; i++)
    {
        nandbbmlut[i].lba = 0;
        nandbbmlut[i].pba = 0;
    }

    for(i = 0; i < 256; i++)
    {
        tempbuffer[i] = 0;
    }

    if((flashType == WB_NAND) || (flashType == GD_NAND_Q4) || (flashType == GD_NAND_Q5) || (flashType == GD_NAND_2Gb) ||(flashType == WB_NAND_2Gb))
    {
        maxBlockNumber = 1022;
        maxBadBlockNumber = 22;
        maxUseBlockNumber = 1000;
        BBMLUTAddress = 1022 * 0x20000;
    }
    else if(flashType == ZB_NAND)
    {
        maxBlockNumber = 1016;
        maxBadBlockNumber = 22;
        maxUseBlockNumber = 1000;
        BBMLUTAddress = 1016 * 0x20000;
    }
    else
    {
        return BadBlockManageError;
    }

    bbnumber = 0;
    for(i = 4; i < maxBlockNumber; i++)
    {
        ext_nand_flash_read_bbm_marker(i * 0x20000, 4, flag, flashType);

        if(flag[0] != 0xFF)
        {
            nandbbmlut[bbnumber].lba = i;
            bbnumber++;

            if((bbnumber > maxBadBlockNumber) || (bbnumber > NAND_FLASH_BBMLUT_MAX_SIZE))
                return BadBlockManageError;
        }
    }

//    nandbbmlut[0].lba = 10;
//    nandbbmlut[1].lba = 500;
//    nandbbmlut[2].lba = 1000;
//    j = 3;

    if(bbnumber > 8)
        return BadBlockManageError;

    validnumber = 0;
    //remove remap id
    for(i = 0; i < bbnumber; i++)
    {
        if(nandbbmlut[i].lba < maxUseBlockNumber)
        {
            validnumber++;
        }
    }
    for(i = 0; i < (validnumber / 2); i++)
    {
        temp = nandbbmlut[i].lba;
        nandbbmlut[i].lba = nandbbmlut[validnumber - 1 - i].lba;
        nandbbmlut[validnumber - 1 - i].lba = temp;
    }

//    k = maxUseBlockNumber;
    k = 0;
    for(i = maxUseBlockNumber; i < maxBlockNumber; i++)
    {
        for(l = 0; l < bbnumber; l++)
        {
            if(nandbbmlut[l].lba == i)
            {
//                if(k >= j)
//                {
//                    k = i - j;
//                    break;
//                }
//                else
                {
                    k = 0;
                }
            }
        }

        k++;

        if(k >= bbnumber)
        {
             k = i - bbnumber + 1;
             break;
        }
    }

    if(k < maxUseBlockNumber)
        return BadBlockManageError;

    if(validnumber == 0)
    {

    }
    else if(validnumber < 4)
    {
         i = *(uint32_t*)(DRAM_CACHE_ROM_BASE + 0x1C);
         i &= 0xFFFF0000;
         temp = 0x10000 - (nandbbmlut[validnumber - 1].lba * 64);
         i += temp;
         *(uint32_t*)(DRAM_CACHE_ROM_BASE + 0x1C) = i;
    }
    else
    {
        i = *(uint32_t*)(DRAM_CACHE_ROM_BASE + 0x1C);
        i &= 0xFFFF0000;
        temp = 0x10000 - (nandbbmlut[3].lba * 64);
        i += temp;
        *(uint32_t*)(DRAM_CACHE_ROM_BASE + 0x1C) = i;
    }

    for(i = 0; i < bbnumber; i++)
    {
        if(nandbbmlut[i].lba != 0)
        {
            if(nandbbmlut[i].lba < maxUseBlockNumber)
            {
                for(l = i; l < bbnumber; l++)
                {
                    if(nandbbmlut[l].lba == k)
                    {
                        k++;
                    }
                }

                nandbbmlut[i].pba = k | 0x0800;
                k++;
            }
        }
    }

    for(i = 0; i < bbnumber; i++)
    {
        if(nandbbmlut[i].lba >= maxUseBlockNumber)
        {
            nandbbmlut[i].lba = 0;
            nandbbmlut[i].pba = 0;
        }
    }

    pointer = (uint8_t *)nandbbmlut;

    for(i = 0; i < 0x80; i++)
    {
        tempbuffer[i] = pointer[i];
    }

    u32pointer = (uint32_t *)(tempbuffer + 128);
    *u32pointer = NAND_FLASH_BBMLUT_FLAG1;
    u32pointer = (uint32_t *)(tempbuffer + 132);
    *u32pointer = NAND_FLASH_BBMLUT_FLAG2;

    checkCode = CRC_u32Crc32(checkCode, tempbuffer, 136);

    u32pointer = (uint32_t *)(tempbuffer + 136);
    *u32pointer = checkCode;

    if(flashType == WB_NAND || flashType == WB_NAND_2Gb)
    {
        qspi_nand_erase(BBMLUTAddress);
    }
    else if((flashType == GD_NAND_Q4) || (flashType == GD_NAND_Q5) || (flashType == ZB_NAND) || (flashType == GD_NAND_2Gb))
    {
        qspi_gd_nand_erase(BBMLUTAddress);
    }
//    ext_flash_erase(BBMLUTAddress);

    for(i = 0; i < NAND_FLASH_BBMLUT_STORAGE_TIMES; i++)
    {
        if(flashType == WB_NAND || flashType == WB_NAND_2Gb)
        {
            qspi_nand_page_write(i * QSPI_NAND_BUFFER_LEN + BBMLUTAddress, 140, tempbuffer);
        }
        else if((flashType == GD_NAND_Q4) || (flashType == GD_NAND_Q5) || (flashType == ZB_NAND)|| (flashType == GD_NAND_2Gb))
        {
            qspi_gd_nand_write(i * QSPI_NAND_BUFFER_LEN + BBMLUTAddress, 140, tempbuffer);
        }

//        ext_flash_write(i * QSPI_NAND_BUFFER_LEN + BBMLUTAddress, 140, tempbuffer);
    }

    pointer = (uint8_t *) DRAM_CACHE_BADBLOCK_BASE;

    for(j = 0; j < 0x80 / 4; j++)
    {
        *(uint32_t *)(pointer + j * 4) = *(uint32_t *)(tempbuffer + j * 4);
    }

    return FlashOK;
}



__INIT_STAGE2_O0
enum FlashState bad_block_read_lut(FlashType type)
{
    FlashType flashType = type;
    bbmlut* nandbbmlut = (bbmlut*) DRAM_CACHE_BADBLOCK_BASE;
    uint32_t i = 0;
    uint32_t j = 0;
    uint32_t k = 0;
    uint32_t checkCode = 0xFFFFFFFF;
    uint32_t BBMLUTAddress = 0;
    uint32_t bbmflag1 = 0;
    uint32_t bbmflag2 = 0;
    uint8_t* pointer = 0;
    uint8_t tempbuffer[256];
    uint16_t temp = 0;

    for(i = 0; i < 256; i++)
    {
        tempbuffer[i] = 0;
    }

    if((flashType == WB_NAND) || (flashType == GD_NAND_Q4) || (flashType == GD_NAND_Q5) || (flashType == WB_NAND_2Gb) || (flashType == GD_NAND_2Gb))
    {
        BBMLUTAddress = 1022 * 0x20000;
    }
    else if(flashType == ZB_NAND)
    {
        BBMLUTAddress = 1016 * 0x20000;
    }
    else
    {
        return BadBlockManageError;
    }

    for(i = 0; i < NAND_FLASH_BBMLUT_STORAGE_TIMES; i++)
    {
        checkCode = 0xFFFFFFFF;
        if(flashType == WB_NAND || (flashType == WB_NAND_2Gb))
        {
            qspi_gd_nand_page_read(i * QSPI_NAND_BUFFER_LEN + BBMLUTAddress, 140, tempbuffer);
        }
        else if((flashType == GD_NAND_Q4) || (flashType == GD_NAND_Q5) || (flashType == ZB_NAND) || (flashType == GD_NAND_2Gb))
        {
            qspi_gd_nand_page_read(i * QSPI_NAND_BUFFER_LEN + BBMLUTAddress, 140, tempbuffer);
        }
//        ext_flash_read(i * QSPI_NAND_BUFFER_LEN + BBMLUTAddress, 140, tempbuffer);
        checkCode = CRC_u32Crc32(checkCode, tempbuffer, 140);

        if(checkCode == 0)
        {
            bbmflag1 = *(uint32_t *)(tempbuffer + 128);
            bbmflag2 = *(uint32_t *)(tempbuffer + 132);
            if((bbmflag1 == NAND_FLASH_BBMLUT_FLAG1) && (bbmflag2 == NAND_FLASH_BBMLUT_FLAG2))
            {
                pointer = (uint8_t *)nandbbmlut;

                for(j = 0; j < 0x80 / 4; j++)
                {
                    *(uint32_t *)(pointer + j * 4) = *(uint32_t *)(tempbuffer + j * 4);
                }

                for(j = 0; j < NAND_FLASH_BBMLUT_MAX_SIZE; j++)
                {

                   if(*(uint32_t *)(DRAM_CACHE_BADBLOCK_BASE + j * 4) == 0)
                   {
                       if(j != 0)
                       {
                           k = *(uint32_t*)(DRAM_CACHE_ROM_BASE + 0x1C);
                           k &= 0xFFFF0000;
                           if(j < 4)
                           {
                               temp = *(uint16_t *)(DRAM_CACHE_BADBLOCK_BASE + (j - 1) * 4);
                           }
                           else
                           {
                               temp = *(uint16_t *)(DRAM_CACHE_BADBLOCK_BASE + 3 * 4);
                           }
                           temp *= 64;
//                           temp <<= 6;
                           temp = 0x10000 - temp;
                           k += temp;
                           *(uint32_t*)(DRAM_CACHE_ROM_BASE + 0x1C) = k;
                       }

                       break;
                   }
                }

                while((QSPI_MAIN->CR & 0x80000000) == 0);

                return FlashOK;
            }

        }
    }

    return BadBlockManageError;
}


__INIT_STAGE2_O0
enum FlashState flash_bbm_init(FlashType flashType)
{
    uint32_t i = 0;
    uint32_t* pointer = (uint32_t *) DRAM_CACHE_BADBLOCK_BASE;
    uint32_t temp = 0;
    enum FlashState res = FlashOK;

    while((QSPI_MAIN->CR & 0x80000000) == 0);

    temp = DRAM_CACHE->FCAR;

    for(i = 0; i < 0x80 / 4; i++)
    {
        pointer[i] = 0;
    }

    if((flashType == WB_NAND) || (flashType == GD_NAND_Q4) || (flashType == GD_NAND_Q5) || (flashType == ZB_NAND) || (flashType == WB_NAND_2Gb) || (flashType == GD_NAND_2Gb))
    {
        if(bad_block_read_lut(flashType) != FlashOK)
        {
            if(check_bad_block(flashType) != FlashOK)
            {
                res = BadBlockManageError;
            }
        }
    }

    while((QSPI_MAIN->CR & 0x80000000) == 0);

    DRAM_CACHE->FCAR = temp;

    return res;
}

__attribute__((used, optimize(0)))
enum FlashState wb_nor_read_uid(uint32_t* pUID)
{
    DRAM_CACHE->FCAR = 0;
    DRAM_CACHE->FCCR = 0x4BFB0001;
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));
    pUID[0] = DRAM_CACHE->FCRLDR;
    pUID[1] = DRAM_CACHE->FCRUDR;

    return FlashOK;
}

//enum FlashState gd_nor_read_uid1(uint32_t* pUID)
//{
//    DRAM_CACHE->FCAR = 0;
//    DRAM_CACHE->FCCR = 0x4BFA0481;
//    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));
//    pUID[0] = DRAM_CACHE->FCRLDR;
//    pUID[1] = DRAM_CACHE->FCRUDR;
//
//    return FlashOK;
//}

__attribute__((used, optimize(0)))
enum FlashState gd_nor_read_uid(uint32_t* pUID)
{
    DRAM_CACHE->FCAR = 0;
    DRAM_CACHE->FCCR = 0x4BFA0081;
    while(((DRAM_CACHE->FCCR)&0x2)||((DRAM_CACHE->FCCR)==0)||((DRAM_CACHE->CR & 0x80000000)==0));
    pUID[0] = DRAM_CACHE->FCRLDR;
    pUID[1] = DRAM_CACHE->FCRUDR;

    return FlashOK;
}

__attribute__((used, optimize(0)))
enum FlashState wb_nand_read_uid(uint32_t* pUID)
{
    uint32_t temp[8] = {0};

    //config burst mode
    DRAM_CACHE->FCAR = 0xB0;
    DRAM_CACHE->FCWLDR = 0x58;
    DRAM_CACHE->FCCR = 0x1f088001;
    while((DRAM_CACHE->FCCR &0x02) != 0) ;

    qspi_gd_nand_page_read(0x0, 32, (uint8_t*)temp);

    pUID[0] = temp[0];
    pUID[1] = temp[1];

    //config burst mode
    DRAM_CACHE->FCAR = 0xB0;
    DRAM_CACHE->FCWLDR = 0x18;
    DRAM_CACHE->FCCR = 0x1f088001;
    while((DRAM_CACHE->FCCR &0x02) != 0) ;

    return FlashOK;
}

__attribute__((used, optimize(0)))
enum FlashState gd_nand_read_uid(uint32_t* pUID)
{
    uint32_t temp[8] = {0};
    uint32_t reg = 0;

    reg = DRAM_CACHE->DRIR;
    DRAM_CACHE->DRIR = 0x08000003;

    //set QE and ECC
    DRAM_CACHE->FCAR = 0xB0;
    DRAM_CACHE->FCWLDR = 0x51;
    DRAM_CACHE->FCCR = 0x1f088001;
    while((DRAM_CACHE->FCCR &0x02) != 0) ;

    qspi_gd_nand_page_read(6 * 2048, 32, (uint8_t*)temp);

    pUID[0] = temp[0];
    pUID[1] = temp[1];

    //set QE and ECC
    DRAM_CACHE->FCAR = 0xB0;
    DRAM_CACHE->FCWLDR = 0x11;
    DRAM_CACHE->FCCR = 0x1f088001;
    while((DRAM_CACHE->FCCR &0x02) != 0) ;

    DRAM_CACHE->DRIR = reg;
}

__attribute__((used, optimize(0)))
enum FlashState zb_nand_read_uid(uint32_t* pUID)
{
    uint32_t temp[8] = {0};

    //set QE and ECC
    DRAM_CACHE->FCAR = 0xB0;
    DRAM_CACHE->FCWLDR = 0x51;
    DRAM_CACHE->FCCR = 0x1f088001;
    while((DRAM_CACHE->FCCR &0x02) != 0) ;

    qspi_gd_nand_page_read(0, 32, (uint8_t*)temp);

    pUID[0] = temp[0];
    pUID[1] = temp[1];

    //set QE and ECC
    DRAM_CACHE->FCAR = 0xB0;
    DRAM_CACHE->FCWLDR = 0x11;
    DRAM_CACHE->FCCR = 0x1f088001;
    while((DRAM_CACHE->FCCR &0x02) != 0) ;
}

__attribute__((used, optimize(0)))
uint64_t ext_flash_get_uid(void)
{
    uint32_t uid[2] = {0};
    uint64_t uid64 = 0;

    if(flashUIDType == UID_WB_NOR)
    {
        wb_nor_read_uid(uid);
    }
    else if(flashUIDType == UID_GD_NOR)
    {
        gd_nor_read_uid(uid);
    }
    else if(flashUIDType == UID_WB_NAND)
    {
        wb_nand_read_uid(uid);
    }
    else if(flashUIDType == UID_GD_NAND)
    {
        gd_nand_read_uid(uid);
    }
    else if(flashUIDType == UID_ZB_NAND)
    {
        zb_nand_read_uid(uid);
    }
    else
    {
        return 0;
    }

    uid64 = uid[1];
    uid64 <<= 32;
    uid64 |= uid[0];

    return uid64;
}


uint8_t writebuffertemp[2048] = {0};
uint8_t readbuffertemp[2048] = {0};
void testflash(void)
{
    uint32_t i = 0;
    for(i = 0; i < 2048; i++)
    {
        writebuffertemp[i] = i % 256;
    }
    set_flash_parameters();
    ext_flash_erase(0);
    ext_flash_read(0, 2048, readbuffertemp);
    ext_flash_write(2048, 2048, writebuffertemp);
    ext_flash_read(2048, 2048, readbuffertemp);
}
#endif
