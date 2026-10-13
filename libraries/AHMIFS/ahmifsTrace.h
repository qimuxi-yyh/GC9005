////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer:     
//
// Create Date:   2015/11/17
// File Name:     Trace.h
// Project Name:  AHMISimulator
// 
// Revision:
// Revision 2.00 - File Created 2015/11/17 by...
// Additional Comments:
//    
// 
////////////////////////////////////////////////////////////////////////////////

#ifndef AHMIFSTRACE__H
#define AHMIFSTRACE__H

#ifdef PC_SIM
#include "stdio.h"
extern	void TraceDlgPrint(char* printdata);
void TraceDlgPrint_cpp(char* printdata);

#ifndef __cplusplus
#define AHMIFS_ERROR_PRINT(errordata)  TraceDlgPrint(errordata)
#endif

#ifdef __cplusplus
#define AHMIFS_ERROR_PRINT(errordata) TraceDlgPrint_cpp(errordata)
#endif

#endif

//#ifdef EMBEDDED

#ifdef __cplusplus
extern "C" {
#endif

#define AHMIFS_ERROR_PRINT(errordata)

#define AHMIFS_ERROR_PRINT(errordata)

#ifdef __cplusplus
}
#endif

//#endif

#define  WriteText sprintf

#endif


