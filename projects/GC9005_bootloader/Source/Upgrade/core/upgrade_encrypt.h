#ifndef __UPGRADE_ENCRYPT_H
#define __UPGRADE_ENCRYPT_H

#ifdef __cplusplus
extern "C" {
#endif

#if defined(UPG_ENCRYPT_UNIT_TEST)
#include "upgrade_encrypt_test_stubs.h"
#else
#include "upgrade_ct.h"
#endif

#include <stdbool.h>
#include <stdint.h>

#ifndef UPG_OK
#define UPG_OK (0)
#endif

#ifndef UPG_ERR
#if defined(UPG_ENCRYPT_UNIT_TEST)
#define UPG_ERR (-1)
#else
#define UPG_ERR (1)
#endif
#endif

#define UPG_ENC_KEY_BUFFER_SIZE       (128u)
#define UPG_ENC_FUNC_MAX_SIZE         (0x30000u)
#define UPG_ENC_DEFAULT_USER_KEY      (0xEDDCD579)

extern uint32_t g_UPG_EncryptUserKey;
extern bool g_UPG_EncryptCpu0Enable;
extern bool g_UPG_EncryptCpu1Enable;
extern uint8_t g_UPG_EncryptKeyBuffer[UPG_ENC_KEY_BUFFER_SIZE];
extern uint32_t g_UPG_EncryptMagicNumber;

uint32_t UPG_ENC_u32Hash(const uint32_t *data, uint32_t words);
bool UPG_ENC_bIsResourceFile(UPG_tenUpgFileType type);
bool UPG_ENC_bIsEncryptableImage(UPG_tenUpgFileType type);
bool UPG_ENC_bShouldEncryptFile(UPG_tenUpgFileType type);
int32_t UPG_ENC_i32LoadKeyBuffer(const uint8_t *data, uint32_t len);
void UPG_ENC_vMarkFuncLoaded(uint32_t size);
bool UPG_ENC_bIsFuncLoaded(void);
bool UPG_ENC_bIsKeyLoaded(void);
bool UPG_ENC_bRuntimeReady(void);
void UPG_ENC_vResetRuntimeForTest(void);

#ifdef __cplusplus
}
#endif

#endif
