/* PRMFR.C -- French prompt table plus 20x20 entry and bounded range copy helpers.
 * Window 66, logical 5000-6FBB; 2 C function(s).
 */
#include "TYPES.H"
#include "PROMPT.H"
#include "GLOBALS.H"
#include "PRMFR.H"




/* ---- functions this module calls ---- */
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void table_entry_copy_20x20(uint8_t *dst, uint16_t idx);
uint8_t table_range_copy_bounded(int16_t start, int16_t len, uint8_t *dst);

/* prompt_fr_tbl @ 66:5000-6f41: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const struct prompt_tbl prompt_fr_tbl = {
    0x00,
    {
        "Veuillez d\246crocher  ",   /* 0 */
        "                    ",   /* 1 */
        "*  Retirez votre   *",   /* 2 */
        "       carte        ",   /* 3 */
        "Introduisez et      ",   /* 4 */
        "retirez votre carte ",   /* 5 */
        "*  Retirez votre   *",   /* 6 */
        "       carte        ",   /* 7 */
        "Placez bande noire \241",   /* 8 */
        "gauche dans la fente",   /* 9 */
        "Enfoncez la carte et",   /* 10 */
        "\262tez-la rapidement  ",   /* 11 */
        "Bande noire vers    ",   /* 12 */
        "le haut et \242 gauche ",   /* 13 */
        "Carte non accept\246e  ",   /* 14 */
        "Consultez la liste  ",   /* 15 */
        "Date non valide     ",   /* 16 */
        "Utilisez autre carte",   /* 17 */
        "Carte non lisible   ",   /* 18 */
        "Utilisez autre carte",   /* 19 */
        "*    Validation    *",   /* 20 */
        "      en cours      ",   /* 21 */
        "* Veuillez attendre*",   /* 22 */
        "                    ",   /* 23 */
        "  Carte non valide  ",   /* 24 */
        "     Raccrochez     ",   /* 25 */
        "Merci. Maintenant   ",   /* 26 */
        "faites le num\246ro    ",   /* 27 */
        "Faites le num\246ro    ",   /* 28 */
        "                    ",   /* 29 */
        "                    ",   /* 30 */
        "Pour corriger: \267    ",   /* 31 */
        "Num\246ro compos\246:     ",   /* 32 */
        "                    ",   /* 33 */
        "Entrez votre NIP    ",   /* 34 */
        "        \270\270\270\270        ",   /* 35 */
        "Vous pouvez faire   ",   /* 36 */
        "l'appel suivant     ",   /* 37 */
        "Entrez no carte ou  ",   /* 38 */
        "attendez t\246l\246phonste",   /* 39 */
        "Essayez autre touche",   /* 40 */
        "ou faites le num\246ro ",   /* 41 */
        "Pour faire un autre ",   /* 42 */
        "appel appuyez sur \267 ",   /* 43 */
        "Pour autre appel : \267",   /* 44 */
        "                    ",   /* 45 */
        "Aucuns frais pour   ",   /* 46 */
        "le dernier appel    ",   /* 47 */
        "  Raccrochez puis   ",   /* 48 */
        "    recommencez     ",   /* 49 */
        "Raccrochez          ",   /* 50 */
        "                    ",   /* 51 */
        "   appels maximum   ",   /* 52 */
        "Raccrochez          ",   /* 53 */
        "Vs ne pouvez obtenir",   /* 54 */
        "ce no. Appuyez sur \267",   /* 55 */
        "                    ",   /* 56 */
        "*  en d\246rangement  *",   /* 57 */
        "  Cartes Seulement  ",   /* 58 */
        "                    ",   /* 59 */
        "  Pi\245ces Seulement  ",   /* 60 */
        "                    ",   /* 61 */
        "Vous avez un appel  ",   /* 62 */
        "      R\246pondez      ",   /* 63 */
        "Veuillez attendre   ",   /* 64 */
        "Maintenance en cours",   /* 65 */
        "                    ",   /* 66 */
        "Erreur. Pour corr:\267 ",   /* 67 */
        "Carte t\246l\246phonique  ",   /* 68 */
        " ne fonctionne pas  ",   /* 69 */
        "* ALARME TRANSMISE *",   /* 70 */
        "   BOITIER OUVERT   ",   /* 71 */
        "Ins\246rez et retirez  ",   /* 72 */
        "carte OU composez no",   /* 73 */
        "Utilisez une carte  ",   /* 74 */
        "ou mettez           ",   /* 75 */
        "Veuillez            ",   /* 76 */
        "Mettre              ",   /* 77 */
        "Cr\246dit:             ",   /* 78 */
        "Mettez              ",   /* 79 */
        "Faites appel suivant",   /* 80 */
        "Cr\246dit:             ",   /* 81 */
        "Il reste:       sec ",   /* 82 */
        "Pour cont:          ",   /* 83 */
        "Vous avez           ",   /* 84 */
        "pour appeler: \267     ",   /* 85 */
        "Ins\246rez votre carte ",   /* 86 */
        "ou attendez le co\257t ",   /* 87 */
        "Trop de petite      ",   /* 88 */
        "monnaie. Recommencez",   /* 89 */
        "En d\246rangement. Ne  ",   /* 90 */
        "mettez plus d'argent",   /* 91 */
        "Merci de choisir    ",   /* 92 */
        "                    ",   /* 93 */
        "     Carte sans     ",   /* 94 */
        "acc\245s \241 ce r\246seau   ",   /* 95 */
        "Probl\246me temporaire ",   /* 96 */
        " Utilizer une carte ",   /* 97 */
        "Probl\246me temporaire ",   /* 98 */
        "    Recommencez     ",   /* 99 */
        "Frais hors capaciter",   /* 100 */
        " Usage de carte SVP ",   /* 101 */
        "  Carte non valide  ",   /* 102 */
        "     Raccrochez     ",   /* 103 */
        "  Carte non valide  ",   /* 104 */
        "     Raccrochez     ",   /* 105 */
        "  Carte non valide  ",   /* 106 */
        "     Raccrochez     ",   /* 107 */
        "  Carte non valide  ",   /* 108 */
        "     Raccrochez     ",   /* 109 */
        "  Carte non valide  ",   /* 110 */
        "     Raccrochez     ",   /* 111 */
        "Vs ne pouvez obtenir",   /* 112 */
        "ce no. Appuyez sur \267",   /* 113 */
        "Ins\246rez votre carte ",   /* 114 */
        "ou composez le no   ",   /* 115 */
        "Ins\246rez votre carte ",   /* 116 */
        "sous le clavier     ",   /* 117 */
        "V\246rifiez si la carte",   /* 118 */
        "  est bien orient\246e ",   /* 119 */
        "Ins\246rez votre carte ",   /* 120 */
        "compl\245tement S.V.P. ",   /* 121 */
        "Ins\246rez votre carte ",   /* 122 */
        "ou d\246posez          ",   /* 123 */
        "Ins\246rez votre carte ",   /* 124 */
        "ou attendez le co\257t ",   /* 125 */
        "Cr\246dit insuffisant  ",   /* 126 */
        "sur votre carte     ",   /* 127 */
        "Composez le num\246ro  ",   /* 128 */
        "Cr\246dit:             ",   /* 129 */
        "Ll reste         sec",   /* 130 */
        "Ins\246rez autre carte ",   /* 131 */
        "Cr\246dit:             ",   /* 132 */
        "Retirez votre carte ",   /* 133 */
        "Frais base          ",   /* 134 */
        "Frais addit         ",   /* 135 */
        "R\246seau choisi refuse",   /* 136 */
        "ce type de paiement ",   /* 137 */
        " Service restreint  ",   /* 138 */
        "                    ",   /* 139 */
        " Services D'urgence,",   /* 140 */
        " T\246l\246phoniste Seul  ",   /* 141 */
        "Cr\246dit:             ",   /* 142 */
        "pour appeler: \267     ",   /* 143 */
        "Connectez \246quipement",   /* 144 */
        "et faire appel      ",   /* 145 */
        "                    ",   /* 146 */
        "Connexion rompue    ",   /* 147 */
        "                    ",   /* 148 */
        "     Raccrochez     ",   /* 149 */
        "                    ",   /* 150 */
        "Prise donn\246es active",   /* 151 */
        "Ins\246rez vorte carte ",   /* 152 */
        "                    ",   /* 153 */
        "Please lift receiver",   /* 154 */
        "     off hook       ",   /* 155 */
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
        "Prem.     min       ",   /* 342 */
        "Suppl     min       ",   /* 343 */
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
        "JavFevMarAvrMaiJun  ",   /* 398 */
        "JulAouSepOctNovDec  ",   /* 399 */
    }
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void table_entry_copy_20x20(uint8_t *dst, uint16_t idx)
{
    memcpy(dst, m66_tbl_5001 + idx * 20, 20);
}

uint8_t table_range_copy_bounded(int16_t start, int16_t len, uint8_t *dst)
{
    uint8_t ok;
    if (0x1f41 >= start + len) {
        memcpy(dst, (uint8_t *)(start + 0x5000), len);
        ok = 1;
    } else
        ok = 0;
    return ok;
}
