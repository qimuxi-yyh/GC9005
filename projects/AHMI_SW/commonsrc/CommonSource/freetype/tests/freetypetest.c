#include <stdio.h>

#include <freetype/freetype.h>
#include <freetype/fttypes.h>
#include <ft2build.h>

//#include "plateform.h"
#ifdef __cplusplus
extern "C" {
#endif
int
FT_Test_main( void )
{
  FT_Library  library;
  FT_Face     face = NULL;
  FT_Error  code;
  FT_UInt  temp;
  FT_UInt  charIndex;
  FT_Bitmap* bitmap;
  FT_Byte val;
  FT_UInt y;
  FT_UInt x;

  /*
   * We assume that `FREETYPE_TESTS_DATA_DIR` was set by `meson test`.
   * Otherwise we default to `../tests/data`.
   *
   * TODO (David): Rewrite this to pass the test directory through the
   * command-line.
   */
  const char*  testdata_dir = getenv( "FREETYPE_TESTS_DATA_DIR" );
  char         filepath[FILENAME_MAX];


#ifdef PLATFORM_WINDOWS  //for windows plateform
  // snprintf( filepath, sizeof( filepath ), "%s",
  //           "D:../../CommonSource/lvgl/examples/libs/freetype/Lato-Regular.ttf" );
  snprintf( filepath, sizeof( filepath ), "%s",
            "D:../../CommonSource/lvgl/examples/libs/freetype/STKAITI.TTF" );
#endif

#ifdef PLATFORM_EMBEDDED //for embedded plateform
  // snprintf( filepath, sizeof( filepath ), "%s",
  //             "F:Lato-Regular.ttf" );
  snprintf( filepath, sizeof( filepath ), "%s",
              "F:STKAITI.TTF" );
#endif

  FT_Init_FreeType( &library );
  if ( FT_New_Face( library, filepath, 0, &face ) != 0 )
  {
    fprintf( stderr, "Could not open file: %s\n", filepath );
    return 1;
  }

//  code = FT_Set_Pixel_Sizes(face, 0, 16);
  code = FT_Set_Char_Size(face, 32 << 6, 32 << 6, 100, 100);
  if ( code )
      printf( "FT set char size error. \n");

  charIndex = FT_Get_Char_Index(face, 0x6211); //65 => 'A'

  code = FT_Load_Glyph(face, charIndex, FT_LOAD_DEFAULT);
  if ( code )
      printf( "FT load glyph error. \n");

  code = FT_Render_Glyph(face->glyph, FT_RENDER_MODE_NORMAL);
  if ( code )
      printf( "FT render glyph error. \n");

  // 获取位图数据
  bitmap = &face->glyph->bitmap;

  // 打印一些字形信息
  printf("Glyph metrics:\n");
  printf("Width: %d pixels\n", bitmap->width);
  printf("Height: %d pixels\n", bitmap->rows);
  printf("BearingX: %d\n", face->glyph->metrics.horiBearingX / 64);
  printf("AdvanceX: %d\n", face->glyph->metrics.horiAdvance / 64);

  // 打印位图内容（简单ASCII表示）
  printf("\nBitmap data:\n");
  for (y = 0; y < bitmap->rows; y++) {
      for (x = 0; x < bitmap->width; x++) {
          val = bitmap->buffer[y * bitmap->pitch + x];
          putchar(val > 128 ? '#' : val > 64 ? '+' : '.');
      }
      printf("\n");
  }

  for (y = 0; y < bitmap->rows; y++) {
    for (x = 0; x < bitmap->width; x++) {
        val = bitmap->buffer[y * bitmap->pitch + x];
        printf("%02x", val);
    }
    printf("\n");
  }

  // 清理资源
  FT_Done_Face(face);
  FT_Done_FreeType(library);

  return 0;
}

#ifdef __cplusplus
}
#endif

/* EOF */
