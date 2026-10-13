/**
  ******************************************************************************
  * @file    gc90x_fixunit.c
  * @author  GraphichinaSX Team
  * @version V1.0.0
  * @date    15-August-2019
  * @brief   This file provides all the fix unit firmware functions.
  ******************************************************************************
	*/
#include "gc90x_fix.h"
#include <assert.h>

//-----------------------------
// name: fix_mult
// @param1 int x
// @param2 int y
// @param3 int shiftR
// addtional comments :
//		return ((x * y) >> shiftR)
//-----------------------------
int64_t fix_mult(int x, int y, int shiftR)
{
	return (int64_t)(((int64_t)x * y) >> shiftR);
}

//-----------------------------
// name: fix_mult20x20
// @param1 int x (fixed-point 1.11.20)
// @param2 int y (fixed-point 1.11.20)
// addtional comments :
//		return ((x * y) >> 20)
//-----------------------------
int64_t fix_mult20x20(int x, int y)
{
	return (int64_t)(((int64_t)x * y) >> 20);
}

//-----------------------------
// name: fix_mult20x13
// @param1 int x (fixed-point 1.11.20)
// @param2 int y (fixed-point 1.18.13)
// addtional comments :
//		return ((x * y) >> 20)
//-----------------------------
int64_t fix_mult20x13(int x, int y)
{
	return (int64_t)(((int64_t)x * y) >> 20);
}

//-----------------------------
// name: fix_mult13x20
// @param1 int x (fixed-point 1.18.13)
// @param2 int y (fixed-point 1.11.20)
// addtional comments :
//		return ((x * y) >> 13)
//-----------------------------
int64_t fix_mult13x20(int x, int y)
{
	return (int64_t)(((int64_t)x * y) >> 13);
}

//-----------------------------
// name: fix_mult13x13
// @param1 int x (fixed-point 1.18.13)
// @param2 int y (fixed-point 1.18.13)
// addtional comments :
//		return ((x * y) >> 13)
//-----------------------------
int64_t fix_mult13x13(int x, int y)
{
	return (int64_t)(((int64_t)x * y) >> 13);
}

//-----------------------------
// name: fix_div64
// @param1 int x_high
// @param2 int x_low
// @param3 int y
// addtional comments :
//		return (((x_high << 32) + x_low) / y)
//-----------------------------
int64_t fix_div64(int x_high, int x_low, int y)
{
    //if x_low < 0; (int64_t)x_low = 0xFFFFFFFF_x_low
	return (((int64_t)((int64_t)x_high << 32) | ((int64_t)x_low & 0x00000000FFFFFFFFLL)) / y);
}

//-----------------------------
// name: fix_div
// @param1 int x
// @param2 int y
// @param3 int shiftL
// addtional comments :
//		return ((x << shiftL) / y)
//-----------------------------
int64_t fix_div(int x, int y, int shiftL)
{
    return (((int64_t)x << shiftL) / y);
}

//-----------------------------
// name: fix_mod64
// @param1 int x_high
// @param2 int x_low
// @param3 int y
// addtional comments :
//		return (((x_high << 32) + x_low) % y)
//-----------------------------
int fix_mod64(int x_high, int x_low, int y)
{
	return (((int64_t)((int64_t)x_high << 32) | ((int64_t)x_low & 0x00000000FFFFFFFFLL)) % y);
}

//-----------------------------
// name: fix_mod
// @param1 int x
// @param2 int y
// @param3 int shiftL
// addtional comments :
//		return ((x << shiftL) % y)
//-----------------------------
int fix_mod(int x, int y, int shiftL)    
{
    return (((int64_t)x << shiftL) % y);
}

