/* TYPES.H -- fixed-width integer types and compiler shims */
#ifndef TYPES_H
#define TYPES_H

/* cc89compat.h -- minimal C89 fixed-width shim for compiling modern-ish C with SC180 1.60d (strict C89, no
 * <stdint.h>). Include FIRST in a translation unit (or via -I) so uint8_t/... resolve. Deliberately omits a
 * `byte` typedef (it collides with parameters named `byte` under 1.60d's strict parser). Self-contained, clean. */
typedef unsigned char  uint8_t;
typedef unsigned int   uint16_t;
typedef unsigned long  uint32_t;
typedef signed char    int8_t;
typedef int            int16_t;
typedef long           int32_t;
typedef unsigned int   uintptr_t;
typedef int            intptr_t;
typedef unsigned char  uchar;
typedef unsigned char  undefined;
typedef unsigned char  bool;
typedef unsigned short ushort;
#define __packed
#define __noreturn

#endif
