; MISC.INC -- ROM addresses the several subsystems code uses that no object of this tree defines
; (resident CONST-pool items, banked addresses without a labelled object, resident addresses without a
; public label).  Included by ABSSYMS.ASM; one object, so the link does not change.
	.public	_alarm_log_far_recs
_alarm_log_far_recs	.equ	0ea40h	; link-time absolute (far-offset)
