; CARD.INC -- ROM addresses the card reader / smart card code uses that no object of this tree defines
; (resident CONST-pool items, banked addresses without a labelled object, resident addresses without a
; public label).  Included by ABSSYMS.ASM; one object, so the link does not change.
	.public	_card_bit_mask_tbl
_card_bit_mask_tbl	.equ	02f4eh	; item of the resident CONST pool with no defining object
	.public	_card_unit_weight
_card_unit_weight	.equ	02f56h	; item of the resident CONST pool with no defining object
	.public	_card_mult_lut
_card_mult_lut	.equ	02f60h	; item of the resident CONST pool with no defining object
	.public	X780c
X780c	.equ	0780ch	; banked address with no labelled object at it
	.public	_X780c
_X780c	.equ	0780ch	; banked address with no labelled object at it
