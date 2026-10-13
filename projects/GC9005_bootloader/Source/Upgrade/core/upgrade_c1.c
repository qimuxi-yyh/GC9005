////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer:     AHMI 
//
// Create Date:   2021/07/05
// File Name:     upgrade_c1.c
// Project Name:  CPU0_Bootloader_Redesign
// 
// Revision:
// Revision 1.0.0 - File Created 2021/06/22 by Zhu Jiahai
////////////////////////////////////////////////////////////////////////////////

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>


#include "DrawProgramBar.h"
#include "crc_c1.h"
#include "upgrade_c1.h"
#include "em_ct.h"
#include "ParsePara.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#include "csi_hal_driver_flash.h"
#include "gc9005_encrypt.h"
#include "ABdriver.h"

#include "mbedtls/pk.h"
#include "mbedtls/error.h"

#if defined(FLASH_DRIVER_SUB)
#include "flash_common.h"
#include "flash_if.h"
#define DBG_TAG "Upg.Core"
#define DBG_LVL DBG_INFO
#include <rtdbg.h>
#endif
extern enum FlashType TextureFlashType;
extern uint32_t TotalTextureFlashSize;

/* variables to be used for save version information */

extern const char BootVersion[32];
extern const char Boot_compile_date[32];
extern const char Boot_compile_time[32];

static char SimGenAllVersion[32];


/* buffer for Texture upgrading */
uint8_t myUpgradebuffer[TextureBufferMaxSize] = {0} /* __attribute__((aligned(0x200))) */ ;
uint8_t myReadBuffer[TextureBufferMaxSize]  /* __attribute__((aligned(0x200))) */;

/* To save the size of cpu1.bin */
static uint32_t u32Cpu1BinSize = 0;

extern UPG_tstWorkBuf *UPG_pstWorkBuf;

extern uint32_t SCREEN_WIDTH;
extern uint32_t SCREEN_HEIGHT;
/* Saved the Flash size initiallized in Flash driver */
extern uint32_t TotalTextureFlashSize;

uint8_t gFileSignedInfo[1024];
const char* publicKey = "-----BEGIN PUBLIC KEY-----\n\
MIIBojANBgkqhkiG9w0BAQEFAAOCAY8AMIIBigKCAYEAyc6ttdnsOzN/JtQhXYHX\n\
CW2I4KCool6c1kU8RD1ktbPM5HlrSw/cHLwePiNXj/r0dhkUijCCPB3m4kVtR33e\n\
g7qr8OLoAhZjXBNBcKQRJFyAVFC9liGLkj3Y5Gl9342jve+adAvpY5/mHkYt5eK5\n\
SFcZdZ+tqbiIMiu407oNL76CXUpxiO1ydrso5VN3KxVZdKa4tBmH+I7cWxMmYJER\n\
Ln2QGJAGYKIr8YbkqIKKD04txmcU4REw8RGm6VsaIMBj9YmADH/Uw97Yp10ZZQdw\n\
FjPvTPAdYGtHB7GGmueZzmWgQk8y0ge2rlXuGKOTWBRyb9ksR7G9Kg0JOq0riIxr\n\
r13JttumyiQVpk5fE49gD2jeNTAX/LgRNKXwYz8hsP35pz1IPH2fP8rwPN9/OKxZ\n\
44EZRuXkcwkXq0C5nbmCRaU6FfyD4RcRhH68l3QNBV/xnL894tJhx2o4ek1e7F4Y\n\
VSvcVAouxUZOfNuuEuP7E0YV3kmF8aUhyiwYSIyLdbTvAgMBAAE=\n\
-----END PUBLIC KEY-----";


/**
  * @name       UPG_u32GetMaxTextureSize
  * @brief      Get max size of Texture that can be saved in Flash
  * @note        
  * @param      none
  * @retval     uint32_t: max size of Texture
  * @author     
  * @date       2023-09-25
  */
uint32_t UPG_u32GetMaxTextureSize(void)
{
    uint32_t res;
    uint32_t totalSize = TotalTextureFlashSize;
#if defined(USE_AB_DRIVER)
    totalSize >>= 1;
#endif


    if(totalSize > TEXTURE_FLASH_OFFSET)
    {
        res = totalSize - TEXTURE_FLASH_OFFSET;
    }
    else
    {
        res = TEXTURE_SIZE_MAX;
    }

    rt_kprintf("MaxTextureSize :%x\n",res);
    return res;
}

/**
  * @name       UPG_i32GetUpgFileName
  * @brief      Get indicated Upgrade file name
  * @note        
  * @param      fileIndex: indicate the file index
  * @param      ppFileName: the pointer to save the filename start address
  * @retval     The result: OK or ERR.
  * @author     
  * @date       2023-07-24
  */
int32_t UPG_i32GetUpgFileName(uint8_t fileIndex, uint8_t** ppFileName)
{
    if((NULL == ppFileName) || (fileIndex >= UPG_enUpgFileCount))
    {
        SYN_ERR_LOG(EM_enErrInParaInvalid, EM_enErrLevelFatal);
        return UPG_ERR;
    }
    else
    {
        *ppFileName = UPG_pstWorkBuf->pstPbConfig[UPG_pstWorkBuf->u8FileIndex].pu8FileName;
    }
    
    return UPG_OK;
}


/**
  * @name       UPG_u8GetCurUpgFileIndex
  * @brief      Get current Upgrade file index
  * @note        
  * @param      none
  * @retval     current Upgrade file index
  * @author     
  * @date       2023-07-24
  */
uint8_t UPG_u8GetCurUpgFileIndex(void)
{
   
    return UPG_pstWorkBuf->u8FileIndex;
   
}


/**
  * @name       UPG_u32GetCpu1BinSize
  * @brief      Get cpu1.bin size
  * @note       If just upgrade cpu1.bin, it will keep the exact value, else it return a defined value
  * @param      none
  * @retval     cpu1.bin size
  * @author     
  * @date       2023-07-28
  */
uint32_t UPG_u32GetCpu1BinSize(void)
{
    if(u32Cpu1BinSize != 0)
    {
        return u32Cpu1BinSize;
    }
    else
    {
        return APP_CPU1_SIZE;
    }
}


/**
  * @name       UPG_vKeepCpu1BinSize
  * @brief      Keep size of cpu1.bin 
  * @note       
  * @param      size: the size of cpu1.bin
  * @retval     none
  * @author     
  * @date       2023-07-28
  */
void UPG_vKeepCpu1BinSize(uint32_t size)
{
    u32Cpu1BinSize = size;
}


/**
  * @name       UPG_i32VerifyCPU0CodeByShareMemory
  * @brief      verify the validity of CPU0 code by share memory through CRC
  * @note       the original CRC value saved in the last four bytes 
  * @param      buffer: pointer to buffer
  * @param      size: size of the code in the buffer
  * @param      filetype: indicate the file type
  * @param      optype: option type
  * @retval     The result: OK or ERR.
  * @author     Zhu Jiahai
  * @date       2021-06-22
  */
int32_t UPG_i32VerifyCPU0CodeByShareMemory(uint8_t* buffer, uint32_t size, uint8_t filetype, uint8_t optype)
{
    //vPortEnterCritical();
    //VerifyFlashByShareMemory((uint32_t)buffer, size);
    //vPortExitCritical();
    
    return UPG_OK;
}

#if defined(FLASH_DRIVER_SUB)

static uint32_t UPG_u32Min(uint32_t a, uint32_t b)
{
    return (a < b) ? a : b;
}

#endif
/**
  * @name       UPG_i32VerifyCPUCodeFromBuffer
  * @brief      verify the validity of CPU code saved in the buffer through CRC
  * @note       the original CRC value saved in the last four bytes 
  * @param      buffer: pointer to buffer
  * @param      size: size of the code in the buffer
  * @param      filetype: indicate the file type
  * @param      optype: option type
  * @retval     The result: OK or ERR.
  * @author     Zhu Jiahai
  * @date       2021-06-22
  */
