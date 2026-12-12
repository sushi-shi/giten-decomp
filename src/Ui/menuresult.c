#include <rva.h>

#include <Input/Mouse.h>
#include <Ui/Menu.h>

void SetHoveredObject(i16 item) {
    g_hoveredObjectId = item;
}

void SetSelectedObject(i16 value) {
    g_selectedObjectId = value;
}
