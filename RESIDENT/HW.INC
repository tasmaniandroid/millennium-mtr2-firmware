; HW.INC -- ROM addresses the hardware code uses that no object of this tree defines
; (resident CONST-pool items, banked addresses without a labelled object, resident addresses without a
; public label).  Included by ABSSYMS.ASM; one object, so the link does not change.
	.public	_ram_0023
_ram_0023	.equ	00023h	; RAM/ROM address with no public label in RESIDENT\
	.public	X508b
X508b	.equ	0508bh	; banked address with no labelled object at it
	.public	_X508b
_X508b	.equ	0508bh	; banked address with no labelled object at it
