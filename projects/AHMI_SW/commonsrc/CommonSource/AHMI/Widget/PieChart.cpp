////////////////////////////////////////////////////////////////////////////////
//pie chart
//created by Zzen1sS
//2023/5/11
////////////////////////////////////////////////////////////////////////////////
#include "publicInclude.h"
#include "AHMIBasicDefine.h"
#include "aniamtion.h"
#include "PieChart.h"
#include "drawImmediately_cd.h"
#if defined(CHIP_GC9002) || defined(CHIP_GC9005)
#include "SBBatchDraw.h"
#endif

#ifdef AHMI_CORE
extern TagClassPtr			TagPtr;
extern DynamicPageClassPtr  gPagePtr;
//extern ProjectScreenOptions gScreenOptions;
//extern u16 WorkingPageID;

extern QueueHandle_t		ActionInstructionQueue;

#if defined(VERSION_2) && defined(EMBEDDED)
extern uint32_t gNewSoureBufferSize;
#endif

//-----------------------------
// name£º DynamicTexClass
// initialize
//  
//
// addtional comments :
//   none
//-----------------------------
PieChartClass::PieChartClass()
{

}

//-----------------------------
// name£º ~DynamicTexClass
// deconstruct
//  
//
// addtional comments :
//   none
//-----------------------------
PieChartClass::~PieChartClass()
{

}

funcStatus PieChartClass::initWidget(
	DynamicPageClassPtr pagePtr,
	WidgetClassPtr p_wptr,
	u32* u32p_sourceShift,
	NewMatrixPtr pWidgetMatrix,
	u8 u8_pageRefresh,
	u8 RefreshType,
	TileBoxClassPtr pTileBox,
	u8 staticTextureEn
)
{
	TagClassPtr bindTag;
	ActionTriggerClass tagtrigger;
	WidgetClassInterface myWidgetClassInterface;
#if (defined VERSION_2) && (defined EMBEDDED)  
	u32 Op_sourceShift = 0;
	funcStatus status;
#endif

	if ((NULL == p_wptr) || (NULL == u32p_sourceShift) || (NULL == pTileBox))
		return (EM_enErrRetModularWidget | EM_ErrRetWidget_NULLPointerErr);

#if (defined PC_SIM) || (defined CHIP_GC9002_NoHyper)
	//if((u8_pageRefresh) || (p_wptr->REFRESH_FLAG & WidgetValueRefreshFlag))
	{
		// find the bind tag
		bindTag = &TagPtr->getTag(p_wptr->BindTagID);
		tagtrigger.mTagPtr = bindTag;
		tagtrigger.mInputType = ACTION_TAG_SET_VALUE;
		//set the widget value
		if (widgetCtrl(pagePtr, p_wptr, u32p_sourceShift, pWidgetMatrix, &tagtrigger, 1) != AHMI_FUNC_SUCCESS)
			return (EM_enErrRetModularWidget | EM_ErrRetWidget_WidgetCtrlErr);

		//p_wptr->REFRESH_FLAG &= (~WidgetValueRefreshFlag);
	}

	return AHMI_FUNC_SUCCESS;
#endif

#if (defined VERSION_2) && (defined EMBEDDED)
	Op_sourceShift = *u32p_sourceShift;
	if ((u8_pageRefresh) || (p_wptr->REFRESH_FLAG & WidgetSourceBufferRefreshFlag) || (RefreshType == ANIMATION_MATRIXREFRESH_PAGE))
	{
		bindTag = &TagPtr->getTag(p_wptr->BindTagID);
		tagtrigger.mTagPtr = bindTag;
		tagtrigger.mInputType = ACTION_TAG_SET_VALUE;
		status = widgetCtrl(pagePtr, p_wptr, u32p_sourceShift, pWidgetMatrix, &tagtrigger, 1);
		if (status == AHMI_FUNC_MATRIX_ILLEGAL)
		{
			*u32p_sourceShift = Op_sourceShift;
			if (myWidgetClassInterface.drawTexture_withCopySourceBuffer(p_wptr, u32p_sourceShift) != AHMI_FUNC_SUCCESS)
				return (EM_enErrRetModularWidget | EM_ErrRetWidget_CopySourcebufferErr);
		}
		else if (status != AHMI_FUNC_SUCCESS)
		{
			return (EM_enErrRetModularWidget | EM_ErrRetWidget_DrawTextureErr);
		}

		if (p_wptr->REFRESH_FLAG & WidgetMainSourceBufferRefreshFlag)
		{
			p_wptr->REFRESH_FLAG &= (~WidgetMainSourceBufferRefreshFlag);
		}
		else if (p_wptr->REFRESH_FLAG & WidgetSubSourceBufferRefreshFlag)
		{
			p_wptr->REFRESH_FLAG &= (~WidgetSubSourceBufferRefreshFlag);
		}
	}
	else
	{
		if (myWidgetClassInterface.drawTexture_withCopySourceBuffer(p_wptr, u32p_sourceShift) != AHMI_FUNC_SUCCESS)
			return (EM_enErrRetModularWidget | EM_ErrRetWidget_CopySourcebufferErr);
	}
#endif

	return AHMI_FUNC_SUCCESS;
}

