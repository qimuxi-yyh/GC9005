////////////////////////////////////////////////////////////////////////////////
// Create Date:   2024/12/12
// File Name:     DrawingBoard.cpp
////////////////////////////////////////////////////////////////////////////////
#include "publicInclude.h"
#include "AHMIBasicDefine.h"
#include "DrawingBoard.h"
#include "drawImmediately_cd.h"
#include "WriteTexture.h"

#ifdef AHMI_CORE
extern DynamicPageClassPtr  gPagePtr;
//extern ProjectScreenOptions gScreenOptions;

#ifdef PC_SIM
extern uint8_t p_DataImageInitFlags[DataImage_Num_Max];
#endif
#if defined(EMBEDDED) && defined(VERSION_2)
extern uint8_t* p_DataImagetexture[DataImage_Num_Max];
#endif


DrawingBoardClass::DrawingBoardClass()
{

}

DrawingBoardClass::~DrawingBoardClass()
{

}

//**************************************
//initialize the widget
//
//@param WidgetClassPtr p_wptr Pointer of widget
//@param u32 *u32p_sourceShift,   //pointer of sourcebuffer
//@param u8_pageRefresh          //whether refresh the page. if refresh, the value of the widget also refresh.
//@param u8 RefreshType ,        //the type of animation
//@param TileBoxClassPtr pTileBox, //tile box @see TileBoxClass
//@param u8 staticTextureEn          //whether to use the static buffer, not used now
//**************************************
funcStatus DrawingBoardClass::initWidget(
	DynamicPageClassPtr pagePtr,
	WidgetClassPtr p_wptr,   
	u32 *u32p_sourceShift, 
	NewMatrixPtr pWidgetMatrix,
	u8 u8_pageRefresh,       
	u8 RefreshType ,         
	TileBoxClassPtr pTileBox,
	u8 staticTextureEn       
	)
{
	#ifndef CHIP_GC9002_NoHyper
	TagClassPtr bindTag;
	ActionTriggerClass tagtrigger;
	WidgetClassInterface myWidgetClassInterface;
	#if (defined VERSION_2) && (defined EMBEDDED)  
	u32 Op_sourceShift = 0;
	funcStatus status;
	#endif

	if((NULL == p_wptr) || (NULL == u32p_sourceShift) || (NULL == pTileBox))
		return (EM_enErrRetModularWidget | EM_ErrRetWidget_NULLPointerErr);
	
	#ifdef PC_SIM
	if(p_DataImageInitFlags[p_wptr->IDnumber] == 0)
	#endif
	#if defined(EMBEDDED) && defined(VERSION_2)
	if(p_DataImagetexture[p_wptr->IDnumber] == 0)
	#endif
	{
		p_wptr->OldValueL = p_wptr->WidgetHeight/2;
		p_wptr->OldValueH = p_wptr->WidgetWidth/2;
		p_wptr->CurValueX = p_wptr->WidgetWidth/2;
		p_wptr->CurValueY = p_wptr->WidgetHeight/2;

		//Initialize DrawingBoard Texture RAM
		initDrawingBoardTextureRAM(p_wptr->IDnumber, p_wptr->WidgetWidth, p_wptr->WidgetHeight);

		TextureClassPtr texturePtr;
		texturePtr = &pagePtr->pBasicTextureList[p_wptr->StartNumofTex + 1];

		#if defined(EMBEDDED) && defined(VERSION_2)
		extern uint32_t  START_ADDR_OFFSET_FROM_GCHEAP;
		texturePtr->TexAddr = ((uint32_t)p_DataImagetexture[p_wptr->IDnumber] + START_ADDR_OFFSET_FROM_GCHEAP);
		#else
		texturePtr->TexAddr = START_ADDR_OF_DataImage + START_ADDR_OFFSET + p_wptr->IDnumber * SIZE_OF_SingleDataImage_BUF;
		#endif

		//icon texture
		texturePtr = &pagePtr->pBasicTextureList[p_wptr->StartNumofTex + 2];

		texturePtr->OffsetX = ((p_wptr->WidgetWidth/2 - texturePtr->TexWidth/2) << 4);
		texturePtr->OffsetY = ((p_wptr->WidgetHeight/2 - texturePtr->TexHeight/2) << 4);
	}
	
	if(p_wptr->REFRESH_FLAG & WidgetValueRefreshFlag)
	{
		//find the bind tag
		bindTag = &TagPtr->getTag(p_wptr->BindTagID);
		//set the value of widget according to tag
		tagtrigger.mTagPtr = bindTag;
		tagtrigger.mInputType = ACTION_TAG_SET_VALUE;
		if(widgetCtrl(pagePtr, p_wptr,&tagtrigger,u8_pageRefresh) != AHMI_FUNC_SUCCESS)
			return (EM_enErrRetModularWidget | EM_ErrRetWidget_WidgetCtrlErr);
        
        p_wptr->REFRESH_FLAG &= (~WidgetValueRefreshFlag);
	}

	#if (defined PC_SIM) || (defined CHIP_GC9002_NoHyper)
	#ifdef VERSION_2
	if(myWidgetClassInterface.drawTexture(p_wptr,u32p_sourceShift, pWidgetMatrix,RefreshType,pTileBox,staticTextureEn,pagePtr) != AHMI_FUNC_SUCCESS)
	#endif	
		return (EM_enErrRetModularWidget | EM_ErrRetWidget_DrawTextureErr);
		
	return AHMI_FUNC_SUCCESS;
	#endif
	
	#if (defined VERSION_2) && (defined EMBEDDED)
	Op_sourceShift = *u32p_sourceShift;
	if((u8_pageRefresh) || (p_wptr->REFRESH_FLAG & WidgetSourceBufferRefreshFlag) || (RefreshType == ANIMATION_MATRIXREFRESH_PAGE))
	{
		status = myWidgetClassInterface.drawTexture(p_wptr,u32p_sourceShift, pWidgetMatrix,RefreshType,pTileBox,staticTextureEn,pagePtr);
		if(status == AHMI_FUNC_MATRIX_ILLEGAL)
		{
			*u32p_sourceShift = Op_sourceShift;
			if(myWidgetClassInterface.drawTexture_withCopySourceBuffer(p_wptr, u32p_sourceShift) != AHMI_FUNC_SUCCESS)
				return (EM_enErrRetModularWidget | EM_ErrRetWidget_CopySourcebufferErr);
		}
		else if(status != AHMI_FUNC_SUCCESS)
		{
			return (EM_enErrRetModularWidget | EM_ErrRetWidget_DrawTextureErr);
		}

		if(p_wptr->REFRESH_FLAG & WidgetMainSourceBufferRefreshFlag)
		{
			p_wptr->REFRESH_FLAG &= (~WidgetMainSourceBufferRefreshFlag);
		}
		else if(p_wptr->REFRESH_FLAG & WidgetSubSourceBufferRefreshFlag)
		{
			p_wptr->REFRESH_FLAG &= (~WidgetSubSourceBufferRefreshFlag);
		}
	}
	else
	{
		if(myWidgetClassInterface.drawTexture_withCopySourceBuffer(p_wptr, u32p_sourceShift) != AHMI_FUNC_SUCCESS)
			return (EM_enErrRetModularWidget | EM_ErrRetWidget_CopySourcebufferErr);
	}
	#endif
	#endif //endof #ifndef CHIP_GC9002_NoHyper
	
	return AHMI_FUNC_SUCCESS;
}

