

#ifndef _GC9005_ENCRYPT_H
#define _GC9005_ENCRYPT_H

#include "gc9005.h"
#include "gc9005_flash.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EncrypyFuncStoryAddr    (0x85000)

/*
 *data:     pointer of data to encrypt
 *encrypt:  pointer of encrypted data
 *length:   size of data in bytes, must be a multiple of 4
 *offset:   system base address for data
 *uid:      64bit flash id
 *flash_type:   0:nor, l:nand
*/
typedef uint8_t (*encrypt)(uint32_t magic, uint8_t* data, uint8_t* encrypt, uint32_t length, uint32_t offset,  uint64_t uid, uint8_t flash_type);

uint8_t sxw_encrypt(uint8_t* data, uint8_t* dst, uint32_t length, uint32_t offset, uint32_t magic_number,  uint64_t uid, uint8_t flash_type);

void Encrypt_EnableDeEncrypt(uint32_t address, uint64_t uid);
void Encrypt_DisableDeEncrypt(void);
#ifdef __cplusplus
}
#endif
#endif /* _DEMOSOC_UART_H */
