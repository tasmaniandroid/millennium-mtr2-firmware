/* PRMEN.C -- English prompt table, record copy and region read.
 * Window 63, logical 5B3A-7AF5; 2 C function(s).
 */
#include "TYPES.H"
#include "TCB.H"
#include "SLOTTAB.H"
#include "REC33.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "PCHANREC.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "DESCBLK.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "PMSG.H"
#include "PCHANQ.H"
#include "NVHDR.H"
#include "NCCRECS.H"
#include "NCCPROV.H"
#include "NCCFRAME.H"
#include "DIALTYPE.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "PROMPT.H"
#include "GLOBALS.H"



#include "CPUZ180.H"
#include "PRMEN.H"


struct prompt_tbl;




/* ---- functions this module calls ---- */
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void prompt_en_record_copy(uint8_t *dst, uint16_t idx);
uint8_t prompt_en_region_read(uint16_t off, uint16_t len, uint8_t *dst);

/* prompt_en_tbl @ 63:5b3a-7a7b: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const struct prompt_tbl prompt_en_tbl = {
    0x00,
    {
        "Please lift receiver",   /* 0 */
        "                    ",   /* 1 */
        "*  Please remove   *",   /* 2 */
        "     your card      ",   /* 3 */
        "Please insert and   ",   /* 4 */
        "remove your card    ",   /* 5 */
        "*  Please remove   *",   /* 6 */
        "     your card      ",   /* 7 */
        "Insert card in slot,",   /* 8 */
        "black strip to left ",   /* 9 */
        "Insert entire card  ",   /* 10 */
        "then remove quickly ",   /* 11 */
        "Try card face down  ",   /* 12 */
        "black strip to left ",   /* 13 */
        "Not an accepted card",   /* 14 */
        "See list, try again ",   /* 15 */
        "Expired or too early",   /* 16 */
        "Try a different card",   /* 17 */
        "Cannot read card    ",   /* 18 */
        "Try a different card",   /* 19 */
        "* Card validation  *",   /* 20 */
        "    in progress     ",   /* 21 */
        "*   Please Wait    *",   /* 22 */
        "                    ",   /* 23 */
        "Card is not valid   ",   /* 24 */
        "Please hang up      ",   /* 25 */
        "*    Thank You     *",   /* 26 */
        "  Dial the number   ",   /* 27 */
        "Dial the number     ",   /* 28 */
        "                    ",   /* 29 */
        "                    ",   /* 30 */
        "Press \267 to correct  ",   /* 31 */
        "Calling...          ",   /* 32 */
        "                    ",   /* 33 */
        "Please dial PIN     ",   /* 34 */
        "        \270\270\270\270        ",   /* 35 */
        "Dial your next call ",   /* 36 */
        "                    ",   /* 37 */
        "Enter card number or",   /* 38 */
        " wait for operator  ",   /* 39 */
        "The button is blank ",   /* 40 */
        "Dial or use another ",   /* 41 */
        "To make another call",   /* 42 */
        "press the \267 button  ",   /* 43 */
        "Use \267 for NEXT CALL ",   /* 44 */
        "                    ",   /* 45 */
        "*  No charge for   *",   /* 46 */
        "      last call     ",   /* 47 */
        "   Please hang up   ",   /* 48 */
        "   and start again  ",   /* 49 */
        "   Please hang up   ",   /* 50 */
        "                    ",   /* 51 */
        "   calls permitted  ",   /* 52 */
        "Hang up, begin again",   /* 53 */
        "No access to that   ",   /* 54 */
        "number.  Use \267      ",   /* 55 */
        "                    ",   /* 56 */
        "*  out of service  *",   /* 57 */
        "    CARD SERVICE    ",   /* 58 */
        "        ONLY        ",   /* 59 */
        "    COIN SERVICE    ",   /* 60 */
        "        ONLY        ",   /* 61 */
        "**    Ringing     **",   /* 62 */
        "    Please answer   ",   /* 63 */
        "Please wait a moment",   /* 64 */
        "restarting telephone",   /* 65 */
        "                    ",   /* 66 */
        "Not valid, use \267    ",   /* 67 */
        "Telephony board is  ",   /* 68 */
        "   not responding   ",   /* 69 */
        "*    ALARM SENT    *",   /* 70 */
        "*    COVER OPEN    *",   /* 71 */
        "Insert & remove card",   /* 72 */
        " OR dial the number ",   /* 73 */
        "Insert & remove card",   /* 74 */
        "or deposit          ",   /* 75 */
        "Please              ",   /* 76 */
        "deposit             ",   /* 77 */
        "Balance:            ",   /* 78 */
        "Deposit:            ",   /* 79 */
        "Dial your next call ",   /* 80 */
        "Balance:            ",   /* 81 */
        "Call ends in    sec ",   /* 82 */
        "To continue,        ",   /* 83 */
        "Time for call       ",   /* 84 */
        "Use \267 for NEXT CALL ",   /* 85 */
        "Insert & remove card",   /* 86 */
        "or wait for rating  ",   /* 87 */
        "Can't continue.     ",   /* 88 */
        "Too many small coins",   /* 89 */
        "Coin problem. Can't ",   /* 90 */
        "accept further coins",   /* 91 */
        "Thank you for using ",   /* 92 */
        "                    ",   /* 93 */
        "Selected carrier not",   /* 94 */
        " supported by card  ",   /* 95 */
        "  Can't Rate Call   ",   /* 96 */
        " Use card or retry  ",   /* 97 */
        "Can't Validate Card ",   /* 98 */
        "    Please retry    ",   /* 99 */
        "  High Value Call   ",   /* 100 */
        " Please use a card  ",   /* 101 */
        "Card is not valid   ",   /* 102 */
        "Please hang up      ",   /* 103 */
        "Card is not valid   ",   /* 104 */
        "Please hang up      ",   /* 105 */
        "Card is not valid   ",   /* 106 */
        "Please hang up      ",   /* 107 */
        "Card is not valid   ",   /* 108 */
        "Please hang up      ",   /* 109 */
        "Card is not valid   ",   /* 110 */
        "Please hang up      ",   /* 111 */
        "No access to that   ",   /* 112 */
        "number.   Use \267     ",   /* 113 */
        "Deposit coin, insert",   /* 114 */
        "card or dial number ",   /* 115 */
        "Insert card in slot ",   /* 116 */
        "   under dial pad   ",   /* 117 */
        "Check orientation of",   /* 118 */
        "card, then re-insert",   /* 119 */
        "Please completely   ",   /* 120 */
        "insert your card    ",   /* 121 */
        "Please insert card  ",   /* 122 */
        "or deposit          ",   /* 123 */
        "Please insert card  ",   /* 124 */
        "or wait for rating  ",   /* 125 */
        "Insufficient money  ",   /* 126 */
        "on your card        ",   /* 127 */
        "Dial your number    ",   /* 128 */
        "Credit:             ",   /* 129 */
        "Call ends in    sec ",   /* 130 */
        "Insert a new card   ",   /* 131 */
        "Credit:             ",   /* 132 */
        "Please remove card  ",   /* 133 */
        "Initial rate        ",   /* 134 */
        "Add'l rate          ",   /* 135 */
        "Payment type denied ",   /* 136 */
        "by selected carrier ",   /* 137 */
        " Restricted service ",   /* 138 */
        "                    ",   /* 139 */
        "Emergency & Operator",   /* 140 */
        "    service only    ",   /* 141 */
        "Credit:             ",   /* 142 */
        "Use \267 for NEXT CALL ",   /* 143 */
        "Connect equipment   ",   /* 144 */
        "and start call      ",   /* 145 */
        "                    ",   /* 146 */
        "Lost connection     ",   /* 147 */
        "                    ",   /* 148 */
        "Replace receiver    ",   /* 149 */
        "                    ",   /* 150 */
        "Datajack in service ",   /* 151 */
        "Please insert card  ",   /* 152 */
        "for charge          ",   /* 153 */
        "Please lift receiver",   /* 154 */
        "     off hook       ",   /* 155 */
        "                    ",   /* 156 */
        "                    ",   /* 157 */
        "                    ",   /* 158 */
        "                    ",   /* 159 */
        "select a function   ",   /* 160 */
        "       LOCKED       ",   /* 161 */
        "  You have not set  ",   /* 162 */
        "   a MONDEX code    ",   /* 163 */
        "Your MONDEX card is ",   /* 164 */
        "      UNLOCKED      ",   /* 165 */
        "  to pay Telco fee  ",   /* 166 */
        "   Card Balance:    ",   /* 167 */
        "  Press MONDEX for  ",   /* 168 */
        "     Card Menu      ",   /* 169 */
        "  Press CALL BANK   ",   /* 170 */
        " for MONDEX Banking ",   /* 171 */
        "has now been changed",   /* 172 */
        "From:       To:     ",   /* 173 */
        "You must UNLOCK your",   /* 174 */
        "  card to continue  ",   /* 175 */
        "     Enter your     ",   /* 176 */
        "    MONDEX code     ",   /* 177 */
        "   and press OK:    ",   /* 178 */
        "       WARNING      ",   /* 179 */
        "Your MONDEX code has",   /* 180 */
        "     NOT been set   ",   /* 181 */
        " Enter a NEW MONDEX ",   /* 182 */
        "   code of 4 to 8   ",   /* 183 */
        "digits and press OK:",   /* 184 */
        "  Telco fee:        ",   /* 185 */
        " To confirm please  ",   /* 186 */
        " re-enter the same  ",   /* 187 */
        "  NEW MONDEX code   ",   /* 188 */
        "  NOT been changed  ",   /* 189 */
        "  Your MONDEX code  ",   /* 190 */
        "  has now been set  ",   /* 191 */
        " Please enter your  ",   /* 192 */
        "OLD MONDEX code and ",   /* 193 */
        "press OK to confirm:",   /* 194 */
        " MONDEX Transaction ",   /* 195 */
        "      Transfer      ",   /* 196 */
        "  Receiving phone   ",   /* 197 */
        "     not ready      ",   /* 198 */
        " Ensure receiving   ",   /* 199 */
        " card is inserted   ",   /* 200 */
        "    Checking...     ",   /* 201 */
        "  Enter amount and  ",   /* 202 */
        "      press OK:     ",   /* 203 */
        "  OK to proceed\077    ",   /* 204 */
        "Telco fee was paid  ",   /* 205 */
        "    Transaction     ",   /* 206 */
        "   in progress...   ",   /* 207 */
        "      Incoming      ",   /* 208 */
        "  transaction...    ",   /* 209 */
        "  Select an amount  ",   /* 210 */
        "   shown below or   ",   /* 211 */
        "press OTHER to enter",   /* 212 */
        "   your own amount  ",   /* 213 */
        "  Enter amount or   ",   /* 214 */
        "    select ALL      ",   /* 215 */
        "Transaction complete",   /* 216 */
        " Statement Inquiry  ",   /* 217 */
        "   Cannot display   ",   /* 218 */
        "   currency  (03)   ",   /* 219 */
        "  Transaction log   ",   /* 220 */
        "   is empty  (04)   ",   /* 221 */
        "  Not enough value  ",   /* 222 */
        "   on card  (05)    ",   /* 223 */
        "Exceeds limit  (06) ",   /* 224 */
        "   failed  (xx)     ",   /* 225 */
        "    Currency not    ",   /* 226 */
        "   accepted  (07)   ",   /* 227 */
        "      No spare      ",   /* 228 */
        "     pocket  (08)   ",   /* 229 */
        "  The MONDEX code   ",   /* 230 */
        "    entered is      ",   /* 231 */
        "  incorrect  (10)   ",   /* 232 */
        "   The NEW MONDEX   ",   /* 233 */
        "   codes entered    ",   /* 234 */
        " do not match  (11) ",   /* 235 */
        "   MONDEX card is   ",   /* 236 */
        "  Locked Out  (12)  ",   /* 237 */
        "Code tries exceeded ",   /* 238 */
        " Contact your bank  ",   /* 239 */
        "  Remove your card  ",   /* 240 */
        "  Transaction #     ",   /* 241 */
        "  code entered is   ",   /* 242 */
        "  not allowed  (13) ",   /* 243 */
        "    MONDEX card     ",   /* 244 */
        "   exception log    ",   /* 245 */
        "   is full  (15)    ",   /* 246 */
        "   worn out  (41)   ",   /* 247 */
        "  MONDEX code must  ",   /* 248 */
        "  be 4 to 8 digits  ",   /* 249 */
        "      in length     ",   /* 250 */
        "   Try again later  ",   /* 251 */
        " Card locked  (17)  ",   /* 252 */
        " Transaction failed ",   /* 253 */
        "    MONDEX card     ",   /* 254 */
        " cannot be used for ",   /* 255 */
        "this transaction(44)",   /* 256 */
        "  MONDEX Card Menu  ",   /* 257 */
        "       is not       ",   /* 258 */
        "  responding  (74)  ",   /* 259 */
        "Dial your number or ",   /* 260 */
        "Coin Credit:        ",   /* 261 */
        "  MONDEX functions  ",   /* 262 */
        "   not available    ",   /* 263 */
        "   on this call     ",   /* 264 */
        " New Card Balance:  ",   /* 265 */
        "     General        ",   /* 266 */
        "    error  (xx)     ",   /* 267 */
        "    Card service    ",   /* 268 */
        "  check error  (73) ",   /* 269 */
        "    value  (16)     ",   /* 270 */
        "   Card Balance     ",   /* 271 */
        "                    ",   /* 272 */
        "                    ",   /* 273 */
        "* LOAD YOUR SMART * ",   /* 274 */
        "   * CARD HERE *    ",   /* 275 */
        "  You will need a   ",   /* 276 */
        "credit or debit card",   /* 277 */
        "  AND an ORCA card  ",   /* 278 */
        "   to continue...   ",   /* 279 */
        "     Load Menu      ",   /* 280 */
        " Please swipe your  ",   /* 281 */
        "credit or debit card",   /* 282 */
        " Please enter your  ",   /* 283 */
        "PIN, then press OK: ",   /* 284 */
        "Select an amount or ",   /* 285 */
        "press OTHER to enter",   /* 286 */
        "  your own amount   ",   /* 287 */
        " Enter load amount, ",   /* 288 */
        "   then press OK:   ",   /* 289 */
        " Please insert your ",   /* 290 */
        "     smart card     ",   /* 291 */
        "   Connecting to    ",   /* 292 */
        "   funding system   ",   /* 293 */
        "   Please wait...   ",   /* 294 */
        " Card Authorization ",   /* 295 */
        "    in progress     ",   /* 296 */
        "    Transaction     ",   /* 297 */
        "Transaction Complete",   /* 298 */
        " New Card Balance:  ",   /* 299 */
        "   Please put the   ",   /* 300 */
        "  receiver Onhook   ",   /* 301 */
        " Select LOAD to add ",   /* 302 */
        "    cash to your    ",   /* 303 */
        "     smart card     ",   /* 304 */
        "    ** ERROR **     ",   /* 305 */
        " PIN must be 4 to 8 ",   /* 306 */
        "  digits in length  ",   /* 307 */
        "   Unable to load   ",   /* 308 */
        "     this card      ",   /* 309 */
        "Amount requested is ",   /* 310 */
        "   less than the    ",   /* 311 */
        "Minimum:            ",   /* 312 */
        "   Exceeds limit    ",   /* 313 */
        "Balance:            ",   /* 314 */
        "Unable to connect to",   /* 315 */
        "   funding system   ",   /* 316 */
        " Your funding card  ",   /* 317 */
        " PIN was incorrect  ",   /* 318 */
        "                    ",   /* 319 */
        " Re-enter your PIN  ",   /* 320 */
        "  Your smart card   ",   /* 321 */
        "     is blocked     ",   /* 322 */
        "  No response from  ",   /* 323 */
        "  Invalid Currency  ",   /* 324 */
        "  Try another card  ",   /* 325 */
        "    Card removed    ",   /* 326 */
        "  Cancelling load   ",   /* 327 */
        "Not an accepted card",   /* 328 */
        "Use a different card",   /* 329 */
        "    for loading     ",   /* 330 */
        " Card is not valid  ",   /* 331 */
        "For the load process",   /* 332 */
        " you need a funding ",   /* 333 */
        "card and smart card ",   /* 334 */
        "Press OK to continue",   /* 335 */
        " Please insert and  ",   /* 336 */
        "remove your funding ",   /* 337 */
        " card to start the  ",   /* 338 */
        "    load process    ",   /* 339 */
        "Max load is:        ",   /* 340 */
        "     was denied     ",   /* 341 */
        "First     min       ",   /* 342 */
        "Add'l     min       ",   /* 343 */
        "                    ",   /* 344 */
        "                    ",   /* 345 */
        "                    ",   /* 346 */
        "                    ",   /* 347 */
        "                    ",   /* 348 */
        "                    ",   /* 349 */
        "                    ",   /* 350 */
        "                    ",   /* 351 */
        "                    ",   /* 352 */
        "                    ",   /* 353 */
        "                    ",   /* 354 */
        "                    ",   /* 355 */
        "                    ",   /* 356 */
        "                    ",   /* 357 */
        "                    ",   /* 358 */
        "                    ",   /* 359 */
        "                    ",   /* 360 */
        "                    ",   /* 361 */
        "                    ",   /* 362 */
        "                    ",   /* 363 */
        "                    ",   /* 364 */
        "                    ",   /* 365 */
        "                    ",   /* 366 */
        "                    ",   /* 367 */
        "                    ",   /* 368 */
        "                    ",   /* 369 */
        "                    ",   /* 370 */
        "                    ",   /* 371 */
        "                    ",   /* 372 */
        "                    ",   /* 373 */
        "                    ",   /* 374 */
        "                    ",   /* 375 */
        "                    ",   /* 376 */
        "                    ",   /* 377 */
        "                    ",   /* 378 */
        "                    ",   /* 379 */
        "                    ",   /* 380 */
        "                    ",   /* 381 */
        "                    ",   /* 382 */
        "                    ",   /* 383 */
        "                    ",   /* 384 */
        "                    ",   /* 385 */
        "                    ",   /* 386 */
        "                    ",   /* 387 */
        "Mondex    LOAD FUNDS",   /* 388 */
        "Other     All       ",   /* 389 */
        "Clear     Retry     ",   /* 390 */
        "OK        Cancel    ",   /* 391 */
        "Previous  Quit      ",   /* 392 */
        "Card Menu Next      ",   /* 393 */
        "Call Bank Transfer  ",   /* 394 */
        "ChngCode  Unlock    ",   /* 395 */
        "Set Code  Lock      ",   /* 396 */
        "Card Bal  Statement ",   /* 397 */
        "JanFebMarAprMayJun  ",   /* 398 */
        "JulAugSepOctNovDec  ",   /* 399 */
    }
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void prompt_en_record_copy(uint8_t *dst, uint16_t idx)
{
    memcpy(dst, m63_prompt_tbl_5b3b + idx * 20, 20);
}

uint8_t prompt_en_region_read(uint16_t off, uint16_t len, uint8_t *dst)
{
    uint8_t ok;
    if (0x1f41 >= (int16_t)(off + len)) {
        memcpy(dst, (const uint8_t *)&prompt_en_tbl + off, len);
        ok = 1;
    } else {
        ok = 0;
    }
    return ok;
}
