#ifndef GITEN_INTS_H
#define GITEN_INTS_H

#if defined(GITEN_BUGFIX) && !defined(GITEN_COMPAT)
#define GITEN_COMPAT
#endif

typedef signed char i8;
typedef unsigned char u8;
typedef short i16;
typedef unsigned short u16;
typedef int i32;
typedef unsigned int u32;
typedef __int64 i64;
typedef unsigned __int64 u64;

typedef i16 b16;
typedef i32 b32;
typedef u8 ub8;
typedef u32 ub32;

#ifndef __cplusplus
#define true 1
#define false 0
#endif

#endif
