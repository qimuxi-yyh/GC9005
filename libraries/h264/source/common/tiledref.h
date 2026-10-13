#ifndef TILEDREF_H_DEFINED
#define TILEDREF_H_DEFINED

#include "basetype.h"

#define TILED_REF_NONE  (0)
#define TILED_REF_8x4   (1)

u32 DecSetupTiledReference( u32 *regBase, u32 tiledModeSupport, u32 interlacedStream );

#endif /* TILEDREF_H_DEFINED */
