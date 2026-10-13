#ifndef FONTLIST__H
#define FONTLIST__H

#include "publicDefine.h"

typedef struct FontStructList
{
	u32* VectorFontLibrary;
	u32* VectorFontFace;
	u32 NLetter;  //字库中字符数
	u32 BaseAddr; //字库在TexBuf中的起始地址
	u32 FontSize; //字库总大小
	u8 type;		  //字库类型
	u8 width;	  //单字宽度
	u8 height;	  //单字高度
	u8 nBits;     //alpha深度

}FontStructList;

typedef struct FontReadInfo
{
	u32 ReadPointer;
	FontStructList fontInfo;
}FontReadInfo;


#endif
