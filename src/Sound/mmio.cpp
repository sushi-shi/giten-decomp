#include <Sound/Mmio.h>

void CMMIO::Open(char* name, DWORD flags) {
    m_hmmio = mmioOpen(name, NULL, flags);
}

void CMMIO::Open(CMMMemoryIOInfo& info) {
    m_hmmio = mmioOpen(NULL, &info, MMIO_READWRITE);
}
