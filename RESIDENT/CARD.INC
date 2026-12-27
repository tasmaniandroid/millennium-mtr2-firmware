; CARD.INC -- ROM addresses the card reader / smart card code uses that no object of this tree defines
; (resident CONST-pool items, banked addresses without a labelled object, resident addresses without a
; public label).  Included by ABSSYMS.ASM; one object, so the link does not change.
	.public	X780c
X780c	.equ	0780ch	; banked address with no labelled object at it
	.public	_X780c
_X780c	.equ	0780ch	; banked address with no labelled object at it
