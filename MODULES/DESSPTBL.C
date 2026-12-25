/* DESSPTBL.C -- DES S-P tables (des_sp_5000...).
 * Window 36, logical 5000-7981; 13 C function(s).
 */
#include "TYPES.H"
#include "KERNEL.H"
#include "CARD.H"
#include "DESSPTBL.H"
#include "KTIME.H"











struct des_ks { uint32_t a; uint32_t b; };

#define SPX(t, x) (*(const uint32_t *)((const uint8_t *)(t) + (((uint8_t)(x)) & 0xfc)))

/* ---- functions this module calls ---- */
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void des_key_permute_pc1(uint8_t *in, uint8_t *out);
void des_key_permute_pc2(uint8_t *in, uint8_t *out);
void des_permute_move_bit(uint8_t *src, uint8_t sbit, uint8_t *dst, uint8_t dbit);
void shl32_with_delay(uint8_t *b);
uint8_t des_byte_parity_bit(uint8_t x);
uint8_t des_key_check_odd_parity(uint8_t *key);
int des_key_schedule(uint8_t *key, struct des_ks *ks);
void des_initial_permutation(uint8_t *in, uint8_t *out);
void des_final_permutation(uint8_t *in, uint8_t *out);
void des_rounds_encrypt(uint8_t *key, uint8_t *blk);
void des_rounds_decrypt(uint8_t *key, uint8_t *blk);
void des_encrypt_block(uint8_t *key, uint8_t *in, uint8_t *out);
void des_decrypt_block(uint8_t *key, uint8_t *in, uint8_t *out);