//-----------------------------
// compute the texture using the tag value
//  
//  @param   WidgetClassPtr p_wptr,   //pointer of the widget
//  @param	 ActionPtr                //the value of the tag
//  @param	 u8_pageRefresh           //refresh type
// addtional comments :
//   none
//-----------------------------
#if defined(EMBEDDED) && defined(VERSION_2)
#include "ahmiv4.h"
#endif
funcStatus DrawingBoardClass::widgetCtrl(
	DynamicPageClassPtr pagePtr,
	WidgetClassPtr p_wptr,		
	ActionTriggerClassPtr ActionPtr,
	u8 u8_pageRefresh			
	)
{
	#ifndef CHIP_GC9002_NoHyper
	//param check
	if((NULL == p_wptr) || (NULL == ActionPtr) || NULL == ActionPtr->mTagPtr || NULL == gPagePtr->pBasicTextureList){
		ERROR_PRINT("ERROR: for NULL pointer");
		return (EM_enErrRetModularWidget | EM_ErrRetWidget_NULLPointerErr);
	}

	u32 oldValue, curValue, linecolor;
	s16 old_x, old_y, cur_x, cur_y;
	u8 linewidth, iconid;
	TextureClassPtr texturePtr;
	texturePtr = &pagePtr->pBasicTextureList[p_wptr->StartNumofTex + 2];

	linewidth = p_wptr->LINEWIDTH;
	linecolor = (u32)((p_wptr->DRAWINGColorH  << 16) + p_wptr->DRAWINGColorL );
	iconid = p_wptr->MARKINGICONID;

	if(p_wptr->REFRESH_FLAG & WidgetValueRefreshFlag)
	{
		//for embedded gpu read right ram data
		#if defined(EMBEDDED) && defined(VERSION_2)
		while(AHMI_vGetGpuStatus() != enGpuStsIdle)
		{
			vTaskDelay(1);
		}
		#endif

		texturePtr->FocusedSlice = iconid;

		if((p_wptr->OldValueL != 0x7FFF) && (p_wptr->OldValueH != 0x7FFF) && (p_wptr->CurValueX != 0x7FFF) && (p_wptr->CurValueY != 0x7FFF))
		{
			oldValue = (u32)((p_wptr->OldValueH  << 16) + p_wptr->OldValueL );
			curValue = (u32)((p_wptr->CurValueX  << 16) + p_wptr->CurValueY );
		}
		else
		{
			curValue = (u32)((p_wptr->CurValueX  << 16) + p_wptr->CurValueY );
			p_wptr->OldValueL = (u16)curValue;
			p_wptr->OldValueH = (u16)(curValue >> 16);

			cur_x = ((curValue & 0xFFFF0000) >> 16);
			cur_y = (curValue & 0xFFFF);
			cur_y = p_wptr->WidgetHeight - cur_y;

			texturePtr->OffsetX = ((cur_x - texturePtr->TexWidth/2) << 4);
			texturePtr->OffsetY = ((cur_y - texturePtr->TexHeight/2) << 4);

			//addIconForDrawingBoard(p_wptr->IDnumber, cur_x, cur_y, p_wptr->WidgetWidth, p_wptr->WidgetHeight, 
			//	texturePtr->TexWidth, texturePtr->TexHeight, texturePtr->TexAddr + iconid * texturePtr->SingleSliceSize);
			return AHMI_FUNC_SUCCESS;
		}
			
		old_x = ((oldValue & 0xFFFF0000) >> 16);
		old_y = (oldValue & 0xFFFF);
		cur_x = ((curValue & 0xFFFF0000) >> 16);
		cur_y = (curValue & 0xFFFF);

		if(old_x < 0 || old_x > p_wptr->WidgetWidth || old_y < 0 || old_y > p_wptr->WidgetHeight ||
			cur_x < 0 || cur_x > p_wptr->WidgetWidth || cur_y < 0 || cur_y > p_wptr->WidgetHeight ||
			((old_x == cur_x) && (old_y == cur_y)))
		{
			return AHMI_FUNC_SUCCESS;
		}

		old_y = p_wptr->WidgetHeight - old_y;
		cur_y = p_wptr->WidgetHeight - cur_y;

		texturePtr->OffsetX = ((cur_x - texturePtr->TexWidth/2) << 4);
		texturePtr->OffsetY = ((cur_y - texturePtr->TexHeight/2) << 4);

		Bresenham(p_wptr->IDnumber,old_x,old_y,cur_x,cur_y,p_wptr->WidgetWidth,p_wptr->WidgetHeight,linewidth,Tex_RGBA8888,linecolor);

		if(p_wptr->DRAWICONFLAG)
		{
			p_wptr->DRAWICONFLAG = 0;
			addIconForDrawingBoard(p_wptr->IDnumber, cur_x, cur_y, p_wptr->WidgetWidth, p_wptr->WidgetHeight, 
				texturePtr->TexWidth, texturePtr->TexHeight, texturePtr->TexAddr + iconid * texturePtr->SingleSliceSize);
		}

		p_wptr->OldValueL = (u16)curValue;
		p_wptr->OldValueH = (u16)(curValue >> 16); 
	}
	#endif //endof #ifndef CHIP_GC9002_NoHyper

	return AHMI_FUNC_SUCCESS;
}

