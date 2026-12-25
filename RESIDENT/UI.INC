; UI.INC -- ROM addresses the display and user interface code uses that no object of this tree defines
; (resident CONST-pool items, banked addresses without a labelled object, resident addresses without a
; public label).  Included by ABSSYMS.ASM; one object, so the link does not change.
	.public	_rom_u8_2f06
_rom_u8_2f06	.equ	02f06h	; item of the resident CONST pool with no defining object
	.public	_rom_u8_2f1c
_rom_u8_2f1c	.equ	02f1ch	; item of the resident CONST pool with no defining object
