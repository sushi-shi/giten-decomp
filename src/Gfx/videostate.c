#include <rva.h>

#include <Gfx/VideoState.h>

VideoPlane* g_planeBuffer;

VideoViewport* GetPlaneViewport(i16 plane) {
    switch (plane) {
        case 0:
        case 1:
        case 2:
            return &g_planeBuffer->viewport;
    }
    return NULL;
}

VideoPlane* GetPlaneHeader(i16 plane) {
    switch (plane) {
        case 0:
        case 1:
        case 2:
            return g_planeBuffer;
    }
    return NULL;
}

b16 ClipViewportRect(VideoViewport* viewport, i16* left, i16* right, i16* top, i16* bottom) {
    return false;
}

void SaveVideoState(void* state) {}

void RestoreVideoState(void* state) {}