#if defined(EMBEDDED) && defined(VERSION_2)
#include "ahmiv4.h"
#endif
//**************************************
//reponse for Tag.setValue
//widgetCtrl
//15-11: reserved
//11:  whether the button is color button
//10-7: only used in complex button, the number of button. 1-15
//6-5: The mode of button:0 is single button,1 is switch button,2 is complex button
//4-0: type of widget, button is BUTTON_TEX
//**************************************
funcStatus DrawingBoardClass::SetValueCtrl(
	DynamicPageClassPtr pagePtr,
    WidgetClassPtr p_wptr,  
    ActionTriggerClassPtr ActionPtr,
    u8 u8_widgetRefresh      
    )
{
	#ifndef CHIP_GC9002_NoHyper
	//param check
	if((NULL == p_wptr) || (NULL == ActionPtr) || NULL == ActionPtr->mTagPtr || NULL == gPagePtr->pBasicTextureList){
		ERROR_PRINT("ERROR: for NULL pointer");
		return (EM_enErrRetModularWidget | EM_ErrRetWidget_NULLPointerErr);
	}

	p_wptr->REFRESH_FLAG |= WidgetValueRefreshFlag;
	if(pagePtr->screenType == RefreshScreenSingle || pagePtr->screenType == RefreshScreenMain)
		p_wptr->REFRESH_FLAG |= WidgetMainSourceBufferRefreshFlag;
	else
		p_wptr->REFRESH_FLAG |= WidgetSubSourceBufferRefreshFlag;
	#endif //endof #ifndef CHIP_GC9002_NoHyper
	
	return AHMI_FUNC_SUCCESS;
}

