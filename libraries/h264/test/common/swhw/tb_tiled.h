/*------------------------------------------------------------------------------
--                                                                            --
--       This software is confidential and proprietary and may be used        --
--        only as expressly authorized by a licensing agreement from          --
--                                                                            --
--                            Hantro Products Oy.                             --
--                                                                            --
--                   (C) COPYRIGHT 2007 HANTRO PRODUCTS OY                    --
--                            ALL RIGHTS RESERVED                             --
--                                                                            --
--                 The entire notice above must be reproduced                 --
--                  on all copies and should not be removed.                  --
--                                                                            --
--------------------------------------------------------------------------------
--
--  Abstract : Converts data to tiled format.
--
--------------------------------------------------------------------------------
--
--  Version control information, please leave untouched.
--
--  $RCSfile: tb_tiled.h,v $
--  $Date: 2010/12/01 12:35:15 $
--  $Revision: 1.5 $
--
------------------------------------------------------------------------------*/
#include <stdio.h>
#include "basetype.h"

extern void TbWriteTiledOutput(FILE *file, u8 *data, u32 mbWidth, u32 mbHeight, 
        u32 picNum, u32 md5SumOutput, u32 inputFormat);
        
extern void TbChangeEndianess(u8 *data, u32 dataSize);

void TBTiledToRaster( u32 tileMode, u8 *pIn, u8 *pOut, u32 picWidth, 
                    u32 picHeight );

