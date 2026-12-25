/* PRMES.C -- Spanish prompt table plus table entry/range copy helpers.
 * Window 69, logical 5000-6FE5; 2 C function(s).
 */
#include "TYPES.H"
#include "PROMPT.H"
#include "GLOBALS.H"




/* ---- functions this module calls ---- */
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void table_entry_copy_20x20_b69(uint8_t *dst, uint16_t idx);
uint8_t table_range_copy_bounded_b69(int16_t start, int16_t len, uint8_t *dst);

/* prompt_es_tbl @ 69:5000-6f41: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const struct prompt_tbl prompt_es_tbl = {
    0x00,
    {
        "Levante el receptor ",   /* 0 */
        "                    ",   /* 1 */
        "*Recoja su tarjeta *",   /* 2 */
        "     por favor      ",   /* 3 */
        "Inserte y recoja su ",   /* 4 */
        "tarjeta   por favor ",   /* 5 */
        "*Recoja su tarjeta *",   /* 6 */
        "     por favor      ",   /* 7 */
        "Inserte en la ranura",   /* 8 */
        "Tira a la izquierda ",   /* 9 */
        "Inserte completa    ",   /* 10 */
        "recojala rapido     ",   /* 11 */
        "Inserte cara abajo  ",   /* 12 */
        "Tira a la izquierda ",   /* 13 */
        "Tarjeta no aceptada ",   /* 14 */
        "Vea la lista        ",   /* 15 */
        "Expirada o avanzada ",   /* 16 */
        "Use otra tarjeta    ",   /* 17 */
        "No se lee la tarjeta",   /* 18 */
        "Use otra tarjeta    ",   /* 19 */
        "*    Validez en    *",   /* 20 */
        "      progreso      ",   /* 21 */
        "*      Espere      *",   /* 22 */
        "      por favor     ",   /* 23 */
        "Tarjeta no es valida",   /* 24 */
        "Por favor cuelgue   ",   /* 25 */
        "*     Gracias     * ",   /* 26 */
        "  Marque el numero  ",   /* 27 */
        "  Marque el numero  ",   /* 28 */
        "     por favor      ",   /* 29 */
        "                    ",   /* 30 */
        "Empuje \267  va cambiar",   /* 31 */
        "Llamando:           ",   /* 32 */
        "                    ",   /* 33 */
        "Marque la clave     ",   /* 34 */
        "        \270\270\270\270        ",   /* 35 */
        " Marque la siguente ",   /* 36 */
        "      llamada       ",   /* 37 */
        "Marque no de tarjeta",   /* 38 */
        "o espere el operador",   /* 39 */
        "Boton esta en blanco",   /* 40 */
        "marque o use otro   ",   /* 41 */
        "Para hacer otra     ",   /* 42 */
        "llamada   empuje \267  ",   /* 43 */
        "Para otra llamada: \267",   /* 44 */
        "                    ",   /* 45 */
        "*No se cobro por la*",   /* 46 */
        "   ultima llamada   ",   /* 47 */
        "  Por favor cuelge  ",   /* 48 */
        " y empiece otra vez ",   /* 49 */
        "Por favor cuelge    ",   /* 50 */
        "                    ",   /* 51 */
        "   se permiten      ",   /* 52 */
        "Empiece otra vez    ",   /* 53 */
        "No hay accesso para ",   /* 54 */
        "ese numero  Use \267   ",   /* 55 */
        "                    ",   /* 56 */
        "*Afuera de servicio*",   /* 57 */
        "Servicio con targeta",   /* 58 */
        "     \256nicamente     ",   /* 59 */
        "Servicio con monedas",   /* 60 */
        "     \256nicamente     ",   /* 61 */
        "**    Sonante     **",   /* 62 */
        " Contesta por favor ",   /* 63 */
        " Espere un momento  ",   /* 64 */
        "se empieza de nuevo ",   /* 65 */
        "                    ",   /* 66 */
        "No es valido Use \267  ",   /* 67 */
        "    El telefono     ",   /* 68 */
        "    no trabaja      ",   /* 69 */
        "* SE MANDO ALARMA  *",   /* 70 */
        "*   TAPA ABIERTA   *",   /* 71 */
        "Inserte la tarjeta  ",   /* 72 */
        "o marque el numero  ",   /* 73 */
        "Inserte la tarjeta  ",   /* 74 */
        "o deposite          ",   /* 75 */
        "Por favor           ",   /* 76 */
        "Deposite            ",   /* 77 */
        "Credito:            ",   /* 78 */
        "Deposite:           ",   /* 79 */
        "Marque la proxima   ",   /* 80 */
        "Credito:            ",   /* 81 */
        "Termina en      seg ",   /* 82 */
        "Deposite            ",   /* 83 */
        "Tiempo              ",   /* 84 */
        "Use \267 para proxima  ",   /* 85 */
        "Inserte la tarjeta  ",   /* 86 */
        "o espere el costo   ",   /* 87 */
        "  No siga.  Muchas  ",   /* 88 */
        "   monedas chicas   ",   /* 89 */
        "Problema con monedas",   /* 90 */
        "no se aceptan mas   ",   /* 91 */
        "Gracias por usar    ",   /* 92 */
        "                    ",   /* 93 */
        "Su larga distancia  ",   /* 94 */
        "no permite su carta ",   /* 95 */
        "Su larga distancia  ",   /* 96 */
        "no permite su carta ",   /* 97 */
        "Inserte la tarjeta  ",   /* 98 */
        "o marque el numero  ",   /* 99 */
        "                    ",   /* 100 */
        "                    ",   /* 101 */
        "                    ",   /* 102 */
        "                    ",   /* 103 */
        "                    ",   /* 104 */
        "                    ",   /* 105 */
        "                    ",   /* 106 */
        "                    ",   /* 107 */
        "                    ",   /* 108 */
        "                    ",   /* 109 */
        "                    ",   /* 110 */
        "                    ",   /* 111 */
        "No hay accesso para ",   /* 112 */
        "ese numero  Use \267   ",   /* 113 */
        "Inserte la tarjeta  ",   /* 114 */
        "o marque wl numero  ",   /* 115 */
        "Inserte la tarjeta  ",   /* 116 */
        "en la ranura        ",   /* 117 */
        " Ponga cara opuesta ",   /* 118 */
        "                    ",   /* 119 */
        "Inserte su tarjeta  ",   /* 120 */
        "completamente       ",   /* 121 */
        "Inserte su tarjeta  ",   /* 122 */
        "o deposite          ",   /* 123 */
        "Inserte su tarjeta  ",   /* 124 */
        "o espere el costo   ",   /* 125 */
        "Expirada tarjeta    ",   /* 126 */
        "Use otra tarjeta    ",   /* 127 */
        "Marque el numero    ",   /* 128 */
        "Credito:            ",   /* 129 */
        "Termina en       seg",   /* 130 */
        "Use otra tarjeta    ",   /* 131 */
        "Credito:            ",   /* 132 */
        "Recoja su tarjeta   ",   /* 133 */
        "Coste inicial       ",   /* 134 */
        "Adicional           ",   /* 135 */
        "Esta Cia. no acepta ",   /* 136 */
        "este tipo de pago   ",   /* 137 */
        "Servicio restringido",   /* 138 */
        "                    ",   /* 139 */
        "   Exclusivo para   ",   /* 140 */
        "emergencia-operador ",   /* 141 */
        "Credito:            ",   /* 142 */
        "Use \267 para proxima  ",   /* 143 */
        "Conecte el equipo   ",   /* 144 */
        "e inicie la llamada ",   /* 145 */
        "                    ",   /* 146 */
        "Perdi\261 conexi\261n     ",   /* 147 */
        "                    ",   /* 148 */
        "Cuelgue             ",   /* 149 */
        "                    ",   /* 150 */
        "Enchuf de datos actv",   /* 151 */
        "Inserte su tarjeta  ",   /* 152 */
        "                    ",   /* 153 */
        "                    ",   /* 154 */
        "                    ",   /* 155 */
        "                    ",   /* 156 */
        "                    ",   /* 157 */
        "                    ",   /* 158 */
        "                    ",   /* 159 */
        "                    ",   /* 160 */
        "                    ",   /* 161 */
        "                    ",   /* 162 */
        "                    ",   /* 163 */
        "                    ",   /* 164 */
        "                    ",   /* 165 */
        "                    ",   /* 166 */
        "                    ",   /* 167 */
        "                    ",   /* 168 */
        "                    ",   /* 169 */
        "                    ",   /* 170 */
        "                    ",   /* 171 */
        "                    ",   /* 172 */
        "                    ",   /* 173 */
        "                    ",   /* 174 */
        "                    ",   /* 175 */
        "                    ",   /* 176 */
        "                    ",   /* 177 */
        "                    ",   /* 178 */
        "                    ",   /* 179 */
        "                    ",   /* 180 */
        "                    ",   /* 181 */
        "                    ",   /* 182 */
        "                    ",   /* 183 */
        "                    ",   /* 184 */
        "                    ",   /* 185 */
        "                    ",   /* 186 */
        "                    ",   /* 187 */
        "                    ",   /* 188 */
        "                    ",   /* 189 */
        "                    ",   /* 190 */
        "                    ",   /* 191 */
        "                    ",   /* 192 */
        "                    ",   /* 193 */
        "                    ",   /* 194 */
        "                    ",   /* 195 */
        "                    ",   /* 196 */
        "                    ",   /* 197 */
        "                    ",   /* 198 */
        "                    ",   /* 199 */
        "                    ",   /* 200 */
        "                    ",   /* 201 */
        "                    ",   /* 202 */
        "                    ",   /* 203 */
        "                    ",   /* 204 */
        "                    ",   /* 205 */
        "                    ",   /* 206 */
        "                    ",   /* 207 */
        "                    ",   /* 208 */
        "                    ",   /* 209 */
        "                    ",   /* 210 */
        "                    ",   /* 211 */
        "                    ",   /* 212 */
        "                    ",   /* 213 */
        "                    ",   /* 214 */
        "                    ",   /* 215 */
        "                    ",   /* 216 */
        "                    ",   /* 217 */
        "                    ",   /* 218 */
        "                    ",   /* 219 */
        "                    ",   /* 220 */
        "                    ",   /* 221 */
        "                    ",   /* 222 */
        "                    ",   /* 223 */
        "                    ",   /* 224 */
        "                    ",   /* 225 */
        "                    ",   /* 226 */
        "                    ",   /* 227 */
        "                    ",   /* 228 */
        "                    ",   /* 229 */
        "                    ",   /* 230 */
        "                    ",   /* 231 */
        "                    ",   /* 232 */
        "                    ",   /* 233 */
        "                    ",   /* 234 */
        "                    ",   /* 235 */
        "                    ",   /* 236 */
        "                    ",   /* 237 */
        "                    ",   /* 238 */
        "                    ",   /* 239 */
        "                    ",   /* 240 */
        "                    ",   /* 241 */
        "                    ",   /* 242 */
        "                    ",   /* 243 */
        "                    ",   /* 244 */
        "                    ",   /* 245 */
        "                    ",   /* 246 */
        "                    ",   /* 247 */
        "                    ",   /* 248 */
        "                    ",   /* 249 */
        "                    ",   /* 250 */
        "                    ",   /* 251 */
        "                    ",   /* 252 */
        "                    ",   /* 253 */
        "                    ",   /* 254 */
        "                    ",   /* 255 */
        "                    ",   /* 256 */
        "                    ",   /* 257 */
        "                    ",   /* 258 */
        "                    ",   /* 259 */
        "                    ",   /* 260 */
        "                    ",   /* 261 */
        "                    ",   /* 262 */
        "                    ",   /* 263 */
        "                    ",   /* 264 */
        "                    ",   /* 265 */
        "                    ",   /* 266 */
        "                    ",   /* 267 */
        "                    ",   /* 268 */
        "                    ",   /* 269 */
        "                    ",   /* 270 */
        "                    ",   /* 271 */
        "                    ",   /* 272 */
        "                    ",   /* 273 */
        "                    ",   /* 274 */
        "                    ",   /* 275 */
        "                    ",   /* 276 */
        "                    ",   /* 277 */
        "                    ",   /* 278 */
        "                    ",   /* 279 */
        "                    ",   /* 280 */
        "                    ",   /* 281 */
        "                    ",   /* 282 */
        "                    ",   /* 283 */
        "                    ",   /* 284 */
        "                    ",   /* 285 */
        "                    ",   /* 286 */
        "                    ",   /* 287 */
        "                    ",   /* 288 */
        "                    ",   /* 289 */
        "                    ",   /* 290 */
        "                    ",   /* 291 */
        "                    ",   /* 292 */
        "                    ",   /* 293 */
        "                    ",   /* 294 */
        "                    ",   /* 295 */
        "                    ",   /* 296 */
        "                    ",   /* 297 */
        "                    ",   /* 298 */
        "                    ",   /* 299 */
        "                    ",   /* 300 */
        "                    ",   /* 301 */
        "                    ",   /* 302 */
        "                    ",   /* 303 */
        "                    ",   /* 304 */
        "                    ",   /* 305 */
        "                    ",   /* 306 */
        "                    ",   /* 307 */
        "                    ",   /* 308 */
        "                    ",   /* 309 */
        "                    ",   /* 310 */
        "                    ",   /* 311 */
        "                    ",   /* 312 */
        "                    ",   /* 313 */
        "                    ",   /* 314 */
        "                    ",   /* 315 */
        "                    ",   /* 316 */
        "                    ",   /* 317 */
        "                    ",   /* 318 */
        "                    ",   /* 319 */
        "                    ",   /* 320 */
        "                    ",   /* 321 */
        "                    ",   /* 322 */
        "                    ",   /* 323 */
        "                    ",   /* 324 */
        "                    ",   /* 325 */
        "                    ",   /* 326 */
        "                    ",   /* 327 */
        "                    ",   /* 328 */
        "                    ",   /* 329 */
        "                    ",   /* 330 */
        "                    ",   /* 331 */
        "                    ",   /* 332 */
        "                    ",   /* 333 */
        "                    ",   /* 334 */
        "                    ",   /* 335 */
        "                    ",   /* 336 */
        "                    ",   /* 337 */
        "                    ",   /* 338 */
        "                    ",   /* 339 */
        "                    ",   /* 340 */
        "                    ",   /* 341 */
        "Prim.     min       ",   /* 342 */
        "Extra     min       ",   /* 343 */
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
        "                    ",   /* 388 */
        "                    ",   /* 389 */
        "                    ",   /* 390 */
        "                    ",   /* 391 */
        "                    ",   /* 392 */
        "                    ",   /* 393 */
        "                    ",   /* 394 */
        "                    ",   /* 395 */
        "                    ",   /* 396 */
        "                    ",   /* 397 */
        "EneFebMarAbrMayJun  ",   /* 398 */
        "JulAgoSepOctNovDic  ",   /* 399 */
    }
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void table_entry_copy_20x20_b69(uint8_t *dst, uint16_t idx)
{
    memcpy(dst, m66_tbl_5001 + idx * 20, 20);
}

uint8_t table_range_copy_bounded_b69(int16_t start, int16_t len, uint8_t *dst)
{
    uint8_t ok;
    if (0x1f41 >= start + len) {
        memcpy(dst, (uint8_t *)(start + 0x5000), len);
        ok = 1;
    } else
        ok = 0;
    return ok;
}
