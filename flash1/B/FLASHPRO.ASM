; FLASHPRO.ASM -- from src/flash1/dl_b/dlb_flashprog.asm
; FLASH1 image B ("Download Appl 0.95"): flash programming primitives that execute from RAM (44f8-4776).
; Hand-written assembly.  The start-up code copies these 27fh bytes from dl_flash_ram_src to DL_RAM_CODE (f5f7h)
; and every caller enters the RAM copy (dl_ram_sector_erase at f676h, dl_ram_block_program at f751h,
; dl_ram_copy_from_bank at f805h, dl_ram_restart_app at f84eh ...), so all internal calls and jumps below are
; written relative to the RAM copy.  29F040 command writes (AA/55 unlock, 80/30 sector erase, A0 byte program)
; go to the chip's 5555h/2AAAh through the Z180 bank area (BBR) using dl_flash_unlock_tab; the reset-window
; sector select (port C0, shadow dl_c0_shadow) is switched to sector D or sector 0 while a chip is in command
; mode and restored afterwards.  Stack arguments follow the SC180 C ABI ((ix+6), (ix+8) ...), HL carries the
; first argument as well.
	.z180
	.defseg	RAM_E000			; agent RAM: this module's two BBR cells (e0d0-e0d1) follow the serial state machine's
	.dseg			; DATA segment: ROM image after BANKRT (44f8), run address f5f7 (XDATA<DATA in MODULES)
DL_RAM_CODE	.equ	0f5f7h	; RAM address of dl_flash_ram_src
BBR	.equ	39h		; Z180 MMU bank base register
P_SECT_SEL	.equ	0c0h	; reset-window flash sector select latch (bits 0-2)
P_WDOG	.equ	63h		; watchdog strobe latch (bit 7)
P_42	.equ	42h		; output latch 42h (shadow dl_p42_shadow)
P_60	.equ	60h		; output latch 60h
	.extern	_dl_c0_shadow
	.extern	_dl_p42_shadow
	.extern	_dl_p63_shadow
_dl_flash_ram_src::		; start of the block copied to RAM (27fh bytes, see dl_flash_ram_end)
dl_flash_unlock_tab:	;  two (addr hi, addr lo, BBR) pairs for the 29F040 command addresses 5555h/2AAAh: chip U2 (FLASH0) seen 1:1 at bank 0, chip X1 (FLASH1, phys 80000h) seen through the bank area (7555h/BBR 7Eh, 7AAAh/BBR 7Bh)
dl_unlock_u2:
	.db	55h,55h,00h,2ah,0aah,00h		; 5555h/bank 0, 2AAAh/bank 0  (U2, FLASH0)
dl_unlock_x1:
	.db	75h,55h,7eh,7ah,0aah,7bh		; 7555h/BBR 7Eh = 85555h, 7AAAh/BBR 7Bh = 82AAAh  (X1, FLASH1)

;---- dl_ram_wdog_strobe  (4504, RAM f603)  pulse port 63h bit 7 (shadow e01a)
rom_dl_ram_wdog_strobe:
	ld	a,(_dl_p63_shadow)
	or	80h
	out0	(P_WDOG),a
	nop
	nop
	and	7fh
	out0	(P_WDOG),a
	ret

;---- dl_ram_delay  (4514, RAM f613)  HL iterations of a short busy loop
rom_dl_ram_delay:
	nop
	nop
	nop
	push	hl
	pop	hl
	nop
	nop
	push	hl
	pop	hl
	push	hl
	pop	hl
	dec	hl
	ld	a,h
	or	l
	jr	nz,rom_dl_ram_delay
	ret

;---- dl_ram_unlock_seq  (4525, RAM f624)  IX=table: write 0AAh to the first command address and 55h to the second, each in its own bank
rom_dl_ram_unlock_seq:
	ld	a,(ix+02h)
	out0	(BBR),a
	ld	h,(ix+00h)
	ld	l,(ix+01h)
	ld	a,0aah
	ld	(hl),a
	ld	a,(ix+05h)
	out0	(BBR),a
	ld	h,(ix+03h)
	ld	l,(ix+04h)
	ld	a,55h
	ld	(hl),a
	ret

;---- dl_ram_window_sector_d  (4544, RAM f643)  port C0 low bits = 1: flash sector D (the running image) in the reset window
rom_dl_ram_window_sector_d:
	ld	a,(_dl_c0_shadow)
	and	0f8h
	or	01h
	out0	(P_SECT_SEL),a
	ret

;---- dl_ram_window_app  (454f, RAM f64e)  port C0 low bits = 6: flash sector 0 (the application) in the reset window
rom_dl_ram_window_app:
	ld	a,(_dl_c0_shadow)
	and	0f8h
	or	06h
	out0	(P_SECT_SEL),a
	ret