/* des_sp_5000 @ 36:5000-5100: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint32_t des_sp_5000[64] = {
    0x00808200UL, 0x00000000UL, 0x00008000UL, 0x00808202UL,
    0x00808002UL, 0x00008202UL, 0x00000002UL, 0x00008000UL,
    0x00000200UL, 0x00808200UL, 0x00808202UL, 0x00000200UL,
    0x00800202UL, 0x00808002UL, 0x00800000UL, 0x00000002UL,
    0x00000202UL, 0x00800200UL, 0x00800200UL, 0x00008200UL,
    0x00008200UL, 0x00808000UL, 0x00808000UL, 0x00800202UL,
    0x00008002UL, 0x00800002UL, 0x00800002UL, 0x00008002UL,
    0x00000000UL, 0x00000202UL, 0x00008202UL, 0x00800000UL,
    0x00008000UL, 0x00808202UL, 0x00000002UL, 0x00808000UL,
    0x00808200UL, 0x00800000UL, 0x00800000UL, 0x00000200UL,
    0x00808002UL, 0x00008000UL, 0x00008200UL, 0x00800002UL,
    0x00000200UL, 0x00000002UL, 0x00800202UL, 0x00008202UL,
    0x00808202UL, 0x00008002UL, 0x00808000UL, 0x00800202UL,
    0x00800002UL, 0x00000202UL, 0x00008202UL, 0x00808200UL,
    0x00000202UL, 0x00800200UL, 0x00800200UL, 0x00000000UL,
    0x00008002UL, 0x00008200UL, 0x00000000UL, 0x00808002UL,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* des_sp_5100 @ 36:5100-5200: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint32_t des_sp_5100[64] = {
    0x40084010UL, 0x40004000UL, 0x00004000UL, 0x00084010UL,
    0x00080000UL, 0x00000010UL, 0x40080010UL, 0x40004010UL,
    0x40000010UL, 0x40084010UL, 0x40084000UL, 0x40000000UL,
    0x40004000UL, 0x00080000UL, 0x00000010UL, 0x40080010UL,
    0x00084000UL, 0x00080010UL, 0x40004010UL, 0x00000000UL,
    0x40000000UL, 0x00004000UL, 0x00084010UL, 0x40080000UL,
    0x00080010UL, 0x40000010UL, 0x00000000UL, 0x00084000UL,
    0x00004010UL, 0x40084000UL, 0x40080000UL, 0x00004010UL,
    0x00000000UL, 0x00084010UL, 0x40080010UL, 0x00080000UL,
    0x40004010UL, 0x40080000UL, 0x40084000UL, 0x00004000UL,
    0x40080000UL, 0x40004000UL, 0x00000010UL, 0x40084010UL,
    0x00084010UL, 0x00000010UL, 0x00004000UL, 0x40000000UL,
    0x00004010UL, 0x40084000UL, 0x00080000UL, 0x40000010UL,
    0x00080010UL, 0x40004010UL, 0x40000010UL, 0x00080010UL,
    0x00084000UL, 0x00000000UL, 0x40004000UL, 0x00004010UL,
    0x40000000UL, 0x40080010UL, 0x40084010UL, 0x00084000UL,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* des_sp_5200 @ 36:5200-5300: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint32_t des_sp_5200[64] = {
    0x00000104UL, 0x04010100UL, 0x00000000UL, 0x04010004UL,
    0x04000100UL, 0x00000000UL, 0x00010104UL, 0x04000100UL,
    0x00010004UL, 0x04000004UL, 0x04000004UL, 0x00010000UL,
    0x04010104UL, 0x00010004UL, 0x04010000UL, 0x00000104UL,
    0x04000000UL, 0x00000004UL, 0x04010100UL, 0x00000100UL,
    0x00010100UL, 0x04010000UL, 0x04010004UL, 0x00010104UL,
    0x04000104UL, 0x00010100UL, 0x00010000UL, 0x04000104UL,
    0x00000004UL, 0x04010104UL, 0x00000100UL, 0x04000000UL,
    0x04010100UL, 0x04000000UL, 0x00010004UL, 0x00000104UL,
    0x00010000UL, 0x04010100UL, 0x04000100UL, 0x00000000UL,
    0x00000100UL, 0x00010004UL, 0x04010104UL, 0x04000100UL,
    0x04000004UL, 0x00000100UL, 0x00000000UL, 0x04010004UL,
    0x04000104UL, 0x00010000UL, 0x04000000UL, 0x04010104UL,
    0x00000004UL, 0x00010104UL, 0x00010100UL, 0x04000004UL,
    0x04010000UL, 0x04000104UL, 0x00000104UL, 0x04010000UL,
    0x00010104UL, 0x00000004UL, 0x04010004UL, 0x00010100UL,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* des_sp_5300 @ 36:5300-5400: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint32_t des_sp_5300[64] = {
    0x80401000UL, 0x80001040UL, 0x80001040UL, 0x00000040UL,
    0x00401040UL, 0x80400040UL, 0x80400000UL, 0x80001000UL,
    0x00000000UL, 0x00401000UL, 0x00401000UL, 0x80401040UL,
    0x80000040UL, 0x00000000UL, 0x00400040UL, 0x80400000UL,
    0x80000000UL, 0x00001000UL, 0x00400000UL, 0x80401000UL,
    0x00000040UL, 0x00400000UL, 0x80001000UL, 0x00001040UL,
    0x80400040UL, 0x80000000UL, 0x00001040UL, 0x00400040UL,
    0x00001000UL, 0x00401040UL, 0x80401040UL, 0x80000040UL,
    0x00400040UL, 0x80400000UL, 0x00401000UL, 0x80401040UL,
    0x80000040UL, 0x00000000UL, 0x00000000UL, 0x00401000UL,
    0x00001040UL, 0x00400040UL, 0x80400040UL, 0x80000000UL,
    0x80401000UL, 0x80001040UL, 0x80001040UL, 0x00000040UL,
    0x80401040UL, 0x80000040UL, 0x80000000UL, 0x00001000UL,
    0x80400000UL, 0x80001000UL, 0x00401040UL, 0x80400040UL,
    0x80001000UL, 0x00001040UL, 0x00400000UL, 0x80401000UL,
    0x00000040UL, 0x00400000UL, 0x00001000UL, 0x00401040UL,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* des_sp_5400 @ 36:5400-5500: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint32_t des_sp_5400[64] = {
    0x00000080UL, 0x01040080UL, 0x01040000UL, 0x21000080UL,
    0x00040000UL, 0x00000080UL, 0x20000000UL, 0x01040000UL,
    0x20040080UL, 0x00040000UL, 0x01000080UL, 0x20040080UL,
    0x21000080UL, 0x21040000UL, 0x00040080UL, 0x20000000UL,
    0x01000000UL, 0x20040000UL, 0x20040000UL, 0x00000000UL,
    0x20000080UL, 0x21040080UL, 0x21040080UL, 0x01000080UL,
    0x21040000UL, 0x20000080UL, 0x00000000UL, 0x21000000UL,
    0x01040080UL, 0x01000000UL, 0x21000000UL, 0x00040080UL,
    0x00040000UL, 0x21000080UL, 0x00000080UL, 0x01000000UL,
    0x20000000UL, 0x01040000UL, 0x21000080UL, 0x20040080UL,
    0x01000080UL, 0x20000000UL, 0x21040000UL, 0x01040080UL,
    0x20040080UL, 0x00000080UL, 0x01000000UL, 0x21040000UL,
    0x21040080UL, 0x00040080UL, 0x21000000UL, 0x21040080UL,
    0x01040000UL, 0x00000000UL, 0x20040000UL, 0x21000000UL,
    0x00040080UL, 0x01000080UL, 0x20000080UL, 0x00040000UL,
    0x00000000UL, 0x20040000UL, 0x01040080UL, 0x20000080UL,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* des_sp_5500 @ 36:5500-5600: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint32_t des_sp_5500[64] = {
    0x10000008UL, 0x10200000UL, 0x00002000UL, 0x10202008UL,
    0x10200000UL, 0x00000008UL, 0x10202008UL, 0x00200000UL,
    0x10002000UL, 0x00202008UL, 0x00200000UL, 0x10000008UL,
    0x00200008UL, 0x10002000UL, 0x10000000UL, 0x00002008UL,
    0x00000000UL, 0x00200008UL, 0x10002008UL, 0x00002000UL,
    0x00202000UL, 0x10002008UL, 0x00000008UL, 0x10200008UL,
    0x10200008UL, 0x00000000UL, 0x00202008UL, 0x10202000UL,
    0x00002008UL, 0x00202000UL, 0x10202000UL, 0x10000000UL,
    0x10002000UL, 0x00000008UL, 0x10200008UL, 0x00202000UL,
    0x10202008UL, 0x00200000UL, 0x00002008UL, 0x10000008UL,
    0x00200000UL, 0x10002000UL, 0x10000000UL, 0x00002008UL,
    0x10000008UL, 0x10202008UL, 0x00202000UL, 0x10200000UL,
    0x00202008UL, 0x10202000UL, 0x00000000UL, 0x10200008UL,
    0x00000008UL, 0x00002000UL, 0x10200000UL, 0x00202008UL,
    0x00002000UL, 0x00200008UL, 0x10002008UL, 0x00000000UL,
    0x10202000UL, 0x10000000UL, 0x00200008UL, 0x10002008UL,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* des_sp_5600 @ 36:5600-5700: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint32_t des_sp_5600[64] = {
    0x00100000UL, 0x02100001UL, 0x02000401UL, 0x00000000UL,
    0x00000400UL, 0x02000401UL, 0x00100401UL, 0x02100400UL,
    0x02100401UL, 0x00100000UL, 0x00000000UL, 0x02000001UL,
    0x00000001UL, 0x02000000UL, 0x02100001UL, 0x00000401UL,
    0x02000400UL, 0x00100401UL, 0x00100001UL, 0x02000400UL,
    0x02000001UL, 0x02100000UL, 0x02100400UL, 0x00100001UL,
    0x02100000UL, 0x00000400UL, 0x00000401UL, 0x02100401UL,
    0x00100400UL, 0x00000001UL, 0x02000000UL, 0x00100400UL,
    0x02000000UL, 0x00100400UL, 0x00100000UL, 0x02000401UL,
    0x02000401UL, 0x02100001UL, 0x02100001UL, 0x00000001UL,
    0x00100001UL, 0x02000000UL, 0x02000400UL, 0x00100000UL,
    0x02100400UL, 0x00000401UL, 0x00100401UL, 0x02100400UL,
    0x00000401UL, 0x02000001UL, 0x02100401UL, 0x02100000UL,
    0x00100400UL, 0x00000000UL, 0x00000001UL, 0x02100401UL,
    0x00000000UL, 0x00100401UL, 0x02100000UL, 0x00000400UL,
    0x02000001UL, 0x02000400UL, 0x00000400UL, 0x00100001UL,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* des_sp_5700 @ 36:5700-5800: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint32_t des_sp_5700[64] = {
    0x08000820UL, 0x00000800UL, 0x00020000UL, 0x08020820UL,
    0x08000000UL, 0x08000820UL, 0x00000020UL, 0x08000000UL,
    0x00020020UL, 0x08020000UL, 0x08020820UL, 0x00020800UL,
    0x08020800UL, 0x00020820UL, 0x00000800UL, 0x00000020UL,
    0x08020000UL, 0x08000020UL, 0x08000800UL, 0x00000820UL,
    0x00020800UL, 0x00020020UL, 0x08020020UL, 0x08020800UL,
    0x00000820UL, 0x00000000UL, 0x00000000UL, 0x08020020UL,
    0x08000020UL, 0x08000800UL, 0x00020820UL, 0x00020000UL,
    0x00020820UL, 0x00020000UL, 0x08020800UL, 0x00000800UL,
    0x00000020UL, 0x08020020UL, 0x00000800UL, 0x00020820UL,
    0x08000800UL, 0x00000020UL, 0x08000020UL, 0x08020000UL,
    0x08020020UL, 0x08000000UL, 0x00020000UL, 0x08000820UL,
    0x00000000UL, 0x08020820UL, 0x00020020UL, 0x08000020UL,
    0x08020000UL, 0x08000800UL, 0x08000820UL, 0x00000000UL,
    0x08020820UL, 0x00020800UL, 0x00020800UL, 0x00000820UL,
    0x00000820UL, 0x00020020UL, 0x08000000UL, 0x08020800UL,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* des_pc1_tab_5800 @ 36:5800-5880: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint16_t des_pc1_tab_5800[64] = {
    56, 48, 40, 32, 24, 16, 8, 0, 57, 49, 41, 33, 25, 17, 9, 1,
    58, 50, 42, 34, 26, 18, 10, 2, 59, 51, 43, 35, 255, 255, 255, 255,
    62, 54, 46, 38, 30, 22, 14, 6, 61, 53, 45, 37, 29, 21, 13, 5,
    60, 52, 44, 36, 28, 20, 12, 4, 27, 19, 11, 3, 255, 255, 255, 255,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* des_pc2_tab_5880 @ 36:5880-5900: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint16_t des_pc2_tab_5880[64] = {
    13, 16, 10, 23, 0, 4, 255, 255, 2, 27, 14, 5, 20, 9, 255, 255,
    22, 18, 11, 3, 25, 7, 255, 255, 15, 6, 26, 19, 12, 1, 255, 255,
    44, 55, 34, 40, 50, 58, 255, 255, 33, 43, 54, 48, 36, 51, 255, 255,
    47, 52, 42, 59, 37, 56, 255, 255, 49, 45, 53, 39, 32, 35, 255, 255,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void des_key_permute_pc1(uint8_t *in, uint8_t *out)
{
    uint16_t i;
    uint16_t idx;
    uint8_t *dp;
    uint8_t *sp;
    memset(out, 0, 8);
    for (i = 0; i < 64; i++) {
        idx = des_pc1_tab_5800[i];
        if (idx != 0xff) {
            sp = in + (idx >> 3);
            dp = out + (i >> 3);
            des_permute_move_bit(sp, idx & 7, dp, i & 7);
        }
    }
}

void des_key_permute_pc2(uint8_t *in, uint8_t *out)
{
    uint16_t i;
    uint16_t idx;
    uint8_t *dp;
    uint8_t *sp;
    memset(out, 0, 8);
    for (i = 0; i < 64; i++) {
        idx = des_pc2_tab_5880[i];
        if (idx != 0xff) {
            sp = in + (idx >> 3);
            dp = out + (i >> 3);
            des_permute_move_bit(sp, idx & 7, dp, i & 7);
        }
    }
}

void des_permute_move_bit(uint8_t *src, uint8_t sbit, uint8_t *dst, uint8_t dbit)
{
    uint8_t m1 = 0x80 >> sbit;
    uint8_t m2 = 0x80 >> dbit;
    if (((*src & m1) && !(*dst & m2)) || (!(*src & m1) && (*dst & m2)))
        *dst ^= m2;
}

/* shl32_with_delay: a shl32 routine between des routines -- the ROM places it here (link order kept) */