__attribute__((used, optimize(0)))
int32_t UPG_i32VerifyCPUCodeFromBuffer(FIL* myfsrc, uint8_t* buffer, uint32_t bufsize, uint32_t filesize, uint8_t filetype, uint8_t optype)
{
    int32_t  err = UPG_OK;
    uint8_t  verifyFlashCodeFlag = 0;  //0: verify the code in file system  1: verify the code in flash
    uint8_t  verifyInputFileSign, verifyInputFileCrc, verifyStoredFileSign, verifyStoredFileCrc;
    uint32_t readCnt = 0;
    uint32_t numOfPage = 0;
    uint32_t remainder = 0;
    uint32_t checkCode = 0xFFFFFFFF;
    uint32_t CheckResult = 0;
    uint32_t CheckOriginalResult = 0;
    FRESULT  fileRes;
    uint8_t  hash[32];
    mbedtls_pk_context pubPKCtx;
    mbedtls_sha256_context hashCtx;
    uint32_t publicKeyBytes = 0;
    int hashRet = MBEDTLS_ERR_ERROR_CORRUPTION_DETECTED;
    int ret = 0;
    int i;
    uint32_t crcLen = 0;
    UPG_tenUpgFileType upgFileType;

    verifyInputFileSign  = UPG_pstWorkBuf->pstPbConfig[filetype].bFlagVerifyInputFileSign;
    verifyInputFileCrc   = UPG_pstWorkBuf->pstPbConfig[filetype].bFlagVerifyInputFileCrc;
    verifyStoredFileSign = UPG_pstWorkBuf->pstPbConfig[filetype].bFlagVerifyStoredFileSign;
    verifyStoredFileCrc  = UPG_pstWorkBuf->pstPbConfig[filetype].bFlagVerifyStoredFileCrc;
    upgFileType = UPG_pstWorkBuf->pstPbConfig[filetype].enUpgFileType;

    //文件超限检查
    if(((uint32_t)buffer & CodeFlashBaseAddrMask) == CodeFlashBaseAddr)
    {
        if(verifyStoredFileSign || verifyStoredFileCrc)
        {
            verifyFlashCodeFlag = 1;
        }
        else
        {
            SYN_ERR_LOG(EM_enErrInParaInvalid, EM_enErrLevelFatal);
            return UPG_ERR;
        }
    }
    else
    {
        if(verifyInputFileSign || verifyInputFileCrc)
        {
            verifyFlashCodeFlag = 0;
        }
        else
        {
            SYN_ERR_LOG(EM_enErrInParaInvalid, EM_enErrLevelFatal);
            return UPG_ERR;
        }

        if((upgFileType == UPG_enUpgFileBootloader) && (filesize > BOOTLOADER_CODE_SIZE_MAX))
        {
            SYN_ERR_LOG(EM_enErrBOOTSizeOverrun, EM_enErrLevelFatal);
            return UPG_ERR;
        }
        if((upgFileType == UPG_enUpgFileCpu0Bin) && (filesize > APP_CPU0_SIZE))
        {
            SYN_ERR_LOG(EM_enErrCPU0SizeOverrun, EM_enErrLevelFatal);
            return UPG_ERR;
        }
        if((upgFileType == UPG_enUpgFileCpu1Bin) && (filesize > CPU1_CODE_SIZE_MAX))
        {
            SYN_ERR_LOG(EM_enErrCPU1SizeOverrun, EM_enErrLevelFatal);
            return UPG_ERR;
        }
    }

    //签名验证初始化
    if(verifyInputFileSign || verifyStoredFileSign)
    {
        mbedtls_pk_init(&pubPKCtx);

        //解析公钥
        ret = mbedtls_pk_parse_public_key(&pubPKCtx, (const unsigned char *)publicKey, strlen(publicKey)+1);
        if (ret != 0)
        {
            SYN_ERR_LOG(EM_enErrVerifyCodeSignFail, EM_enErrLevelFatal);
            err = UPG_ERR;
        }

        if(UPG_OK == err)
        {
            mbedtls_sha256_init(&hashCtx);
            if ((hashRet = mbedtls_sha256_starts(&hashCtx, 0)) != 0)
            {
                SYN_ERR_LOG(EM_enErrVerifyCodeSignFail, EM_enErrLevelFatal);
                err = UPG_ERR;
            }
        }

        if(UPG_OK == err)
        {
            publicKeyBytes = mbedtls_pk_get_bitlen(&pubPKCtx) / 8;
            f_lseek(myfsrc, (filesize - publicKeyBytes));
            fileRes = f_read(myfsrc, gFileSignedInfo, publicKeyBytes, (UINT*)(&readCnt));
            if(fileRes != FR_OK)
            {
                SYN_ERR_LOG(EM_enErrReadDataFromFileFail, EM_enErrLevelFatal);
                err = UPG_ERR;
            }
        }
    }

    if((upgFileType == UPG_enUpgFileCpu0Bin) || (upgFileType == UPG_enUpgFileCpu1Bin))
    {
        crcLen = 4;
    }

    //读取代码中附带的CRC结果
    if((UPG_OK == err) && (verifyInputFileCrc || verifyStoredFileCrc))
    {
        if(verifyFlashCodeFlag == 1)
        {
#if defined FLASH_DRIVER_SUB
            /* [FIX-BBM] 使用 flash_read 代替 XIP 直接解引用，避免 DRAM Cache LUT 重映射导致读到替换块 */
            uint32_t crcOffset = filesize - publicKeyBytes - crcLen;
            uint32_t crcAddr   = (uint32_t)buffer + crcOffset;
            uint8_t  crcBuf[8] = {0};
            flash_read(crcAddr, crcBuf, crcLen);
            for(i = 0; i < crcLen; i++)
            {
                CheckOriginalResult |= crcBuf[i] << (8 * i);
            }
#else
            for(i = 0; i < crcLen; i++)
            {
                CheckOriginalResult |= (*(buffer + filesize - publicKeyBytes - crcLen + i)) << (8 * i);
            }
#endif
        }
        else
        {
            f_lseek(myfsrc, (filesize - publicKeyBytes - crcLen));
            fileRes = f_read(myfsrc, &CheckOriginalResult, crcLen, (UINT*)(&readCnt));
            if(fileRes != FR_OK)
            {
                SYN_ERR_LOG(EM_enErrReadDataFromFileFail, EM_enErrLevelFatal);
                err = UPG_ERR;
            }
        }

        if(UPG_OK == err)
        {
            CRC_vInit();
        }
    }

    if(UPG_OK == err)
    {
        numOfPage = (filesize - publicKeyBytes - crcLen) / bufsize;
        if((filesize - publicKeyBytes - crcLen) % bufsize)
            numOfPage++;

        remainder = (filesize - publicKeyBytes - crcLen) % bufsize;
        if(remainder == 0)
        {
            remainder = bufsize;
        }
    }

    if(UPG_OK == err)
    {
        if(verifyFlashCodeFlag == 0)
        {
            f_lseek(myfsrc, 0);
        }

        for(i = 0; i < numOfPage; i++)
        {
            if(verifyFlashCodeFlag == 0)
            {
                if(i == (numOfPage - 1))
                {
                    fileRes = f_read(myfsrc, buffer, remainder, (UINT*)(&readCnt));
                }
                else
                {
                    fileRes = f_read(myfsrc, buffer, bufsize, (UINT*)(&readCnt));
                }

                if(fileRes != FR_OK)
                {
                    SYN_ERR_LOG(EM_enErrReadDataFromFileFail, EM_enErrLevelFatal);
                    err = UPG_ERR;
                    break;
                }
            }

#if defined FLASH_DRIVER_SUB
            /* [FIX-BBM] 从 flash 校验时，用 flash_read() 读到 myUpgradebuffer，
             * 避免 XIP 直接解引用被 DRAM Cache LUT 重映射到替换块。
             * 写入走的是原始物理地址，校验读也必须走相同的物理路径。 */
            if(verifyFlashCodeFlag == 1)
            {
                uint32_t readSize = (i == (numOfPage - 1)) ? remainder : bufsize;
                uint32_t readAddr = (uint32_t)buffer + (uint32_t)i * bufsize;
                flash_read(readAddr, myUpgradebuffer, readSize);
            }

            if(i == (numOfPage - 1))
            {
                if(verifyInputFileCrc || verifyStoredFileCrc)
                {
                    if(verifyFlashCodeFlag == 1)
                        checkCode = CRC_u32Crc32(checkCode, myUpgradebuffer, remainder);
                    else
                        checkCode = CRC_u32Crc32(checkCode, buffer, remainder);
                }

                if(verifyInputFileSign || verifyStoredFileSign)
                {
                    if(verifyFlashCodeFlag == 1)
                        hashRet = mbedtls_sha256_update(&hashCtx, myUpgradebuffer, remainder);
                    else
                        hashRet = mbedtls_sha256_update(&hashCtx, buffer, remainder);
                    if (hashRet != 0)
                    {
                        SYN_ERR_LOG(EM_enErrVerifyCodeSignFail, EM_enErrLevelFatal);
                        err = UPG_ERR;
                        break;
                    }
                }
            }
            else
            {
                if(verifyInputFileCrc || verifyStoredFileCrc)
                {
                    if(verifyFlashCodeFlag == 1)
                        checkCode = CRC_u32Crc32(checkCode, myUpgradebuffer, bufsize);
                    else
                        checkCode = CRC_u32Crc32(checkCode, buffer, bufsize);
                }

                if(verifyInputFileSign || verifyStoredFileSign)
                {
                    if(verifyFlashCodeFlag == 1)
                        hashRet = mbedtls_sha256_update(&hashCtx, myUpgradebuffer, bufsize);
                    else
                        hashRet = mbedtls_sha256_update(&hashCtx, buffer, bufsize);
                    if (hashRet != 0)
                    {
                        SYN_ERR_LOG(EM_enErrVerifyCodeSignFail, EM_enErrLevelFatal);
                        err = UPG_ERR;
                        break;
                    }
                }
            }
#else
            if(i == (numOfPage - 1))
            {
                if(verifyInputFileCrc || verifyStoredFileCrc)
                {
                    checkCode = CRC_u32Crc32(checkCode, (buffer + verifyFlashCodeFlag * bufsize * i), remainder);
                }

                if(verifyInputFileSign || verifyStoredFileSign)
                {
                    hashRet = mbedtls_sha256_update(&hashCtx, (buffer + verifyFlashCodeFlag * bufsize * i), remainder);
                    if (hashRet != 0)
                    {
                        SYN_ERR_LOG(EM_enErrVerifyCodeSignFail, EM_enErrLevelFatal);
                        err = UPG_ERR;
                        break;
                    }
                }
            }
            else
            {
                if(verifyInputFileCrc || verifyStoredFileCrc)
                {
                    checkCode = CRC_u32Crc32(checkCode, (buffer + verifyFlashCodeFlag * bufsize * i), bufsize);
                }

                if(verifyInputFileSign || verifyStoredFileSign)
                {
                    hashRet = mbedtls_sha256_update(&hashCtx, (buffer + verifyFlashCodeFlag * bufsize * i), bufsize);
                    if (hashRet != 0)
                    {
                        SYN_ERR_LOG(EM_enErrVerifyCodeSignFail, EM_enErrLevelFatal);
                        err = UPG_ERR;
                        break;
                    }
                }
            }
#endif

            if((filetype < UPG_enUpgFileCount) && (optype < UPGRADE_OPTYPE_END))
            {
                DrawProgressBar(SCREEN_WIDTH, SCREEN_HEIGHT, filetype, optype, (i + 1) * SCREEN_WIDTH / numOfPage);
            }
        }
    }

    if(UPG_OK == err)
    {
        if(verifyInputFileCrc || verifyStoredFileCrc)
        {
            CheckResult |= (~checkCode);
            if(CheckResult != CheckOriginalResult)
            {
                if(upgFileType != UPG_enUpgFileBootloader)
                {
                    UPG_LOG("cpu code verify failed. system reset \r\n");
                    HAL_RCC_SystemReset();
                    SYN_ERR_LOG(EM_enErrVerifyCodeCrcFail, EM_enErrLevelFatal);
                    err = UPG_ERR;
                }
            }
            else
            {
                if(upgFileType == UPG_enUpgFileWlanFW)
                {
                    if(verifyFlashCodeFlag == 1)
                    {
#if defined FLASH_DRIVER_SUB
                        flash_write(BOOTLOADER_SAVE_ADDR, (unsigned char *)(&filesize), 4);
#else
                        csi_hal_internal_flash_write(BOOTLOADER_SAVE_ADDR, 4, (unsigned char *)(&filesize));
#endif
                    }
                }
            }
        }
    }

    if(UPG_OK == err)
    {
        if(verifyInputFileSign || verifyStoredFileSign)
        {
            if ((hashRet = mbedtls_sha256_finish(&hashCtx, hash)) != 0)
            {
                SYN_ERR_LOG(EM_enErrVerifyCodeSignFail, EM_enErrLevelFatal);
                err = UPG_ERR;
            }

            if(UPG_OK == err)
            {
                ret = mbedtls_pk_verify(&pubPKCtx, MBEDTLS_MD_SHA256, hash, 32, gFileSignedInfo, publicKeyBytes);
                //使用PSS代替PKCS方案进行加签和验签
                //mbedtls_pk_rsassa_pss_options options;
                //options.mgf1_hash_id = MBEDTLS_MD_SHA256;
                //options.expected_salt_len = 32;
                //int ret = mbedtls_pk_verify_ext(MBEDTLS_PK_RSASSA_PSS, &options, &pubPKCtx, MBEDTLS_MD_SHA256, hash, 32, gFileSignedInfo, sizeof(gFileSignedInfo));
                if (ret != 0)
                {
                    SYN_ERR_LOG(EM_enErrVerifyCodeSignFail, EM_enErrLevelFatal);
                    err = UPG_ERR;
                }
            }
        }
    }

    if(verifyInputFileSign || verifyStoredFileSign)
    {
        mbedtls_pk_free(&pubPKCtx);
        mbedtls_sha256_free(&hashCtx);
    }

    return err;
}