//clip arc with mask tex
void clipArc(WidgetClassPtr p_wptr, u32* u32p_sourceShift, NewMatrixPtr pWidgetMatrix, TextureClassPtr setPuremaskTexPtr, u32 startOffset, u32 stopOffset)//23.9
{
	//0:clear
	//1/2/3/4 mask
	//5 img
	u8 i;
	u8 numOfQuad;
	u32 lastArc;//23.9
	u32 offset;//23.9
	s32 ShearAngleX;
	offset = startOffset;

	if (startOffset == stopOffset)
	{
		return;
	}

	stopOffset = stopOffset - startOffset;
	startOffset = 0;
	numOfQuad = stopOffset / (90 << 9);
	lastArc = stopOffset % (90 << 9);

	for (i = 0; i < numOfQuad; i++)
	{
		//show
		setPuremaskTexPtr->RotateAngle = -90 * 16 + i * 90 * 16 + (offset >> 5);
		setPuremaskTexPtr->ShearAngleX = 0;
		setPuremaskTexPtr->WriteNewSourceBuffer(u32p_sourceShift, pWidgetMatrix, setPuremaskTexPtr, p_wptr);
	}

	if (numOfQuad < 4)
	{
		//last arc
		//ShearAngleX = (90-lastArc)*16;
		ShearAngleX = (90 * 16 - (lastArc >> 5));
		if (ShearAngleX >= 89 * 16)
			ShearAngleX = 89 * 16;
		if (ShearAngleX <= -89 * 16)
			ShearAngleX = -89 * 16;

		if (lastArc > 0)
		{
			//show
			setPuremaskTexPtr->RotateAngle = -90 * 16 + i * 90 * 16 + (offset >> 5);
			setPuremaskTexPtr->ShearAngleX = ShearAngleX;
			setPuremaskTexPtr->WriteNewSourceBuffer(u32p_sourceShift, pWidgetMatrix, setPuremaskTexPtr, p_wptr);
		}
	}
}

