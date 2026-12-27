; CDR.INC -- ROM addresses the call records and stats code uses that no object of this tree defines
; (resident CONST-pool items, banked addresses without a labelled object, resident addresses without a
; public label).  Included by ABSSYMS.ASM; one object, so the link does not change.
	.public	_trace_ring_far_recs
_trace_ring_far_recs	.equ	08c80h	; link-time absolute (far-offset)