//**************************************
//reponse for Mouse.Touch
//The widget don't support touch action.
//**************************************
funcStatus DrawingBoardClass::MouseTouchCtrl(
    DynamicPageClassPtr pagePtr,
	WidgetClassPtr p_wptr,  
	ActionTriggerClassPtr ActionPtr,
	PIDPoint* pPressPoint,
	PIDPoint* pReleasePoint,
	PIDPoint* pAbsolutePressPoint,
	PIDPoint* pAbsoluteReleasePoint,
	u8 u8_widgetRefresh       
    )
{
	#ifndef CHIP_GC9002_NoHyper
	//s32 tag_value = 0;
	s32 cur_x;
	s32 cur_y;

	//param check
	if((NULL == p_wptr) || (NULL == ActionPtr) || NULL == ActionPtr->mTagPtr || NULL == gPagePtr->pBasicTextureList){
		ERROR_PRINT("ERROR: for NULL pointer");
		return (EM_enErrRetModularWidget | EM_ErrRetWidget_NULLPointerErr);
	}
	
	if( (s16)(p_wptr->WidgetOffsetX) > MAX_WIDTH_AND_HEIGHT || 
		(s16)(p_wptr->WidgetOffsetY) > MAX_WIDTH_AND_HEIGHT || 
		(s16)(p_wptr->WidgetOffsetX) < -MAX_WIDTH_AND_HEIGHT || 
		(s16)(p_wptr->WidgetOffsetY) < -MAX_WIDTH_AND_HEIGHT ||
		p_wptr->WidgetWidth > MAX_WIDTH_AND_HEIGHT ||
		p_wptr->WidgetHeight > MAX_WIDTH_AND_HEIGHT || 
		p_wptr->WidgetWidth == 0 ||  
		p_wptr->WidgetHeight == 0)
	{
		ERROR_PRINT("ERROR: when drawing touch track widght, the offset\\width\\height exceeds the boundary");
		return (EM_enErrRetModularWidget | EM_ErrRetWidget_WidgetSizeErr);
	}

    if( ActionPtr->mInputType == ACTION_MOUSE_PRESS )
	{
		p_wptr->PressFlag = 1;

		cur_x  = ((s16)(pPressPoint->x));
		cur_y  = ((s16)(pPressPoint->y));

		if (cur_x<0)
		{
			cur_x = 0;
		}else if (cur_x>p_wptr->WidgetWidth)
		{
			cur_x = p_wptr->WidgetWidth;
		}

		if (cur_y<0)
		{
			cur_y = 0;
		}else if (cur_y>p_wptr->WidgetHeight)
		{
			cur_y = p_wptr->WidgetHeight;
		}

		cur_y = p_wptr->WidgetHeight - cur_y;

		p_wptr->CurValueX = cur_x;
		p_wptr->CurValueY = cur_y;

		p_wptr->DRAWICONFLAG = 1;
		SetValueCtrl(pagePtr, p_wptr, ActionPtr, u8_widgetRefresh);

		//if(cur_x >= 0 && cur_y >= 0)
		//{
		//	tag_value = ((cur_y) + ((cur_x) << 16)) ; //caculate value
		//}
		//else if(cur_x < 0 && cur_y >= 0)
		//{
		//	tag_value = ((cur_y) | ((cur_x) << 16)) ; //caculate value
		//}
		//else if(cur_x >= 0 && cur_y < 0)
		//{
		//	tag_value = ((cur_y & 0x0000FFFF) | ((cur_x) << 16)) ; //caculate value
		//}
		//else if(cur_x < 0 && cur_y < 0)
		//{
		//	tag_value = ((cur_y & 0x0000FFFF) | ((cur_x) << 16)) ; //caculate value
		//}

		//TagPtr->getTag(p_wptr->BindTagID).setRawValue(tag_value);

		//p_wptr->REFRESH_FLAG |= WidgetValueRefreshFlag;
		if(pagePtr->screenType == RefreshScreenSingle || pagePtr->screenType == RefreshScreenMain)
			p_wptr->REFRESH_FLAG |= WidgetMainSourceBufferRefreshFlag;
		else
			p_wptr->REFRESH_FLAG |= WidgetSubSourceBufferRefreshFlag;
	}
	else if(ActionPtr->mInputType == ACTION_MOUSE_HOLDING)
	{
		if(p_wptr->PressFlag)
		{

		}
	}
    else if(ActionPtr->mInputType == ACTION_MOUSE_RELEASE)
	{
		p_wptr->PressFlag = 0;
	}
    if(p_wptr->TouchPropagation & TouchPropagationSet)
	{   
        /* Touch propagation. */
        return WIDGET_TOUCH_CANCEL;
	}
	#endif //endof #ifndef CHIP_GC9002_NoHyper
	
    /* Don,t propagation. */
    return AHMI_FUNC_SUCCESS;
}

#endif
