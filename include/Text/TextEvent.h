#ifndef GITEN_TEXT_TEXTEVENT_H
#define GITEN_TEXT_TEXTEVENT_H

#include <Enums.h>

typedef enum TextEvent {
    TEXT_EVENT_CANCEL = -1,
    TEXT_EVENT_NONE = 0,
    TEXT_EVENT_CHOOSE = 1,
    TEXT_EVENT_CHOOSE_RIGHT = 2,
    TEXT_EVENT_UNHIGHLIGHT = 3,
    TEXT_EVENT_HIGHLIGHT = 4
} TextEvent;

#endif
