MTR2 FW 2.12 (NLA1X05) -- source tree
=====================================

This tree is the source of the Nortel Millennium MTR2 payphone firmware FW 2.12 (NLA1X05), reconstructed so that the Softools
toolchain of its era rebuilds the flash image byte for byte.  Every module is C (or the resident kernel's hand assembly)
under role names; the documents below are generated from the tree.

FIRMWARE OVERVIEW
  The Nortel Millennium MTR2 payphone controller (Z180, a 512 KB flash banked through 12 KB windows at logical 0x5000) runs
  this firmware.  A resident kernel (RESIDENT\*.ASM: CRT0 start-up, KSCHED cooperative task scheduler, KISR interrupt
  service, KIPC/KTIME/KUTIL kernel services, HEAPTONE tone/heap helpers, SLE4406 and INT1BODY drivers) starts at reset in
  CRT0, initialises the hardware and enters the scheduler loop, which runs the tasks of the task descriptor table (CONST
  pool, RESIDENT\CPHEAD.C).  The application lives in 41 banked windows (MODULES\*.C): call handling (CAL*), dialling
  (DIA*/DTM*), coin hardware (CN*), smartcard and APDU layer (CRD*/APD*), the NCC data link and its UART (NCC*/SIO*),
  display/keypad UI (UI*/VFD*), call detail records (CDR*), configuration/EEPROM (CFG*), craft menu (CRF*) and peripherals
  (PER*).  Resident code reaches banked code through the 6-byte far-call entries ("veneers") that SLINK generates at 0x3197
  (989 of them); banked code reaches other banks the same way.  MAP.TXT lists every module (window, address range,
  purpose, functions) by subsystem; RAMMAP.TXT lists the RAM cells.

Toolchain required: Softools SC180 1.60d (C compiler, core 2.20), SASM (assembler) and SLINK 2.99b (banking linker) with
DOS4GW.EXE and the kit's SC180.LIB.  They come from the Softools kit and are not in this tree; other versions change the
code or the veneer order (NOTES.TXT, Toolchain).

Build (DOS / dosemu / DOSBox-X, Softools 1.60d kit):
  copy SC180.EXE SASM.EXE SLINK.EXE DOS4GW.EXE SC180.LIB into this directory,
  copy the kit's INCLUDE\*.H into SYSINC\, then run BUILD.BAT.  No other step; BUILD.BAT starts from an empty OBJ\.
  Output: FW.BIN = the complete 512 KB flash image (524,288 bytes, written by SLINK; the erased-flash 0FFh tail comes from
          RESIDENT\ROMFILL.ASM), FW.MAP (banked map), BUILD.LOG, LINK.LOG.
  Reference ROM (FW 2.12 (NLA1X05), FLASH0 (the application chip), 524,288 B; the dump itself is not part of this tree)
    sha256:
      4e05f977940f64de917f3921f6e8c2451558a3e2e7a6cda413e7add3205805fb
  Expected FW.BIN sha256 = the same value (the build target is a byte-identical image; the link reports the 92 Warning 184
  explained below and nothing else).
  The second chip (FLASH1, the boot loader and download application) is the tree under flash1\ with its own README.TXT and
  BUILD.BAT; its reference sha256 is 5aa523bd75521b1e6d7bcf9191061b671434ea436a11ae053e5264e6b064144c.

Where edits go: this tree is the source.  Edit the modules/headers here and rebuild; keep FW.BIN identical unless a change
is intended (a different declaration order or object grouping moves the veneer table, see NOTES.TXT).

Versions and branches
  This tree: fw-2.12 (main), tag fw-2.12-nla1x05.
  The other release of the same lineage: fw-2.11, tag fw-2.11-nka1x02-r2 (fw-2.12 is the descendant of fw-2.11);
  the two trees share their module names, headers and conventions, and differ where the firmware does.
  The second chip's tree, flash1\, exists on fw-2.12 only.

Layout
  RESIDENT\*.ASM      resident code 0x0000-0x0F10: CRT0, HEAPTONE, INT1BODY, KIPC, KISR, KSCHED, KTIME, KUTIL, SLE4406 (hand
    assembly)
  RESIDENT\ABSSYMS.ASM absolute equates for ROM addresses no object of the tree defines, one RESIDENT\*.INC per subsystem (7
    files)
  RESIDENT\ROMFILL.ASM 0FFh fill after the last window's content (linked last)
  SC180.LIB           runtime library 0x0F11-0x19E0 (helpers, mem/str, heap, strtol) and MMU180 (0x30F3, banking runtime)
  CONST pool          0x19E1-0x30F2: CPHEAD, CPMID, CPT21 (const-only objects linked among the banked modules) + tail tables
    at the end of their owner modules
  MODULES\<ROLE>.C     194 C modules: 191 banked modules named by role (glossary below) + RAM8000.C, RAMCELLS.C, RESC.C (not
    banked);
                      MAP.TXT gives window, range, purpose and functions of each (1835 functions in ROM order)
  ASM\<ROLE>n.ASI      114 hand-assembly routines, included by their module at their ROM position
  INCLUDE\<MOD>.H     one header per module: the prototypes of the functions <MOD>.C defines, as defined (159 of 217 headers)
  INCLUDE\<SUBSYS>.H  one header per subsystem: types, macros and global data (no function prototypes); GLOBALS.H the RAM
    cells
  FW.LNK              link order: resident objects, SC180.LIB, banked modules in ROM order, ROMFILL; 31 -R lines bind the
    extern
                      spellings that differ from the public name (each explained in ALIASES.TXT)
  The project record (the decisions by window and phase, the tables the generators read) is kept outside this tree.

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

What the ROM forces on the source
  92 Warning 184 at the link (type mismatch between an extern and the public it binds to): each is a declaration shape the
  ROM's bytes require of a caller against another module's definition -- the period idiom of a K&R `f()` declaration (default
  argument promotions) or a second typed shape of one routine; ALIASES.TXT lists the spellings the -R lines of FW.LNK bind
  (12 <x>_alt/_altN shapes, 1 <x>_far own-stub spellings, 7 assembler-level spellings, 1 DUPCOPY second public labels).
  No compiler-floor exception: every routine in the windows is compiled C; the resident kernel is hand assembly by design.

Design notes (why the tree is shaped the way it is, SC180 facts, the RAM units, the link form): NOTES.TXT.
Names that still carry an address (the generated name floor): NAMES.TXT.  Spellings the ROM forces: ALIASES.TXT.