/**
  * @name       UPG_i32VerifyTextureACF
  * @brief      verify the validity of Texture
  * @note        
  * @param      myfsrc: pointer to file 
  * @retval     The result: OK or ERR.
  * @author     Yn
  * @date       2022-12-14
  */
__attribute__((used, optimize(0)))
int32_t UPG_i32VerifyTextureACF(FIL* myfsrc, uint8_t* buffer, uint32_t bufsize, uint32_t filesize, uint8_t filetype, uint8_t optype)
{
    int32_t  err = UPG_OK;
    uint8_t  verifyFlashTextureFlag = 0;  //0: verify the texture in file system  1: verify the texture in flash
    uint8_t  verifyInputFileSign, verifyInputFileCrc, verifyStoredFileSign, verifyStoredFileCrc;
    uint32_t readCnt = 0;
    uint32_t numOfPage = 0;
    uint32_t remainder = 0;
    uint32_t checkCode = 0xA55A5AA5;
    uint32_t NewProgressValue = 0;
    uint32_t OldProgressValue = 0;
    FRESULT  fileRes;
    uint8_t  hash[32];
    mbedtls_pk_context pubPKCtx;
    mbedtls_sha256_context hashCtx;
    uint8_t *verifyBuffer;
    uint32_t verifySize;
    uint32_t publicKeyBytes = 0;
    int hashRet = MBEDTLS_ERR_ERROR_CORRUPTION_DETECTED;
    int ret = 0;
    int i;
    UPG_tenUpgFileType upgFileType = UPG_pstWorkBuf->pstPbConfig[filetype].enUpgFileType;

    verifyInputFileSign  = UPG_pstWorkBuf->pstPbConfig[filetype].bFlagVerifyInputFileSign;
    verifyInputFileCrc   = UPG_pstWorkBuf->pstPbConfig[filetype].bFlagVerifyInputFileCrc;
    verifyStoredFileSign = UPG_pstWorkBuf->pstPbConfig[filetype].bFlagVerifyStoredFileSign;
    verifyStoredFileCrc  = UPG_pstWorkBuf->pstPbConfig[filetype].bFlagVerifyStoredFileCrc;

    if(((uint32_t)buffer & CodeFlashBaseAddrMask) == CodeFlashBaseAddr)
    {
        if(verifyStoredFileSign || verifyStoredFileCrc)
        {
            verifyFlashTextureFlag = 1;
        }
        else
        {
            SYN_ERR_LOG(EM_enErrInParaInvalid, EM_enErrLevelFatal);
            return UPG_ERR;
        }
    }
    else
    {
        if(verifyInputFileSign || verifyInputFileCrc)
        {
            verifyFlashTextureFlag = 0;
        }
        else
        {
            SYN_ERR_LOG(EM_enErrInParaInvalid, EM_enErrLevelFatal);
            return UPG_ERR;
        }

        if(filesize > UPG_u32GetMaxTextureSize())
        {
            SYN_ERR_LOG(EM_enErrTextureSizeOverrun, EM_enErrLevelFatal);
            return UPG_ERR;
        }
    }

    //签名验证初始化
    if(verifyInputFileSign || verifyStoredFileSign)
    {
        mbedtls_pk_init(&pubPKCtx);

        //解析公钥
        ret = mbedtls_pk_parse_public_key(&pubPKCtx, (const unsigned char *)publicKey, strlen(publicKey)+1);
        if (ret != 0)
        {
            SYN_ERR_LOG(EM_enErrVerifyCodeSignFail, EM_enErrLevelFatal);
            err = UPG_ERR;
        }

        if(UPG_OK == err)
        {
            mbedtls_sha256_init(&hashCtx);
            if ((hashRet = mbedtls_sha256_starts(&hashCtx, 0)) != 0)
            {
                SYN_ERR_LOG(EM_enErrVerifyCodeSignFail, EM_enErrLevelFatal);
                err = UPG_ERR;
            }
        }

        if(UPG_OK == err)
        {
            publicKeyBytes = mbedtls_pk_get_bitlen(&pubPKCtx) / 8;
            f_lseek(myfsrc, (filesize - publicKeyBytes));
            fileRes = f_read(myfsrc, gFileSignedInfo, publicKeyBytes, (UINT*)(&readCnt));
            if(fileRes != FR_OK)
            {
                SYN_ERR_LOG(EM_enErrReadDataFromFileFail, EM_enErrLevelFatal);
                err = UPG_ERR;
            }
        }
    }

    if(UPG_OK == err)
    {
        numOfPage = (filesize - publicKeyBytes) / bufsize;
        remainder = (filesize - publicKeyBytes) % bufsize;
        if(remainder > 0)
            numOfPage++;
        else
            remainder = bufsize;
    }

    if(UPG_OK == err)
    {
        if(verifyFlashTextureFlag == 0)
        {
            f_lseek(myfsrc, 0);
        }

        for(i = 0; i < numOfPage; i++)
        {
            if(i == (numOfPage - 1))
            {
                verifySize = remainder;
            }
            else
            {
                verifySize = bufsize;
            }

            if(verifyFlashTextureFlag == 0)
            {
                fileRes = f_read(myfsrc, buffer, verifySize, (UINT*)(&readCnt));

                if(fileRes != FR_OK)
                {
                    SYN_ERR_LOG(EM_enErrReadDataFromFileFail, EM_enErrLevelFatal);
                    err = UPG_ERR;
                    break;
                }

                verifyBuffer = buffer;
            }
            else
            {
#if defined FLASH_DRIVER_SUB
                ret = flash_read((uint32_t)buffer + (uint32_t)i * bufsize, myReadBuffer, verifySize);
                if(ret != FLASH_STATUS_OK)
                {
                    SYN_ERR_LOG(EM_enErrReadDataFromFileFail, EM_enErrLevelFatal);
                    err = UPG_ERR;
                    break;
                }
                verifyBuffer = myReadBuffer;
#else
                verifyBuffer = buffer + bufsize * i;
#endif
            }

            if(verifyInputFileCrc || verifyStoredFileCrc)
            {
                checkCode = CRC_u32XorCheck((unsigned int*)&checkCode, (unsigned int *)verifyBuffer, verifySize / 4);
            }

            if(verifyInputFileSign || verifyStoredFileSign)
            {
                hashRet = mbedtls_sha256_update(&hashCtx, verifyBuffer, verifySize);
                if (hashRet != 0)
                {
                    SYN_ERR_LOG(EM_enErrVerifyCodeSignFail, EM_enErrLevelFatal);
                    err = UPG_ERR;
                    break;
                }
            }

            OldProgressValue = NewProgressValue;
            NewProgressValue = i * SCREEN_WIDTH / (numOfPage - 1);

            if(NewProgressValue != OldProgressValue)
            {
                DrawProgressBar(SCREEN_WIDTH, SCREEN_HEIGHT, filetype, optype, NewProgressValue);
            }
        }
    }

    if(UPG_OK == err)
    {
        if(verifyInputFileCrc || verifyStoredFileCrc)
        {
            if(checkCode != 0)
            {
                if(upgFileType != UPG_enUpgFileBootloader)
                {
                    UPG_LOG("acf verify failed. system reset \r\n");
                    HAL_RCC_SystemReset();
                    SYN_ERR_LOG(EM_enErrVerifyTextureFail, EM_enErrLevelFatal);
                    err = UPG_ERR;
                }
            }
        }
    }

    if(UPG_OK == err)
    {
        if(verifyInputFileSign || verifyStoredFileSign)
        {
            if ((hashRet = mbedtls_sha256_finish(&hashCtx, hash)) != 0)
            {
                SYN_ERR_LOG(EM_enErrVerifyCodeSignFail, EM_enErrLevelFatal);
                err = UPG_ERR;
            }

            if(UPG_OK == err)
            {
                ret = mbedtls_pk_verify(&pubPKCtx, MBEDTLS_MD_SHA256, hash, 32, gFileSignedInfo, publicKeyBytes);
                //使用PSS代替PKCS方案进行加签和验签
                //mbedtls_pk_rsassa_pss_options options;
                //options.mgf1_hash_id = MBEDTLS_MD_SHA256;
                //options.expected_salt_len = 32;
                //int ret = mbedtls_pk_verify_ext(MBEDTLS_PK_RSASSA_PSS, &options, &pubPKCtx, MBEDTLS_MD_SHA256, hash, 32, gFileSignedInfo, sizeof(gFileSignedInfo));
                if (ret != 0)
                {
                    SYN_ERR_LOG(EM_enErrVerifyCodeSignFail, EM_enErrLevelFatal);
                    err = UPG_ERR;
                }
            }
        }
    }

    if(verifyInputFileSign || verifyStoredFileSign)
    {
        mbedtls_pk_free(&pubPKCtx);
        mbedtls_sha256_free(&hashCtx);
    }

    return err;
}


