#ifndef ZOIDS_TYPES_H
#define ZOIDS_TYPES_H

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef signed long long s64;
typedef unsigned long long u64;
typedef float f32;
typedef double f64;

/* integers wide enough to hold a pointer: 32-bit on the GameCube (same types as
   before, so the original build still matches), 64-bit on the PC/Android port */
#if defined(__SIZEOF_POINTER__) && __SIZEOF_POINTER__ == 8
typedef __UINTPTR_TYPE__ uptr;
typedef __INTPTR_TYPE__ sptr;
#else /* exactly u32/s32, so C++ mangled names do not change in the original build */
typedef unsigned int uptr;
typedef signed int sptr;
#endif

typedef struct Vec3 {
    f32 x;
    f32 y;
    f32 z;
} Vec3;

/* size of padding in local struct copies: GameCube size, 64-bit port size */
#ifdef ZOIDS_PORT64
#define P64SZ(gc, pc) (pc)
#else
#define P64SZ(gc, pc) (gc)
#endif

/* struct parameters the function reads through a pointer while its callers pass the struct
   by value: Metrowerks passes such structs as a pointer to a copy, x64 does not
   (port/tools/param_mismatch.py). On the port the parameter is a value and the function
   binds the old pointer name to it with BYVAL_BIND at the top of its body. */
#ifdef ZOIDS_PORT64
#define BYVAL_PTR(T, name) T name##_value
#define BYVAL_BIND(T, name) T *name = &name##_value
#else
#define BYVAL_PTR(T, name) T *name
#endif

#endif
