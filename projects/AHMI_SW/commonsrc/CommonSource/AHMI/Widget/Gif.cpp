////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer:     
//
// Create Date:   2023/4/19
// File Name:     Gif.cpp
// Project Name:  AHMISimulator
// 
// Revision:
// Additional Comments:
//   
// 
////////////////////////////////////////////////////////////////////////////////
#include "publicInclude.h"
#include "AHMIBasicDefine.h"
#include "aniamtion.h"
#include "Gif.h"
#include "drawImmediately_cd.h"

#ifndef CHIP_GC9002_NoHyper
#if defined(CHIP_GC9002)
#include "../gziplib/gzipBlock.h"
#include "../gziplib/zlib.h"
#include "csi_spiflash.h"
#include "gc90x_heap.h"
#include "csi_ahmi.h"
u16 workingGifId;
u16 workingGzipType;
extern uint8_t *checkListBuffer;
extern Gifbuffer GzipbufferPtr;

extern uint8_t* readBuffer;
extern bool updateflag ;
extern uint16_t gzipcurpageid;
//extern uint8_t *gzipDrawBufferPtr;
volatile uint8_t *gzipDrawBufferPtr;
#endif
#endif

#ifdef AHMI_CORE

extern TagClassPtr			TagPtr;
extern DynamicPageClassPtr  gPagePtr;
//extern ProjectScreenOptions gScreenOptions;
extern u16  WorkingPageID;

extern QueueHandle_t		ActionInstructionQueue;

#ifdef PC_SIM
#define GIFTexStartOffset	0x19000000//400*1024*1024;
#define SingleGIFTexFileSize		0x200000//2*1024*1024;
#endif

//-----------------------------
// name: DynamicTexClass
// initialize
//  
//
// addtional comments :
//   none
//-----------------------------
GifClass::GifClass()
{

}

//-----------------------------
// name: ~DynamicTexClass
// deconstruct
//  
//
// addtional comments :
//   none
//-----------------------------
GifClass::~GifClass()
{

}

