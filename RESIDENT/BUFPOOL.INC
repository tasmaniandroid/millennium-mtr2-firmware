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
	.public	_tab_193e
_tab_193e	.equ	0193eh	; item of the resident CONST pool with no defining object
	.public	_ram_1c3a
_ram_1c3a	.equ	01c3ah	; item of the resident CONST pool with no defining object
	.public	_ram_2448
_ram_2448	.equ	02448h	; item of the resident CONST pool with no defining object
	.public	_ncc_rec_tab_b_ctl_ent
_ncc_rec_tab_b_ctl_ent	.equ	02691h	; item of the resident CONST pool with no defining object
	.public	_ncc_rec_tab_b_count
_ncc_rec_tab_b_count	.equ	02759h	; item of the resident CONST pool with no defining object
	.public	_ncc_rec_tab_a_ctl_ent
_ncc_rec_tab_a_ctl_ent	.equ	0275bh	; item of the resident CONST pool with no defining object
	.public	_ncc_rec_tab_a_end_w
_ncc_rec_tab_a_end_w	.equ	029aah	; item of the resident CONST pool with no defining object
	.public	_b03_gap_6312
_b03_gap_6312	.equ	06312h	; banked address with no labelled object at it