/**
  * @name       UPG_i32VerifyTextureACF_Every2K
  * @brief      verify the validity of Texture
  * @note        
  * @param      myfsrc: pointer to file 
  * @retval     The result: OK or ERR.
  * @author     Zhu Jiahai
  * @date       2021-06-22
  */
__attribute__((used, optimize(0)))
int32_t UPG_i32VerifyTextureACF_Every2K(FIL* myfsrc)
{
    uint32_t checkCode = 0xA55A5AA5;
    uint32_t sizeOfFile = 0;
    uint32_t size = 0, i = 0;
    uint32_t numOfPage = 0;
    uint32_t remainder = 0;
    uint32_t CheckResult = 0;
    uint32_t CheckOriginalResult = 0;
    FRESULT fileRes;

    /* Get size of the file*/
    sizeOfFile = f_size(myfsrc);

    /* Get number of data frame.*/
    numOfPage = (sizeOfFile - 4) / TextureBufferMaxSize;
    
    if((sizeOfFile - 4) % TextureBufferMaxSize)
        numOfPage++;

    /* Change read pointer to start position for the file. */
    f_lseek(myfsrc, (sizeOfFile - 4));

    fileRes = f_read(myfsrc, &CheckOriginalResult, 4, (unsigned int*)&size);

    if(fileRes != FR_OK)
        return UPG_FAILURE;

    /* Change read pointer to start position for the file. */
    f_lseek(myfsrc, 0);

    remainder = (sizeOfFile - 4) % TextureBufferMaxSize;
    if(remainder == 0)
    {
        remainder = TextureBufferMaxSize;
    }

    /* Write data to cpu1 by data frame. */
    for(i = 0; i < numOfPage; i++)
    {
        if(i == (numOfPage - 1))
        {
            fileRes = f_read(myfsrc, myUpgradebuffer, remainder, (unsigned int*)&size);

            /*If read data successful. */
            if(fileRes == FR_OK)
            {
                CheckResult = CRC_u32XorCheck((unsigned int*)&checkCode, (unsigned int *)myUpgradebuffer, size/4);
            }
        }
        else
        {
            fileRes = f_read(myfsrc, myUpgradebuffer, TextureBufferMaxSize, (unsigned int *)&size);

            /*If read data successful. */
            if(fileRes == FR_OK)
            {
                CheckResult = CRC_u32XorCheck((unsigned int *)&checkCode, (unsigned int *)myUpgradebuffer, size/4);
            }
        }

    }

    if(CheckResult == CheckOriginalResult)
    {
        return UPG_OK;
    }
    else
    {
        /* verify Texture fail */
        SYN_ERR_LOG(EM_enErrVerifyTextureFail, EM_enErrLevelFatal);
        return UPG_ERR;
    }
}

/**
  * @name       UPG_i32VerifyTextureData
  * @brief      verify the validity of Texture
  * @note        
  * @param      filesize: file size
  * @retval     The result: OK or ERR.
  * @author     Yn
  * @date       2022-12-15
  */
__attribute__((used, optimize(0)))
int32_t UPG_i32VerifyTextureData(uint32_t startaddr, uint32_t filesize)
{
    uint32_t checkCode = 0xA55A5AA5;
    uint32_t sizeOfFile = 0;
    uint32_t size = 0, i = 0;
    uint32_t numOfPage = 0;
    uint32_t CheckResult = 0xFFFFFFFF;
    uint32_t fileRes = UPG_ERR;
    uint32_t readAddr = startaddr;
    uint8_t fileIndex;

    fileIndex = UPG_u8GetCurUpgFileIndex();

    {
        uint32_t OldProgressValue = 0;
        uint32_t NewProgressValue = 0;

        /* Get size of the file*/
        sizeOfFile = filesize;

        /* Get number of data frame.*/
        numOfPage = (sizeOfFile) / TextureBufferMaxSize;

        if((sizeOfFile) % TextureBufferMaxSize)
            numOfPage++;

        /* Write data to cpu1 by data frame. */
        for(i = 0; i < numOfPage; i++)
        {
            if(sizeOfFile > TextureBufferMaxSize)
                size = TextureBufferMaxSize;
            else
                size = sizeOfFile;

#if defined FLASH_DRIVER_SUB
            fileRes = flash_read((readAddr & 0xFFFFF800), myUpgradebuffer, size);
#else
            fileRes = csi_hal_extern_flash_read((readAddr & 0xFFFFF800), size, myUpgradebuffer);
#endif

            /*If read data successful. */
            if(fileRes == OK)
            {
                CheckResult = CRC_u32XorCheck((unsigned int*)&checkCode, (unsigned int *)myUpgradebuffer, size/4);
            }

            sizeOfFile -= TextureBufferMaxSize;
            readAddr += TextureBufferMaxSize;

            OldProgressValue = NewProgressValue;

            /* get new progress value */
            NewProgressValue = i * SCREEN_WIDTH / (numOfPage - 1);

            if(NewProgressValue != OldProgressValue)
            {
                DrawProgressBar(SCREEN_WIDTH, SCREEN_HEIGHT, fileIndex, VERIFY_DATA, NewProgressValue);
            }
        }

        if(CheckResult == 0)
        {
            return UPG_OK;
        }
        else
        {
            return UPG_ERR;
        }
    }
}


/**
  * @name       UPG_i32EraseCpu0Flash
  * @brief      to erase CPU0 Flash
  * @note        
  * @param      address: beginning address of Flash planned to erase
  * @param      size: erasing size 
  * @retval     The result: OK or ERR.
  * @author     Zhu Jiahai
  * @date       2021-06-22
  */
int32_t UPG_i32EraseCpu0Flash(uint32_t address, uint32_t size)
{
    //EraseFlashByShareMemory(address, size);

    return UPG_OK;
}

/**
  * @name       UPG_i32EraseCpu1Flash
  * @brief      to erase CPU1 Flash
  * @note        
  * @param      address: beginning address of Flash planned to erase
  * @param      size: erasing size 
  * @retval     The result: OK or ERR.
  * @author     Zhu Jiahai
  * @date       2021-06-22
  */
