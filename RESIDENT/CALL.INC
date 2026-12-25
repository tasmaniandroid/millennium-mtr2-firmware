; CALL.INC -- ROM addresses the call processing code uses that no object of this tree defines
; (resident CONST-pool items, banked addresses without a labelled object, resident addresses without a
; public label).  Included by ABSSYMS.ASM; one object, so the link does not change.
	.public	_event_ring_phys_base_01c5
_event_ring_phys_base_01c5	.equ	001c5h	; RAM/ROM address with no public label in RESIDENT\
	.public	_v_2f3e
_v_2f3e	.equ	02f3eh	; item of the resident CONST pool with no defining object
	.public	_step_tab
_step_tab	.equ	031e8h	; item of the resident CONST pool with no defining object
	.public	X5b70
X5b70	.equ	05b70h	; banked address with no labelled object at it
	.public	_X5b70
_X5b70	.equ	05b70h	; banked address with no labelled object at it
	.public	X5c0c
X5c0c	.equ	05c0ch	; banked address with no labelled object at it
	.public	_X5c0c
_X5c0c	.equ	05c0ch	; banked address with no labelled object at it
	.public	_b03_gap_5f67
_b03_gap_5f67	.equ	05f67h	; banked address with no labelled object at it
