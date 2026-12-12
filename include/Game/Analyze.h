#ifndef GITEN_GAME_ANALYZE_H
#define GITEN_GAME_ANALYZE_H

#include <rva.h>

#include <EnumDomain.h>

typedef enum AnalyzeStep {
    ANALYZE_STEP_CLOSE = -1,
    ANALYZE_STEP_SHOW_NAME = 0,
    ANALYZE_STEP_SHOW_DATA = 1,
    ANALYZE_STEP_WAIT = 2,
    ANALYZE_STEP_OFFER_DETAIL = 3,
    ANALYZE_STEP_RUN_MENU = 4,
    ANALYZE_STEP_SHOW_DETAIL = 5,
    ANALYZE_STEP_END_DETAIL = 6
} AnalyzeStep;

#define ANALYZE_ROSTER_ENTRY 15

i16 RunAnalyzeWindow(void);

#endif
