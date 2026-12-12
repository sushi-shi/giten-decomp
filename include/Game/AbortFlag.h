#ifndef GITEN_GAME_ABORTFLAG_H
#define GITEN_GAME_ABORTFLAG_H

#include <rva.h>

#include <Ints.h>

#ifdef __cplusplus
extern "C" {
#endif

    b16 IsAbortPending(void);
    void SetAbortPending(b16 pending);
    b16 ExchangeAbortPending(b16 pending);

#ifdef __cplusplus
}
#endif

#endif
