/* DT6.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef DT6_H
#define DT6_H

#include "TYPES.H"

struct dt6 { uint8_t y, mo, d, h, mi, s; };   /* year, month, day, hour, minute, second (BCD as the RTC supplies them) */

#endif
