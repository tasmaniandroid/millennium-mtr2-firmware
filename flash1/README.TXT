README.TXT -- FW 2.12 NLA1X05 second chip (FLASH1.BIN, sha256 5aa523bd75521b1e...), native tree

The chip (524,288 B) holds two self-contained Z180 programs, each built by ONE native SLINK link at logical 0000,
a 514-byte record table and erase fill (0FFh):

  3F000-3F201  record table   REC\RECORDS.ASM (generated: page CRCs of the FLASH0 image + image B)
  40000-41FFF  image A        A\ (4 modules), A.LNK
  50000-57FFF  image B        B\ (17 modules), B.LNK; repeated at 60000

Conventions of this tree (so the DOS build needs no edit of compiler output):
  every C module: #pragma SEG(CONST,CODE) (its pool follows its code) and .equ lines for the Z180 port names it uses

Everything else is 0FFh.  BUILD.BAT builds A.BIN, B.BIN and REC.BIN; the chip is those three laid over 0FFh,
each image cut to its page: the first 0x2000 bytes of A.BIN at 40000; the first 0x8000 bytes of B.BIN at 50000 and again at 60000.
SLINK may emit an image longer than its page (B.BIN runs past 0x8000 with initial-value data the chip does not
hold); only the page goes into the chip.

image A modules (link order):
  A\CRT0.ASM     boot loader entry, stack and memory set-up
  A\INIT.ASM     hardware and MMU initialisation, hand-over to the application or image B
  A\EEPROM.C     EEPROM access
  A\EEPROMCF.C   configuration records in EEPROM

image B modules (link order):
  B\CRT0.ASM     download application entry
  B\LIBPULL.ASM  library pulls for the link
  B\FAR.C        far-call veneers
  B\KERN.ASM     kernel: tasks, timers, interrupts
  B\AGENT.C      download agent (session top level)
  B\VFD.ASM      display driver, low level
  B\VFDC.C       display routines
  B\DISPLAY.C    display messages
  B\PROTO.C      download protocol
  B\ERASE.C      flash erase
  B\XMODEM.ASM   XMODEM transfer
  B\STRINGS4.ASM string table
  B\FLASHPRO.ASM flash programming
  B\SESSION.C    download session state
  B\BLOCKS.C     block handling
  B\EEPROM.C     EEPROM access (shared with image A)
  B\EEPROMCF.C   configuration records in EEPROM (shared with image A)