funcStatus GifClass::initWidget(
	DynamicPageClassPtr pagePtr,
	WidgetClassPtr p_wptr,   
	u32 *u32p_sourceShift,  
	DynamicPageClassPtr pageptr,
	NewMatrixPtr pWidgetMatrix,
	u8 u8_pageRefresh,       
	u8 RefreshType ,         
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

	if((NULL == p_wptr) || (NULL == u32p_sourceShift) || (NULL == pTileBox))
		return (EM_enErrRetModularWidget | EM_ErrRetWidget_NULLPointerErr);

	if((u8_pageRefresh) || (p_wptr->REFRESH_FLAG & WidgetValueRefreshFlag))
	{
		
		//set the widget value
		if(widgetCtrl(pageptr,p_wptr,u8_pageRefresh) != AHMI_FUNC_SUCCESS)
			return (EM_enErrRetModularWidget | EM_ErrRetWidget_WidgetCtrlErr);
        
        p_wptr->REFRESH_FLAG &= (~WidgetValueRefreshFlag);
	}

	#if (defined PC_SIM) || (defined CHIP_GC9002_NoHyper)
	if(myWidgetClassInterface.drawTexture(p_wptr,u32p_sourceShift, pWidgetMatrix,RefreshType,pTileBox,staticTextureEn, pagePtr) != AHMI_FUNC_SUCCESS)
		return (EM_enErrRetModularWidget | EM_ErrRetWidget_DrawTextureErr);
			
	return AHMI_FUNC_SUCCESS;
	#endif
	
	#if (defined VERSION_2) && (defined EMBEDDED)
	Op_sourceShift = *u32p_sourceShift;
	if((u8_pageRefresh) || (p_wptr->REFRESH_FLAG & WidgetSourceBufferRefreshFlag) || (RefreshType == ANIMATION_MATRIXREFRESH_PAGE))
	{
		status = myWidgetClassInterface.drawTexture(p_wptr,u32p_sourceShift, pWidgetMatrix,RefreshType,pTileBox,staticTextureEn, pagePtr);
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
	
	return AHMI_FUNC_SUCCESS;
}


#ifdef CDC_UPG_GZIP
extern "C"
{

	extern bool upggZipFlag;
	extern int32_t UPG_PAS__i32upgradeGifid();
	
}
#endif

funcStatus GifClass::widgetCtrl(
	DynamicPageClassPtr pageptr,
	WidgetClassPtr p_wptr,			
	u8 u8_pageRefresh				
	)
{
	u16 value;
	u16 sliceNum;
	
	TextureClassPtr texturePtr;
	DynamicPageClassPtr pCurrentPage;

	if((NULL == p_wptr)|| NULL == gPagePtr->pBasicTextureList){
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
		ERROR_PRINT("ERROR: when drawing gif widget, the offset\\width\\height exceeds the boundary");
		return (EM_enErrRetModularWidget | EM_ErrRetWidget_WidgetSizeErr);
	}

	#if defined(USE_GZIP_LIB) || defined(USE_INTER_GZIP_LIB)    
	workingGifId = p_wptr->GifID&(~0x8000);
	workingGzipType = (p_wptr->GifID>>15);
	#endif

    pCurrentPage = pageptr;
    texturePtr = &pCurrentPage->pBasicTextureList[p_wptr->StartNumofTex];
	
	#if defined(USE_GZIP_LIB) || defined(USE_INTER_GZIP_LIB)   
	if((p_wptr->GifID != 0xFFFF))
	{
		GzipBlockInfoSt* block = getGzipBlockInfo(workingGifId,workingGzipType);
		p_wptr->GifInterval = 0;
		
		if(workingGzipType == GZIPTYPE_Intern&&block->initflag ==false&&block->dataOriginAddr == 0)
		{
			block->dataOriginAddr = ((texturePtr->TexAddr)+TEXTUREFLASH_START_ADDR);
		}
		#ifdef CDC_UPG_GZIP
		if(u8_pageRefresh||upggZipFlag)
		#else
		if(u8_pageRefresh)
		#endif
		{
			
			texturePtr->TexWidth = p_wptr->WidgetWidth;
			texturePtr->TexHeight = p_wptr->WidgetHeight;
		
			block->checkFlag = false;
			gzipDrawBufferPtr  = (uint8_t*)0xffffffff;
			gzipcurpageid = 0;
			texturePtr->mTexAttr |= FORCE_UNDISPLAY;
		}
		else
		{
			
			if(gzipcurpageid > 0&&block->state == GZIPBLOCK_USED)
			{
				texturePtr->FocusedSlice = 0;
				p_wptr->GifNowIdx = 0;
				p_wptr->GifSliceNum = block->bheader.picnum;
				texturePtr->TexWidth = block->bheader.gifWidth;
				texturePtr->TexHeight = block->bheader.gifHeight;
				texturePtr->SingleSliceSize = block->bheader.singlesliceSize;
				gzipDrawBufferPtr = readBuffer;
				texturePtr->mTexAttr &= (~FORCE_UNDISPLAY);
				texturePtr->TexAddr = (uint32_t)gzipDrawBufferPtr;
			}
			else {
				texturePtr->TexWidth = p_wptr->WidgetWidth;
				texturePtr->TexHeight = p_wptr->WidgetHeight;
	//			texturePtr->mTexAttr &= 0xFFFFFF0F;
	//			texturePtr->mTexAttr |= PURECOLOR;
				texturePtr->TexAddr = 0xffffffff;
				gzipDrawBufferPtr  = (uint8_t*)0xffffffff;
				texturePtr->mTexAttr |= FORCE_UNDISPLAY;
			}
			

		}
		texturePtr->ScalerX = 0x200 * p_wptr->WidgetWidth / texturePtr->TexWidth;
		texturePtr->ScalerY = 0x200 * p_wptr->WidgetHeight / texturePtr->TexHeight;
		return AHMI_FUNC_SUCCESS;
	}
	#endif
//
	if(u8_pageRefresh && (p_wptr->GifID != 0xFFFF))
	{
		#ifdef PC_SIM
		extern u8 TextureBuffer[TEXBUFSIZE];
		FILE *fp_tmp;
		errno_t err;
		int TexTotalSize = 0;
		int GIFTexOffset = 0;
		int GIFTexStartAddr = 0;

		//add gif STC or RGBA to texturebuffer according to p_wptr->GifID
		char GIFFileName[240];

		if(p_wptr->GifID & 0x8000)
		{
			#ifdef NDEBUG
			strcpy(GIFFileName, "GIF_");
			#else
			strcpy(GIFFileName, "..\\..\\..\\testData_0304\\GIF_");
			#endif
			GIFTexOffset = 0;
		}
		else
		{
			#ifdef NDEBUG
			strcpy(GIFFileName, "InternalGIF_");
			#else
			strcpy(GIFFileName, "..\\..\\..\\testData_0304\\InternalGIF_");
			#endif
			GIFTexOffset = 50*1024*1024;
		}
		char id[8];
		char suffix[8] = ".acf";
		sprintf(id, "%d", (p_wptr->GifID & 0x7FFF));
		strcat(GIFFileName, id);
		strcat(GIFFileName, suffix);
		err = fopen_s(&fp_tmp, GIFFileName, "rb");
		if(err != 0)
		{
			char text[100];
			sprintf(text, "Cannot Open %s File.\r\n", GIFFileName);
			ERROR_PRINT(text);
			texturePtr->mTexAttr |= FORCE_UNDISPLAY;
			return AHMI_FUNC_SUCCESS;
		}
		fseek(fp_tmp,0,SEEK_END);
		TexTotalSize = ftell(fp_tmp);
		
		GIFTexStartAddr = GIFTexStartOffset + GIFTexOffset + SingleGIFTexFileSize * (p_wptr->GifID & 0x7FFF);

		fseek(fp_tmp,0,SEEK_SET);
		fread_s((char *)&TextureBuffer[GIFTexStartAddr], TexTotalSize, sizeof(unsigned char), TexTotalSize, fp_tmp);
		fclose(fp_tmp);

		//verify GIF.acf head
		if(TextureBuffer[GIFTexStartAddr + 0] != 'G' ||
		   TextureBuffer[GIFTexStartAddr + 1] != 'I' ||
		   TextureBuffer[GIFTexStartAddr + 2] != 'F' ||
		   TextureBuffer[GIFTexStartAddr + 3] != '8' ||
		   texturePtr->TexWidth == 0 || texturePtr->TexHeight == 0)
		{
			texturePtr->mTexAttr |= FORCE_UNDISPLAY;
			return AHMI_FUNC_SUCCESS;
		}

		//get GIF parameters
		texturePtr->TexWidth = *(uint16_t *)&TextureBuffer[GIFTexStartAddr + 4];
		texturePtr->TexHeight = *(uint16_t *)&TextureBuffer[GIFTexStartAddr + 6];
		texturePtr->mTexAttr &= 0xFFFFF70F;//clear textype and FORCE_UNDISPLAY
		texturePtr->mTexAttr |= *(uint32_t *)&TextureBuffer[GIFTexStartAddr + 8];
		texturePtr->TexAddr = GIFTexStartAddr + *(uint32_t *)&TextureBuffer[GIFTexStartAddr + 12];
		texturePtr->SingleSliceSize = *(uint32_t *)&TextureBuffer[GIFTexStartAddr + 16];

		p_wptr->GifNowIdx = 0;
		p_wptr->GifSliceNum = *(uint16_t *)&TextureBuffer[GIFTexStartAddr + 20];
		p_wptr->GifInterval = *(uint16_t *)&TextureBuffer[GIFTexStartAddr + 24];
		#endif

		//calculate scale
		texturePtr->ScalerX = 0x200 * p_wptr->WidgetWidth / texturePtr->TexWidth;
		texturePtr->ScalerY = 0x200 * p_wptr->WidgetHeight / texturePtr->TexHeight;
	}

	if(u8_pageRefresh)
	{
		p_wptr->GifNowIdx = 0;
	}

    value = p_wptr->GifNowIdx;

    sliceNum = p_wptr->GifSliceNum;

    if (value < sliceNum)
    {
        texturePtr->FocusedSlice = value;
    }
    else
    {
        ERROR_PRINT("ERROR: when drawing gif widget, the idx exceeds the boundary");
        return (EM_enErrRetModularWidget | EM_ErrRetWidget_WidgetCtrlErr);
    }

    
    return AHMI_FUNC_SUCCESS;
}

//**************************************
//reponse for Tag.setValue
//widgetCtrl
//15-11: reserved
//11:  whether the button is color button
//10-7: only used in complex button, the number of button. 1-15
//6-5: The mode of button:0 is single button,1 is switch button,2 is complex button
//4-0: type of widget
//**************************************
funcStatus GifClass::SetValueCtrl(
	DynamicPageClassPtr pageptr,
	WidgetClassPtr p_wptr,  
	u8 u8_widgetRefresh      
	)
{
	DynamicPageClassPtr pCurrentPage;
    u16 value;
	u16 nowTime;
	u16 interval;
	u16 sliceNum;

	if((NULL == p_wptr) || NULL == gPagePtr->pBasicTextureList){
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
		ERROR_PRINT("ERROR: when drawing gif widget, the offset\\width\\height exceeds the boundary");
		return (EM_enErrRetModularWidget | EM_ErrRetWidget_WidgetSizeErr);
	}

	#if defined(USE_GZIP_LIB) || defined(USE_INTER_GZIP_LIB)
	workingGifId = p_wptr->GifID&(~0x8000);
	#endif

	value = p_wptr->GifNowIdx;
	nowTime = p_wptr->GifNowTime;
	interval = p_wptr->GifInterval;
	sliceNum = p_wptr->GifSliceNum;
//	if(sliceNum == 0)
//		return AHMI_FUNC_SUCCESS;

	pCurrentPage = pageptr;

	if(sliceNum != 0)
		p_wptr->GifNowIdx = (value+1)%sliceNum;
	
	#if defined(USE_GZIP_LIB) || defined(USE_INTER_GZIP_LIB)
	if(p_wptr->GifID != 0xFFFF)
	{
		p_wptr->GifInterval = 0;
	}
	#endif

	if(u8_widgetRefresh == 1)
	{
		//refresh this widget
		p_wptr->REFRESH_FLAG |= WidgetValueRefreshFlag;
		if(pageptr->screenType == RefreshScreenSingle || pageptr->screenType == RefreshScreenMain)
			p_wptr->REFRESH_FLAG |= WidgetMainSourceBufferRefreshFlag;
		else
			p_wptr->REFRESH_FLAG |= WidgetSubSourceBufferRefreshFlag;
		
		
	}
    
	
    
	return AHMI_FUNC_SUCCESS;
}


#endif
