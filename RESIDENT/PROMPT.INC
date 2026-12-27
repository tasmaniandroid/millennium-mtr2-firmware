; PROMPT.INC -- ROM addresses the speech prompts code uses that no object of this tree defines
; (resident CONST-pool items, banked addresses without a labelled object, resident addresses without a
; public label).  Included by ABSSYMS.ASM; one object, so the link does not change.
	.public	_prompt_tbl_recs
_prompt_tbl_recs	.equ	05001h	; link-time absolute (absolute)
