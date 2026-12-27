; BUFPOOL.INC -- ROM addresses the buffers and descriptor pools code uses that no object of this tree defines
; (resident CONST-pool items, banked addresses without a labelled object, resident addresses without a
; public label).  Included by ABSSYMS.ASM; one object, so the link does not change.
	.public	_phys_rom_split
_phys_rom_split	.equ	001a3h	; RAM/ROM address with no public label in RESIDENT\
	.public	_phys_ram_base
_phys_ram_base	.equ	001a9h	; RAM/ROM address with no public label in RESIDENT\
	.public	_phys_ram_base_arr
_phys_ram_base_arr	.equ	001a9h	; RAM/ROM address with no public label in RESIDENT\
	.public	_far_phys_base
_far_phys_base	.equ	001adh	; RAM/ROM address with no public label in RESIDENT\
	.public	_phys_base_ram
_phys_base_ram	.equ	001c1h	; RAM/ROM address with no public label in RESIDENT\
	.public	_b03_gap_6312
_b03_gap_6312	.equ	06312h	; banked address with no labelled object at it