//*****************************
//dynamic texture 
//only one layer of texture to be displayed, but can be multi-slice
//   
//   ...
//   slice 2
//   slice 1 <- focused slice (to be displayed)
//   slice 0
// the tag value means the focused slice
//WidgetAttr£º
//15-8 : reserved
//5-7  : the mode£º0£ºswitch between different texture 1£ºrotate
//4-0  : the type of the widget
//*****************************
funcStatus PieChartClass::widgetCtrl(
	DynamicPageClassPtr pagePtr,
	WidgetClassPtr p_wptr,
	u32* u32p_sourceShift,
	NewMatrixPtr pWidgetMatrix,
	ActionTriggerClassPtr ActionPtr,
	u8 u8_pageRefresh
)
{
	u32 value;
	u16 count;
	u32 baseOffset;//1.6.9
	u32 curOffset;//23.9
	u32 curArc;//23.9
	u32 totalValue;
	u32 i;
	TextureClassPtr texturePtr, clearpuremaskTexPtr, setpuremaskTexPtr, elementsTexPtr;
	u16 arrayElemNum;

	if ((NULL == p_wptr) || (NULL == ActionPtr) || NULL == ActionPtr->mTagPtr || NULL == gPagePtr->pBasicTextureList) {
		ERROR_PRINT("ERROR: for NULL pointer");
		return (EM_enErrRetModularWidget | EM_ErrRetWidget_NULLPointerErr);
	}

	if ((s16)(p_wptr->WidgetOffsetX) > MAX_WIDTH_AND_HEIGHT ||
		(s16)(p_wptr->WidgetOffsetY) > MAX_WIDTH_AND_HEIGHT ||
		(s16)(p_wptr->WidgetOffsetX) < -MAX_WIDTH_AND_HEIGHT ||
		(s16)(p_wptr->WidgetOffsetY) < -MAX_WIDTH_AND_HEIGHT ||
		p_wptr->WidgetWidth > MAX_WIDTH_AND_HEIGHT ||
		p_wptr->WidgetHeight > MAX_WIDTH_AND_HEIGHT ||
		p_wptr->WidgetWidth == 0 ||
		p_wptr->WidgetHeight == 0)
	{
		ERROR_PRINT("ERROR: when drawing pie chart widget, the offset\\width\\height exceeds the boundary");
		return (EM_enErrRetModularWidget | EM_ErrRetWidget_WidgetSizeErr);
	}

#if (defined VERSION_2) && (defined EMBEDDED)  
	u32 mSourceBufferStartPos;
	u32 mSourceBufferLength = 0;
	mSourceBufferStartPos = *u32p_sourceShift;
	switch (pagePtr->screenType)
	{
	case RefreshScreenSingle:
	case RefreshScreenMain:
		p_wptr->SourceBufferStartPos = mSourceBufferStartPos;
		break;
	case RefreshScreenSub:
		p_wptr->SubSourceBufferStartPos = mSourceBufferStartPos;
		break;
	default:
		break;
	}
#endif

	funcStatus status;

	//draw background
	texturePtr = &pagePtr->pBasicTextureList[p_wptr->StartNumofTex];
	if (((texturePtr->mTexAttr & TEXTYPEMASK) == PURECOLOR) && ((texturePtr->TexAddr && 0xFF000000) == 0))
	{
		//don't draw
	}
	else
	{
		status = texturePtr->WriteNewSourceBuffer(u32p_sourceShift, pWidgetMatrix, texturePtr, p_wptr);
		if (status == AHMI_FUNC_MATRIX_ILLEGAL)
		{
			return status;
		}
	}

	clearpuremaskTexPtr = &pagePtr->pBasicTextureList[p_wptr->StartNumofTex + 1];
	setpuremaskTexPtr = &pagePtr->pBasicTextureList[p_wptr->StartNumofTex + 2];
	elementsTexPtr = &pagePtr->pBasicTextureList[p_wptr->StartNumofTex + 3];

	count = p_wptr->PiechartCount;
	baseOffset = p_wptr->PiechartOffset;
	baseOffset = (baseOffset << 9);

	arrayElemNum = ActionPtr->mTagPtr->getCurArryElemNum();

	totalValue = 0;
	for (i = 0; i < count; i++)
	{
		if (i >= arrayElemNum)
		{
			totalValue += 0;
		}
		else
		{
			value = ActionPtr->mTagPtr->getArrayS32Value(i);
			totalValue += value;

		}

	}

	curOffset = baseOffset;
	for (i = 0; i < count; i++)
	{
		if (i >= arrayElemNum)
		{
			value = 0;
		}
		else
		{
			value = ActionPtr->mTagPtr->getArrayS32Value(i);

		}
		if (totalValue == 0)
		{
			curArc = 0;
		}
		else
		{
			curArc = value * (360 << 9) / totalValue;
		}

		if (curArc != 0)
		{
			//draw clear alpha puremask
			status = clearpuremaskTexPtr->WriteNewSourceBuffer(u32p_sourceShift, pWidgetMatrix, clearpuremaskTexPtr, p_wptr);
			if (status == AHMI_FUNC_MATRIX_ILLEGAL)
			{
				return status;
			}

			//draw set alpha puremask
			clipArc(p_wptr, u32p_sourceShift, pWidgetMatrix, setpuremaskTexPtr, curOffset, curOffset + curArc);

			//draw elements texture
			elementsTexPtr->FocusedSlice = i;
			status = elementsTexPtr->WriteNewSourceBuffer(u32p_sourceShift, pWidgetMatrix, elementsTexPtr, p_wptr);
			if (status == AHMI_FUNC_MATRIX_ILLEGAL)
			{
				return status;
			}

#if defined(CHIP_GC9002) || defined(CHIP_GC9005)
			if ((((*u32p_sourceShift) + (64 * 3 + 24 * 3)) - SBBatchDraw_u32GetSBBatchDrawLastSBPos()) > SBBatchDraw_u32GetSBBatchDrawMaxSize())
			{
				SBBatchDraw_vStartSBBatchDraw(*u32p_sourceShift);
				vTaskDelay(5);
			}
#endif
		}
		curOffset += curArc;
	}

#if (defined VERSION_2) && (defined EMBEDDED)
#if defined(CHIP_GC9002) || defined(CHIP_GC9005)
	if (BatchDraw_u8GetBatchDrawType() == BatchDraw_SB)
	{
		mSourceBufferLength = *u32p_sourceShift - mSourceBufferStartPos;
		switch (pagePtr->screenType)
		{
		case RefreshScreenSingle:
		case RefreshScreenMain:
			p_wptr->SourceBufferLength = mSourceBufferLength;
			break;
		case RefreshScreenSub:
			p_wptr->SubSourceBufferLength = mSourceBufferLength;
			break;
		default:
			break;
		}
		if ((*u32p_sourceShift - SBBatchDraw_u32GetSBBatchDrawLastSBPos()) > SBBatchDraw_u32GetSBBatchDrawMaxSize())
		{
			SBBatchDraw_vStartSBBatchDraw(mSourceBufferStartPos);
		}
	}
	else if (BatchDraw_u8GetBatchDrawType() == BatchDraw_FB)
	{
		PointClass p0(0, 0);
		PointClass p1((p_wptr->WidgetWidth) << 4, 0);
		PointClass p2((p_wptr->WidgetWidth) << 4, (p_wptr->WidgetHeight) << 4);
		PointClass p3(0, (p_wptr->WidgetHeight) << 4);
		p0.rightMulMatrix(pWidgetMatrix);
		p1.rightMulMatrix(pWidgetMatrix);
		p2.rightMulMatrix(pWidgetMatrix);
		p3.rightMulMatrix(pWidgetMatrix);

		mSourceBufferLength = *u32p_sourceShift - mSourceBufferStartPos;
		p_wptr->SourceBufferLength = mSourceBufferLength;

		FBBatchDraw_vCopyWidgetSB(((p0.mPointX << 12) & 0xFFFF0000) | (p0.mPointY >> 4),
			((p1.mPointX << 12) & 0xFFFF0000) | (p1.mPointY >> 4),
			((p2.mPointX << 12) & 0xFFFF0000) | (p2.mPointY >> 4),
			((p3.mPointX << 12) & 0xFFFF0000) | (p3.mPointY >> 4),
			p_wptr->SourceBufferStartPos, p_wptr->SourceBufferLength, &(p_wptr->SourceBufferAttachQuad));
	}
#else
	mSourceBufferLength = *u32p_sourceShift - mSourceBufferStartPos;
	switch (pagePtr->screenType)
	{
	case RefreshScreenSingle:
	case RefreshScreenMain:
		p_wptr->SourceBufferLength = mSourceBufferLength;
		break;
	case RefreshScreenSub:
		p_wptr->SubSourceBufferLength = mSourceBufferLength;
		break;
	default:
		break;
	}
#endif
	if (gNewSoureBufferSize == 64)
	{
		switch (pagePtr->screenType)
		{
		case RefreshScreenSingle:
		case RefreshScreenMain:
			p_wptr->SourceBufferLength &= (~0x8000);
			break;
		case RefreshScreenSub:
			p_wptr->SubSourceBufferLength &= (~0x8000);
			break;
		default:
			break;
		}
	}
	else if (gNewSoureBufferSize == 24)
	{
		switch (pagePtr->screenType)
		{
		case RefreshScreenSingle:
		case RefreshScreenMain:
			p_wptr->SourceBufferLength |= 0x8000;
			break;
		case RefreshScreenSub:
			p_wptr->SubSourceBufferLength |= 0x8000;
			break;
		default:
			break;
		}
	}
	else
	{
		return (EM_enErrRetModularWidget | EM_ErrRetWidget_CopySourcebufferErr);
	}
#endif

	return AHMI_FUNC_SUCCESS;
}

