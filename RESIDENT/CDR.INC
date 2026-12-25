; CDR.INC -- ROM addresses the call records and stats code uses that no object of this tree defines
; (resident CONST-pool items, banked addresses without a labelled object, resident addresses without a
; public label).  Included by ABSSYMS.ASM; one object, so the link does not change.
	.public	X1c5
X1c5	.equ	001c5h	; RAM/ROM address with no public label in RESIDENT\
	.public	_X1c5
_X1c5	.equ	001c5h	; RAM/ROM address with no public label in RESIDENT\
	.public	X1c7
X1c7	.equ	001c7h	; RAM/ROM address with no public label in RESIDENT\
	.public	_X1c7
_X1c7	.equ	001c7h	; RAM/ROM address with no public label in RESIDENT\
	.public	_secs_per_day
_secs_per_day	.equ	0246dh	; item of the resident CONST pool with no defining object
