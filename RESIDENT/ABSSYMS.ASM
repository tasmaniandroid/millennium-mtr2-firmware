; ABSSYMS.ASM -- absolute addresses of the symbols no object of this tree defines.
;   RAM      : the fixed-address RAM cells (the ROM keeps no RAM image; every cell is named in INCLUDE\GLOBALS.H)
;   CONST    : items of the resident CONST pool 0x19E1-0x30F2 that no object defines
;   stubs    : far-call stubs whose target has no label
	.z180
; ROM-side equates, one file per subsystem:
	.include	"RESIDENT\BUFPOOL.INC"
	.include	"RESIDENT\CALL.INC"
	.include	"RESIDENT\CDR.INC"
	.include	"RESIDENT\KERNEL.INC"
	.include	"RESIDENT\MISC.INC"
	.include	"RESIDENT\NVSTORE.INC"
	.include	"RESIDENT\PROMPT.INC"
	.public	_sys_stack_top
_sys_stack_top	.equ	0cfc8h	; RAM
	.end
