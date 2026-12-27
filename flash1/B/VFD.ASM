; VFD.ASM -- from src/flash1/dl_b/dlb_vfd.asm
;==============================================================================================
; dlb_vfd.asm -- "Download Appl 0.95" image: display port leaves and the display strings, logical 1a3d-1ab9
; Placement: CODE between the agent C module (ends 1a3ch) and the display C module (1abah).
; Hand-written assembly: register-passed bytes (L), a count in HL; string pool as data.
;==============================================================================================
	.z180
	.extern	_dl_p42_shadow
;----------------------------------------------------------------------------------------------
; dl_vfd_data_out  (1a3dh, 13 B)  register entry L = byte: latch 42h bits 5,6 low (data select), byte to port 60h
;----------------------------------------------------------------------------------------------
_dl_vfd_data_out::
	ld	a,(_dl_p42_shadow)		; 1a3d
	and	0dfh		; 1a40
	and	0bfh		; 1a42
	out	(42h),a		; 1a44
	out0	(60h),l		; 1a46
	ret		; 1a49
;----------------------------------------------------------------------------------------------
; dl_vfd_cmd_out  (1a4ah, 13 B)  register entry L = byte: latch 42h bit5 high, bit6 low (command select), byte to port 60h
;----------------------------------------------------------------------------------------------
_dl_vfd_cmd_out::
	ld	a,(_dl_p42_shadow)		; 1a4a
	or	20h		; 1a4d
	and	0bfh		; 1a4f
	out	(42h),a		; 1a51
	out0	(60h),l		; 1a53
	ret		; 1a56
;----------------------------------------------------------------------------------------------
; dl_busy_wait  (1a57h, 11 B)  register entry HL = count: ~20-cycle busy loop per count
;----------------------------------------------------------------------------------------------
_dl_busy_wait::
	nop		; 1a57
	push	hl		; 1a58
	pop	hl		; 1a59
	push	hl		; 1a5a
	pop	hl		; 1a5b
	dec	hl		; 1a5c
	ld	a,h		; 1a5d
	or	l		; 1a5e
	jr	nz,_dl_busy_wait		; 1a5f
	ret		; 1a61
;----------------------------------------------------------------------------------------------
; display strings (20 columns, NUL-terminated) and the 4 spinner characters used by the display code at 1b00h+
;----------------------------------------------------------------------------------------------
_dl_str_download_appl::
	.db	"Download Appl 0."	; 1a62
	.db	"95  ",0	; 1a72
_dl_str_out_of_service::
	.db	"   Out Of Servic"	; 1a77
	.db	"e   ",0	; 1a87
_dl_str_terminal_restarting::
	.db	"Terminal Restart"	; 1a8c
	.db	"ing ",0	; 1a9c
_dl_str_blank::
	.db	"                "	; 1aa1
	.db	"    ",0	; 1ab1
_dl_vfd_spin_chars::
	.db	">^<^"	; 1ab6

