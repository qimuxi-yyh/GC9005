#ifndef WRITETEXTURE__H
#define WRITETEXTURE__H
#include "stdint.h"
#include "string.h"

#ifdef __cplusplus
 extern "C" {
#endif

#define Tex_Alpha1		0
#define Tex_RGBA8888		1

typedef struct Point
{
	int   X; 
	int   Y;
}Point;

void add_to_bitarray(uint8_t *bitarr, int32_t num);//num means data to be inset
uint8_t get_from_bitarray(uint8_t *bitarr, int32_t num);
void initDataImageTextureRAM(uint32_t dataImageID, uint32_t width, uint32_t height);
void updataDataImageTexture(uint32_t dataImageID, uint8_t* rawDataArr, uint16_t rawDataNum, uint8_t rawDataByteLen, uint8_t rawDataColorType, uint16_t lineID, uint16_t width, uint16_t height, uint8_t rowOrColumn, uint8_t shouldShift);
void initOscilloscopeTextureRAM(uint32_t OscilloscopeID, uint32_t OscilloscopeWidth, uint32_t OscilloscopeHeight);
void memset00OscilloscopeTextureRAM(uint32_t OscilloscopeID, uint32_t OscilloscopeWidth, uint32_t OscilloscopeHeight);
void updataOscilloscopeTexture_alpha1(uint32_t OscilloscopeID, uint16_t Data, uint16_t DataNum, uint32_t DataMax, uint32_t DataNumMax, uint8_t showMode, uint8_t linewidth);
void drawPointTexture(uint32_t OscilloscopeID, uint16_t x, uint16_t y, uint32_t width, uint32_t height, uint8_t linewidth, uint8_t TexType, uint32_t lineColor);
void Bezier(uint32_t OscilloscopeID, int x1, int y1, int x2, int y2, int x3, int y3, uint32_t width, uint32_t height, uint8_t linewidth);
void Bresenham(uint32_t OscilloscopeID, int x1, int y1, int x2, int y2, uint32_t width, uint32_t height, uint8_t linewidth, uint8_t TexType, uint32_t lineColor);
Point GetFinalPoint_s16(int16_t t, int n);//t 1.2.13
Point GetCenterPoint(Point a, Point b, Point c);
void GetAllPoint(Point a, Point b, Point c);
void GetAllPoint_ForTouchTrack(Point a, Point b, Point c);// .4
void HandleAllPoint(void);

void writeQRCode_alpha1(uint32_t qrID,uint32_t qrwidth, char *QRSourceString);
	 

void initDrawingBoardTextureRAM(uint32_t DrawingBoardID, uint32_t width, uint32_t height);
void addIconForDrawingBoard(uint32_t DrawingBoardID, uint16_t x, uint16_t y, uint32_t BoardWidth, uint32_t BoardHeight, uint32_t iconWidth, uint32_t iconHeight, uint32_t iconTexAddr);


uint32_t initVectorFontText(uint32_t width, uint32_t height);
void clearVectorFontText(uint32_t addr, uint32_t width, uint32_t height);
void SetText(uint32_t startaddr, uint32_t sourceaddr,uint32_t totalwidth, uint32_t totalheight, int16_t posX, int16_t posY, uint16_t FontWidth, uint16_t FontHeight);

#ifdef __cplusplus
}
#endif

#endif