void shl32_with_delay(uint8_t *b)
{
    b[3] &= 0xf0;
    b[3] |= b[0] >> 4;
    b[3] &= 0xf8;
    b[0] = (b[0] << 1) | (b[1] >> 7);
    b[1] = (b[1] << 1) | (b[2] >> 7);
    b[2] = (b[2] << 1) | (b[3] >> 7);
    b[3] <<= 1;
}

uint8_t des_byte_parity_bit(uint8_t x)
{
    x ^= x >> 4;
    x ^= x >> 2;
    x ^= x >> 1;
    return x & 1;
}

uint8_t des_key_check_odd_parity(uint8_t *key)
{
    uint16_t i;
    for (i = 0; i < 8; i++) {
        if (des_byte_parity_bit(key[i]) == 0)
            return 0;
    }
    return 1;
}

int des_key_schedule(uint8_t *key, struct des_ks *ks)
{
    uint8_t cd[8];
    uint8_t kb[8];
    uint16_t i;
    des_key_permute_pc1(key, cd);
    for (i = 0; i < 16; i++) {
        if (i == 0 || i == 1 || i == 8 || i == 15) {
            shl32_with_delay(cd);
            shl32_with_delay(cd + 4);
        } else {
            shl32_with_delay(cd);
            shl32_with_delay(cd + 4);
            shl32_with_delay(cd);
            shl32_with_delay(cd + 4);
        }
        des_key_permute_pc2(cd, kb);
        wdog_strobe();
        ks[i].a = 0L;
        ks[i].b = 0L;
        ks[i].a |= (uint32_t)kb[0] << 24;
        ks[i].a |= (uint32_t)kb[1] << 16;
        ks[i].a |= (uint32_t)kb[2] << 8;
        ks[i].a |= (uint32_t)kb[3];
        ks[i].b |= (uint32_t)kb[4] << 24;
        ks[i].b |= (uint32_t)kb[5] << 16;
        ks[i].b |= (uint32_t)kb[6] << 8;
        ks[i].b |= (uint32_t)kb[7];
    }
    if (des_key_check_odd_parity(key))
        return 0;
    return -1;
}

