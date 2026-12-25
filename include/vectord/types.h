/* VECTORD X — fundamental types (freestanding-safe) */
#ifndef VECTORD_TYPES_H
#define VECTORD_TYPES_H

typedef unsigned char      u8;
typedef unsigned short     u16;
typedef unsigned int       u32;
typedef unsigned long long u64;
typedef signed char        i8;
typedef signed short       i16;
typedef signed int         i32;
typedef signed long long   i64;

/* Freestanding kernel only — host tests use libc size_t */
#ifdef VECTORD_FREESTANDING
typedef u64 size_t;
typedef i64 ssize_t;
typedef u64 uintptr_t;
typedef i64 intptr_t;
#ifndef NULL
#define NULL ((void *)0)
#endif
#ifndef __cplusplus
typedef _Bool bool;
#define true  1
#define false 0
#endif
#else
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#endif

#define VECTORD_PACKED __attribute__((packed))
#define VECTORD_ALIGN(n) __attribute__((aligned(n)))
#define VECTORD_NORETURN __attribute__((noreturn))

#endif /* VECTORD_TYPES_H */
