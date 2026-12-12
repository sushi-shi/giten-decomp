#ifndef GITEN_GAME_FUSIONMENU_H
#define GITEN_GAME_FUSIONMENU_H

#include <EnumDomain.h>
#include <Game/FusionMenuStep.h>
#include <Ints.h>

typedef enum FusionMenuPhase {
    FUSION_MENU_PHASE_OPEN = 0,
    FUSION_MENU_PHASE_CLOSE = 1,
    FUSION_MENU_PHASE_SELECT = 2
} FusionMenuPhase;

typedef enum FusionMenuLifecycleStep {
    FUSION_MENU_LIFECYCLE_ADVANCE = 0,
    FUSION_MENU_LIFECYCLE_APPLY = 1
} FusionMenuLifecycleStep;

b16 RunFusionMenuState(void);
void PushFusionMenu(i16 kind, i16 resultVariable);
void FinishFusionMenuSelection(i16 status, i16 selection);

#endif
