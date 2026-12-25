/* PMSG.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef PMSG_H
#define PMSG_H

#include "TYPES.H"

struct periph_msg_slot {
    uint8_t free;                                   /* c65e + i*251: 1 = free, 0 = in use */
    uint8_t data[250];                              /* c65f + i*251: the frame (data[2] = frame type) */
};

#endif
