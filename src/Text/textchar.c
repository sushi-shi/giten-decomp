#include <rva.h>

#include <Text/TextPlane.h>

#include <mbctype.h>

static __inline i16 ReadTextTrailByte(u16* code, const u8* text, i16 pos) {
    *code <<= 8;
    *code += text[pos++];
    return pos;
}

i16 ReadTextChar(u16* code, const u8* text, i16 pos) {
    *code = 0;
    if (text[pos] == 0) {
        return pos;
    }
    *code = text[pos++];
    if (*code >= 0xfe) {
        pos = ReadTextTrailByte(code, text, pos);
        return pos;
    }
    if (_ismbblead(*code)) {
        if (text[pos] == 0) {
            *code = 0x81a6;
            return pos;
        }
        pos = ReadTextTrailByte(code, text, pos);
    }
    return pos;
}
