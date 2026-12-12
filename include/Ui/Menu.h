#ifndef GITEN_UI_MENU_H
#define GITEN_UI_MENU_H

#include <rva.h>

#include <EnumDomain.h>
#include <Ints.h>
#include <Ui/MenuBox.h>

enum {
    LIST_MENU_OPEN = -1,
    LIST_MENU_CANCELLED = -2
};

i16 RunListMenu(MenuBox* menu);

MenuBox* CloseListMenu(MenuBox* menu);

void SetHoveredObject(i16 item);
void SetSelectedObject(i16 value);

#endif
