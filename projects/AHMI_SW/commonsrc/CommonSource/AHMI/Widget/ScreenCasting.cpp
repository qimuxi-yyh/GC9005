////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer:     
//
// Create Date:   2025/5/9
// File Name:     ScreenCasting.cpp
// Project Name:  AHMISimulator
// 
// Revision:
// Revision 3.00 - File Created 2025/5/9 by mazy
// Additional Comments:
// Revision:
// Revision
// Additional Comments:
//
//
////////////////////////////////////////////////////////////////////////////////
#include "publicInclude.h"
#include "AHMIBasicDefine.h"
#include "aniamtion.h"
#include "ScreenCasting.h"
#include "drawImmediately_cd.h"
#if defined(EMBEDDED) && defined(VERSION_2)
#include "csi_ahmi.h"
#if defined (CHIP_GC9005)
#include "screencast.h"
#include "h264decode.h"
#endif
#endif
#if defined (PC_SIM)
extern "C"
{

}
#endif

#if defined (CHIP_GC9005) || defined (PC_SIM)

#ifdef AHMI_CORE
extern TagClassPtr          TagPtr;
extern DynamicPageClassPtr  gPagePtr;
extern ConfigInfoClass ConfigData;

extern  k_msgq_handle_t   RefreshQueueWithoutDoubleBuffer;


#define  RAMOFFSET_FOR_GPU          0x60000000

#if defined (PC_SIM)

#endif

ScreenCastingClass::ScreenCastingClass()
{

}

ScreenCastingClass::~ScreenCastingClass()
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
funcStatus ScreenCastingClass::initWidget(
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
	WidgetClassInterface myWidgetClassInterface;
	ActionTriggerClass tagtrigger;
	uint32_t pageId = p_wptr->ATTATCH_PAGE;
    TextureClassPtr screenCastingTexturePtr;
    DynamicPageClassPtr pCurrentPage = pagePtr;

	if((NULL == p_wptr) || (NULL == u32p_sourceShift) || (NULL == pTileBox))
		return (EM_enErrRetModularWidget | EM_ErrRetWidget_NULLPointerErr);

	if((u8_pageRefresh) || (p_wptr->REFRESH_FLAG & WidgetValueRefreshFlag))
    {
        tagtrigger.mTagPtr = NULL;
        tagtrigger.mInputType = ACTION_TAG_SET_VALUE;
#if defined(CHIP_GC9005)
        if(u8_pageRefresh)
        {
#if defined(SC_AND_MP4_USE_H264)
            H264_DecodeDeinit();
#endif

            screenCastingTexturePtr = &pCurrentPage->pBasicTextureList[p_wptr->StartNumofTex];

            if(NULL == gScreenCastWidgetClassPtr)
            {
                screenCastingTexturePtr->TexWidth = 0;
                screenCastingTexturePtr->TexHeight = 0;
                screenCastingTexturePtr->mTexAttr &= 0xFFFFFF0F;
                screenCastingTexturePtr->mTexAttr |= PURECOLOR;
                screenCastingTexturePtr->TexAddr = 0xFF000000;
                gScreenCastWidgetClassPtr = (uint32_t*)p_wptr;
                gScreenCastWidgetPageId = pageId;
            }

#if defined(SC_AND_MP4_USE_H264)
            SC_H264_DecodeDeInit();
#else
            SC_H264_DecodePageRefresh();
#endif
        }
#endif
        if(widgetCtrl(pagePtr, p_wptr, &tagtrigger, 1) != AHMI_FUNC_SUCCESS)
            return (EM_enErrRetModularWidget | EM_ErrRetWidget_WidgetCtrlErr);

        p_wptr->REFRESH_FLAG &= (~WidgetValueRefreshFlag);
    }

    if(myWidgetClassInterface.drawTexture(p_wptr,u32p_sourceShift, pWidgetMatrix,RefreshType,pTileBox,staticTextureEn, pagePtr) != AHMI_FUNC_SUCCESS)
        return (EM_enErrRetModularWidget | EM_ErrRetWidget_CopySourcebufferErr);

	return AHMI_FUNC_SUCCESS;
}

