#include "gc90xx_hal.h"
#include "gc9005_flash.h"
#include "rtdef.h"
#include "crc_c1.h"


uint8_t NandFlashBuffer[128 * 1024] = {0};

#define disable_irq_for_flash()         uint32_t level; level = __RV_CSR_READ_CLEAR(CSR_MSTATUS, MSTATUS_MIE)

#define enable_irq_for_flash()          __RV_CSR_WRITE(CSR_MSTATUS, level);

#define DRAM_CACHE_ROM_BASE      (0x40109080)
#define DRAM_CACHE_BADBLOCK_BASE (0x40109000)

#define STAGE2_CODE_START_ADDE   (0xA0000800)
#define QSPI_DATA_START_ADDR     (0x42000800)
#define ILM_DATA_START_ADDR      (0x00080800)

#define InitStage2CodeMaxSize    (20480)
#define NorFlashPageSize         (256)
#define NandFlashPageSize        (2048)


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
    if((FlashID == 0x001940EF) || (FlashID == 0xC81940C8) || (FlashID == 0x20194020) || (FlashID == 0x5E19405E) || FlashID == 0x9d19709d)
    {
        TextureFlashType = NOR256; //32MB nor flash  W25Q256 & GD25Q256 & GD25Q257 & XM25QH256 & ZB25Q256
    }
    else if((FlashID == 0x002040EF) || (FlashID == 0xFF1A47C8) || (FlashID == 0x20204620))
    {
        TextureFlashType = NOR512; //64MB nor flash  W25Q512 & GD25B512
    }
    else if(FlashID == 0x4D182001)
    {
      TextureFlashType = S25FL127S; //16MB nor flash
    }
    else if((FlashID == 0x001840EF) || (FlashID == 0x001870EF) || (FlashID == 0xC81840C8) || (FlashID == 0x68184068) || (FlashID == 0x20187020) || (FlashID == 0x5E18405E) || (FlashID == 0x20184020))
    {
        TextureFlashType = NOR; //16MB nor flash  W25Q128 & GD25Q127 & BY25Q128 & XM25QH128 & ZB25VQ128 & XM25QH128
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
    else if(FlashID == 0xC848B1C8)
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

    if((FlashID == 0x001940EF) || (FlashID == 0xC81940C8) || (FlashID == 0x20194020) || (FlashID == 0x5E19405E))
    {
        TextureFlashType = NOR256;// 32MB nor flash
//        TextureFlashSize = 32 * 1024 *1024;//W25Q256 & GD25Q257 & XM25QH256 & ZB25Q256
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
    else if((FlashID == 0x001840EF) || (FlashID == 0x001870EF) || (FlashID == 0xC81840C8) || (FlashID == 0x68184068) || (FlashID == 0x20187020) || (FlashID == 0x5E18405E) || (FlashID == 0x20184020))
    {
        TextureFlashType = NOR;// 16MB nor flash
//        TextureFlashSize = 16 * 1024 *1024;//W25Q128 & GD25Q127 & BY25Q128 & XM25QH128 & ZB25VQ128 & XM25QH128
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
    else if(FlashID == 0xC848B1C8)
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
    DRAM_CACHE->DSCR = 0xAB18001; //4x 1Gb, 128K per block, 2k per page, 2 byte addr
    DRAM_CACHE->PageInfo = set_device_size(1024) + USING_NAND_FLASH + PAGE_SIZE_2KB ;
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
    DRAM_CACHE->PageInfo = set_device_size(1024) + USING_NAND_FLASH + PAGE_SIZE_2KB;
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
    DRAM_CACHE->FCWLDR = 0x02;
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

typedef struct
{
    __IO uint32_t SIR;
    __IO uint32_t DV;
    __IO uint32_t CT;
    __IO uint32_t SR;
    __IO uint32_t STR;
    __IO uint32_t IMR;
    __IO uint32_t ORR;
    __IO uint32_t DTBR;
    __IO uint32_t MER;
    __IO uint32_t SBR;
    __IO uint32_t FBR;
    __IO uint32_t INTERRUPT;
    __IO uint32_t FSR;
    __IO uint32_t OUTPUTFORMAT;
    __IO uint32_t FILTERRANGE;
    uint32_t  RESERVED1[5];
    __IO uint32_t FRAMECOUNT;
    uint32_t  RESERVED2[3];
    __IO uint32_t RCR0;
    __IO uint32_t RCR1;
    uint32_t  RESERVED3[2];
    __IO uint32_t DIR0;
    __IO uint32_t DIR1;
    uint32_t  RESERVED4[2];
    __IO uint32_t CCLR0;
    __IO uint32_t CCUR0;
    __IO uint32_t CCLR1;
    __IO uint32_t CCUR1;
    uint32_t  RESERVED5[4];
    __IO uint32_t DPCLR0;
    __IO uint32_t DPCUR0;
    __IO uint32_t DPCLR1;
    __IO uint32_t DPCUR1;
    uint32_t  RESERVED6[4];
    __IO uint32_t EWC;          //enable window cut
    __IO uint32_t WCP0;         //cut window coordinate p0 {x0,y0}, 1.11.4
    __IO uint32_t WCP1;         //cut window coordinate p1 {x1,y1}, 1.11.4
    __IO uint32_t WCP2;         //cut window coordinate p2 {x2,y2}, 1.11.4
    __IO uint32_t WCP3;         //cut window coordinate p3 {x3,y3}, 1.11.4
    __IO uint32_t YW;           //rgb to y weight
    __IO uint32_t SBA;          //sram base addr
}   AHMI_TypeDef;

#define AHMI_BASE    0x50005000
#define AHMI         ((AHMI_TypeDef *) AHMI_BASE)

void DramCache_Reset(void)
{
    #define DRAMCACHEReset_EN     ((uint32_t)0x00000002)
    #define DRAMCACHEReset_DIS    ((uint32_t)0xfffffffd)
    /* DramCache reset */
    AHMI->CT |= DRAMCACHEReset_EN;
    AHMI->CT &= DRAMCACHEReset_DIS;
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
        state = qspi_gd_nand_Q5_init();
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
        state = qspi_gd_nand_Q5_config_flash();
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
    else if((FlashID == 0xC81940C8)  || (FlashID == 0x5E19405E))
    {
        TextureFlashType = NOR256;// 32MB nor flash
        TextureFlashSize = 32 * 1024 *1024;//GD25Q257 & GD25Q256 & ZB25Q256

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
    else if((FlashID == 0x001840EF) || (FlashID == 0x001870EF) || (FlashID == 0x20187020)|| (FlashID == 0x20184020))
    {
        TextureFlashType = NOR;// 16MB nor flash
        TextureFlashSize = 16 * 1024 *1024;//W25Q128 & XM25QH128 & ZB25VQ128 & XM25QH128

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
    else if(FlashID == 0xC848B1C8)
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

    else if((TextureFlashType == WB_NAND) || (TextureFlashType == GD_NAND_Q4) || (TextureFlashType == GD_NAND_Q5) || (TextureFlashType == DS_NAND) || (TextureFlashType == ZB_NAND))
    {
        return 128 * 1024;
    }
    else
    {
        return 64 * 1024;
    }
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
        state = flash_bbm_init(flashType);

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

    disable_irq_for_flash();

    ext_flash_clrWriteProtect();
    enable_irq_for_flash();

    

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

//    ext_flash_setWriteProtect();

//    enable_irq_for_flash();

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

    disable_irq_for_flash();
    ext_flash_clrWriteProtect();
    enable_irq_for_flash();

    if((TextureFlashType == WB_NAND) || (TextureFlashType == GD_NAND_Q4) || (TextureFlashType == GD_NAND_Q5) || (TextureFlashType == DS_NAND)  || (TextureFlashType == ZB_NAND) || (TextureFlashType == WB_NAND_2Gb) || (TextureFlashType == GD_NAND_2Gb))
    {
        addr = bad_block_address_remap(addr);
    }

    switch(TextureFlashType)
    {
        case(S25FL127S):
        case(NOR):
        {
 //           disable_irq_for_flash();
            state = qspi2_nor_sector_erase(addr);
 //           enable_irq_for_flash();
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
//            disable_irq_for_flash();
            state = qspi2_nor256_sector_erase(addr);
//            enable_irq_for_flash();
            break;
        }
        default:
            break;
    }

//    ext_flash_setWriteProtect();

//    enable_irq_for_flash();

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
enum FlashState qspi_gd_nand_page_write(unsigned long addr, unsigned long size, unsigned char *buffer)
{
    unsigned long ad = DRAM_CACHE_BUFFER_ADDR;
    unsigned long sz = size;
    unsigned long *bu = (unsigned long *)buffer;
    uint16_t addr1, addr2;
    uint32_t maxCheckCnt = 0;

    addr1 = addr % QSPI_NAND_BUFFER_LEN;                //column address
    addr2 = addr >> COLUMN_ADDR_LEN;    //page address

    ad |= addr1;
    sz = (sz+3)/4*4;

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
enum FlashState qspi_gd_nand_write(unsigned long addr, unsigned long size, unsigned char *buffer)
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
enum FlashState qspi_nand_page_write(unsigned long addr, unsigned long size, unsigned char *buffer)
{
    unsigned long ad = DRAM_CACHE_BUFFER_ADDR;
    unsigned long sz = size;
    unsigned long *bu = (unsigned long *)buffer;
    uint16_t addr1, addr2;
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
enum FlashState qspi_nand_write(unsigned long addr, unsigned long size, unsigned char *buffer)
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
enum FlashState qspi2_nor_page_write(unsigned long addr, unsigned long size, unsigned char *buffer)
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
enum FlashState qspi2_nor_write(unsigned long addr, unsigned long size, unsigned char *buffer)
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
enum FlashState qspi2_nor256_page_write(unsigned long addr, unsigned long size, unsigned char *buffer)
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
enum FlashState qspi2_nor256_write(unsigned long addr, unsigned long size, unsigned char *buffer)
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
enum FlashState ext_flash_write(unsigned long addr, unsigned long size, unsigned char *buffer)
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

//    disable_irq_for_flash();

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

//    enable_irq_for_flash();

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
enum FlashState inter_flash_write(unsigned long addr, unsigned long size, unsigned char *buffer)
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

    return state;
}

__attribute__((used, optimize(0)))
enum FlashState qspi_nand_write_interface(unsigned long addr, unsigned long size, unsigned char *buffer)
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
enum FlashState ext_nand_write(unsigned long addr, unsigned long size, unsigned char *buffer)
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
        case(WB_NAND):  state = qspi_gd_nand_ood_read(addr, size, buffer);//qspi_gd_nand_page_read(addr,size,buffer);
            break;
        case(WB_NAND_2Gb):  state = qspi_gd_nand_ood_read(addr, size, buffer);//qspi_gd_nand_page_read(addr,size,buffer);
            break;
        case(GD_NAND_Q4):  state = qspi_gd_nand_ood_read(addr, size, buffer);
            break;
        case(GD_NAND_Q5):  state = qspi_gd_nand_ood_read(addr, size, buffer);
            break;
        case(GD_NAND_2Gb):  state = qspi_gd_nand_ood_read(addr, size, buffer);
            break;
        case(ZB_NAND):  state = qspi_gd_nand_page_read(addr + 1024, size, buffer);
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
