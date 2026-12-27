/* dt6.h -- broken-down RTC date/time record (6 bytes: y mo d h mi s).
 * Types only: shared by the RTC conversion routines and their callers.
 * Keep this header free of prototypes (SC180 1.60d per-TU symbol budget). */
#ifndef DT6_H
#define DT6_H
#include <STDINT.H>

struct dt6 { uint8_t y, mo, d, h, mi, s; };   /* year, month, day, hour, minute, second (BCD as the RTC supplies them) */

#endif
