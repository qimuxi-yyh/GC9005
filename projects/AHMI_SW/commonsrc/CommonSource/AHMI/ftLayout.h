#ifndef FTLAYOUT__H
#define FTLAYOUT__H

#include "publicDefine.h"
#include "FontList.h"
#include "WriteTexture.h"
#include "encoding.h"


#include <freetype/freetype.h>
#include <freetype/fttypes.h>
#include <ft2build.h>

#ifdef __cplusplus
extern "C"{
#endif

#define     FT_LINEMODE_CLOCK               0
#define     FT_LINEMODE_NUMBER              1
#define     FT_LINEMODE_SINGELINETEXTINPUT  2
#define     FT_LINEMODE_MULTILINETEXTINPUT  3

#define     FT_ENCODING_ASCII 0
#define     FT_ENCODING_UTF8 1
#define     FT_ENCODING_GB2312  2
#define     FT_ENCODING_UNICODE 3

funcStatus textNumberToString(uint32_t value, char *pStr, uint8_t StrLength, uint8_t numofDisStr, uint8_t signflag, uint8_t decimaldigits, uint8_t numRadix, uint8_t markingMode, uint8_t transformMode);
funcStatus textGetTotalWidth(char* text,u32 textType,FT_Library* fontLibrary, FT_Face* fontFace,u16 fontID,u16 fontWidth, u16 fontHeight, u16* totalLength);
funcStatus textCalLineWidthsAndHeights(char* text,u32 textType,FT_Library* fontLibrary, FT_Face* fontFace,u16 fontID,u16 fontWidth, u16 fontHeight, u16 texWidth, u16 texHeight, u16 linemode, u16* totalLength, u8 changeLineMode = 0, int *line_widths = NULL, int *line_count = NULL, int *line_heights = NULL);
funcStatus textLayoutLines(char* text,u32 textType,u32 textureAddr, FT_Library* fontLibrary, FT_Face* fontFace,u16 fontID,u16 fontWidth, u16 fontHeight, u16 texWidth, u16 texHeight, u16 linemode, u8 horizontalAlign = 1/*CENTERALIGN*/, u8 verticalAlign = 1/*MIDDLEALIGN*/, u8 direction = 0, u8 changeLineMode = 0, u8 lineSpacing = 0);
#ifdef __cplusplus
}
#endif
#endif