void des_initial_permutation(uint8_t *in, uint8_t *out)
{
    uint32_t l;
    uint32_t r;
    uint32_t t;
    l = *(uint32_t *)in;
    r = *(uint32_t *)(in + 4);
    l = ((l & 0xffUL) << 24) | ((l & 0xff00UL) << 8) | ((l & 0xff0000UL) >> 8) | ((l & 0xff000000UL) >> 24);
    r = ((r & 0xffUL) << 24) | ((r & 0xff00UL) << 8) | ((r & 0xff0000UL) >> 8) | ((r & 0xff000000UL) >> 24);
    t = ((l >> 4) ^ r) & 0x0f0f0f0fUL;
    r ^= t;
    l ^= (t << 4);
    t = ((l >> 16) ^ r) & 0x0000ffffUL;
    r ^= t;
    l ^= (t << 16);
    t = ((r >> 2) ^ l) & 0x33333333UL;
    l ^= t;
    r ^= (t << 2);
    t = ((r >> 8) ^ l) & 0x00ff00ffUL;
    l ^= t;
    r ^= (t << 8);
    t = ((l >> 1) ^ r) & 0x55555555UL;
    r ^= t;
    l ^= (t << 1);
    *(uint32_t *)out = l;
    *(uint32_t *)(out + 4) = r;
}

