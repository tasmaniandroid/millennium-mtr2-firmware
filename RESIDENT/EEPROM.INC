; EEPROM.INC -- ROM addresses the configuration code uses that no object of this tree defines
; (resident CONST-pool items, banked addresses without a labelled object, resident addresses without a
; public label).  Included by ABSSYMS.ASM; one object, so the link does not change.
	.public	_vfd_bringup_msg_a
_vfd_bringup_msg_a	.equ	01930h	; item of the resident CONST pool with no defining object
	.public	_vfd_bringup_msg_b
_vfd_bringup_msg_b	.equ	01937h	; item of the resident CONST pool with no defining object
	.public	_vfd_bringup_msg_b_end
_vfd_bringup_msg_b_end	.equ	0193eh	; item of the resident CONST pool with no defining object
	.public	_ncc_audit_default_rows
_ncc_audit_default_rows	.equ	0194ah	; item of the resident CONST pool with no defining object
	.public	_tbl_194a
_tbl_194a	.equ	0194ah	; item of the resident CONST pool with no defining object
	.public	_tbl_1953
_tbl_1953	.equ	01953h	; item of the resident CONST pool with no defining object
	.public	_tbl_195c
_tbl_195c	.equ	0195ch	; item of the resident CONST pool with no defining object
	.public	_tbl_1977
_tbl_1977	.equ	01977h	; item of the resident CONST pool with no defining object
	.public	_tbl_1989
_tbl_1989	.equ	01989h	; item of the resident CONST pool with no defining object
	.public	_ncc_rec_tab_b
_ncc_rec_tab_b	.equ	02691h	; item of the resident CONST pool with no defining object
	.public	_ncc_rec_tab_a
_ncc_rec_tab_a	.equ	0275bh	; item of the resident CONST pool with no defining object
	.public	_config_tbl_2f64
_config_tbl_2f64	.equ	02f64h	; item of the resident CONST pool with no defining object
	.public	_cfg_tbl_2f66
_cfg_tbl_2f66	.equ	02f66h	; item of the resident CONST pool with no defining object
	.public	_config_sel_limit_2f6a
_config_sel_limit_2f6a	.equ	02f6ah	; item of the resident CONST pool with no defining object
	.public	_cfg_tbl_2f6b
_cfg_tbl_2f6b	.equ	02f6bh	; item of the resident CONST pool with no defining object
	.public	_config_tbl_2f7b
_config_tbl_2f7b	.equ	02f7bh	; item of the resident CONST pool with no defining object
	.public	X7a3a
X7a3a	.equ	07a3ah	; banked address with no labelled object at it
	.public	_X7a3a
_X7a3a	.equ	07a3ah	; banked address with no labelled object at it
