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
//    defines the inlcude files that will be included by all files
// 
////////////////////////////////////////////////////////////////////////////////

#ifndef PUBLICINCLUDE__H
#define PUBLICINCLUDE__H

#include "AHMICfgDefinition.h"
#include "privateInclude.h"
#include "publicDefine.h"
#include "tagClassCfg.h"
#include "RefreshMsgClass.h"
#include "matrixClass.h"
#include "ActionProcessor.h"
#include "DynamicPageClass.h"
#include "canvasClass.h"
#include "SubCanvasClass.h"
#include "TextureClass.h"
#include "widgetClass.h"
#include "tileBoxClass.h"
#include "DynamicPageCfgClass.h"
#include "WaveFilter.h"
#include "validation.h"
#include "KBState.h"
#include "TagClass.h"
#include "TimerClass.h"
#include "tagUpdate.h"
#include "ActionTriggerClass.h"
#include "TextureClass.h"
#include "WidgetClassInterface.h"
#include "refreshQueueHandler.h"
#include "IntervalClass.h"
#include "animationQueueHandler.h"
#include "aniamtion.h"
#include "animationAction.h"
#include "StringClass.h"
#include "ArrayDataClass.h"
#include "Hinter.h"
#include "Easing.h"
#include "encoding.h"
#include "WaveFilterTickArg.h"
#include "DelayArg.h"
#if !defined(PC_SIM_Gen) && !defined(PC_TEX_TOOL)
#include "csi_kernel.h"
#include "em_c1.h"
#include "em_ct.h"
#include "em_ci.h"
#include "ButtonClass.h"
#endif




#endif

