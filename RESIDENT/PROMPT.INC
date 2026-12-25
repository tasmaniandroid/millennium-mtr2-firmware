; PROMPT.INC -- ROM addresses the speech prompts code uses that no object of this tree defines
; (resident CONST-pool items, banked addresses without a labelled object, resident addresses without a
; public label).  Included by ABSSYMS.ASM; one object, so the link does not change.
	.public	_m66_tbl_5001
_m66_tbl_5001	.equ	05001h	; banked address with no labelled object at it
	.public	_m63_prompt_tbl_5b3b
_m63_prompt_tbl_5b3b	.equ	05b3bh	; banked address with no labelled object at it
