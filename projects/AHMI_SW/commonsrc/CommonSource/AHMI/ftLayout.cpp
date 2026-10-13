#include "ftLayout.h"
#include "publicInclude.h"
#if defined(CHIP_GC9002) || defined(CHIP_GC9005)
#include "gc90x_heap.h"
#endif
#ifdef CHIP_GC9005
#include "wdg.h"
#endif
#ifdef PC_SIM
extern u8 TextureBuffer[TEXBUFSIZE];
#endif

#ifdef __cplusplus
extern "C"{
#endif

funcStatus textNumberToString(uint32_t value, char *pStr, uint8_t StrLength, uint8_t numofDisStr, uint8_t signflag, uint8_t decimaldigits, uint8_t numRadix, uint8_t markingMode, uint8_t transformMode)
{
	int tmp = value;
	int tmpLen = (numofDisStr - 1);
	int negativeflag = 0;
	memset(pStr, 0, StrLength);
	if(numRadix == 0)//decimalism
	{
		while(tmpLen)
		{
			tmpLen--;

			if(signflag)
			{
				if(tmp < 0)
				{
					negativeflag = 1;
					tmp = -tmp;
				}
			}

			if(tmpLen < 0)
				break;

			if(tmpLen == 0 && negativeflag)
				pStr[tmpLen] = '-';
			else
			{
				if((tmpLen == (numofDisStr - (2 - 0) - decimaldigits)) && (decimaldigits > 0))
					pStr[tmpLen] = '.';
				else
				{
					pStr[tmpLen] = tmp%10 + 0x30;
					tmp /= 10;
				}
			}
		}
	}
	else if(numRadix == 1)//hexadecimal
	{
		uint8_t value = 0;

		while(tmpLen)
		{
			tmpLen--;

			if(tmpLen < 0)
				break;

			value = (tmp%16);
			if(value >= 0 && value <= 9)
			{
				pStr[tmpLen] = value + 0x30;
				if(markingMode && tmpLen == 1)
					pStr[tmpLen] = 'x';
			}
			else
			{
				if(!transformMode)
					pStr[tmpLen] = value + 0x57;//'a'- 'f'
				else
					pStr[tmpLen] = value + 0x37;//'A'- 'F'
			}
			tmp /= 16;
		}
	}
	return AHMI_FUNC_SUCCESS;
}

funcStatus textGetTotalWidth(char* text,u32 textType,FT_Library* fontLibrary, FT_Face* fontFace,u16 fontID,u16 fontWidth, u16 fontHeight, u16* totalLength)
{
	FT_UInt charIndex, charCounter = 0;
	u16 totalwidth = 0;
	u8 *curString;

	if((text == NULL) || (fontLibrary == NULL) || (fontFace == NULL))
	{
		return AHMI_FUNC_FAILURE; 
	}

	if(*fontLibrary == NULL)
	{
		if(FT_Init_FreeType(fontLibrary) != 0)
		{
			*fontLibrary = 0;
			fprintf( stderr, "Could not init free type.\n" );
			return AHMI_FUNC_FAILURE;
		}
	}
	
	if(*fontFace == NULL)
	{
		char filepath[4];
		filepath[0] = fontID & 0xFF;
		filepath[1] = (fontID >> 8) & 0xFF;
		filepath[2] = 0;
		filepath[3] = 0;
		
		if ( FT_New_Face(*fontLibrary, filepath, 0, fontFace) != 0 )
		{
			*fontFace = 0;
			fprintf( stderr, "Could not open file: %s\n", filepath );
			return AHMI_FUNC_FAILURE;
		}
	}


	if (FT_Set_Pixel_Sizes(*fontFace, fontWidth, fontHeight)) 
	{
		return AHMI_FUNC_FAILURE;
	}
			
	curString = (u8*)text;

	if(textType == FT_ENCODING_ASCII)
	{
		charIndex = *curString;
	}
	else if(textType == FT_ENCODING_UNICODE)
	{
		charIndex = *(uint32_t *)curString;
	}

	while(charIndex != 0)
	{
#if defined(CHIP_GC9005)
	    Feed_WDG1AndKeepAlive();
#endif
		if(textType == FT_ENCODING_ASCII)
		{
			charIndex = *curString;
			curString++;
		}
		else if(textType == FT_ENCODING_UNICODE)
		{
			charIndex = *(uint32_t *)curString;
			curString += 4;
		}
		else
		{
			charIndex =  *curString;
			curString++;
		}
		
		charCounter++;

		if(charIndex == 0 || charCounter > 480)
			break;

		FT_UInt glyph_index = FT_Get_Char_Index(*fontFace, charIndex);
		FT_Load_Glyph(*fontFace, glyph_index, FT_LOAD_NO_HINTING);
		FT_Render_Glyph((*fontFace)->glyph, FT_RENDER_MODE_NORMAL);

		FT_Glyph_Metrics metrics = (*fontFace)->glyph->metrics;

		totalwidth += (metrics.horiAdvance / 64);
	}

	*totalLength = totalwidth;

	return AHMI_FUNC_SUCCESS;
}

funcStatus textCalLineWidthsAndHeights(char* text,u32 textType,FT_Library* fontLibrary, FT_Face* fontFace,u16 fontID,u16 fontWidth, u16 fontHeight, u16 texWidth, u16 texHeight, u16 linemode, u16* totalLength, u8 changeLineMode, int *line_widths, int *line_count, int *line_heights)
{
	FT_UInt charIndex, charCounter = 0;
	u8 * curString;
	u16 totalheight = 0;
	int current_whole_word_width = 0;
	int current_line_width = 0;
	int max_line_height = 0;
	int current_line = 0;
	int space_width = 0;

	if((text == NULL) || (fontLibrary == NULL) || (fontFace == NULL))
	{
		return AHMI_FUNC_FAILURE; 
	}

	if(*fontLibrary == NULL)
	{
		if(FT_Init_FreeType(fontLibrary) != 0)
		{
			*fontLibrary = 0;
			fprintf( stderr, "Could not init free type.\n" );
			return AHMI_FUNC_FAILURE;
		}
	}
	
	if(*fontFace == NULL)
	{
		char filepath[4];
		filepath[0] = fontID & 0xFF;
		filepath[1] = (fontID >> 8) & 0xFF;
		filepath[2] = 0;
		filepath[3] = 0;
		
		if ( FT_New_Face(*fontLibrary, filepath, 0, fontFace) != 0 )
		{
			*fontFace = 0;
			fprintf( stderr, "Could not open file: %s\n", filepath );
			return AHMI_FUNC_FAILURE;
		}
	}


	if (FT_Set_Pixel_Sizes(*fontFace, fontWidth, fontHeight)) 
	{
		return AHMI_FUNC_FAILURE;
	}
		
	curString = (u8*)text;

	if(textType == FT_ENCODING_ASCII)
	{
		charIndex = *curString;
	}
	else if(textType == FT_ENCODING_UNICODE)
	{
		charIndex = *(uint32_t *)curString;
	}

	while(charIndex != 0)
	{
#if defined(CHIP_GC9005)
	    Feed_WDG1AndKeepAlive();
#endif

		if(textType == FT_ENCODING_ASCII)
		{
			charIndex = *curString;
			curString++;
		}
		else if(textType == FT_ENCODING_UNICODE)
		{
			charIndex = *(uint32_t *)curString;
			curString += 4;
		}
		else
		{
			charIndex =  *curString;
			curString++;
		}
		
		charCounter++;

		if(charIndex == 0 || charCounter > 480)
			break;

		if (charIndex == '\n') 
		{
			if(linemode > 1)
			{
				if(line_widths != NULL)
					line_widths[current_line] = current_line_width;
				if(line_heights != NULL)
					line_heights[current_line] = max_line_height;
				current_line++;
				totalheight += max_line_height;
				current_line_width = 0;
				max_line_height = 0;
				continue;
			}
			else
			{
				current_line_width += fontWidth / 4;
			}
        }
		else if(charIndex < ' ')
		{
			current_line_width += fontWidth / 4;
		}

		FT_UInt glyph_index = FT_Get_Char_Index(*fontFace, charIndex);
		FT_Load_Glyph(*fontFace, glyph_index, FT_LOAD_NO_HINTING);
		FT_Render_Glyph((*fontFace)->glyph, FT_RENDER_MODE_NORMAL);

		FT_Glyph_Metrics metrics = (*fontFace)->glyph->metrics;

        int glyph_width = metrics.horiAdvance >> 6;
		int glyph_height = metrics.height >> 6;
		if(glyph_height < fontHeight)
			glyph_height = fontHeight;

		if(charIndex == ' ')
		{
			current_whole_word_width = current_line_width;
			space_width = glyph_width;
		}

        if ((current_line_width + glyph_width > texWidth) && (linemode > 1)) {
			if(line_widths != NULL)
			{
				if(changeLineMode == 0 || current_whole_word_width == 0)
					line_widths[current_line] = current_line_width;
				else
					line_widths[current_line] = current_whole_word_width;
			}
			if(line_heights != NULL)
				line_heights[current_line] = max_line_height;
			current_line++;
            totalheight += max_line_height;
			if(changeLineMode == 0 || current_whole_word_width == 0)
				current_line_width = glyph_width;
			else
			{
				current_line_width = current_line_width + glyph_width - current_whole_word_width - space_width;
				current_whole_word_width = 0;
			}
            max_line_height = glyph_height;
        } else {
            current_line_width += glyph_width;
            if (glyph_height > max_line_height) {
                max_line_height = glyph_height;
            }
        }
	}

	totalheight += max_line_height;

	if(totalLength != NULL)
	{
		*totalLength = totalheight;
	}

	if(line_widths != NULL && line_count != NULL && line_heights != NULL)
	{
		line_widths[current_line] = current_line_width;
		line_heights[current_line] = max_line_height;
		*line_count = current_line + 1;
	}

	return AHMI_FUNC_SUCCESS;
}

/* ============================================================
 * Arabic text shaping (internal helpers)
 *
 * Converts Arabic base characters (U+0600..U+06FF) to their
 * contextual presentation forms (U+FE70..U+FEFF) and reverses
 * the sequence to visual (left-to-right) rendering order.
 *
 * Only activated for UNICODE text with direction != 0.
 * Non-Arabic characters pass through unchanged.
 * ============================================================ */

#define ARABIC_JOIN_NONE 0  /* does not join */
#define ARABIC_JOIN_R    1  /* right-joining only (alef family, dal, ra, waw ...) */
#define ARABIC_JOIN_D    2  /* dual-joining (most letters) */
#define ARABIC_JOIN_T    3  /* transparent ???diacritics, does not break joining */

typedef struct { u32 base; u8 joinType; u32 forms[4]; } ArabicShapeEntry;
/* forms index: 0=isolated, 1=final, 2=initial, 3=medial */
static const ArabicShapeEntry s_arabicTable[] = {
    {0x0621, ARABIC_JOIN_R, {0xFE80, 0,      0,      0     }},  /* ?? */
    {0x0622, ARABIC_JOIN_R, {0xFE81, 0xFE82, 0,      0     }},  /* ?¡é */
    {0x0623, ARABIC_JOIN_R, {0xFE83, 0xFE84, 0,      0     }},  /* ?¡ê */
    {0x0624, ARABIC_JOIN_R, {0xFE85, 0xFE86, 0,      0     }},  /* ?¡è */
    {0x0625, ARABIC_JOIN_R, {0xFE87, 0xFE88, 0,      0     }},  /* ?£¤ */
    {0x0626, ARABIC_JOIN_D, {0xFE89, 0xFE8A, 0xFE8B, 0xFE8C}},  /* ?| */
    {0x0627, ARABIC_JOIN_R, {0xFE8D, 0xFE8E, 0,      0     }},  /* ?¡ì */
    {0x0628, ARABIC_JOIN_D, {0xFE8F, 0xFE90, 0xFE91, 0xFE92}},  /* ?¡§ */
    {0x0629, ARABIC_JOIN_R, {0xFE93, 0xFE94, 0,      0     }},  /* ?? */
    {0x062A, ARABIC_JOIN_D, {0xFE95, 0xFE96, 0xFE97, 0xFE98}},  /* ?a */
    {0x062B, ARABIC_JOIN_D, {0xFE99, 0xFE9A, 0xFE9B, 0xFE9C}},  /* ?? */
    {0x062C, ARABIC_JOIN_D, {0xFE9D, 0xFE9E, 0xFE9F, 0xFEA0}},  /* ?? */
    {0x062D, ARABIC_JOIN_D, {0xFEA1, 0xFEA2, 0xFEA3, 0xFEA4}},  /* ?- */
    {0x062E, ARABIC_JOIN_D, {0xFEA5, 0xFEA6, 0xFEA7, 0xFEA8}},  /* ?? */
    {0x062F, ARABIC_JOIN_R, {0xFEA9, 0xFEAA, 0,      0     }},  /* ?¡¥ */
    {0x0630, ARABIC_JOIN_R, {0xFEAB, 0xFEAC, 0,      0     }},  /* ?¡ã */
    {0x0631, ARABIC_JOIN_R, {0xFEAD, 0xFEAE, 0,      0     }},  /* ?¡À */
    {0x0632, ARABIC_JOIN_R, {0xFEAF, 0xFEB0, 0,      0     }},  /* ?2 */
    {0x0633, ARABIC_JOIN_D, {0xFEB1, 0xFEB2, 0xFEB3, 0xFEB4}},  /* ?3 */
    {0x0634, ARABIC_JOIN_D, {0xFEB5, 0xFEB6, 0xFEB7, 0xFEB8}},  /* ?¡ä */
    {0x0635, ARABIC_JOIN_D, {0xFEB9, 0xFEBA, 0xFEBB, 0xFEBC}},  /* ?¦Ì */
    {0x0636, ARABIC_JOIN_D, {0xFEBD, 0xFEBE, 0xFEBF, 0xFEC0}},  /* ?? */
    {0x0637, ARABIC_JOIN_D, {0xFEC1, 0xFEC2, 0xFEC3, 0xFEC4}},  /* ?¡¤ */
    {0x0638, ARABIC_JOIN_D, {0xFEC5, 0xFEC6, 0xFEC7, 0xFEC8}},  /* ?? */
    {0x0639, ARABIC_JOIN_D, {0xFEC9, 0xFECA, 0xFECB, 0xFECC}},  /* ?1 */
    {0x063A, ARABIC_JOIN_D, {0xFECD, 0xFECE, 0xFECF, 0xFED0}},  /* ?o */
    {0x0641, ARABIC_JOIN_D, {0xFED1, 0xFED2, 0xFED3, 0xFED4}},  /* ¨´? */
    {0x0642, ARABIC_JOIN_D, {0xFED5, 0xFED6, 0xFED7, 0xFED8}},  /* ¨´? */
    {0x0643, ARABIC_JOIN_D, {0xFED9, 0xFEDA, 0xFEDB, 0xFEDC}},  /* ¨´? */
    {0x0644, ARABIC_JOIN_D, {0xFEDD, 0xFEDE, 0xFEDF, 0xFEE0}},  /* ¨´? */
    {0x0645, ARABIC_JOIN_D, {0xFEE1, 0xFEE2, 0xFEE3, 0xFEE4}},  /* ¨´¡­ */
    {0x0646, ARABIC_JOIN_D, {0xFEE5, 0xFEE6, 0xFEE7, 0xFEE8}},  /* ¨´? */
    {0x0647, ARABIC_JOIN_D, {0xFEE9, 0xFEEA, 0xFEEB, 0xFEEC}},  /* ¨´? */
    {0x0648, ARABIC_JOIN_R, {0xFEED, 0xFEEE, 0,      0     }},  /* ¨´? */
    {0x0649, ARABIC_JOIN_R, {0xFEEF, 0xFEF0, 0,      0     }},  /* ¨´¡ë */
    {0x064A, ARABIC_JOIN_D, {0xFEF1, 0xFEF2, 0xFEF3, 0xFEF4}},  /* ¨´? */
    {0x0671, ARABIC_JOIN_R, {0xFB50, 0xFB51, 0,      0     }},  /* ¨´¡À alef wasla */
};
#define ARABIC_TABLE_LEN ((int)(sizeof(s_arabicTable)/sizeof(s_arabicTable[0])))

/* Mandatory lam (U+0644) + alef-variant ligatures */
typedef struct { u32 alef; u32 iso; u32 fin; } LamAlefEntry;
static const LamAlefEntry s_lamAlefTable[] = {
    {0x0622, 0xFEF5, 0xFEF6},  /* lam + alef madda above */
    {0x0623, 0xFEF7, 0xFEF8},  /* lam + alef hamza above */
    {0x0625, 0xFEF9, 0xFEFA},  /* lam + alef hamza below */
    {0x0627, 0xFEFB, 0xFEFC},  /* lam + alef */
};
#define LAM_ALEF_LEN ((int)(sizeof(s_lamAlefTable)/sizeof(s_lamAlefTable[0])))

static u8 arabicJoinType(u32 cp)
{
    /* Tashkeel / harakat: transparent combining marks */
    if ((cp >= 0x064B && cp <= 0x065F) || cp == 0x0670) return ARABIC_JOIN_T;
    for (int i = 0; i < ARABIC_TABLE_LEN; i++)
        if (s_arabicTable[i].base == cp) return s_arabicTable[i].joinType;
    return ARABIC_JOIN_NONE;
}

/* Scan backward for nearest non-transparent character, starting at 'from'. */
static int arabicPrevNonT(u32* arr, int from)
{
    for (int i = from; i >= 0; i--)
        if (arabicJoinType(arr[i]) != ARABIC_JOIN_T) return i;
    return -1;
}

/* Scan forward for nearest non-transparent character, starting at 'from'. */
static int arabicNextNonT(u32* arr, int len, int from)
{
    for (int i = from; i < len && arr[i] != 0; i++)
        if (arabicJoinType(arr[i]) != ARABIC_JOIN_T) return i;
    return -1;
}

static u8 arabicHasArabic(u32* arr, int len)
{
    for (int i = 0; i < len && arr[i] != 0; i++)
        if (arr[i] >= 0x0600 && arr[i] <= 0x06FF) return 1;
    return 0;
}

static u8 hebrewHasHebrew(u32* arr, int len)
{
    for (int i = 0; i < len && arr[i] != 0; i++)
        if (arr[i] >= 0x0500 && arr[i] <= 0x05FF) return 1;
    return 0;
}

/*
 * arabicShapeReverse()
 *
 * Input : Unicode codepoints in logical order (standard Arabic storage),
 *         0-terminated, up to inputLen elements.
 * Output: Contextual presentation-form codepoints in visual (LTR) order,
 *         ready for left-to-right rendering on screen.
 * Returns the number of output codepoints written.
 *
 * Joining rules (per Unicode Arabic joining algorithm):
 *   A character C has a RIGHT connection when:
 *     - C is D or R type, AND
 *     - the nearest non-T character to its logical-left (index i-1) is D type.
 *   A character C has a LEFT connection when:
 *     - C is D type, AND
 *     - the nearest non-T character to its logical-right (index i+1) is D or R type.
 *   Form selection: medial(3) > final(1) > initial(2) > isolated(0).
 */
static int arabicShapeReverse(u32* input, int inputLen, u32* output)
{
    u32 shaped[128];
    int shapedLen = 0;
    int i = 0;

    while (i < inputLen && input[i] != 0 && shapedLen < 127)
    {
        u32 cp = input[i];

        /* Non-Arabic: pass through unchanged */
        if (cp < 0x0600 || cp > 0x06FF)
        {
            shaped[shapedLen++] = cp;
            i++;
            continue;
        }

        u8 myType = arabicJoinType(cp);

        /* Transparent or non-joining: pass through */
        if (myType == ARABIC_JOIN_T || myType == ARABIC_JOIN_NONE)
        {
            shaped[shapedLen++] = cp;
            i++;
            continue;
        }

        /* Check for mandatory lam-alef ligature (lam = U+0644, dual-joining) */
        u8 lamAlefDone = 0;
        if (cp == 0x0644)
        {
            int nxt = arabicNextNonT(input, inputLen, i + 1);
            if (nxt >= 0)
            {
                for (int k = 0; k < LAM_ALEF_LEN; k++)
                {
                    if (s_lamAlefTable[k].alef == input[nxt])
                    {
                        /* Lam has a right connection if previous non-T is dual-joining */
                        int prv = arabicPrevNonT(input, i - 1);
                        u8 connRight = (prv >= 0 && arabicJoinType(input[prv]) == ARABIC_JOIN_D);
                        shaped[shapedLen++] = connRight ? s_lamAlefTable[k].fin
                                                        : s_lamAlefTable[k].iso;
                        i = nxt + 1;  /* consume both lam and alef */
                        lamAlefDone = 1;
                        break;
                    }
                }
            }
        }

        if (!lamAlefDone)
        {
            int prv = arabicPrevNonT(input, i - 1);
            int nxt = arabicNextNonT(input, inputLen, i + 1);

            u8 connRight = (myType == ARABIC_JOIN_D || myType == ARABIC_JOIN_R)
                           && (prv >= 0 && arabicJoinType(input[prv]) == ARABIC_JOIN_D);

            u8 connLeft  = (myType == ARABIC_JOIN_D)
                           && (nxt >= 0)
                           && (arabicJoinType(input[nxt]) == ARABIC_JOIN_D
                               || arabicJoinType(input[nxt]) == ARABIC_JOIN_R);

            int formIdx = (connRight && connLeft) ? 3
                        : connRight               ? 1
                        : connLeft                ? 2
                        :                           0;

            u32 result = cp;
            for (int k = 0; k < ARABIC_TABLE_LEN; k++)
            {
                if (s_arabicTable[k].base == cp)
                {
                    u32 f = s_arabicTable[k].forms[formIdx];
                    result = f ? f : s_arabicTable[k].forms[0];  /* fallback to isolated */
                    break;
                }
            }
            shaped[shapedLen++] = result;
            i++;
        }
    }

    /* Reverse into output to obtain visual (left-to-right) rendering order */
    for (int j = 0; j < shapedLen; j++)
        output[j] = shaped[shapedLen - 1 - j];

    return shapedLen;
}

/* ============================================================ */

static bool isUnicodePunct(u32 c)
{
    return (c >= 0x21 && c <= 0x2F) ||  /* !"#$%&'()*+,-./ */
           (c >= 0x3A && c <= 0x40) ||  /* :;<=>?@ */
           (c >= 0x5B && c <= 0x60) ||  /* [\]^_` */
           (c >= 0x7B && c <= 0x7E);    /* {|}~ */
}

funcStatus textLayoutLines(char* text,u32 textType,u32 textureAddr, FT_Library* fontLibrary, FT_Face* fontFace,u16 fontID,u16 fontWidth, u16 fontHeight, u16 texWidth, u16 texHeight, u16 linemode, u8 horizontalAlign, u8 verticalAlign, u8 direction, u8 changeLineMode, u8 lineSpacing)
{
	int startX = 0;
	int startY = 0;
	int currentX = 0;
	int currentY = 0;
	uint32_t maxY = 0;
	uint32_t texAddr = 0;
	FT_UInt charIndex, charCounter = 0;
	u8 * curString;
	int line_widths[100] = {0};
	int line_heights[100] = {0};
	int line_count;
	int curline = 0;

	if((text == NULL) || (fontLibrary == NULL) || (fontFace == NULL) || (textureAddr == 0))
	{
		return AHMI_FUNC_FAILURE; 
	}

	if(*fontLibrary == NULL)
	{
		if(FT_Init_FreeType(fontLibrary) != 0)
		{
			*fontLibrary = 0;
			fprintf( stderr, "Could not init free type.\n" );
			return AHMI_FUNC_FAILURE;
		}
	}
	
	if(*fontFace == NULL)
	{
		char filepath[4];
		filepath[0] = fontID & 0xFF;
		filepath[1] = (fontID >> 8) & 0xFF;
		filepath[2] = 0;
		filepath[3] = 0;
		
		if ( FT_New_Face(*fontLibrary, filepath, 0, fontFace) != 0 )
		{
			*fontFace = 0;
			fprintf( stderr, "Could not open file: %s\n", filepath );
			return AHMI_FUNC_FAILURE;
		}
	}


	if (FT_Set_Pixel_Sizes(*fontFace, fontWidth, fontHeight)) 
	{
		return AHMI_FUNC_FAILURE;
	}
		
	/* Arabic shaping pre-processing.
	 * Only applied for UNICODE text rendered in RTL direction.
	 * Converts base Arabic codepoints to contextual presentation forms
	 * and reverses to visual order so the render loop can proceed LTR. */
	u32 arabicInBuf[128];
	u32 arabicOutBuf[128];
	u32 arabicPackedBuf[129]; /* u32 array repacked as char* for the render loop */
	char* renderText = text;
	if (textType == FT_ENCODING_UNICODE)
	{
		int inLen = 0;
		u32* src = (u32*)text;
		while (inLen < 128 && src[inLen] != 0)
		{
			arabicInBuf[inLen] = src[inLen];
			inLen++;
		}
		arabicInBuf[inLen] = 0;
		if (arabicHasArabic(arabicInBuf, inLen))
		{
			if(direction == 1)
			{
				for (int ri = 0; ri < inLen / 2; ri++)
				{
				  u32 tmp = arabicInBuf[ri];
				  arabicInBuf[ri] = arabicInBuf[inLen - 1 - ri];
				  arabicInBuf[inLen - 1 - ri] = tmp;
				}
			}
			int outLen = arabicShapeReverse(arabicInBuf, inLen, arabicOutBuf);
			for (int ai = 0; ai < outLen; ai++)
				arabicPackedBuf[ai] = arabicOutBuf[ai];
			arabicPackedBuf[outLen] = 0;
			renderText = (char*)arabicPackedBuf;
		}
		else
		{
			u8 tmpDirection = direction;
			if(hebrewHasHebrew(arabicInBuf, inLen))
			{
				if(direction == 0)
					tmpDirection = 1;
				else
					tmpDirection = 0;
			}

			if(tmpDirection == 1)
			{
				int len = 0;
				while(len < 480 && src[len] != 0) len++;

				bool hasFrontPunct = (len > 0) && isUnicodePunct(src[0]);
				bool hasTailPunct  = (len > 0) && isUnicodePunct(src[len - 1]);

				int start = 0, end = len;
				if(hasFrontPunct && !hasTailPunct)
					start = 1;
				else if(!hasFrontPunct && hasTailPunct)
					end = len - 1;

				int count = end - start;
				for(int j = 0; j < count / 2; j++)
				{
					uint32_t tmp = src[start + j];
					src[start + j] = src[end - 1 - j];
					src[end - 1 - j] = tmp;
				}
			}
		}
	}

	textCalLineWidthsAndHeights(renderText, textType, fontLibrary, fontFace, fontID, fontWidth, fontHeight, texWidth, texHeight, linemode, NULL, changeLineMode, line_widths, &line_count, line_heights);
	if(direction)
	{
		switch (horizontalAlign)
		{
			case CENTERALIGN:
				startX = (texWidth - line_widths[curline])/2;
				break;
			case LEFTALIGN:
				startX = texWidth - line_widths[curline];
				break;
			case RIGHTALIGN:
			default:
				startX = 0;
				break;
		}
	}
	else
	{
		switch (horizontalAlign)
		{
			case CENTERALIGN:
				startX = (texWidth - line_widths[curline])/2;
				break;
			case RIGHTALIGN:
				startX = texWidth - line_widths[curline];
				break;
			case LEFTALIGN:
			default:
				startX = 0;
				break;
		}
	}

	int baseline = 0;
	if(linemode == FT_LINEMODE_MULTILINETEXTINPUT)
	{
		int ascender = (*fontFace)->size->metrics.ascender / 64;
		int descender = (*fontFace)->size->metrics.descender / 64;
		baseline = ascender + (line_heights[curline] - (ascender - descender) - 1) / 2;
	}
	else
	{
		FT_UInt glyph_index = FT_Get_Char_Index(*fontFace, '0');
		FT_Load_Glyph(*fontFace, glyph_index, FT_LOAD_NO_HINTING);
		FT_Render_Glyph((*fontFace)->glyph, FT_RENDER_MODE_NORMAL);
		FT_Bitmap* bitmap = &((*fontFace)->glyph->bitmap);
		FT_Glyph_Metrics metrics = (*fontFace)->glyph->metrics;
		baseline = (metrics.horiBearingY - 1) / 64 + (texHeight - bitmap->rows) / 2;
	}

	curString = (u8*)renderText;

	if(textType == FT_ENCODING_ASCII)
	{
		charIndex = *curString;
	}
	else if(textType == FT_ENCODING_UNICODE)
	{
		charIndex = *(uint32_t *)curString;
	}

	while(charIndex != 0)
	{
#if defined(CHIP_GC9005)
	    Feed_WDG1AndKeepAlive();
#endif

		if(textType == FT_ENCODING_ASCII)
		{
			charIndex = *curString;
			curString++;
		}
		else if(textType == FT_ENCODING_UNICODE)
		{
			charIndex = *(uint32_t *)curString;
			curString += 4;
		}
		else
		{
			charIndex =  *curString;
			curString++;
		}
		
		charCounter++;

		if(charIndex == 0 || charCounter > 480)
			break;

		if(charIndex == '\n')
		{
			if(linemode != FT_LINEMODE_MULTILINETEXTINPUT)
			{
				currentX += fontWidth / 4;
			}
			else
			{
				curline++;
				if(direction)
				{
					switch (horizontalAlign)
					{
						case CENTERALIGN:
							startX = (texWidth - line_widths[curline])/2;
							break;
						case LEFTALIGN:
							startX = texWidth - line_widths[curline];
							break;
						case RIGHTALIGN:
						default:
							startX = 0;
							break;
					}
				}
				else
				{
					switch (horizontalAlign)
					{
						case CENTERALIGN:
							startX = (texWidth - line_widths[curline])/2;
							break;
						case RIGHTALIGN:
							startX = texWidth - line_widths[curline];
							break;
						case LEFTALIGN:
						default:
							startX = 0;
							break;
					}
				}
				currentX = 0;
				currentY += line_heights[curline];
				currentY += lineSpacing;
				maxY = 0;
			}
			continue;
		}
		else if(charIndex < ' ')
		{
			currentX += fontWidth / 4;
			continue;
		}

		FT_UInt glyph_index = FT_Get_Char_Index(*fontFace, charIndex);
		FT_Load_Glyph(*fontFace, glyph_index, FT_LOAD_NO_HINTING);
		FT_Render_Glyph((*fontFace)->glyph, FT_RENDER_MODE_NORMAL);

		FT_Bitmap* bitmap = &((*fontFace)->glyph->bitmap);
		FT_Glyph_Metrics metrics = (*fontFace)->glyph->metrics;

		//if(lines == 1)
		//	currentY = (texHeight - fontHeight) / 2;

		int drawX = startX + currentX + (int)(metrics.horiBearingX  / 64);
		int drawY = startY + currentY + baseline - (metrics.horiBearingY - 1) / 64;

#ifdef PC_SIM
		texAddr = (u32)&TextureBuffer[textureAddr];
#endif
#ifdef EMBEDDED
		texAddr = textureAddr;
#endif

		uint32_t fontaddr = (uint32_t)bitmap->buffer;
		uint8_t *pfont = NULL;
		if(bitmap->pixel_mode == FT_PIXEL_MODE_MONO)
		{
			#ifdef PC_SIM
			pfont = (uint8_t *)malloc(500);
			#endif
			#if defined(CHIP_GC9002) || defined(CHIP_GC9005)
			pfont = (uint8_t *)gcMalloc(500);
			#endif
			uint32_t pos = 0;
			for(uint32_t line = 0; line < bitmap->rows; line++)
			{
				for(uint32_t col = 0; col < bitmap->width; col++)
				{
					if(bitmap->buffer[bitmap->pitch*line+col/8] & (1 << (7-(col%8))))
						*(pfont + pos++) = 0xa0;
					else
						*(pfont + pos++) = 0;
				}
			}
			fontaddr = (uint32_t)pfont;
		}

		//if((drawX + (int)bitmap->width) <= (int)texWidth)
		if((currentX + (int)(metrics.horiAdvance / 64)) <= line_widths[curline])
		{
			SetText(texAddr, fontaddr, texWidth,
			texHeight, drawX, drawY, bitmap->width, bitmap->rows);

			currentX += (int)(metrics.horiAdvance / 64);
			//currentY += 0;
		}
		else
		{
			if(linemode != FT_LINEMODE_MULTILINETEXTINPUT)
			{
				 if(drawX < texWidth)
				 {
					SetText(texAddr, fontaddr, texWidth,
					texHeight, drawX, drawY, bitmap->width, bitmap->rows);
				 }
				 break;
			}
			else
			{
				curline++;
				if(direction)
				{
					switch (horizontalAlign)
					{
						case CENTERALIGN:
							startX = (texWidth - line_widths[curline])/2;
							break;
						case LEFTALIGN:
							startX = texWidth - line_widths[curline];
							break;
						case RIGHTALIGN:
						default:
							startX = 0;
							break;
					}
				}
				else
				{
					switch (horizontalAlign)
					{
						case CENTERALIGN:
							startX = (texWidth - line_widths[curline])/2;
							break;
						case RIGHTALIGN:
							startX = texWidth - line_widths[curline];
							break;
						case LEFTALIGN:
						default:
							startX = 0;
							break;
					}
				}
				currentX = 0;
				currentY += line_heights[curline];
				currentY += lineSpacing;
				maxY = 0;

				drawX = startX + currentX + (int)(metrics.horiBearingX  / 64);
				drawY = startY + currentY + baseline - (metrics.horiBearingY - 1) / 64;

				if((drawY >= texHeight) && (bitmap->width != 0))
				{
					break;
				}

				SetText(texAddr, fontaddr, texWidth,
				texHeight, drawX, drawY, bitmap->width, bitmap->rows);

				if(bitmap->width != 0)
					currentX += (int)(metrics.horiAdvance / 64);
				//currentY += 0;
			}
		}

		#ifdef PC_SIM
		if(pfont != NULL)
			free(pfont);
		#endif
		#if defined(CHIP_GC9002) || defined(CHIP_GC9005)
		if(pfont != NULL)
			gcFree(pfont);
		#endif
		
	}

	return AHMI_FUNC_SUCCESS;
}

#ifdef __cplusplus
}
#endif
