; NVSTORE.INC -- ROM addresses the non-volatile store code uses that no object of this tree defines
; (resident CONST-pool items, banked addresses without a labelled object, resident addresses without a
; public label).  Included by ABSSYMS.ASM; one object, so the link does not change.
	.public	_nv_chain1_far
_nv_chain1_far	.equ	0e800h	; link-time absolute (far-offset)
	.public	_nv_chain2_far
_nv_chain2_far	.equ	0f000h	; link-time absolute (far-offset)