void des_final_permutation(uint8_t *in, uint8_t *out)
{
    uint32_t l;
    uint32_t r;
    uint32_t t;
    l = *(uint32_t *)in;
    r = *(uint32_t *)(in + 4);
    t = ((l >> 1) ^ r) & 0x55555555UL;
    r ^= t;
    l ^= (t << 1);
    t = ((r >> 8) ^ l) & 0x00ff00ffUL;
    l ^= t;
    r ^= (t << 8);
    t = ((r >> 2) ^ l) & 0x33333333UL;
    l ^= t;
    r ^= (t << 2);
    t = ((l >> 16) ^ r) & 0x0000ffffUL;
    r ^= t;
    l ^= (t << 16);
    t = ((l >> 4) ^ r) & 0x0f0f0f0fUL;
    r ^= t;
    l ^= (t << 4);
    l = ((l & 0xffUL) << 24) | ((l & 0xff00UL) << 8) | ((l & 0xff0000UL) >> 8) | ((l & 0xff000000UL) >> 24);
    r = ((r & 0xffUL) << 24) | ((r & 0xff00UL) << 8) | ((r & 0xff0000UL) >> 8) | ((r & 0xff000000UL) >> 24);
    *(uint32_t *)out = l;
    *(uint32_t *)(out + 4) = r;
}