//-----------------------------
// name: fix_mult_vec20x20
// @param1 int result[]
// @param2 int x[]
// @param3 int y
// @param4 int acc
// addtional comments :
//		when acc = 0, it means vector multiplication start(result[0] = 0 + ((x[0] * y) >> 20)...)
//		when acc = 1, it means cumulative last result(result[0] = lastresult[0] + ((x[0] * y) >> 20)...)
//-----------------------------
void fix_mult_vec20x20(int result[], int x[], int y, int acc)
{
	int i;

	if(acc==0)
	{
		result[0]=result[1]=result[2]=0;
	}	
	if(y==0)
	{
		return;
	}
	else if(y == 0x100000)
	{
		result[0] += x[0] ;
		result[1] += x[1] ;
		result[2] += x[2] ;			
	}	
	else
	{
		for(i=0;i<3;i++)
		{
			if(x[i] == 0) ;
			else if(x[i] == 0x100000) result[i] += y;
			else
			{
				result[i] += (((int64_t)x[i] * y) >> 20);
			}
		}	
	}
}

//-----------------------------
// name: fix_mult_vec20x13
// @param1 int result[]
// @param2 int x[]
// @param3 int y
// @param4 int acc
// addtional comments :
//		when acc = 0, it means vector multiplication start(result[0] = 0 + ((x[0] * y) >> 20)...)
//		when acc = 1, it means cumulative last result(result[0] = lastresult[0] + ((x[0] * y) >> 20)...)
//-----------------------------
void fix_mult_vec20x13(int result[], int x[],int y,int acc)
{
	int i;
	if(acc==0)
	{
		result[0]=result[1]=result[2]=0;
	}	

	if(y==0)
	{
		return;
	}
	else if(y == 0x2000)
	{
		result[0] += x[0]>>7 ;
		result[1] += x[1]>>7 ;
		result[2] += x[2]>>7 ;
	}	
	else
	{
		for(i=0;i<3;i++)
		{
			if(x[i] == 0) result[i] += 0;
			else if(x[i] == 0x100000) result[i] += y;
			else
			{
				result[i] += (((int64_t)x[i] * y) >> 20);
			}
		}	
	}
}

//-----------------------------
// name: fix_mult_vec13x20
// @param1 int result[]
// @param2 int x[]
// @param3 int y
// @param4 int acc
// addtional comments :
//		when acc = 0, it means vector multiplication start(result[0] = 0 + ((x[0] * y) >> 13)...)
//		when acc = 1, it means cumulative last result(result[0] = lastresult[0] + ((x[0] * y) >> 13)...)
//-----------------------------
void fix_mult_vec13x20(int result[], int x[],int y,int acc)
{
	int i;
	if(acc==0)
	{
		result[0]=result[1]=result[2]=0;
	}

	if(y==0)
	{
		return;
	}
	else if(y == 0x100000)
	{
		result[0] += x[0]<<7 ;
		result[1] += x[1]<<7 ;
		result[2] += x[2]<<7 ;
	}	
	else
	{
		for(i=0;i<3;i++)
		{
			if(x[i] == 0) result[i] += 0;
			else if(x[i] == 0x2000) result[i] += y;
			else
			{
				result[i] += (((int64_t)x[i] * y) >> 13);
			}
		}	
	}
}

//-----------------------------
// name: fix_mult_vec13x13
// @param1 int result[]
// @param2 int x[]
// @param3 int y
// @param4 int acc
// addtional comments :
//		when acc = 0, it means vector multiplication start(result[0] = 0 + ((x[0] * y) >> 13)...)
//		when acc = 1, it means cumulative last result(result[0] = lastresult[0] + ((x[0] * y) >> 13)...)
//-----------------------------
void fix_mult_vec13x13(int result[], int x[],int y,int acc)
{
	int i;
	if(acc==0)
	{
		result[0]=result[1]=result[2]=0;
	}

	if(y==0)
	{
		return;
	}
	else if(y == 0x2000)
	{
		result[0] += x[0] ;
		result[1] += x[1] ;
		result[2] += x[2] ;
	}	
	else
	{
		for(i=0;i<3;i++)
		{
			if(x[i] == 0) result[i] += 0;
			else if(x[i] == 0x2000) result[i] += y;
			else
			{
				result[i] += (((int64_t)x[i] * y) >> 13);
			}
		}	
	}
}