__attribute__((used, optimize(0)))
int32_t UPG_i32EraseCpu1Flash(uint32_t address, uint32_t size)
{
#if defined FLASH_DRIVER_SUB
    int32_t flashRet;
    uint8_t fileIndex;

    fileIndex = UPG_u8GetCurUpgFileIndex();

    DrawProgressBar(SCREEN_WIDTH, SCREEN_HEIGHT, fileIndex, ERASE, 0);

    flashRet = flash_erase(address, size);
    if(flashRet != FLASH_STATUS_OK)
    {
        return UPG_ERR;
    }

    DrawProgressBar(SCREEN_WIDTH, SCREEN_HEIGHT, fileIndex, ERASE, SCREEN_WIDTH);

    return UPG_OK;
#else
    uint32_t EraseOfSector;
    int32_t i, value = 0;
    uint8_t fileIndex;

    fileIndex = UPG_u8GetCurUpgFileIndex();

    DrawProgressBar(SCREEN_WIDTH, SCREEN_HEIGHT, fileIndex, ERASE, 0);

    /* Calculate number of sector. */
    EraseOfSector = size / CodeFlashSectorSize;
    if(size % CodeFlashSectorSize)
        EraseOfSector++;

    
    /*Erase Upgrade Flash*/
    for( i = 0; i < EraseOfSector; i++ )
    {
        csi_hal_interal_flash_sector_erase(address + i * CodeFlashSectorSize);

        value = (i + 1) * SCREEN_WIDTH / EraseOfSector;
        DrawProgressBar(SCREEN_WIDTH, SCREEN_HEIGHT, fileIndex, ERASE, value);
    }

    return UPG_OK;
#endif
}

/**
  * @brief  Erase texture flash
  * @note
  * @param  address:start address of flash area that wanted to be erased .
  * @param  size:size of the erased ares.
  * @retval The result of send the command: SUCCESS or FAILURE.
  */
__attribute__((used, optimize(0)))
uint32_t UPG_u32EraseTextureFlash(uint32_t address, uint32_t size)
{
#if defined FLASH_DRIVER_SUB
    uint32_t ret = UPG_OK;
    uint8_t fileIndex = UPG_u8GetCurUpgFileIndex();
    int32_t flashRet;

    DrawProgressBar(SCREEN_WIDTH, SCREEN_HEIGHT, fileIndex, ERASE, 0);

    UPG_LOG("Texture erase start addr=0x%08lX size=%lu\r\n",
            (unsigned long)address,
            (unsigned long)size);

    flashRet = flash_erase(address, size);
    if(flashRet != FLASH_STATUS_OK)
    {
        return UPG_ERR;
    }

    DrawProgressBar(SCREEN_WIDTH, SCREEN_HEIGHT, fileIndex, ERASE, SCREEN_WIDTH);

    return ret;
#else
    uint32_t EraseOfBlock = 0;
    uint32_t i = 0, value = 0;  
    uint32_t ret = UPG_OK;
    uint8_t fileIndex = UPG_u8GetCurUpgFileIndex();
    uint32_t blockIndex;

    DrawProgressBar(SCREEN_WIDTH, SCREEN_HEIGHT, fileIndex, ERASE, 0);

    blockIndex = address / TextureNorFlashBlockSize;
    UPG_LOG("Texture erase start addr=0x%08lX size=%lu block=%lu\r\n",
            (unsigned long)address,
            (unsigned long)size,
            (unsigned long)blockIndex);

    EraseOfBlock = size / TextureNorFlashBlockSize; 
    
    if(size % TextureNorFlashBlockSize)
    {
        EraseOfBlock++;
    }
    
    /* Erase blocks. */
    for(i = 0; i < EraseOfBlock; i++)
    {
        UPG_LOG("Texture erase block=%lu addr=0x%08lX\r\n",
                (unsigned long)(blockIndex + i),
                (unsigned long)(address + i * TextureNorFlashBlockSize));
        /* Erase block with start page ID. */
        csi_hal_extern_flash_block_erase(address + i * TextureNorFlashBlockSize);
        //INTERNAL_FLASH_BlockErasePage(address + i*TextureNorFlashBlockSize);
        //ret = ext_flash_erase(address + i*TextureNorFlashBlockSize);

        value = (i + 1) * SCREEN_WIDTH / EraseOfBlock;
        DrawProgressBar(SCREEN_WIDTH, SCREEN_HEIGHT, fileIndex, ERASE, value);
    }

    return ret;
#endif
}

/**
  * @brief  write texture flash
  * @note
  * @param  address:start address of flash area that wanted to be erased .
  * @param  size:size of the erased ares.
  * @retval The result of send the command: OK or OTHER.
  */
uint32_t UPG_u32WriteTextureFlash(uint32_t address, uint8_t* pbuffer, uint32_t size)
{
    uint32_t ret = UPG_OK;

#if 0
    UPG_LOG("Texture write addr=0x%08lX size=%lu block=%lu\r\n",
            (unsigned long)address,
            (unsigned long)size,
            (unsigned long)(address / TextureNorFlashBlockSize));
#endif
#if defined FLASH_DRIVER_SUB
    flash_write(address, (uint8_t *)pbuffer, size);
#else
    csi_hal_extern_flash_write(address, size, (uint8_t *)pbuffer);
#endif

    return ret; 
}



/**
  * @brief  read texture flash
  * @note
  * @param  address:start address of flash area that wanted to be erased .
  * @param  size:size of the erased ares.
  * @retval The result of send the command: OK or OTHER.
  */
uint32_t UPG_u32ReadTextureFlash(uint32_t address, uint8_t* pbuffer, uint32_t size)
{
    uint32_t ret = UPG_OK;

#if defined FLASH_DRIVER_SUB
    flash_read(address, pbuffer, size);
#else
    csi_hal_extern_flash_read(address, size, pbuffer);
#endif

    return ret;
}

__attribute__((used, optimize(0)))
uint32_t UPG_u32VerifyTextureData(uint32_t TextureSize)
{
    uint32_t checkCode = 0xA55A5AA5;
    uint32_t sizeOfFile = 0;
    uint32_t size = 0, i = 0;
    uint32_t numOfPage = 0;
    uint32_t CheckResult = 0xFFFFFFFF;
    uint32_t fileRes = UPG_ERR;
    uint32_t readAddr = 0;

    /* Get size of the file*/
    sizeOfFile = TextureSize;

    /* Get number of data frame.*/
    numOfPage = (sizeOfFile) / TextureBufferMaxSize;
    
    if((sizeOfFile) % TextureBufferMaxSize)
        numOfPage++;

    /* Write data to cpu1 by data frame. */
    for(i = 0; i < numOfPage; i++)
    {
        if(sizeOfFile > TextureBufferMaxSize)
            size = TextureBufferMaxSize;
        else
            size = sizeOfFile;

#if defined FLASH_DRIVER_SUB
        fileRes = flash_read((readAddr & 0xFFFFF800), myUpgradebuffer, size);
#else
        fileRes = csi_hal_extern_flash_read((readAddr & 0xFFFFF800), size, myUpgradebuffer);;
#endif

        /*If read data successful. */
        if(fileRes == UPG_OK)
        {
            CheckResult = CRC_u32XorCheck((unsigned int*)&checkCode, (unsigned int *)myUpgradebuffer, size/4);
        }
        
        sizeOfFile -= TextureBufferMaxSize;
        readAddr += TextureBufferMaxSize;
    }

    if(CheckResult == 0)
    {
        return UPG_SUCCESS;
    }
    else
    {
        return UPG_FAILURE;
    }
}

uint8_t tempDisplayParaBuffer[4096] = {0};

/**
  * @name       UPG_i32WriteCpu1FlashFromBuffer
  * @brief      write CPU1 Flash from buffer
  * @note       
  * @param      buffer: pointer to buffer
  * @param      FlashStartAddress: start of address
  * @param      size: size of the code in the buffer
  * @param      size: size of the code in the buffer
  * @param      filetype: indicate the file type
  * @retval     The result: OK or ERR.
  * @author     Zhu Jiahai
  * @date       2021-06-22
  */
