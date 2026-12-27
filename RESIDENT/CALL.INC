; CALL.INC -- ROM addresses the call processing code uses that no object of this tree defines
; (resident CONST-pool items, banked addresses without a labelled object, resident addresses without a
; public label).  Included by ABSSYMS.ASM; one object, so the link does not change.
	.public	_event_ring_phys_base_01c5
_event_ring_phys_base_01c5	.equ	001c5h	; RAM/ROM address with no public label in RESIDENT\