//-----------------------------
// compute the texture using the tag value
//  
//  @param   WidgetClassPtr p_wptr,   //pointer of the widget
//  @param	 u32 tagValue             //the value of the tag
//  @param u8 RefreshType             //the type of animation
// addtional comments :
//   none
//-----------------------------
funcStatus ScreenCastingClass::widgetCtrl(
	DynamicPageClassPtr pagePtr,
	WidgetClassPtr p_wptr,
	ActionTriggerClassPtr ActionPtr,
	u8 u8_pageRefresh
	)
{
	TextureClassPtr screenCastingTexturePtr;
	DynamicPageClassPtr pCurrentPage = pagePtr;
	uint32_t pageId = p_wptr->ATTATCH_PAGE;

	if(NULL == p_wptr)
		return (EM_enErrRetModularWidget | EM_ErrRetWidget_NULLPointerErr);

#if defined(CHIP_GC9005)
    if(u8_pageRefresh)
    {
        screenCastingTexturePtr = &pCurrentPage->pBasicTextureList[p_wptr->StartNumofTex];

        uint32_t textureAddr = SC_Get_AvaliableDecodedPic(pageId);
        if(textureAddr > 0)
        {
            screenCastingTexturePtr->TexWidth = gScreenCastPicWidth;
            screenCastingTexturePtr->TexHeight = gScreenCastPicHeight;
            screenCastingTexturePtr->ScalerX = ((p_wptr->WidgetWidth - 1) * 512 + screenCastingTexturePtr->TexWidth - 1) / (screenCastingTexturePtr->TexWidth - 1);
            screenCastingTexturePtr->ScalerY = ((p_wptr->WidgetHeight - 1) * 512 + screenCastingTexturePtr->TexHeight - 1) / (screenCastingTexturePtr->TexHeight - 1);
            screenCastingTexturePtr->staticTexture = 0;
            screenCastingTexturePtr->mTexAttr &= 0xFFFFFF0F;
            screenCastingTexturePtr->mTexAttr |= SFBC;
            screenCastingTexturePtr->TexAddr = (textureAddr - START_ADDR_OF_RAM) | 0x80000000;
        }
        else
        {
            screenCastingTexturePtr->mTexAttr &= 0xFFFFFF0F;
            screenCastingTexturePtr->mTexAttr |= PURECOLOR;
            screenCastingTexturePtr->TexAddr = 0xFF000000;
        }
    }

#elif defined (PC_SIM)


#else
        ERROR_PRINT("device not support");
        return (EM_enErrRetModularWidget | EM_ErrRetWidget_WidgetCtrlErr);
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
//4-0: type of widget, button is BUTTON_TEX
//**************************************
funcStatus ScreenCastingClass::SetValueCtrl(
	DynamicPageClassPtr pagePtr,
    WidgetClassPtr p_wptr,  
    ActionTriggerClassPtr ActionPtr,
    u8 u8_widgetRefresh      
    )
{
    p_wptr->REFRESH_FLAG |= WidgetValueRefreshFlag;
    
	return AHMI_FUNC_SUCCESS;
}

//**************************************
//reponse for Mouse.Touch
//The widget don't support touch action.
//**************************************
funcStatus ScreenCastingClass::MouseTouchCtrl(
    WidgetClassPtr p_wptr,  
    ActionTriggerClassPtr ActionPtr,
    PIDPoint* pPressPoint,
    PIDPoint* pReleasePoint,
    PIDPoint* pAbsolutePressPoint,
    PIDPoint* pAbsoluteReleasePoint,
    u8 u8_pageRefresh      
    )
{
    
    if(p_wptr->TouchPropagation & TouchPropagationSet)
	{   
        /* Touch propagation. */
        return WIDGET_TOUCH_CANCEL;
	}
    
    /* Don,t propagation. */
    return AHMI_FUNC_SUCCESS;
}
     

//**************************************
//reponse for Keyboard.Touch
//
//@param WidgetClassPtr p_wptr Pointer of widget
//@param ActionPtr             Pointer of trigger
//@param u8_pageRefresh        whether refresh the page. if refresh, the value of the widget also refresh.
//**************************************
funcStatus ScreenCastingClass::KeyboardTouchCtrl(
	DynamicPageClassPtr pagePtr,
    WidgetClassPtr p_wptr,  
    ActionTriggerClassPtr ActionPtr,
    u8 u8_pageRefresh      
    )
{
    p_wptr->REFRESH_FLAG |= WidgetValueRefreshFlag;
    
	return AHMI_FUNC_SUCCESS;
}

#endif

#endif  //defined (CHIP_GC9005) || defined (PC_SIM)
