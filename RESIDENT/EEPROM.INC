; EEPROM.INC -- ROM addresses the configuration code uses that no object of this tree defines
; (resident CONST-pool items, banked addresses without a labelled object, resident addresses without a
; public label).  Included by ABSSYMS.ASM; one object, so the link does not change.
	.public	X7a3a
X7a3a	.equ	07a3ah	; banked address with no labelled object at it
	.public	_X7a3a
_X7a3a	.equ	07a3ah	; banked address with no labelled object at it