void des_rounds_encrypt(uint8_t *key, uint8_t *blk)
{
    uint32_t L, R, K0, K1;
    int i;
    uint32_t f, w;
    L = *(uint32_t *)blk;
    R = *(uint32_t *)(blk + 4);
    i = 0;
    do {
        K0 = ((struct des_ks *)key)[i].a;
        K1 = ((struct des_ks *)key)[i++].b;
        w = (R << 3) | (R >> 29);
        f = SPX(des_sp_5700, w ^ K1);
        w = (w >> 4) | (w << 28);
        f |= SPX(des_sp_5600, (K1 >> 8) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5500, (K1 >> 16) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5400, (K1 >> 24) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5300, w ^ K0);
        w >>= 4;
        f |= SPX(des_sp_5200, (K0 >> 8) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5100, (K0 >> 16) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5000, (K0 >> 24) ^ w);
        L ^= f;
        K0 = ((struct des_ks *)key)[i].a;
        K1 = ((struct des_ks *)key)[i++].b;
        w = (L << 3) | (L >> 29);
        f = SPX(des_sp_5700, w ^ K1);
        w = (w >> 4) | (w << 28);
        f |= SPX(des_sp_5600, (K1 >> 8) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5500, (K1 >> 16) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5400, (K1 >> 24) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5300, w ^ K0);
        w >>= 4;
        f |= SPX(des_sp_5200, (K0 >> 8) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5100, (K0 >> 16) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5000, (K0 >> 24) ^ w);
        R ^= f;
    } while (i < 16);
    *(uint32_t *)blk = R;
    *(uint32_t *)(blk + 4) = L;
}

void des_rounds_decrypt(uint8_t *key, uint8_t *blk)
{
    uint32_t L, R, K0, K1;
    int i;
    uint32_t f, w;
    L = *(uint32_t *)blk;
    R = *(uint32_t *)(blk + 4);
    i = 15;
    do {
        K0 = ((struct des_ks *)key)[i].a;
        K1 = ((struct des_ks *)key)[i--].b;
        w = (R << 3) | (R >> 29);
        f = SPX(des_sp_5700, w ^ K1);
        w = (w >> 4) | (w << 28);
        f |= SPX(des_sp_5600, (K1 >> 8) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5500, (K1 >> 16) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5400, (K1 >> 24) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5300, w ^ K0);
        w >>= 4;
        f |= SPX(des_sp_5200, (K0 >> 8) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5100, (K0 >> 16) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5000, (K0 >> 24) ^ w);
        L ^= f;
        K0 = ((struct des_ks *)key)[i].a;
        K1 = ((struct des_ks *)key)[i--].b;
        w = (L << 3) | (L >> 29);
        f = SPX(des_sp_5700, w ^ K1);
        w = (w >> 4) | (w << 28);
        f |= SPX(des_sp_5600, (K1 >> 8) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5500, (K1 >> 16) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5400, (K1 >> 24) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5300, w ^ K0);
        w >>= 4;
        f |= SPX(des_sp_5200, (K0 >> 8) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5100, (K0 >> 16) ^ w);
        w >>= 4;
        f |= SPX(des_sp_5000, (K0 >> 24) ^ w);
        R ^= f;
    } while (i > 0);
    *(uint32_t *)blk = R;
    *(uint32_t *)(blk + 4) = L;
}

void des_encrypt_block(uint8_t *key, uint8_t *in, uint8_t *out)
{
    uint8_t blk[8];
    des_initial_permutation(in, blk);
    des_rounds_encrypt(key, blk);
    des_final_permutation(blk, out);
}

void des_decrypt_block(uint8_t *key, uint8_t *in, uint8_t *out)
{
    uint8_t blk[8];
    des_initial_permutation(in, blk);
    des_rounds_decrypt(key, blk);
    des_final_permutation(blk, out);
}