__attribute__((used, optimize(0)))
int32_t UPG_i32WriteCpu1FlashFromBuffer(FIL* myfsrc, uint32_t FlashStartAddress, uint8_t* buffer, uint32_t bufsize, uint32_t filesize, uint8_t filetype, uint8_t optype)
{
    uint32_t sizeOfFile = filesize;
    uint32_t i,j,numOfPage = 0;
    uint32_t count1;
    uint32_t count2;
    uint32_t NewProgressValue = 0;
    uint32_t temp[2] = {0};
    uint32_t configFlag = 0;
    uint32_t additionSize = 0;
    uint8_t* pTemp = 0;
//    uint32_t OldProgressValue = 0;
//  uint8_t *tembuffer = NULL;
    FRESULT fileRes;

    f_lseek(myfsrc, 0);

    numOfPage = sizeOfFile / bufsize;
    if(sizeOfFile % bufsize)
        numOfPage++;

//  tembuffer = buffer;
    
    if((FlashStartAddress & StartAddrOfCodeFlash2Mask) == OffsetAddrOfDisplayPara)
    {
        temp[0] = DisplayParaFlag;
        temp[1] = sizeOfFile;
        configFlag = 1;
        additionSize = DisplayParaHeadSize;
//      FlashStartAddress -= 8;
//      FlashStartAddress = BANK_WRITE_START_ADDR_PRODUCT_PARA;

        /* Write product.bin flag and size to code flash */
        //INTERNAL_FLASH_WriteData(BANK_WRITE_START_ADDR_PRODUCT_PARA, 8, (uint8_t *)(temp));
//      csi_hal_internal_flash_write(BANK_WRITE_START_ADDR_PRODUCT_PARA, 8, (uint8_t *)(temp));
    }
    else if((FlashStartAddress & StartAddrOfCodeFlash2Mask) == OffsetAddrOfHWConfigMask)
    {
        temp[0] = HWConfigFlag;
        temp[1] = sizeOfFile;
        configFlag = 1;
        additionSize = HWConfigHeadSize;

        /* Write hwconfig.bin flag and size to code flash */
        //INTERNAL_FLASH_WriteData(BANK_WRITE_START_ADDR_HWCONFIG, 8, (uint8_t *)(temp));
        //csi_hal_internal_flash_write(BANK_WRITE_START_ADDR_HWCONFIG, 8, (uint8_t *)(temp));
    }

    if(configFlag == 1)
    {
        FlashStartAddress -= additionSize;

        numOfPage = (sizeOfFile + additionSize) / bufsize;
        if((sizeOfFile + additionSize) % bufsize)
        {
            numOfPage++;
        }

        pTemp = (uint8_t *)temp;
        for(i = 0; i < additionSize; i++)
        {
            buffer[i] = pTemp[i];
            tempDisplayParaBuffer[i] = pTemp[i];
        }
    }

//  for( i = 0; i < numOfPage; i++)
//  {
//      csi_hal_internal_flash_read(FlashStartAddress + i * bufsize, 2048, (unsigned char *)myReadBuffer);
//          for (j=0; j< 2048; j++)
//          {
//              /* If wrote data not equal read data.*/
//              if (0xFF != myReadBuffer[j])
//              {
//                  rt_kprintf("not 0xFF address:%8x ,error value: %2x .\n", FlashStartAddress + i * bufsize + j, myReadBuffer[j]);
//              }
//          }
//  }

    /*Program Upgrade Flash*/
    for( i = 0; i < numOfPage; i++)
    {
        if(configFlag != 1)
        {
            if(sizeOfFile >= bufsize)
            {
                count1 = bufsize;
            }
            else
            {
                count1 = sizeOfFile;
            }
        }
        else
        {
            if(i == 0)
            {
                fileRes = f_read(myfsrc, tempDisplayParaBuffer + additionSize, sizeOfFile, (unsigned int*)&count2);

                 if(fileRes != FR_OK)
                 {
                      /* verify input CPU code fail */
                      SYN_ERR_LOG(EM_enErrVerifyCodeCrcFail, EM_enErrLevelFatal);
                      return UPG_ERR;
                 }

                 sizeOfFile += additionSize;

                if(sizeOfFile >= bufsize)
                {
                    count1 = bufsize;
                }
                else
                {
                   count1 = sizeOfFile;
                }

                buffer = tempDisplayParaBuffer;
            }
            else
            {
                buffer += count1;

                if(sizeOfFile >= bufsize)
                {
                    count1 = bufsize;
                }
                else
                {
                    count1 = sizeOfFile;
                }
            }
        }
        
        if((bufsize < filesize) && (configFlag != 1))
        {
            fileRes = f_read(myfsrc, buffer, count1, (unsigned int*)&count2);

            if(fileRes != FR_OK)
            {
                /* verify input CPU code fail */
                SYN_ERR_LOG(EM_enErrVerifyCodeCrcFail, EM_enErrLevelFatal);
                return UPG_ERR;
            }
        }

        sizeOfFile -= count1;

        //UART_SendData(UART0, '+');
        /* Write a page data to flash. */
//      qspi_nor_write(FlashStartAddress + i*QSPI_NOR_BUFFER_LEN, count1, (unsigned char *)tembuffer);
//      INTERNAL_FLASH_WriteData(FlashStartAddress + i*QSPI_NOR_BUFFER_LEN, count1, (unsigned char *)tembuffer);
#if defined FLASH_DRIVER_SUB
        flash_write(FlashStartAddress + i * bufsize, (unsigned char *)buffer, count1);
#else
        csi_hal_internal_flash_write(FlashStartAddress + i * bufsize, count1, (unsigned char *)buffer);
#endif
        //UART_SendData(UART0, '=');


        /* Flush ICache.*/
        //FlushIcache;
#if (UPG_VERIFY_READ_AFTER_WRITE)
        /* Read a page data from flash. */
//      qspi_nor_read(FlashStartAddress + i*QSPI_NOR_BUFFER_LEN, count1, (unsigned char *)myReadBuffer);
//      INTERNAL_FLASH_ReadData(FlashStartAddress + i*QSPI_NOR_BUFFER_LEN, count1, (unsigned char *)myReadBuffer);
#if defined FLASH_DRIVER_SUB
        flash_read(FlashStartAddress + i * bufsize, (unsigned char *)myReadBuffer, count1);
#else
        csi_hal_internal_flash_read(FlashStartAddress + i * bufsize, count1, (unsigned char *)myReadBuffer);
#endif
        
        /* Verify a page data.*/
        for (j=0; j< count1; j++)
        {
            /* If wrote data not equal read data.*/
            if (buffer[j] != myReadBuffer[j])
            {
//              rt_kprintf("error address:%8x ,current value: %2x ,error value: %2x .\n", FlashStartAddress + i * bufsize + j, buffer[j], myReadBuffer[j]);
//                SYN_ERR_LOG(EM_enErrWrCPU0FlashFail, EM_enErrLevelFatal);
                return UPG_ERR;
            }
        }
#endif
//        tembuffer += bufsize;
//        sizeOfFile -= bufsize;

        /* get old progress value */
//        OldProgressValue = NewProgressValue;                              
    
        NewProgressValue = i * SCREEN_WIDTH / (numOfPage - 1);
        //if(NewProgressValue != OldProgressValue)  
        {
            /* draw Progress Bar*/
            DrawProgressBar(SCREEN_WIDTH, SCREEN_HEIGHT, filetype, optype, NewProgressValue);
        }
    }

#if defined FLASH_DRIVER_SUB
    if(flash_flush() != FLASH_STATUS_OK)
    {
        return UPG_ERR;
    }
#endif

    return UPG_OK;
}

__attribute__((used, optimize(0)))
int32_t UPG_i32WriteTextureFlashFromBuffer(FIL* myfsrc, uint32_t FlashStartAddress, uint8_t* buffer, uint32_t bufsize, uint32_t filesize, uint8_t filetype, uint8_t optype)
{
    uint32_t writesize = 0;
    uint32_t numOfPage = 0;
    uint32_t i = 0, j = 0, count = 0;
    uint32_t OldProgressValue, NewProgressValue;
    FRESULT myres;
    int32_t res = UPG_OK;
            
    f_lseek(myfsrc, 0);

    numOfPage = (filesize + bufsize - 1) / bufsize;

    for(i = 0; i < numOfPage; i++)
    {                
        myres = f_read(myfsrc, buffer, bufsize, (unsigned int*)&count);
        if(myres != FR_OK)
        {
            res = UPG_ERR;
            break;
        }

        if(count == 0)
        {
            SYN_ERR_LOG(EM_enErrWriteTextureFlashFail, EM_enErrLevelSerious);
            return UPG_ERR;
        }

        if(count >= bufsize)
            writesize = bufsize;
        else
            writesize = count;

        UPG_u32WriteTextureFlash((FlashStartAddress & 0xFFFFF800), buffer, writesize);
#if (UPG_VERIFY_READ_AFTER_WRITE)
        UPG_u32ReadTextureFlash((FlashStartAddress & 0xFFFFF800), myReadBuffer, writesize);

        for(j = 0; j < writesize; j++)
        {
            if(myReadBuffer[j] != buffer[j])
            {
                SYN_ERR_LOG(EM_enErrWriteTextureFlashFail, EM_enErrLevelSerious);
                return UPG_ERR;
            }
        }
#endif
        FlashStartAddress += writesize;

        OldProgressValue = NewProgressValue;
        NewProgressValue = i * SCREEN_WIDTH / (numOfPage - 1);

        if(OldProgressValue != NewProgressValue)
        {
            DrawProgressBar(SCREEN_WIDTH, SCREEN_HEIGHT, filetype, optype, NewProgressValue);
        }
        
        //vTaskDelay(100 / portTICK_RATE_MS);
    }

#if defined FLASH_DRIVER_SUB
    if(flash_flush() != FLASH_STATUS_OK)
    {
        return UPG_ERR;
    }
#endif

    return res;
}


/**
  * @name       UPG_i32GetVersionOnFlash
  * @brief      Get version of CPU0/1 stored on Flash
  * @note       
  * @param      u8Index: file index to indicate which CPU version to get
  * @param      ppcVersion: [inout]pointer to get the version
  * @retval     The result: OK or ERR.
  * @author     Zhu Jiahai
  * @date       2021-06-22
  */
int32_t UPG_i32GetVersionOnFlash(uint8_t u8Index, char** ppcVersion)
{   
    if(NULL == ppcVersion)
    {
        /* Input parameter error */
        SYN_ERR_LOG(EM_enErrInParaInvalid, EM_enErrLevelSerious);
        return UPG_ERR;
    }
    
    if(UPG_enUpgFileCpu0Bin == u8Index)
    {
        *ppcVersion = (char*)CPU0_VERSION_ADDRESS;
    }
    else if(UPG_enUpgFileCpu1Bin == u8Index)
    {
        *ppcVersion = (char*)CPU1_VERSION_ADDRESS;
    }
    else if(UPG_enUpgFileTexture == u8Index)
    {
        if(UPG_SUCCESS == GetVersionFromTextureFlash((uint8_t *)SimGenAllVersion, NULL, NULL))
        {
            *ppcVersion = (char*)SimGenAllVersion;
        }
        else
        {
            return UPG_ERR;
        }
    }

    return UPG_OK;
}


