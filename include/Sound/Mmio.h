#ifndef GITEN_SOUND_MMIO_H
#define GITEN_SOUND_MMIO_H

#include <rva.h>

#include <Platform/WinMM.h>

#include <string.h>

class CMMChunk : public MMCKINFO {
protected:
    CMMChunk() {}
};

class CMMIdChunk : public CMMChunk {
public:
    CMMIdChunk(char c0, char c1, char c2, char c3) {
        ckid = mmioFOURCC(c0, c1, c2, c3);
    }
};

class CMMTypeChunk : public CMMChunk {
public:
    CMMTypeChunk(char c0, char c1, char c2, char c3) {
        fccType = mmioFOURCC(c0, c1, c2, c3);
    }
};

class CMMIOInfo : public MMIOINFO {
public:
    CMMIOInfo() {
        ZeroMemory(this, sizeof(MMIOINFO));
    }
};

class CMMMemoryIOInfo : public CMMIOInfo {
public:
    CMMMemoryIOInfo(char* buffer, LONG size, DWORD expansionBytes) {
        pIOProc = NULL;
        fccIOProc = FOURCC_MEM;
        pchBuffer = buffer;
        cchBuffer = size;
        adwInfo[0] = expansionBytes;
    }
};

class CMMIO {
public:
    CMMIO(CMMMemoryIOInfo& info) {
        Open(info);
    }

    void Open(char* name, DWORD flags);

    void Open(CMMMemoryIOInfo& info);

    LONG Read(void* buffer, LONG size) {
        return mmioRead(m_hmmio, static_cast<HPSTR>(buffer), size);
    }

    MMRESULT Ascend(CMMChunk& chunk, UINT flags) {
        return mmioAscend(m_hmmio, &chunk, flags);
    }

    MMRESULT Descend(CMMChunk& chunk, UINT flags) {
        return mmioDescend(m_hmmio, &chunk, NULL, flags);
    }

    MMRESULT Descend(CMMChunk& chunk, CMMChunk& parent, UINT flags) {
        return mmioDescend(m_hmmio, &chunk, &parent, flags);
    }

private:
    HMMIO m_hmmio;
};

#endif
