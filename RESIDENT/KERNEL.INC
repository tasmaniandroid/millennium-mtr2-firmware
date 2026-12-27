; KERNEL.INC -- ROM addresses the kernel, timers, utilities and the resident code code uses that no object of this tree defines
; (resident CONST-pool items, banked addresses without a labelled object, resident addresses without a
; public label).  Included by ABSSYMS.ASM; one object, so the link does not change.
	.public	_digit_tab_00e6
_digit_tab_00e6	.equ	000e6h	; RAM/ROM address with no public label in RESIDENT\
	.public	_month_abbrev_tbl
_month_abbrev_tbl	.equ	0018eh	; RAM/ROM address with no public label in RESIDENT\
	.public	_card_rst_high
_card_rst_high	.equ	00de4h	; RAM/ROM address with no public label in RESIDENT\
	.public	_npa_rec_far_tbl
_npa_rec_far_tbl	.equ	08bf8h	; link-time absolute (far-offset)
	.public	_rate_elt_far_tbl
_rate_elt_far_tbl	.equ	09903h	; link-time absolute (far-offset)
