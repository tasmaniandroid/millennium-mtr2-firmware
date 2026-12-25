; ABSSYMS.ASM -- absolute addresses of the symbols no object of this tree defines.
;   RAM      : none -- every RAM cell is a C definition in MODULES\RAM8000.C / MODULES\RAMCELLS.C
;   CONST    : items of the resident CONST pool 0x1930-0x324D that no object defines
;   stubs    : far-call stubs whose target has no label
	.z180
; ROM-side equates, one file per subsystem:
	.include	"RESIDENT\BUFPOOL.INC"
	.include	"RESIDENT\CALL.INC"
	.include	"RESIDENT\CARD.INC"
	.include	"RESIDENT\CDR.INC"
	.include	"RESIDENT\CRAFT.INC"
	.include	"RESIDENT\EEPROM.INC"
	.include	"RESIDENT\HW.INC"
	.include	"RESIDENT\KERNEL.INC"
	.include	"RESIDENT\NCC.INC"
	.include	"RESIDENT\PCHAN.INC"
	.include	"RESIDENT\PERIPH.INC"
	.include	"RESIDENT\PROMPT.INC"
	.include	"RESIDENT\UI.INC"
	.end
