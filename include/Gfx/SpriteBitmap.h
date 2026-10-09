#ifndef GITEN_GFX_SPRITEBITMAP_H
#define GITEN_GFX_SPRITEBITMAP_H

#include <Ints.h>

#define SPRITE_DATA_UNIT_BYTES 2

// @identity-TODO: the copy helper sizes the payload as width * height * two
// bytes after this eight-byte header; its encoding and units remain unproved.
typedef struct SpriteBitmap {
    i16 offsetX;
    i16 offsetY;
    i16 width;
    i16 height;
} SpriteBitmap;

i32 CopySpriteBitmap(SpriteBitmap* image);

#endif // GITEN_GFX_SPRITEBITMAP_H