;---- dl_ram_sector_erase_x1  (455a, RAM f659)  (no reference found) HL=address in the window, stack=window word: erase on chip X1 unconditionally
rom_dl_ram_sector_erase_x1:
	di
	in0	a,(BBR)
	ld	(_dl_bbr_save),a
	push	ix
	ld	ix,00h
	add	ix,sp
	ld	e,(ix+06h)
	ld	d,(ix+07h)
	push	hl
	ld	ix,dl_unlock_x1-_dl_flash_ram_src+DL_RAM_CODE
	jp	dl_ram_erase_seq-_dl_flash_ram_src+DL_RAM_CODE

;---- dl_ram_sector_erase  (4577, RAM f676)  HL = window word (BBR in the low byte, used as the address), stack: window word, sector number, page: AA/55/80/AA/55/30 sector erase, poll for 0FFh; A=1 ok, 0 timeout
rom_dl_ram_sector_erase:
	di
	in0	a,(BBR)
	ld	(_dl_bbr_save),a
	push	ix
	ld	ix,00h
	add	ix,sp
	ld	e,(ix+06h)
	ld	d,(ix+07h)
	push	hl
	ld	a,e
	sub	7ah
	jr	c,dl_ram_erase_u2
	ld	ix,dl_unlock_x1-_dl_flash_ram_src+DL_RAM_CODE
	jp	L_45ae-_dl_flash_ram_src+DL_RAM_CODE