/**
  * @name       UPG_bCheckIfTextureCompressed
  * @brief      Check if Texture.acf is compressed
  * @note       
  * @param      textureStartAddr: Texture start Address
  * @param      bIsCompressed: [inout]pointer to get the compressed status
  * @retval     The result: FlashOK or error
  * @author     
  * @date       2024-06-06
  */
__attribute__((used, optimize(0)))
enum FlashState UPG_bCheckIfTextureCompressed(uint32_t textureStartAddr, bool* bIsCompressed)
{
    uint8_t temp[4];
    uint32_t flag = 0;
    enum FlashState ret;

#if defined FLASH_DRIVER_SUB
    ret = flash_read(textureStartAddr + 0, temp, 4);
#else
    ret = csi_hal_extern_flash_read(textureStartAddr + 0, 4, temp);
#endif

    if(ret!=FlashOK) return OtherError;

    flag = (uint32_t)temp[0] | ((uint32_t)temp[1] << 8) |  ((uint32_t)temp[2] << 16) | ((uint32_t)temp[3] << 24);

    if(flag == 0xFFFFFFFF)
    {
        *bIsCompressed = FALSE;
        return FlashOK;
    }

    if(flag < UPG_u32GetMaxTextureSize())
    {
        //check uncompress file
#if defined FLASH_DRIVER_SUB
        ret = flash_read(textureStartAddr + flag + 0x20, temp, 4);
#else
        ret = csi_hal_extern_flash_read(textureStartAddr + flag + 0x20, 4, temp);
#endif

        if(ret!=FlashOK) return OtherError;

        flag = (uint32_t)temp[0] | ((uint32_t)temp[1] << 8) |  ((uint32_t)temp[2] << 16) | ((uint32_t)temp[3] << 24);

        if(flag == 0x494d4841)
        {
            *bIsCompressed = FALSE;
            return FlashOK;
        }
    }

    //check compress file
#if defined FLASH_DRIVER_SUB
    ret = flash_read(textureStartAddr + 0x40000, temp, 4);
#else
    ret = csi_hal_extern_flash_read(textureStartAddr + 0x40000, 4, temp);
#endif

    if(ret!=FlashOK) return OtherError;

    flag = (uint32_t)temp[0] | ((uint32_t)temp[1] << 8) |  ((uint32_t)temp[2] << 16) | ((uint32_t)temp[3] << 24);

    if(flag == 0x494d4841)
    {
        
        *bIsCompressed = TRUE;
        return FlashOK;
    }

    *bIsCompressed = FALSE;
    return NoACFinFlash;

}


/**
  * @name       UPG_i32GetVersionOnFlash
  * @brief      Get version of CPU0/1 stored on Flash
  * @note       
  * @param      textureStartAddr: texture start address
  * @param      pInfoAddr: [inout]pointer to get the InfoAddr
  * @retval     The result: OK or ERR.
  * @author     
  * @date       2024-06-06
  */
__attribute__((used, optimize(0)))
int32_t UPG_i32GetTextureInfoAddr(uint32_t textureStartAddr, uint32_t* pInfoAddr)
{
    uint32_t offset = 0;
    enum FlashState flashState;
    bool bIsCompressed;
    uint32_t infoOffset;
    int32_t res = UPG_OK;

    
    flashState = UPG_bCheckIfTextureCompressed(textureStartAddr, &bIsCompressed);
    if(flashState != FlashOK)
    {
        SYN_ERR_LOG(EM_enErrGetVerFromTextureFail, EM_enErrLevelSerious);
        res = UPG_ERR;
    }
    else
    {
        /* If compressed, get infoOffset from last 4 Bytes 0f 128K, else get infoOffset from the front 4 Bytes*/
        if(bIsCompressed)
        {
            infoOffset = TEXTURE_COMPRESSED_INFO_OFFSET;
        }
        else
        {
            infoOffset = TEXTURE_NO_COMPRESSED_INFO_OFFSET;
        }

#if defined FLASH_DRIVER_SUB
        flashState = flash_read(textureStartAddr + infoOffset, (unsigned char *)&offset, 4);
#else
        flashState = csi_hal_extern_flash_read(textureStartAddr + infoOffset, 4, (unsigned char *)&offset);
#endif
        if(flashState != FlashOK)
        {
            SYN_ERR_LOG(EM_enErrGetVerFromTextureFail, EM_enErrLevelSerious);
            res = UPG_ERR;
        }
        else
        {
            *pInfoAddr = offset;
        }
    }
    
    
    return res;
}


/**
  * @name       GetVersionFromTextureFlash
  * @brief      Get version of Texture
  * @note       
  * @param      pYTH: [inout]pointer to SimGenAll verison
  * @param      pIDE: [inout]pointer to IDE the version
  * @param      pDEVICEID: [inout]pointer to DeviceId
  * @retval     The result: UPG_SUCCESS or UPG_FAILURE.
  * @author     
  * @date       2021-06-22
  */
__attribute__((used, optimize(0)))
uint32_t GetVersionFromTextureFlash( uint8_t *pYTH, uint8_t *pIDE, uint8_t *pDEVICEID)
{
    uint32_t offset = 0;
    char mCPU1APPVERSION[32];
    int32_t res;

    res = UPG_i32GetTextureInfoAddr(TEXTURE_START_ADDRESS, &offset);
    if(res)
    {
        SYN_ERR_LOG(EM_enErrGetVerFromTextureFail, EM_enErrLevelSerious);
        return UPG_FAILURE;
    }

    
    if(offset % 0x100 != 0)
    {
        return UPG_FAILURE;
    }
    
    memcpy((uint8_t*)(mCPU1APPVERSION), (uint8_t*)CPU1_APP_VERSION_STORE_ADDR, 32);

    if((mCPU1APPVERSION[5] == '1') && ((mCPU1APPVERSION[6] == '7') || (mCPU1APPVERSION[6] == '8') || (mCPU1APPVERSION[6] == '9')))
    {
        /* do nothing */
    }
    else if((mCPU1APPVERSION[5] == '2') && ((mCPU1APPVERSION[6] == '0') || (mCPU1APPVERSION[6] == '1') || (mCPU1APPVERSION[6] == '2')))
    {
        /* do nothing */
    }
    else if((mCPU1APPVERSION[5] == '1') && (mCPU1APPVERSION[6] == '6'))
    {
        offset = 0;
    }
    else
    {
        return UPG_FAILURE;
    }
#if defined FLASH_DRIVER_SUB
    if(pYTH)
    {
        flash_read((SIM_GEN_ALL_VERSION_STROE_ADDR + offset), pYTH, 32);
    }
    if(pIDE)
    {
        flash_read((IDE_VERSION_STORE_ADDR + offset), pIDE, 32);
    }
    if(pDEVICEID)
    {
        flash_read((DEVICE_ID_STORE_ADDR + offset), pDEVICEID, 32);
    }
#else
    if(pYTH)
    {
        csi_hal_extern_flash_read((SIM_GEN_ALL_VERSION_STROE_ADDR + offset), 32, pYTH);
    }
    if(pIDE)
    {
        csi_hal_extern_flash_read((IDE_VERSION_STORE_ADDR + offset), 32, pIDE);
    }
    if(pDEVICEID)
    {
        csi_hal_extern_flash_read((DEVICE_ID_STORE_ADDR + offset), 32, pDEVICEID);
    }
#endif
    return UPG_SUCCESS;
}

