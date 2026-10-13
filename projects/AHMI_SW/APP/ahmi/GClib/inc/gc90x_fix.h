#ifndef __FIX_UNIT_H__
#define __FIX_UNIT_H__

#include "platform.h"

//#include "CPU1_CMSDK_CM0.h"
#ifdef CHIP_GC9002
#include "core_rv32.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define __IO volatile
#include <stdint.h>

int64_t fix_mult(int x, int y, int shiftR);
int64_t fix_mult20x20(int x, int y);
int64_t fix_mult20x13(int x, int y);
int64_t fix_mult13x20(int x, int y);
int64_t fix_mult13x13(int x, int y);
int64_t fix_div64(int x_high, int x_low, int y);
int64_t fix_div(int x, int y, int shiftL);
int fix_mod64(int x_high, int x_low, int y);
int fix_mod(int x, int y, int shiftL);

void fix_mult_vec13x13(int result[], int x[],int y,int acc);
void fix_mult_vec20x20(int result[], int x[],int y,int acc);
void fix_mult_vec20x13(int result[], int x[],int y,int acc);
void fix_mult_vec13x20(int result[], int x[],int y,int acc);

#ifdef __cplusplus
}
#endif

#endif