//**************************************
//reponse for Tag.setValue
//widgetCtrl
//15-11: reserved
//11:  whether the button is color button
//10-7: only used in complex button, the number of button. 1-15
//6-5: The mode of button:0 is single button,1 is switch button,2 is complex button
//4-0: type of widget, button is ALPHA_IMG
//**************************************
funcStatus PieChartClass::SetValueCtrl(
	DynamicPageClassPtr pagePtr,
	WidgetClassPtr p_wptr,
	ActionTriggerClassPtr ActionPtr,
	u8 u8_widgetRefresh
)
{
	s32 value;
	s32	maxValue;
	s32	minValue;
	s32 oldValue;
	u16 oldValueinit;

	if ((NULL == p_wptr) || (NULL == ActionPtr) || NULL == ActionPtr->mTagPtr || NULL == gPagePtr->pBasicTextureList) {
		ERROR_PRINT("ERROR: for NULL pointer");
		return (EM_enErrRetModularWidget | EM_ErrRetWidget_NULLPointerErr);
	}




	p_wptr->WidgetAttr |= 0x8000;


	p_wptr->REFRESH_FLAG |= WidgetValueRefreshFlag;
	if (pagePtr->screenType == RefreshScreenSingle || pagePtr->screenType == RefreshScreenMain)
		p_wptr->REFRESH_FLAG |= WidgetMainSourceBufferRefreshFlag;
	else
		p_wptr->REFRESH_FLAG |= WidgetSubSourceBufferRefreshFlag;

	return AHMI_FUNC_SUCCESS;
}



#endif
