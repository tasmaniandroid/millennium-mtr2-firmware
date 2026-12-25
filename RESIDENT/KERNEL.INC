; KERNEL.INC -- ROM addresses the kernel, timers, utilities and the resident code code uses that no object of this tree defines
; (resident CONST-pool items, banked addresses without a labelled object, resident addresses without a
; public label).  Included by ABSSYMS.ASM; one object, so the link does not change.
	.public	_ram_0014
_ram_0014	.equ	00014h	; RAM/ROM address with no public label in RESIDENT\
	.public	_k_long60_001b
_k_long60_001b	.equ	0001bh	; RAM/ROM address with no public label in RESIDENT\
	.public	_ram_0024_s
_ram_0024_s	.equ	00024h	; RAM/ROM address with no public label in RESIDENT\
	.public	_digit_tab_00e6
_digit_tab_00e6	.equ	000e6h	; RAM/ROM address with no public label in RESIDENT\
	.public	_month_abbrev_tbl
_month_abbrev_tbl	.equ	0018eh	; RAM/ROM address with no public label in RESIDENT\
	.public	X1ab
X1ab	.equ	001abh	; RAM/ROM address with no public label in RESIDENT\
	.public	_X1ab
_X1ab	.equ	001abh	; RAM/ROM address with no public label in RESIDENT\
	.public	_phys_ring_base
_phys_ring_base	.equ	001b5h	; RAM/ROM address with no public label in RESIDENT\
	.public	_secs_per_day_s
_secs_per_day_s	.equ	0246dh	; item of the resident CONST pool with no defining object
	.public	_rtc_month_len_2473
_rtc_month_len_2473	.equ	02473h	; item of the resident CONST pool with no defining object
	.public	_vfd_glyph_tab
_vfd_glyph_tab	.equ	02f1dh	; item of the resident CONST pool with no defining object
	.public	_nv_store_size
_nv_store_size	.equ	0323ah	; item of the resident CONST pool with no defining object
	.public	X6403
X6403	.equ	06403h	; banked address with no labelled object at it
	.public	_X6403
_X6403	.equ	06403h	; banked address with no labelled object at it
