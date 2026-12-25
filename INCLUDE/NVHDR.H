/* NVHDR.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef NVHDR_H
#define NVHDR_H

#include "TYPES.H"

/* fidelity: NV-store format header @8786 (0x0b bytes), peer-evidenced (nv_header_magic_ok) */
typedef struct nv_hdr_s {
    uint8_t  magic0;     /* 8786 = 0x55 */
    uint16_t len;        /* 8787 = nv_store_size */
    uint32_t flash_base; /* 8789 = 0x000e0000 (NV store flash base, phys 0x0e0000) */
    uint8_t  magic1;     /* 878d = 0xc3 */
    uint8_t  _pad[2];    /* 878e-878f */
    uint8_t  magic2;     /* 8790 = 0xaa */
} nv_hdr_t;              /* packed, 1-byte aligned; byte-gate confirms layout */

#endif