__attribute__((used, optimize(0)))
int32_t UPG_i32PrintVersionToFile(UPG_tstWorkBuf *pstWorkBuf)
{
    char PathName[32] = "1:version.txt";
    static char tmp_buf[1024];
    static uint8_t SimGenAllVersion[50];
    static uint8_t IdeVersion[50];
    static uint8_t DeviceId[50];
    FRESULT res;
    UINT bw;
    FIL versionFile;
    FIL* fp = &versionFile;
    
    if(NULL == pstWorkBuf)
    {
        /* Input parameter error */
        SYN_ERR_LOG(EM_enErrInParaInvalid, EM_enErrLevelSerious);
        return UPG_ERR;
    }
    
    //    UPG_vCbReadVersion(0);

    if(pstWorkBuf->enComMode == UPG_enComMSD)
    {
        PathName[0] = '2';
    }

    /* Find the special file by name for version code. */
    res = f_open(fp, PathName, FA_CREATE_ALWAYS | FA_WRITE);
    if (res == FR_OK)
    {
        char* cpu0_version = (char*)CPU0_APP_VERSION_STORE_ADDR; // cpu0 version string
        char* cpu0_compile_date = (char*)CPU0_APP_COMPILE_DATA_STORE_ADDR;
        char* cpu0_compile_time = (char*)CPU0_APP_COMPILE_TIME_STORE_ADDR;

        char* cpu1_version = (char*)CPU1_APP_VERSION_STORE_ADDR; // cpu1 version string
        char* cpu1_compile_date = (char*)CPU1_APP_COMPILE_DATA_STORE_ADDR;
        char* cpu1_compile_time = (char*)CPU1_APP_COMPILE_TIME_STORE_ADDR;

        // Bootloader
        snprintf(tmp_buf, sizeof(tmp_buf),
                "Bootloader:\r\n\t--Version:%s\r\n\t--Compile:%s,%s\r\n",
                BootVersion, Boot_compile_date, Boot_compile_time);
        
        // cpu0 app
        if ((cpu0_version[0] == 0x00) || (cpu0_version[1] == 0xFF))
        {
            snprintf(tmp_buf+strlen(tmp_buf), sizeof(tmp_buf)-strlen(tmp_buf), "CPU0: unkonwn\r\n");
        }
        else
        {
            snprintf(tmp_buf+strlen(tmp_buf), sizeof(tmp_buf)-strlen(tmp_buf),
                    "CPU0:\r\n\t--Version:%s\r\n\t--Compile:%s,%s\r\n",
                    cpu0_version, cpu0_compile_date, cpu0_compile_time);
        }
        // cpu1 app
        if ((cpu1_version[0] == 0x00) || (cpu1_version[1] == 0xFF))
        {
            snprintf(tmp_buf+strlen(tmp_buf), sizeof(tmp_buf)-strlen(tmp_buf), "CPU1: unkonwn\r\n");
        }
        else
        {
            snprintf(tmp_buf+strlen(tmp_buf), sizeof(tmp_buf)-strlen(tmp_buf),
                        "CPU1:\r\n\t--Version:%s\r\n\t--Compile:%s,%s\r\n",
                        cpu1_version, cpu1_compile_date, cpu1_compile_time);
        }

        if(GetVersionFromTextureFlash(SimGenAllVersion, IdeVersion, DeviceId) != UPG_SUCCESS)
        {
            SYN_ERR_LOG(EM_enErrGetVerFromTextureFail, EM_enErrLevelSerious);
        }

        // SimGenAll
        snprintf(tmp_buf+strlen(tmp_buf), sizeof(tmp_buf)-strlen(tmp_buf),
                "SimGenAll:\r\n\t--Version:%s\r\n", SimGenAllVersion);

        // IDE
        snprintf(tmp_buf+strlen(tmp_buf), sizeof(tmp_buf)-strlen(tmp_buf),
                "IDE:\r\n\t--Version:%s\r\n", IdeVersion);

        // DeviceID
        snprintf(tmp_buf+strlen(tmp_buf), sizeof(tmp_buf)-strlen(tmp_buf),
                "DeviceID:\r\n\t--Version:%s\r\n", DeviceId);

        f_write(fp, tmp_buf, strlen(tmp_buf), &bw);

        /* Close file. */
        f_close(fp);
    }
    else
    {
        /* Open file "version.txt" fail */
        SYN_ERR_LOG(EM_enErrOpenVersionTxt, EM_enErrLevelSerious);
    }
    return UPG_OK;
}



/**
  * @name       UPG_bIfCpu1HasCode
  * @brief      check if CPU1 has already burnt code 
  * @note       
  * @param      none
  * @retval     The result: True or False
  * @author     Zhu Jiahai
  * @date       2021-06-22
  */
bool UPG_bIfCpu1HasCode(void)
{
//    char* pAddress;
    char pAddress[32] = {0};

//    pAddress = (char*)CPU1_VERSION_ADDRESS;

#if defined FLASH_DRIVER_SUB
    flash_read(CPU1_VERSION_ADDRESS, (unsigned char *)(pAddress), 32);
#else
    csi_hal_internal_flash_read(CPU1_VERSION_ADDRESS, 32, (unsigned char *)(pAddress));
#endif

    if ('1'==pAddress[0] && '.'==pAddress[1])
    {
        return UPG_TRUE;
    }
    else
    {
#ifdef USE_SXW_ENCRYPT
        DRAM_CACHE->DramCacheFlush = 1;

        Encrypt_EnableDeEncrypt(0x42000000, get_flash_uid());

#if defined FLASH_DRIVER_SUB
        flash_read(CPU1_VERSION_ADDRESS, (unsigned char *)(pAddress), 32);
#else
        csi_hal_internal_flash_read(CPU1_VERSION_ADDRESS, 32, (unsigned char *)(pAddress));
#endif

        DRAM_CACHE->DramCacheFlush = 1;
        Encrypt_DisableDeEncrypt();

        if ('1'==pAddress[0] && '.'==pAddress[1])
        {
            return UPG_TRUE;
        }
        else
        {
            return UPG_FALSE;
        }
#else
        return UPG_FALSE;
#endif
    }
}


/**
  * @name       UPG_vCbReadVersion
  * @brief      callback function to copy the version to specified variable 
  * @note       
  * @param      pointer to the start address of buffer
  * @retval     void
  * @author     Zhu Jiahai
  * @date       2021-06-22
  */
void UPG_vCbReadVersion(uint32_t* address)
{
//    memcpy(Boot1Version, (uint8_t*)((uint32_t)0x8001000), 64);
//    memcpy(Boot1CompileDate, (uint8_t*)((uint32_t)(0x8001000+64)), 32);
//    memcpy(Boot1CompileTime, (uint8_t*)((uint32_t)(0x8001000+96)), 32);

//    memcpy(AppVersion, (uint8_t*)((uint32_t)CPU1_VERSION_ADDRESS), 64);
//    memcpy(AppCompileDate, (uint8_t*)((uint32_t)(CPU1_VERSION_ADDRESS+64)), 32);
//    memcpy(AppCompileTime, (uint8_t*)((uint32_t)(CPU1_VERSION_ADDRESS+96)), 32);   

//    memcpy(DeviceId, (uint8_t*)((uint32_t)address+192), 32);
//    
//    UPG__bGetVersionFromCpu1Vaild = UPG_TRUE;
}


/**
  * @name       UPG_vMain
  * @brief      main function of Upgrade module 
  * @note       
  * @param      void
  * @retval     void
  * @author     Zhu Jiahai
  * @date       2021-06-22
  */
void UPG_vMain(void)
{
    UPG_SM__vMainSmProcess();
}



/**
  * @name       UPG_vInit
  * @brief      Initialization function of Upgrade module 
  * @note       
  * @param      void
  * @retval     void
  * @author     Zhu Jiahai
  * @date       2021-06-22
  */
void UPG_vInit(void)
{
    UPG_SM__vInit();
}

void UpgradeMain_Task(void* pvParameters)
{
    SRV_TIMER_vInit();
    EM_vInit();

    UPG_vInit();

    for(;;)
    {
        UPG_vMain();
        vTaskDelay(1);
    }
}
xTaskHandle     UpgradeMainTaskHandle;
void UPG_Main_vInit(void)
{
    portBASE_TYPE xReturn;
    xReturn = xTaskCreate(UpgradeMain_Task, "UpgradeMainTask", configMINIMAL_STACK_SIZE * 8, NULL, 2, &UpgradeMainTaskHandle);
    if (xReturn != pdTRUE)
    {
        return;
    }

}





/**
  * @name       UPG_vCopyCode2Ram
  * @brief      Copy data from Flash to Ram
  * @note       copy bytes to align source pointer
  * @param      dst: destination pointer
  * @param      src: source pointer
  * @param      size: total copy size
  * @retval     none
  * @author     Zhu Jiahai
  * @date       2023-05-23
  */
void UPG_vCopyCode2Ram(void* dst, void* src, uint32_t size)
{
    uint8_t *pByteDst = (uint8_t *)dst;
    uint8_t *pByteSrc = (uint8_t *)src;
    uint32_t *pWordDst;
    uint32_t *pWordSrc;
    
#if defined(USE_AB_DRIVER)
    //if(APP_CPU0_RAM_ADDR == (uint32_t)dst)
    //{
    //    uint32_t Cpu0RunAddrFlag = getFlagValue(Cpu0RunAddrFlagAddr);
    //    if((Cpu0RunAddrFlag != APart) && (Cpu0RunAddrFlag != BPart))
    //    {
    //        return ;
    //    }
    //}

    //if(APP_CPU1_RAM_ADDR == (uint32_t)dst)
    //{
    //    uint32_t Cpu1RunAddrFlag = getFlagValue(Cpu1RunAddrFlagAddr);
    //    if((Cpu1RunAddrFlag != APart) && (Cpu1RunAddrFlag != BPart))
    //    {
    //        return ;
    //    }
    // }
#endif

    /* copy bytes to align source pointer */
    while((((uint32_t)pByteSrc & 0x3) != 0) && (size > 0))
    {
        *pByteDst++ = *pByteSrc++;
        size--;      
    }
    
    pWordDst = (uint32_t *)pByteDst;
    pWordSrc = (uint32_t *)pByteSrc;
    while(size >= 4)
    {
        *pWordDst++ = *pWordSrc++;
        size -= 4;
    }

    if(size > 0)
    {
        pByteDst = (uint8_t *)pWordDst;
        pByteSrc = (uint8_t *)pWordSrc;
        while(size > 0)
        {
            *pByteDst++ = *pByteSrc++;
            size--;      
        }
    }
}


/**
  * @name       UPG_u8GetUpgFileTotalCount
  * @brief      Get the total count of upgrade files
  * @note       
  * @param      void
  * @retval     total count
  * @author     
  * @date       2024-07-19
  */
uint8_t UPG_u8GetUpgFileTotalCount(void)
{
    return UPG_pstWorkBuf->u8FileCount;
}


