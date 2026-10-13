////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer:     
//
// Create Date:   2016/03/21
// File Name:     DynamicPage.h
// Project Name:  AHMISimulator
// 
// Revision:
// Revision 2.00 - File Created 2016/03/21 by Zhou Yuzhi 
// Additional Comments:
//    the include file for C
// 
///////////////////////////////////////////////////////////////////////////////
#include "ActionTrigger.h"
#include "AHMIBasicStructure.h"

//#ifndef PC_SIM_Gen
#if !defined(PC_SIM_Gen) && !defined(PC_TEX_TOOL)
#include "FreeRTOS.h"
#include "queue.h"
#include "portmacro.h"
#include "projdefs.h"
#include "task.h"
#endif


