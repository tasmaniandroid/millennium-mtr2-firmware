/* CRFMSGLN.C -- Craft message line copy.
 * 1 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CRAFT.H"
#include "CRFMSGLN.H"

#include <STRING.H>

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void craft_msg_lines_copy(uint8_t lang, uint16_t idx, uint8_t *dst);

/* craft_msg_en @ 18:5000-5c58: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const char craft_msg_en[79][40] = {
    "Enter PIN:     \270\270\270\270\270\267=FIX,*=SAVE,#=STOP ",   /* 0 */
    "Please use key now  & open the terminal ",   /* 1 */
    "  Maintenance mode  *   Please wait    *",   /* 2 */
    "Enter op code:   \270\270\270\267=FIX,*=SAVE,#=STOP ",   /* 3 */
    "Not a valid opcode        Try again     ",   /* 4 */
    "Last code not saved Maximum of 8 codes  ",   /* 5 */
    "Use *=MENU,#=INSTALLor dial item number ",   /* 6 */
    "Not installed       Use # to INSTALL    ",   /* 7 */
    "Menu selection:  \270\270\270\267 = FIX             ",   /* 8 */
    "Not a valid menu    item. Try again     ",   /* 9 */
    "C.O.  line check    Go offhook          ",   /* 10 */
    "Checking C.O.       connection          ",   /* 11 */
    "Go back onhook                          ",   /* 12 */
    "   \270\270\270-\270\270\270-\270\270\270\270     Enter line tel. num ",   /* 13 */
    "   XXX-XXX-XXXX      Use \267= FIX, *= SAVE",   /* 14 */
    "                      Enter ALL digits  ",   /* 15 */
    "   \270\270\270\270\270\270\270\270\270\270       Enter serial number ",   /* 16 */
    "                    Enter NCC tel.number",   /* 17 */
    "Answer detect check Go offhook          ",   /* 18 */
    "Checking answer     detection           ",   /* 19 */
    "Press * to start NCC     download       ",   /* 20 */
    "*   Please wait    *                    ",   /* 21 */
    "                    Fix Number?  *=Y,#=N",   /* 22 */
    "Download in progress*   Please wait    *",   /* 23 */
    "Go offhook,press allbuttons, then onhook",   /* 24 */
    "Card reader problem Check for blockage  ",   /* 25 */
    "Sensor error. Try   cleaning or replace ",   /* 26 */
    "Clean and try again May need replacement",   /* 27 */
    "Install is complete  close terminal now ",   /* 28 */
    "227.Check cardreaderUse 1= DO IT, *=NEXT",   /* 29 */
    "546. Check C.O. lineUse 1= DO IT, *=NEXT",   /* 30 */
    "347. Check display  Use 1= DO IT, *=NEXT",   /* 31 */
    "539. Check dialpad  Use 1= DO IT, *=NEXT",   /* 32 */
    "225.Make/Answer callUse 1= DO IT, *=NEXT",   /* 33 */
    "835.Show tel. numberUse 1= DO IT, *=NEXT",   /* 34 */
    "                    To continue, press *",   /* 35 */
    "622. Show NCC numberUse 1= DO IT, *=NEXT",   /* 36 */
    "673. Enter op codes Use 1= DO IT, *=NEXT",   /* 37 */
    "369. Force download Use 1= DO IT, *=NEXT",   /* 38 */
    "732. Call records   Use 1= DO IT, *=NEXT",   /* 39 */
    "Call records presentPress * for NCC call",   /* 40 */
    "No call records     To continue, press *",   /* 41 */
    "688. Out of service Use 1= DO IT, *=NEXT",   /* 42 */
    "Press 1=card reader 2=coin, 3=whole set ",   /* 43 */
    "Message activated   Op code sent to NCC ",   /* 44 */
    "274. VFD brightness Use 1= DO IT, *=NEXT",   /* 45 */
    "Choose level: 1=100%2 = 75%, 3 = 50%    ",   /* 46 */
    "636. Check memory   Use 1= DO IT, *=NEXT",   /* 47 */
    "Completed:          To continue, press *",   /* 48 */
    "Failed:             Press * to try again",   /* 49 */
    "349. Fix tel. numberUse 1= DO IT, #=BACK",   /* 50 */
    "                    Go onhook when done ",   /* 51 */
    "Deposit a           calibration coin    ",   /* 52 */
    "Deposit a coin      to test escrow unit ",   /* 53 */
    "264. Check coin unitUse 1= DO IT, *=NEXT",   /* 54 */
    "Not a valid PIN     Access denied       ",   /* 55 */
    "Memory errors       Attempting reboot   ",   /* 56 */
    "737. Fix string     Use 1= DO IT, #=BACK",   /* 57 */
    "                     Use \267= FIX, *= SAVE",   /* 58 */
    "362. Fix NCC number Use 1= DO IT, #=BACK",   /* 59 */
    "                    Enter predial string",   /* 60 */
    "728.Check Smart CardUse 1= DO IT, *=NEXT",   /* 61 */
    "  Please insert a        smart card     ",   /* 62 */
    "Insert a smart card  to start the test  ",   /* 63 */
    "Smard Card Test OkayTo continue, press *",   /* 64 */
    "Smart Card Test FailTo continue, press *",   /* 65 */
    "DO CDR UPLOAD       #-YES *-NO          ",   /* 66 */
    "CDRs UPLOADING      PLEASE WAIT         ",   /* 67 */
    "267.Answer DetectionUse 1= DO IT, *=NEXT",   /* 68 */
    "324. Output debug   Use 1= DO IT, #=BACK",   /* 69 */
    "738. Fix AMP        Use 1= DO IT, #=BACK",   /* 70 */
    "                    Enter AMP string    ",   /* 71 */
    "*   Please wait    *   Testing refund   ",   /* 72 */
    "*   Please wait    * Testing collection ",   /* 73 */
    "398. F/W Version    Use 1= DO IT, *=NEXT",   /* 74 */
    "252. Show alarms    Use 1= DO IT, *=NEXT",   /* 75 */
    "222. Cash box amountUse 1= DO IT, *=NEXT",   /* 76 */
    "Go offhook and      listen to handset   ",   /* 77 */
    "Press * to repeat orgo onhook for menu  ",   /* 78 */
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* craft_msg_fr @ 18:5c58-68b0: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const char craft_msg_fr[79][40] = {
    "Entrez NIP :   \270\270\270\270\270CORR:\267, SAUV:*,FIN:#",   /* 0 */
    "Ouvrir le terminal  \241 l'aide de la cl\246  ",   /* 1 */
    "* Mode maintenance *     Patientez      ",   /* 2 */
    "Entrez code op:  \270\270\270CORR:\267, SAUV:*,FIN:#",   /* 3 */
    "Code d'op\246ration nonvalide. Recommenc\246z ",   /* 4 */
    "Dernier code non    enregistr\246. Max:8   ",   /* 5 */
    "MENU:*, MISE SERV:# ou no option au menu",   /* 6 */
    "Pas pr\247t pour mise  serv. Appuyez sur # ",   /* 7 */
    "Option choisie:  \270\270\270Pour corriger :\267    ",   /* 8 */
    "Option choisie non  valide. Recommencez ",   /* 9 */
    "V\246rif racc au       central. D\246crochez  ",   /* 10 */
    "V\246rif raccordement  au central en cours ",   /* 11 */
    "Raccrochez                              ",   /* 12 */
    "   \270\270\270-\270\270\270-\270\270\270\270     Entrez no du t\246l    ",   /* 13 */
    "   XXX-XXX-XXXX     CORR: \267      SAUV: *",   /* 14 */
    "                    Entrez TOUS chiffres",   /* 15 */
    "   \270\270\270\270\270\270\270\270\270\270       Entrez no de s\246rie  ",   /* 16 */
    "                    Entrez no du CCR    ",   /* 17 */
    "V\246rif superv d\246croch     D\246crochez      ",   /* 18 */
    "V\246rification superv d\246crochage en cours ",   /* 19 */
    "T\246l\246chargement      depuis le CCR: *    ",   /* 20 */
    "*    Patientez     *                    ",   /* 21 */
    "                    Correction? O:*,N:# ",   /* 22 */
    "T\246l\246chargement en   cours.     Patientez",   /* 23 */
    "D\246crochez,app toutestouches, raccrochez ",   /* 24 */
    "Anomalie du lecteur de cartes. Blocage? ",   /* 25 */
    "Anomalie d\246tecteur  Nettoyez ou rempl   ",   /* 26 */
    "Nettoyez et v\246rifiezRempl n\246cessaire?   ",   /* 27 */
    "Pr\247t pour mise serv Refermez le terminal",   /* 28 */
    "227V\246rif lect cartesEx\246c:1,Option suiv:*",   /* 29 */
    "546.V\246rif racc centrEx\246c:1,Option suiv:*",   /* 30 */
    "347. V\246rif affichageEx\246c:1,Option suiv:*",   /* 31 */
    "539. V\246rif clavier  Ex\246c:1,Option suiv:*",   /* 32 */
    "225.Mode d\246p-arriv\246eEx\246c:1,Option suiv:*",   /* 33 */
    "835. Affich no t\246l  Ex\246c:1,Option suiv:*",   /* 34 */
    "                    Pour continuer: *   ",   /* 35 */
    "622. Aff no du CCR  Ex\246c:1,Option suiv:*",   /* 36 */
    "673. Entr\246e codes opEx\246c:1,Option suiv:*",   /* 37 */
    "369. T\246l\246chargement Ex\246c:1,Option suiv:*",   /* 38 */
    "732.Donn\246es communicEx\246c:1,Option suiv:*",   /* 39 */
    "Donn\246es communic:OUIPour appeler CCR: * ",   /* 40 */
    "Donn\246es communic:NONPour continuer: *   ",   /* 41 */
    "688. Mise hors serv Ex\246c:1,Option suiv:*",   /* 42 */
    "Lect cartes:1,Disp \241monnaie:2,Appareil:3",   /* 43 */
    "Commande re\254ue      Code op transmis CCR",   /* 44 */
    "274.Luminosit\246 \246cranEx\246c:1,Option suiv:*",   /* 45 */
    "Choisir niveau:     100%:1 75%:2 50%:3  ",   /* 46 */
    "636. V\246rif m\246moire  Ex\246c:1,Option suiv:*",   /* 47 */
    "Commande ex\246cut\246e-  Pour continuer: *   ",   /* 48 */
    "Commande non ex\246c-  Pour recommencer: * ",   /* 49 */
    "349. Corr  no t\246l   Ex\246c:1,Option pr\246c:#",   /* 50 */
    "                    Raccroch apr\245s v\246rif",   /* 51 */
    "Mettre une          pi\245ce calibr\246e      ",   /* 52 */
    "Mettre une          pi\245ce de monnaie    ",   /* 53 */
    "264.Disp \241 monnaie  Ex\246c:1,Option suiv:*",   /* 54 */
    "NIP non valide      Acces interdit      ",   /* 55 */
    "Anomalie m\246moire    R\246initialis en cours",   /* 56 */
    "737. Fix string     Use 1= DO IT, #=BACK",   /* 57 */
    "                    CORR: \267      SAUV: *",   /* 58 */
    "362. Fix NCC number Use 1= DO IT, #=BACK",   /* 59 */
    "                    Enter predial string",   /* 60 */
    "728.Check Smart CardUse 1= DO IT, *=NEXT",   /* 61 */
    "  Please insert a        smart card     ",   /* 62 */
    "Insert a smart card  to start the test  ",   /* 63 */
    "Smard Card Test OkayTo continue, press *",   /* 64 */
    "Smart Card Test FailTo continue, press *",   /* 65 */
    "DO CDR UPLOAD       #-YES *-NO          ",   /* 66 */
    "CDRs UPLOADING      PLEASE WAIT         ",   /* 67 */
    "267. Superv d\246croch Ex\246c:1,Option suiv:*",   /* 68 */
    "324. Output debug   Ex\246c:1,Option pr\246c:#",   /* 69 */
    "738.  Changer le PMAEx\246c:1,Option suiv:*",   /* 70 */
    "                       Entrez le PMA    ",   /* 71 */
    "V\246rif. remboursement     Patientez      ",   /* 72 */
    " V\246rif. collection       Patientez      ",   /* 73 */
    "398. Ver. de Micro  Ex\246c:1,Option suiv:*",   /* 74 */
    "252. Show alarms    Use 1= DO IT, *=NEXT",   /* 75 */
    "222. Cash box amountUse 1= DO IT, *=NEXT",   /* 76 */
    "Go offhook and      listen to handset   ",   /* 77 */
    "Press * to repeat orgo onhook for menu  ",   /* 78 */
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* craft_msg_es @ 18:68b0-7508: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const char craft_msg_es[79][40] = {
    "Ingrese Clave: \270\270\270\270\270\267=CAMB,*=GRAB,#=PARA",   /* 0 */
    "Use la llave ahora yabra el terminal    ",   /* 1 */
    "* Por favor, espere*  El Mantenimiento  ",   /* 2 */
    "Marque cod. Op.: \270\270\270\267=CAMB,*=GRAB,#=PARA",   /* 3 */
    "C\261digo inv\242lido     Por favor Reintente ",   /* 4 */
    "Ultimo cod. no grab\261M\242ximo 8 d\251gitos    ",   /* 5 */
    "Use*=MENU #=INSTALARo marque N\377 de item ",   /* 6 */
    "No instalado        Use # para INSTALAR ",   /* 7 */
    "Menu:            \270\270\270\267 = CAMBIAR         ",   /* 8 */
    "Selecci\261n Inv\242lida  Por favor Reintente ",   /* 9 */
    "Chequeo de l\251nea    Descuelgue Auricular",   /* 10 */
    "Chequeando conexi\261n de l\251nea telef\261nica ",   /* 11 */
    "Cuelgue el Auricular                    ",   /* 12 */
    "   \270\270\270-\270\270\270-\270\270\270\270     Ingrese N\377 Terminal ",   /* 13 */
    "   XXX-XXX-XXXX     Use \267=CAMB, *=GRAB  ",   /* 14 */
    "                    Entre todo el n\256mero",   /* 15 */
    "   \270\270\270\270\270\270\270\270\270\270       Entre N\377 de serial  ",   /* 16 */
    "                    Ingrese N\377 de NCC   ",   /* 17 */
    "Detectando superv.  de l\251nea, descuelgue",   /* 18 */
    "Detectando superv.  de respuesta        ",   /* 19 */
    "Pulse * para iniciarcarga desde NCC     ",   /* 20 */
    "* Espere por favor *                    ",   /* 21 */
    "                    \265Correg.N\377? *=S\251#=No",   /* 22 */
    "Carga en Progreso   * Por favor espere *",   /* 23 */
    "Descuelgue,pres.todatecla, luego cuelgue",   /* 24 */
    "Probl.Lector tarjetaChequear bloqueo    ",   /* 25 */
    "Error en el sensor  Limpiar o replazar  ",   /* 26 */
    "Limpiar y reintentaro reemplazar tarjeta",   /* 27 */
    "Instalaci\261n completacierra el terminal  ",   /* 28 */
    "227.Cheq.Lector tarjUse 1=Cheq.,*=Seguir",   /* 29 */
    "546.Cheq l\251nea Tel  Use 1=Cheq.,*=Seguir",   /* 30 */
    "347.Cheq Display    Use 1=Cheq.,*=Seguir",   /* 31 */
    "539.Cheq Teclas     Use 1=Cheq.,*=Seguir",   /* 32 */
    "225.Llamada prueba  Use 1=Cheq.,*=Seguir",   /* 33 */
    "835.Mostrar N\377 Tel  Use 1=Cheq.,*=Seguir",   /* 34 */
    "                    Para seguir, pulse *",   /* 35 */
    "622.Mostrar N\377 NCC  Use 1=Cheq.,*=Seguir",   /* 36 */
    "673.Marque cod. op. Use 1=Cheq.,*=Seguir",   /* 37 */
    "369.Carga sistema   Use 1=Cheq.,*=Seguir",   /* 38 */
    "732.Env\251a registros Use 1=Cheq.,*=Seguir",   /* 39 */
    "Hay registros       Pulse * llamada NCC ",   /* 40 */
    "No hay registros    Para seguir, pulse *",   /* 41 */
    "688.Parar servicio  Use 1=Hacer,*=Seguir",   /* 42 */
    "Pulse 1=lector tarj.2=moneda, 3=completo",   /* 43 */
    "Mensaje activado    Cod. Oper. Enviado  ",   /* 44 */
    "274.Brillo display  Use 1=Cheq.,*=Seguir",   /* 45 */
    "Elija nivel:        1=100%  2=75%  3=50%",   /* 46 */
    "636.Cheq memoria    Use 1=Cheq.,*=Seguir",   /* 47 */
    "Completado:         Para seguir, pulse *",   /* 48 */
    "Fall\261:              Pulse * y reintente ",   /* 49 */
    "349.Corregir N\377 Tel.1=Proceda, #=Regrese",   /* 50 */
    "                    Colgar al terminar  ",   /* 51 */
    "Deposite moneda paraprobar validador    ",   /* 52 */
    "Deposite moneda paraprobar unidad escrow",   /* 53 */
    "264.Cheq. Moneda    Use 1=Cheq.,*=Seguir",   /* 54 */
    "Clave inv\242lido      Acceso denegado     ",   /* 55 */
    "Error en la memoria Intentando reiniciar",   /* 56 */
    "737.Arregle prefijo 1=Proceda, #=Regrese",   /* 57 */
    "                    Use \267=CAMB, *=GRAB  ",   /* 58 */
    "362.Arreglar N\377 NCC 1=Proceda, #=Regrese",   /* 59 */
    "                    Ingresar prefijo    ",   /* 60 */
    "728.Check Smart CardUse 1= DO IT, *=NEXT",   /* 61 */
    "  Please insert a        smart card     ",   /* 62 */
    "Insert a smart card  to start the test  ",   /* 63 */
    "Smard Card Test OkayTo continue, press *",   /* 64 */
    "Smart Card Test FailTo continue, press *",   /* 65 */
    "DO CDR UPLOAD       #-YES *-NO          ",   /* 66 */
    "CDRs UPLOADING      PLEASE WAIT         ",   /* 67 */
    "267.Cheq. superv.   Use 1=Cheq.,*=Seguir",   /* 68 */
    "324.Depurar datos   1=Proceda, #=Regrese",   /* 69 */
    "738. Fix AMP        Use 1= DO IT, #=BACK",   /* 70 */
    "                    Enter AMP string    ",   /* 71 */
    "*   Please wait    *   Testing refund   ",   /* 72 */
    "*   Please wait    * Testing collection ",   /* 73 */
    "398. F/W Version    Use 1= DO IT, *=NEXT",   /* 74 */
    "252. Show alarms    Use 1= DO IT, *=NEXT",   /* 75 */
    "222. Cash box amountUse 1= DO IT, *=NEXT",   /* 76 */
    "Go offhook and      listen to handset   ",   /* 77 */
    "Press * to repeat orgo onhook for menu  ",   /* 78 */
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* craft_msg_count @ 18:7508-750a: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint16_t craft_msg_count = 79;
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* craft_msg_lang_tbl @ 18:750a-7510: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
uint8_t *craft_msg_lang_tbl[3] = { (uint8_t *)craft_msg_en, (uint8_t *)craft_msg_fr, (uint8_t *)craft_msg_es };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void craft_msg_lines_copy(uint8_t lang, uint16_t idx, uint8_t *dst)
{
    memcpy(dst, craft_msg_lang_tbl[lang] + idx * 2 * 20, 40);
}
