MTR2 FW 2.11 (NKA1X02) -- source tree
=====================================

FIRMWARE OVERVIEW
  The Nortel Millennium MTR2 payphone controller (Z180 + 512 KB flash, banked through 12 KB windows at logical
  0x5000) runs this firmware. A small resident kernel (RESIDENT\*.ASM: CRT0 start-up, KSCHED cooperative task
  scheduler, KISR interrupt service, KIPC/KTIME/KUTIL kernel services, HEAPTONE tone/heap helpers, SLE4406 and
  INT1BODY drivers) starts at reset in CRT0, initialises the hardware and enters the scheduler loop, which runs the
  tasks listed in the task descriptor table (CONST pool, CPHEAD.C). The application lives in 41 banked windows
  (MODULES\*.C): call handling (CAL*), dialling (DIA*/DTM*), coin hardware (CN*), smartcard and APDU layer
  (CRD*/APD*), the NCC data link and its UART (NCC*/SIO*), display/keypad UI (UI*/VFD*), call detail records (CDR*),
  configuration/EEPROM (CFG*), craft menu (CRF*) and peripherals. Resident code reaches banked code through the
  6-byte far-call entries ("veneers") that SLINK generates at 0x32F2; banked code reaches other banks the same way.
  MAP.TXT lists every module (window, address range, purpose, functions) by subsystem; RAMMAP.TXT lists the RAM cells.

Toolchain required: Softools SC180 1.60d (C compiler, core 2.20), SASM (assembler) and SLINK 2.99b (banking
linker) with DOS4GW.EXE and the kit's SC180.LIB -- other versions change the code or the veneer order.

Build (DOS / dosemu / DOSBox-X, Softools 1.60d kit):
  copy SC180.EXE SASM.EXE SLINK.EXE DOS4GW.EXE SC180.LIB into this directory,
  copy the kit's INCLUDE\*.H into SYSINC\, then run BUILD.BAT. No other step.
  (Feature builds on the mods-2.11 branch: SET MODS=<feature> first; see MODS.TXT. Unset = this reference build.)
  Output: FW.BIN = the complete 512 KB flash image (524,288 bytes, written by SLINK; the erased-flash 0FFh tail
          comes from RESIDENT\ROMFILL.ASM), FW.MAP (banked map), BUILD.LOG, LINK.LOG.
  Reference ROM (FW 2.11 NKA1X02, U2 ST M29F040B, 524,288 B) sha256:
      a0b88b3efcd46c9aa7455a11d4a38686800a7ae1a0b539ecd8981ea44c4e87e6
  Expected FW.BIN sha256 = the same value (the build target is a byte-identical image).

Where edits go: this tree is the source. Edit the modules/headers here and rebuild; keep FW.BIN identical unless a
change is intended (a different declaration order or object grouping moves the veneer table, see NOTES.TXT).

Layout
  RESIDENT\*.ASM      resident code 0x0000-0x0E8E: CRT0, KSCHED, KISR, KIPC, KTIME, KUTIL, HEAPTONE, SLE4406, INT1BODY (hand assembly)
  RESIDENT\ABSSYMS.ASM 53 absolute equates: 53 ROM addresses with no defining object (RESIDENT\*.INC, one per subsystem)
                      (all but the few in NAMES.TXT carry their GLOBALS.H / role name)
  RESIDENT\LIBREFS.ASM reference-only segment pulling the SC180.LIB members the ROM carries ('omit': no bytes)
  RESIDENT\ROMFILL.ASM 0FFh fill after the last window's content (linked last)
  SC180.LIB           runtime library: 0x0E8F-0x192F (helpers, mem/str, heap, strtol) + MMU180 (BANK_CODE 0x324E)
  CONST pool          0x1930-0x324D: CPHEAD + CPMID (const-only objects linked among the banked modules) + tail tables defined at the end of their owner modules (CPT24 closes the pool)
  MODULES\<ROLE>.C     198 C modules: 196 banked modules named by role (glossary below) + RAM8000.C, RAMCELLS.C (not banked); MAP.TXT gives window,
                      range, purpose and functions of each (1657 C functions in ROM order)
  ASM\<ROLE>n.ASI      124 hand-assembly routines, included by their module at their ROM position
  INCLUDE\<MOD>.H     one header per module: the prototypes of the functions <MOD>.C defines, as defined
  INCLUDE\<SUBSYS>.H  one header per subsystem: types, macros and global data (no function prototypes)
  FW.LNK              link order: resident objects, SC180.LIB, banked modules in ROM order, ROMFILL; -R lines
                      bind the extern spellings that differ from the public name (each explained in ALIASES.TXT)

Module name prefixes
  APD  APDU protocol (card command layer)
  AUX  auxiliary device
  BLK  block queues
  BMP  bitmap and bus-lock
  BUF  buffers, rings, chains
  BYT  byte/BCD/endian conversion
  CAL  call engine (state, phase, route, charge)
  CDR  call detail records
  CFG  configuration and EEPROM config block
  CMD  command tables
  CN   coin hardware
  CRC  CRC16 and range helpers
  CRD  smartcard (ASCI0, T=0/T=1, ATR, card ops)
  CRF  craft/installer menu and operations
  DES  DES tables
  DIA  dialling (digits, strings, parse)
  DIG  packed-digit helpers
  DLA  DLA hand-off
  DMA  DMA channels
  DSC  descriptor pool/vtables
  DTM  DTMF
  ERR  error counters
  EVT  events and event log
  FAR  far-bank accessors and wrappers
  HK   hook tables
  HW   hardware and boot (ports, board, CPU setup)
  LIN  line control and line events
  LRC  line record state
  MDM  modem chip
  MSG  UI messages and queue
  NCC  NCC network link
  NV   NV store
  OPC  opcode buffer
  PCH  protocol channels A/B
  PER  peripheral link, queue and tasks
  PLK  protocol link layer (bank 4E)
  PRM  prompt tables (by language)
  PRV  provisioning
  RAT  rates and tariff
  RNG  ring records
  RTC  real-time clock
  SAT  saturating increments
  SIO  serial I/O (ASCI, CSIO)
  SPC  speech
  STA  statistics
  STB  stubs
  SVC  service handles
  SVM  service mode UI
  SWP  card swipe
  TBL  table copy
  TMR  timers
  TRC  trace ring
  UI   user interface (screens, state, tasks)
  UTL  utilities
  VFD  VFD driver
  CARDIO  smartcard byte/bit I/O and region read/write (window 6F)
  CPHEAD, CPMID  the resident CONST pool halves (const-only objects)
  A trailing bank number tells same-role modules in different banks apart: CRDOP5D/CRDOP6C/CRDOP6F, CALEV44,
  FARGET29, FARWRB24, PRMB6C (window 5D/6C/6F, 44, 29, 24, 6C).

Design notes (why the tree is shaped the way it is, SC180 facts, the RAM units): NOTES.TXT.
Names that still carry an address (the generated name floor): NAMES.TXT.
