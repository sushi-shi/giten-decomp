#include <rva.h>

#include <Util/BitChangeMode.h>
#include <Util/BitMask.h>
#include <Util/BitSet.h>

b32 TestBit(u8* bits, i16 index) {
    return (bits[index / CHAR_BIT] & GetMsbBitMask(index)) != false;
}

b32 SetBit(u8* bits, u16 index) {
    b32 prev = TestBit(bits, index);
    bits[index >> 3] |= GetMsbBitMask(index);
    return prev;
}

b32 ClearBit(u8* bits, u16 index) {
    b32 prev = TestBit(bits, index);
    bits[index >> 3] &= ~GetMsbBitMask(index);
    return prev;
}

b32 ToggleBit(u8* bits, u16 index) {
    b32 prev = TestBit(bits, index);
    bits[index >> 3] ^= GetMsbBitMask(index);
    return prev;
}

b32 ChangeBit(u8* bits, u16 index, i16 op) {
    if (op < BIT_CHANGE_CLEAR) {
        return ToggleBit(bits, index);
    }
    if (op > BIT_CHANGE_CLEAR) {
        return SetBit(bits, index);
    }
    return ClearBit(bits, index);
}
