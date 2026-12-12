#ifndef GITEN_SOUND_WAVERESOURCE_H
#define GITEN_SOUND_WAVERESOURCE_H

#include <Ints.h>
#include <Platform/WinMM.h>

struct WaveResource {
    FOURCC riffTag;
    DWORD riffSize;
    FOURCC waveTag;
    FOURCC formatTag;
    DWORD formatSize;
    PCMWAVEFORMAT format;
    FOURCC dataTag;
    DWORD dataSize;
    u8 samples[];
};

#endif