dl_ram_erase_u2:		; chip U2 unless the sector is D (then the window shows sector D and X1's command addresses are used)
	ld	a,(ix+08h)
	cp	0dh
	jr	nz,dl_ram_erase_u2_app
	call	rom_dl_ram_window_sector_d-_dl_flash_ram_src+DL_RAM_CODE
	ld	ix,dl_unlock_x1-_dl_flash_ram_src+DL_RAM_CODE
	jp	dl_ram_erase_seq-_dl_flash_ram_src+DL_RAM_CODE
dl_ram_erase_u2_app:		; 
	ld	ix,dl_unlock_u2-_dl_flash_ram_src+DL_RAM_CODE
L_45ae:
	call	rom_dl_ram_window_app-_dl_flash_ram_src+DL_RAM_CODE
dl_ram_erase_seq:		; 
	ld	a,00h
	out0	(BBR),a
	call	rom_dl_ram_unlock_seq-_dl_flash_ram_src+DL_RAM_CODE
	ld	a,(ix+02h)
	out0	(BBR),a
	ld	h,(ix+00h)
	ld	l,(ix+01h)
	ld	a,80h
	ld	(hl),a
	call	rom_dl_ram_unlock_seq-_dl_flash_ram_src+DL_RAM_CODE
	pop	hl
	out0	(BBR),e
	ld	a,30h
	ld	(hl),a
	nop
	push	hl
	nop
	ld	hl,5555h
	call	rom_dl_ram_delay-_dl_flash_ram_src+DL_RAM_CODE
	call	rom_dl_ram_wdog_strobe-_dl_flash_ram_src+DL_RAM_CODE
	ld	hl,5555h
	call	rom_dl_ram_delay-_dl_flash_ram_src+DL_RAM_CODE
	call	rom_dl_ram_wdog_strobe-_dl_flash_ram_src+DL_RAM_CODE
	ld	hl,5555h
	call	rom_dl_ram_delay-_dl_flash_ram_src+DL_RAM_CODE
	call	rom_dl_ram_wdog_strobe-_dl_flash_ram_src+DL_RAM_CODE
	pop	hl
	ld	bc,2710h
dl_ram_erase_poll:		; 
	ld	a,(hl)
	cp	0ffh
	jr	z,dl_ram_erase_ok
	ex	de,hl
	ld	hl,0c8h
	call	rom_dl_ram_delay-_dl_flash_ram_src+DL_RAM_CODE
	ex	de,hl
	dec	bc
	ld	a,c
	or	b
	jr	z,dl_ram_erase_fail
	call	rom_dl_ram_wdog_strobe-_dl_flash_ram_src+DL_RAM_CODE
	jp	dl_ram_erase_poll-_dl_flash_ram_src+DL_RAM_CODE
dl_ram_erase_ok:		; 
	pop	ix
dl_ram_op_ok:		; restore BBR and port C0, A=1
	ld	a,(_dl_bbr_save)
	out0	(BBR),a
	ld	a,(_dl_c0_shadow)
	out0	(P_SECT_SEL),a
	ld	a,01h
	ei
	ret
dl_ram_erase_fail:		; 
	pop	ix
dl_ram_op_fail:		; restore BBR and port C0, A=0
	ld	a,(_dl_bbr_save)
	out0	(BBR),a
	ld	a,(_dl_c0_shadow)
	out0	(P_SECT_SEL),a
	ld	a,00h
	ei
	ret

;---- dl_ram_byte_is_erased  (4630, RAM f72f)  (no reference found) HL=address, stack=BBR: A=1 if the byte reads 0FFh (the fail path pops IX twice)
rom_dl_ram_byte_is_erased:
	di
	in0	a,(BBR)
	ld	(_dl_bbr_save),a
	push	ix
	ld	ix,00h
	add	ix,sp
	ld	a,(ix+06h)
	ld	d,(ix+07h)
	pop	ix
	out0	(BBR),a
	ld	a,(hl)
	cp	0ffh
	jr	z,dl_ram_op_ok
	jp	dl_ram_op_fail-_dl_flash_ram_src+DL_RAM_CODE

;---- dl_ram_block_program  (4652, RAM f751)  HL=source, stack: dest, window word, count, sector: byte-program loop (AA/55/A0 + data, poll 1000 times); A=1 ok, 0 fail
rom_dl_ram_block_program:
	di
	push	ix
	ld	ix,00h
	add	ix,sp
	in0	a,(BBR)
	ld	(_dl_bbr_save),a
	ld	e,(ix+06h)
	ld	d,(ix+07h)
	ld	c,(ix+08h)
	ld	b,(ix+09h)
	out0	(BBR),c
	ld	a,c
	ld	(_dl_prog_bbr),a
	ld	c,(ix+0ah)
	ld	b,(ix+0bh)
	push	hl
	or	a
	ld	a,(_dl_prog_bbr)
	sub	7ah
	jr	c,dl_ram_prog_u2
	ld	ix,dl_unlock_x1-_dl_flash_ram_src+DL_RAM_CODE
	jp	L_469f-_dl_flash_ram_src+DL_RAM_CODE
dl_ram_prog_u2:		; 
	ld	a,(ix+0ch)
	cp	0dh
	jr	nz,dl_ram_prog_u2_app
	call	rom_dl_ram_window_sector_d-_dl_flash_ram_src+DL_RAM_CODE
	ld	ix,dl_unlock_x1-_dl_flash_ram_src+DL_RAM_CODE
	jp	dl_ram_prog_byte-_dl_flash_ram_src+DL_RAM_CODE
dl_ram_prog_u2_app:		; 
	ld	ix,dl_unlock_u2-_dl_flash_ram_src+DL_RAM_CODE
L_469f:
	call	rom_dl_ram_window_app-_dl_flash_ram_src+DL_RAM_CODE
dl_ram_prog_byte:		; 
	call	rom_dl_ram_unlock_seq-_dl_flash_ram_src+DL_RAM_CODE
	ld	a,(ix+02h)
	out0	(BBR),a
	ld	h,(ix+00h)
	ld	l,(ix+01h)
	ld	a,0a0h
	ld	(hl),a
	ld	a,(_dl_prog_bbr)
	out0	(BBR),a
	pop	hl
	ld	a,(hl)
	inc	hl
	push	hl
	ex	de,hl
	ld	(hl),a
	push	bc
	ld	d,a
	ld	bc,03e8h
dl_ram_prog_poll:		; 
	ld	e,(hl)
	cp	e
	jr	z,dl_ram_prog_next
	dec	bc
	nop
	nop
	ld	a,c
	or	b
	jr	z,dl_ram_prog_fail
	ld	a,d
	jp	dl_ram_prog_poll-_dl_flash_ram_src+DL_RAM_CODE
dl_ram_prog_next:		; 
	pop	bc
	inc	hl
	ex	de,hl
	dec	bc
	ld	a,c
	or	b
	jr	nz,dl_ram_prog_byte
	pop	hl
	ld	a,(_dl_bbr_save)
	out0	(BBR),a
	ld	a,(_dl_c0_shadow)
	out0	(P_SECT_SEL),a
	call	rom_dl_ram_wdog_strobe-_dl_flash_ram_src+DL_RAM_CODE
	ei
	pop	ix
	ld	a,01h
	ret
dl_ram_prog_fail:		; 
	pop	bc
	pop	hl
	ld	a,(_dl_bbr_save)
	out0	(BBR),a
	ld	a,(_dl_c0_shadow)
	out0	(P_SECT_SEL),a
	pop	ix
	ld	a,00h
	ei
	ret

;---- dl_ram_copy_from_bank  (4706, RAM f805)  HL=BBR, stack: dest, source, length, sector: ldir with the bank area mapped to BBR (sector D or the application in the window); A = port C0 shadow
rom_dl_ram_copy_from_bank:
	di
	push	ix
	ld	ix,00h
	add	ix,sp
	in0	a,(BBR)
	ld	(_dl_bbr_save),a
	ld	a,l
	out0	(BBR),a
	ld	a,(ix+0ch)
	cp	0dh
	jr	nz,dl_ram_copy_go
	call	rom_dl_ram_window_sector_d-_dl_flash_ram_src+DL_RAM_CODE
	jp	L_4729-_dl_flash_ram_src+DL_RAM_CODE
dl_ram_copy_go:		; 
	call	rom_dl_ram_window_app-_dl_flash_ram_src+DL_RAM_CODE
L_4729:
	ld	l,(ix+06h)
	ld	h,(ix+07h)
	ld	e,(ix+08h)
	ld	d,(ix+09h)
	ld	c,(ix+0ah)
	ld	b,(ix+0bh)
	ldir
	ld	a,(_dl_bbr_save)
	out0	(BBR),a
	pop	ix
	ld	a,01h
	ld	a,(_dl_c0_shadow)
	out0	(P_SECT_SEL),a
	ei
	ret

;---- dl_ram_restart_app  (474f, RAM f84e)  flash sector 0 (the application) into the reset window, drop two stack words, jump to 0000
rom_dl_ram_restart_app:
	ld	a,(_dl_c0_shadow)
	or	06h
	out0	(P_SECT_SEL),a
	pop	hl
	pop	hl
	jp	0000h		; reset vector of the sector now in the window
dl_ram_ret_475c:		; (no reference found) bare ret
	ret

;---- dl_ram_p42_bit5_clr  (475d, RAM f85c)  L -> port 60h with port 42h bits 5 and 6 clear (shadow e017)
rom_dl_ram_p42_bit5_clr:
	ld	a,(_dl_p42_shadow)
	and	0dfh
	and	0bfh
	out	(P_42),a
	out0	(P_60),l
	ret

;---- dl_ram_p42_bit5_set  (476a, RAM f869)  L -> port 60h with port 42h bit 5 set, bit 6 clear
rom_dl_ram_p42_bit5_set:
	ld	a,(_dl_p42_shadow)
	or	20h
	and	0bfh
	out	(P_42),a
	out0	(P_60),l
	ret

_dl_flash_ram_end::		; 4777: end of the RAM-copied block

; public entry points of the RAM copy (absolute)
_dl_ram_wdog_strobe::	.equ	rom_dl_ram_wdog_strobe-_dl_flash_ram_src+DL_RAM_CODE	; f603
_dl_ram_delay::	.equ	rom_dl_ram_delay-_dl_flash_ram_src+DL_RAM_CODE	; f613
_dl_ram_unlock_seq::	.equ	rom_dl_ram_unlock_seq-_dl_flash_ram_src+DL_RAM_CODE	; f624
_dl_ram_window_sector_d::	.equ	rom_dl_ram_window_sector_d-_dl_flash_ram_src+DL_RAM_CODE	; f643
_dl_ram_window_app::	.equ	rom_dl_ram_window_app-_dl_flash_ram_src+DL_RAM_CODE	; f64e
_dl_ram_sector_erase_x1::	.equ	rom_dl_ram_sector_erase_x1-_dl_flash_ram_src+DL_RAM_CODE	; f659
_dl_ram_sector_erase::	.equ	rom_dl_ram_sector_erase-_dl_flash_ram_src+DL_RAM_CODE	; f676
_dl_ram_byte_is_erased::	.equ	rom_dl_ram_byte_is_erased-_dl_flash_ram_src+DL_RAM_CODE	; f72f
_dl_ram_block_program::	.equ	rom_dl_ram_block_program-_dl_flash_ram_src+DL_RAM_CODE	; f751
_dl_ram_copy_from_bank::	.equ	rom_dl_ram_copy_from_bank-_dl_flash_ram_src+DL_RAM_CODE	; f805
_dl_ram_restart_app::	.equ	rom_dl_ram_restart_app-_dl_flash_ram_src+DL_RAM_CODE	; f84e
_dl_ram_p42_bit5_clr::	.equ	rom_dl_ram_p42_bit5_clr-_dl_flash_ram_src+DL_RAM_CODE	; f85c
_dl_ram_p42_bit5_set::	.equ	rom_dl_ram_p42_bit5_set-_dl_flash_ram_src+DL_RAM_CODE	; f869

; RAM of the programming routines: e0d0-e0d1 (after the serial state machine's cells; dl_session.c continues at e0d2)
	.seg	RAM_E000
_dl_bbr_save::		.ds	1			; e0d0  BBR saved while a chip is addressed through the bank area
_dl_prog_bbr::		.ds	1			; e0d1  BBR of the chip being programmed
	.end
