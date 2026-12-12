#ifndef GITEN_GFX_VIDEOSTATE_H
#define GITEN_GFX_VIDEOSTATE_H

#include <rva.h>

#include <Ints.h>

#include <stddef.h>

typedef struct VideoViewport {
    i16 x;
    i16 y;
    i16 sourceX;
    i16 sourceY;
    i16 width;
    i16 height;
    i16 screenLeft;
    i16 screenTop;
    i16 screenRight;
    i16 screenBottom;
    i16 clipLeft;
    i16 clipTop;
    i16 clipRight;
    i16 clipBottom;
} VideoViewport;

typedef struct VideoPlane {
    u16 flags;
    VideoViewport viewport;
} VideoPlane;

void SaveVideoState(void* state);

void RestoreVideoState(void* state);

VideoViewport* GetPlaneViewport(i16 plane);

VideoPlane* GetPlaneHeader(i16 plane);

b16 ClipViewportRect(VideoViewport* viewport, i16* left, i16* right, i16* top, i16* bottom);

#endif
