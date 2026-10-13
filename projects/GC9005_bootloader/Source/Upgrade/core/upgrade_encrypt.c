#include "upgrade_encrypt.h"

#include <string.h>

uint32_t g_UPG_EncryptUserKey = UPG_ENC_DEFAULT_USER_KEY;
bool g_UPG_EncryptCpu0Enable = false;
bool g_UPG_EncryptCpu1Enable = false;
uint8_t g_UPG_EncryptKeyBuffer[UPG_ENC_KEY_BUFFER_SIZE] = {0};
uint32_t g_UPG_EncryptMagicNumber = 0u;

static bool s_encrypt_func_loaded = false;
static bool s_encrypt_key_loaded = false;

uint32_t UPG_ENC_u32Hash(const uint32_t *data, uint32_t words)
{
    uint32_t seed = 0xA5A55A5Au;
    uint32_t i;

    if(data == 0)
    {
        return seed;
    }

    for(i = 0; i < words; i++)
    {
        seed ^= data[i];
        seed *= 0x1000193u;
    }

    return seed;
}

static uint32_t UPG_ENC_u32LoadLe32(const uint8_t *data)
{
    return ((uint32_t)data[0]) |
           ((uint32_t)data[1] << 8) |
           ((uint32_t)data[2] << 16) |
           ((uint32_t)data[3] << 24);
}

static uint32_t UPG_ENC_u32HashKeyBytes(const uint8_t *data)
{
    uint32_t words[UPG_ENC_KEY_BUFFER_SIZE / 4u];
    uint32_t i;

    for(i = 0; i < (UPG_ENC_KEY_BUFFER_SIZE / 4u); i++)
    {
        words[i] = UPG_ENC_u32LoadLe32(data + (i * 4u));
    }

    return UPG_ENC_u32Hash(words, UPG_ENC_KEY_BUFFER_SIZE / 4u);
}

bool UPG_ENC_bIsResourceFile(UPG_tenUpgFileType type)
{
    return (type == UPG_enUpgFileEncryptFunc) || (type == UPG_enUpgFileEncryptKey);
}

bool UPG_ENC_bIsEncryptableImage(UPG_tenUpgFileType type)
{
    return (type == UPG_enUpgFileCpu0Bin) || (type == UPG_enUpgFileCpu1Bin);
}

bool UPG_ENC_bShouldEncryptFile(UPG_tenUpgFileType type)
{
    if(type == UPG_enUpgFileCpu0Bin)
    {
        return g_UPG_EncryptCpu0Enable;
    }

    if(type == UPG_enUpgFileCpu1Bin)
    {
        return g_UPG_EncryptCpu1Enable;
    }

    return false;
}

int32_t UPG_ENC_i32LoadKeyBuffer(const uint8_t *data, uint32_t len)
{
    if((data == 0) || (len < UPG_ENC_KEY_BUFFER_SIZE))
    {
        return UPG_ERR;
    }

    memcpy(g_UPG_EncryptKeyBuffer, data, UPG_ENC_KEY_BUFFER_SIZE);
    g_UPG_EncryptMagicNumber = g_UPG_EncryptUserKey ^ UPG_ENC_u32HashKeyBytes(g_UPG_EncryptKeyBuffer);
    s_encrypt_key_loaded = true;
    return UPG_OK;
}

void UPG_ENC_vMarkFuncLoaded(uint32_t size)
{
    (void)size;
    s_encrypt_func_loaded = true;
}

bool UPG_ENC_bIsFuncLoaded(void)
{
    return s_encrypt_func_loaded;
}

bool UPG_ENC_bIsKeyLoaded(void)
{
    return s_encrypt_key_loaded;
}

bool UPG_ENC_bRuntimeReady(void)
{
    return s_encrypt_func_loaded && s_encrypt_key_loaded;
}

void UPG_ENC_vResetRuntimeForTest(void)
{
    s_encrypt_func_loaded = false;
    s_encrypt_key_loaded = false;
    g_UPG_EncryptUserKey = UPG_ENC_DEFAULT_USER_KEY;
    g_UPG_EncryptCpu0Enable = false;
    g_UPG_EncryptCpu1Enable = false;
    g_UPG_EncryptMagicNumber = 0u;
    memset(g_UPG_EncryptKeyBuffer, 0, sizeof(g_UPG_EncryptKeyBuffer));
}
