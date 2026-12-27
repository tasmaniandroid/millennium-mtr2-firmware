; KERN.ASM -- from src/flash1/dl_b/dlb_kern.asm
;==============================================================================================
; dlb_kern.asm -- "Download Appl 0.95" image: hand-written kernel of the download agent, logical 087c-105f
; CRC table + register-entry CRC step, spare ISR bodies, port output, hardware init + main loop, watchdog,
; critical sections / NMI deferral, serial-EEPROM bit-bang, DTMF dial sequencer, modem register bit-bang,
; status-bit debounce slots, latch 40h sector-select bits, the dl status block defaults.
; Placement: CODE right after the C module at 06bd-087b (link order), ends where the C at 1060h starts.
; Hand-written assembly: register-passed values, shared tails, fall-through entries, inline data tables.
; C-callable entries take arg1 in HL and the rest at (ix+6), (ix+8) (stack ABI as the compiler emits it).
;==============================================================================================
	.z180
	.defseg	RAM_E000			; agent RAM: this module's latch shadows + dial sequencer cells follow dlb_crt0.asm's (e016-e03b)
	.defseg	RAM_F559			; the EEPROM image buffer follows the entry flags of dlb_crt0.asm (f55b)
	.extern	_display_state_reset
	.extern	_dl_resume_from_nv
	.extern	_dl_xm_tmo_none
	.extern	_dl_xm_tick
	.extern	_dl_session_begin
	.extern	_dl_select_active_copy
	.extern	_dl_session_reset
	.extern	_dl_dispatch_event
	.extern	_dl_callback_build
	.extern	_dl_cell_e003
	.extern	_dl_crit_nest
	.extern	_dl_data_reinit
	.extern	_dl_debounce_active
	.extern	_dl_debounce_mask
	.extern	_dl_debounce_slots
	.extern	_dl_entry_code
	.extern	_dl_rx_flag_f55a
	.extern	_dl_xm_timeout_fn
	.extern	_dl_int2_active
	.extern	_dl_itc_shadow
	.extern	_dl_nmi_defer
	.extern	_dl_nmi_latched
	.extern	_dl_ram_restart_app
	.extern	_dl_reset_entry
	.extern	_dl_state_run
	.extern	_dl_tick_div8
	.extern	_dl_timers_tick
	.extern	_dl_trap_halt
	.extern	_port40_out_shadow
;----------------------------------------------------------------------------------------------
; dl_crc16_tab  (087ch, 512 B)  CRC-16 (poly 1021h) byte table, 256 little-endian words; read by dl_crc16_far and dl_crc16_update
;----------------------------------------------------------------------------------------------
_dl_crc16_tab::
	.dw	0000h,1021h,2042h,3063h,4084h,50a5h,60c6h,70e7h	; 087c
	.dw	8108h,9129h,0a14ah,0b16bh,0c18ch,0d1adh,0e1ceh,0f1efh	; 088c
	.dw	1231h,0210h,3273h,2252h,52b5h,4294h,72f7h,62d6h	; 089c
	.dw	9339h,8318h,0b37bh,0a35ah,0d3bdh,0c39ch,0f3ffh,0e3deh	; 08ac
	.dw	2462h,3443h,0420h,1401h,64e6h,74c7h,44a4h,5485h	; 08bc
	.dw	0a56ah,0b54bh,8528h,9509h,0e5eeh,0f5cfh,0c5ach,0d58dh	; 08cc
	.dw	3653h,2672h,1611h,0630h,76d7h,66f6h,5695h,46b4h	; 08dc
	.dw	0b75bh,0a77ah,9719h,8738h,0f7dfh,0e7feh,0d79dh,0c7bch	; 08ec
	.dw	48c4h,58e5h,6886h,78a7h,0840h,1861h,2802h,3823h	; 08fc
	.dw	0c9cch,0d9edh,0e98eh,0f9afh,8948h,9969h,0a90ah,0b92bh	; 090c
	.dw	5af5h,4ad4h,7ab7h,6a96h,1a71h,0a50h,3a33h,2a12h	; 091c
	.dw	0dbfdh,0cbdch,0fbbfh,0eb9eh,9b79h,8b58h,0bb3bh,0ab1ah	; 092c
	.dw	6ca6h,7c87h,4ce4h,5cc5h,2c22h,3c03h,0c60h,1c41h	; 093c
	.dw	0edaeh,0fd8fh,0cdech,0ddcdh,0ad2ah,0bd0bh,8d68h,9d49h	; 094c
	.dw	7e97h,6eb6h,5ed5h,4ef4h,3e13h,2e32h,1e51h,0e70h	; 095c
	.dw	0ff9fh,0efbeh,0dfddh,0cffch,0bf1bh,0af3ah,9f59h,8f78h	; 096c
	.dw	9188h,81a9h,0b1cah,0a1ebh,0d10ch,0c12dh,0f14eh,0e16fh	; 097c
	.dw	1080h,00a1h,30c2h,20e3h,5004h,4025h,7046h,6067h	; 098c
	.dw	83b9h,9398h,0a3fbh,0b3dah,0c33dh,0d31ch,0e37fh,0f35eh	; 099c
	.dw	02b1h,1290h,22f3h,32d2h,4235h,5214h,6277h,7256h	; 09ac
	.dw	0b5eah,0a5cbh,95a8h,8589h,0f56eh,0e54fh,0d52ch,0c50dh	; 09bc
	.dw	34e2h,24c3h,14a0h,0481h,7466h,6447h,5424h,4405h	; 09cc
	.dw	0a7dbh,0b7fah,8799h,97b8h,0e75fh,0f77eh,0c71dh,0d73ch	; 09dc
	.dw	26d3h,36f2h,0691h,16b0h,6657h,7676h,4615h,5634h	; 09ec
	.dw	0d94ch,0c96dh,0f90eh,0e92fh,99c8h,89e9h,0b98ah,0a9abh	; 09fc
	.dw	5844h,4865h,7806h,6827h,18c0h,08e1h,3882h,28a3h	; 0a0c
	.dw	0cb7dh,0db5ch,0eb3fh,0fb1eh,8bf9h,9bd8h,0abbbh,0bb9ah	; 0a1c
	.dw	4a75h,5a54h,6a37h,7a16h,0af1h,1ad0h,2ab3h,3a92h	; 0a2c
	.dw	0fd2eh,0ed0fh,0dd6ch,0cd4dh,0bdaah,0ad8bh,9de8h,8dc9h	; 0a3c
	.dw	7c26h,6c07h,5c64h,4c45h,3ca2h,2c83h,1ce0h,0cc1h	; 0a4c
	.dw	0ef1fh,0ff3eh,0cf5dh,0df7ch,0af9bh,0bfbah,8fd9h,9ff8h	; 0a5c
	.dw	6e17h,7e36h,4e55h,5e74h,2e93h,3eb2h,0ed1h,1ef0h	; 0a6c
;----------------------------------------------------------------------------------------------
; dl_crc16_update  (0a7ch, 26 B)  register entry: IX -> 2-byte CRC accumulator (lo,hi), E = data byte; one table step
;----------------------------------------------------------------------------------------------
_dl_crc16_update::
	ld	a,(ix+1)		; 0a7c
	xor	e		; 0a7f
	ld	l,a		; 0a80
	ld	h,00h		; 0a81
	add	hl,hl		; 0a83
	ld	bc,_dl_crc16_tab		; 0a84
	add	hl,bc		; 0a87
	ld	b,(hl)		; 0a88
	ld	a,(ix+0)		; 0a89
	ld	(ix+0),b		; 0a8c
	inc	hl		; 0a8f
	ld	b,(hl)		; 0a90
	xor	b		; 0a91
	ld	(ix+1),a		; 0a92
	ret		; 0a95
;----------------------------------------------------------------------------------------------
; dl_prt0_tick_body  (0a96h, 40 B)  callable copy of the PRT0 service body (TCR/TMDR0 read, ITE2 re-arm after 8 ticks); unreferenced
;----------------------------------------------------------------------------------------------
_dl_prt0_tick_body::
	in0	a,(10h)		; 0a96
	in0	a,(0ch)		; 0a99
	in0	a,(0dh)		; 0a9c
	ld	a,(_dl_tick_div8)		; 0a9f
	inc	a		; 0aa2
	cp	08h		; 0aa3
	jr	c,L0aba		; 0aa5
	in0	a,(34h)		; 0aa7
	or	04h		; 0aaa
	ld	(_dl_itc_shadow),a		; 0aac
	ld	b,a		; 0aaf
	ld	a,(_dl_int2_active)		; 0ab0
	and	a		; 0ab3
	jr	nz,L0ab9		; 0ab4
	out0	(34h),b		; 0ab6
L0ab9:
	xor	a		; 0ab9
L0aba:
	ld	(_dl_tick_div8),a		; 0aba
	ret		; 0abd
;----------------------------------------------------------------------------------------------
; dl_int2_isr_alt  (0abeh, 62 B)  INT2 service variant: no EI inside, periph service + timers only; not in the vector table (unreferenced)
;----------------------------------------------------------------------------------------------
_dl_int2_isr_alt::
	di		; 0abe
	push	af		; 0abf
	push	bc		; 0ac0
	push	de		; 0ac1
	push	hl		; 0ac2
	ex	af,af'		; 0ac3
	exx		; 0ac4
	push	af		; 0ac5
	push	bc		; 0ac6
	push	de		; 0ac7
	push	hl		; 0ac8
	push	ix		; 0ac9
	ld	a,01h		; 0acb
	ld	(_dl_int2_active),a		; 0acd
	in0	a,(34h)		; 0ad0
	and	0fbh		; 0ad3
	out0	(34h),a		; 0ad5
	call	_dl_xm_tick		; 0ad8
	call	_dl_timers_tick		; 0adb
	xor	a		; 0ade
	ld	(_dl_int2_active),a		; 0adf
	ld	a,(_dl_itc_shadow)		; 0ae2
	and	04h		; 0ae5
	in0	b,(34h)		; 0ae7
	or	b		; 0aea
	out0	(34h),a		; 0aeb
	pop	ix		; 0aee
	pop	hl		; 0af0
	pop	de		; 0af1
	pop	bc		; 0af2
	pop	af		; 0af3
	exx		; 0af4
	ex	af,af'		; 0af5
	pop	hl		; 0af6
	pop	de		; 0af7
	pop	bc		; 0af8
	pop	af		; 0af9
	ei		; 0afa
	ret		; 0afb
;----------------------------------------------------------------------------------------------
; dl_outport  (0afch, 21 B)  C-callable: outport(port, value) -- port in HL (arg1), value at (ix+6); OUT (C),E
;----------------------------------------------------------------------------------------------
_dl_outport::
	push	ix		; 0afc
	ld	ix,00h		; 0afe
	add	ix,sp		; 0b02
	ld	e,(ix+6)		; 0b04
	ld	d,(ix+7)		; 0b07
	pop	ix		; 0b0a
	ld	b,h		; 0b0c
	ld	c,l		; 0b0d
	out	(c),e		; 0b0e
	ret		; 0b10
;----------------------------------------------------------------------------------------------
; dl_main  (0b11h, 265 B)  hardware init and main loop: ASCI/PRT/DMA/ITC off, IM 1, entry code kept (dl_entry_code), latches 41h-44h and
; C1h/C2h set, modem probe, I = 1, PRT0 = 03FFh at 11h, DMA off; then either the warm or the reset path (RAM routine dl_ram_restart_app),
; the DATA re-copy, the callback digit build, and the loop: watchdog, periph poll, state machine step
;----------------------------------------------------------------------------------------------
_dl_main::
	ld	a,00h		; 0b11
	out0	(1fh),a		; 0b13
	call	_dl_wdog_strobe		; 0b16
	xor	a		; 0b19
	out0	(10h),a		; 0b1a
	out0	(3fh),a		; 0b1d
	out0	(34h),a		; 0b20
	out0	(30h),a		; 0b23
	out0	(04h),a		; 0b26
	out0	(05h),a		; 0b29
	out0	(00h),a		; 0b2c
	out0	(02h),a		; 0b2f
	out0	(01h),a		; 0b32
	out0	(03h),a		; 0b35
	im	1		; 0b38
	ld	a,c		; 0b3a
	ld	(_dl_entry_code),a		; 0b3b
	ld	hl,_dl_xm_tmo_none		; 0b3e
	ld	(_dl_xm_timeout_fn),hl		; 0b41
	call	_dl_dial_idle_set		; 0b44
	ld	a,07h		; 0b47
	out0	(0ah),a		; 0b49
	ld	a,0c9h		; 0b4c
	out0	(31h),a		; 0b4e
	ld	a,00h		; 0b51
	ld	(_dl_nmi_defer),a		; 0b53
	ld	(_dl_cell_e003),a		; 0b56
	ld	(_dl_nmi_latched),a		; 0b59
	ld	(_dl_int2_active),a		; 0b5c
	ld	(_dl_itc_shadow),a		; 0b5f
	ld	(_dl_tick_div8),a		; 0b62
	ld	a,01h		; 0b65
	ld	(_dl_crit_nest),a		; 0b67
	ld	a,81h		; 0b6a
	out	(44h),a		; 0b6c
	ld	a,0ffh		; 0b6e
	ld	(_dl_p41_shadow),a		; 0b70
	out	(41h),a		; 0b73
	ld	a,2eh		; 0b75
	ld	(_dl_p42_shadow),a		; 0b77
	out	(42h),a		; 0b7a
	ld	a,40h		; 0b7c
	ld	(_dl_p43_shadow),a		; 0b7e
	out	(43h),a		; 0b81
	ld	a,00h		; 0b83
	out	(0c1h),a		; 0b85
	ld	a,60h		; 0b87
	out	(0c2h),a		; 0b89
	call	_dl_modem_probe		; 0b8b
	call	_dl_wdog_strobe		; 0b8e
	call	_dl_select_active_copy		; 0b91
	xor	a		; 0b94
	ld	(_dl_crit_nest),a		; 0b95
	ld	a,01h		; 0b98
	ld	i,a		; 0b9a
	ld	a,(_dl_p42_shadow)		; 0b9c
	and	0efh		; 0b9f
	ld	(_dl_p42_shadow),a		; 0ba1
	out	(42h),a		; 0ba4
	ld	a,00h		; 0ba6
	out0	(0ch),a		; 0ba8
	ld	a,03h		; 0bab
	out0	(0dh),a		; 0bad
	ld	a,0ffh		; 0bb0
	out0	(0eh),a		; 0bb2
	ld	a,02h		; 0bb5
	out0	(0fh),a		; 0bb7
	ld	a,11h		; 0bba
	out0	(10h),a		; 0bbc
	ld	a,74h		; 0bbf
	out0	(32h),a		; 0bc1
	ld	a,00h		; 0bc4
	out0	(30h),a		; 0bc6
	call	_dl_wdog_strobe		; 0bc9
	ld	sp,0fffeh		; 0bcc
	ld	a,(_dl_reset_entry)		; 0bcf
	cp	00h		; 0bd2
	jr	z,L0be7		; 0bd4
	call	_dl_session_begin		; 0bd6
	ld	a,(_dl_rx_flag_f55a)		; 0bd9
	or	a		; 0bdc
	ld	hl,00h		; 0bdd
	push	hl		; 0be0
	call	z,_dl_ram_restart_app		; 0be1
	pop	hl		; 0be4
	jr	L0bf3		; 0be5
L0be7:
	call	_dl_resume_from_nv		; 0be7
	or	a		; 0bea
	ld	hl,01h		; 0beb
	push	hl		; 0bee
	call	z,_dl_ram_restart_app		; 0bef
	pop	hl		; 0bf2
L0bf3:
	call	_dl_session_reset		; 0bf3
	call	_display_state_reset		; 0bf6
	call	_dl_data_reinit		; 0bf9
	ei		; 0bfc
	call	_dl_callback_build		; 0bfd
L0c00:
	nop		; 0c00
	nop		; 0c01
	call	_dl_wdog_strobe		; 0c02
	call	_dl_dispatch_event		; 0c05
	call	_dl_state_run		; 0c08
	ld	a,(_dl_rx_flag_f55a)		; 0c0b
	or	a		; 0c0e
	ld	hl,01h		; 0c0f
	push	hl		; 0c12
	call	z,_dl_ram_restart_app		; 0c13
	pop	hl		; 0c16
	jp	L0c00		; 0c17
;----------------------------------------------------------------------------------------------
; dl_wdog_strobe  (0c1ah, 16 B)  watchdog strobe: pulse port 63h bit7 (shadow dl_p63_shadow)
;----------------------------------------------------------------------------------------------
_dl_wdog_strobe::
	ld	a,(_dl_p63_shadow)		; 0c1a
	or	80h		; 0c1d
	out0	(63h),a		; 0c1f
	nop		; 0c22
	nop		; 0c23
	and	7fh		; 0c24
	out0	(63h),a		; 0c26
	ret		; 0c29
;----------------------------------------------------------------------------------------------
; dl_crit_exit  (0c2ah, 10 B)  leave critical section: EI unless dl_crit_nest != 0
;----------------------------------------------------------------------------------------------
_dl_crit_exit::
	push	af		; 0c2a
	ld	a,(_dl_crit_nest)		; 0c2b
	and	a		; 0c2e
	jr	nz,L0c32		; 0c2f
	ei		; 0c31
L0c32:
	pop	af		; 0c32
	ret		; 0c33
;----------------------------------------------------------------------------------------------
; dl_irq_disable  (0c34h, 2 B)  DI; ret
;----------------------------------------------------------------------------------------------
_dl_irq_disable::
	di		; 0c34
	ret		; 0c35
;----------------------------------------------------------------------------------------------
; dl_crit_enter  (0c36h, 12 B)  DI and set dl_nmi_defer bit0 (an NMI during the section is latched, not trapped)
;----------------------------------------------------------------------------------------------
_dl_crit_enter::
	di		; 0c36
	push	af		; 0c37
	ld	a,(_dl_nmi_defer)		; 0c38
	or	01h		; 0c3b
	ld	(_dl_nmi_defer),a		; 0c3d
	pop	af		; 0c40
	ret		; 0c41
;----------------------------------------------------------------------------------------------
; dl_nmi_defer_end  (0c42h, 19 B)  clear dl_nmi_defer bit0; a latched NMI -> trap code 2, else dl_crit_exit
;----------------------------------------------------------------------------------------------
_dl_nmi_defer_end::
	ld	a,(_dl_nmi_defer)		; 0c42
	and	0feh		; 0c45
	ld	(_dl_nmi_defer),a		; 0c47
	ld	a,(_dl_nmi_latched)		; 0c4a
	and	a		; 0c4d
	jr	z,_dl_crit_exit		; 0c4e
	ld	l,02h		; 0c50
	jp	_dl_trap_halt		; 0c52
;----------------------------------------------------------------------------------------------
; dl_eeprom_read_block  (0c55h, 25 B)  C-callable (buf, nbytes): read ((nbytes+1)&~1)/2 words from EEPROM address 0 into buf
; (serial EEPROM on latch 40h bit6 = CS, 41h bit0 = DI, 42h bit7 = CLK, port 40h bit4 = DO)
;----------------------------------------------------------------------------------------------
_dl_eeprom_read_block::
	push	ix		; 0c55
	ld	ix,00h		; 0c57
	add	ix,sp		; 0c5b
	ld	e,(ix+6)		; 0c5d
	ld	d,(ix+7)		; 0c60
	pop	ix		; 0c63
	ld	a,e		; 0c65
	inc	a		; 0c66
	and	0feh		; 0c67
	ld	b,a		; 0c69
	ld	c,00h		; 0c6a
	jr	L0c84		; 0c6c
;----------------------------------------------------------------------------------------------
; eeprom_read_words_rel  (0c6eh, 79 B)  C-callable (buf, idx): read the word at EEPROM address idx into buf+idx; shared read loop
;----------------------------------------------------------------------------------------------
_eeprom_read_words_rel::
	push	ix		; 0c6e
	ld	ix,00h		; 0c70
	add	ix,sp		; 0c74
	ld	e,(ix+6)		; 0c76
	ld	d,(ix+7)		; 0c79
	pop	ix		; 0c7c
	ld	d,00h		; 0c7e
	add	hl,de		; 0c80
	ld	b,02h		; 0c81
	ld	c,e		; 0c83
L0c84:
	ex	de,hl		; 0c84
L0c85:
	push	bc		; 0c85
	ld	a,80h		; 0c86
	call	_dl_eeprom_send_cmd		; 0c88
	di		; 0c8b
	ld	a,(_dl_p41_shadow)		; 0c8c
	and	0feh		; 0c8f
	ld	(_dl_p41_shadow),a		; 0c91
	out0	(41h),a		; 0c94
	ld	b,11h		; 0c97
	ld	hl,00h		; 0c99
L0c9c:
	in0	a,(40h)		; 0c9c
	rrca		; 0c9f
	rrca		; 0ca0
	rrca		; 0ca1
	rrca		; 0ca2
	adc	hl,hl		; 0ca3
	call	_dl_eeprom_clock_pulse		; 0ca5
	dec	b		; 0ca8
	jr	nz,L0c9c		; 0ca9
	call	_dl_eeprom_deselect		; 0cab
	ld	a,h		; 0cae
	ld	(de),a		; 0caf
	inc	de		; 0cb0
	ld	a,l		; 0cb1
	ld	(de),a		; 0cb2
	inc	de		; 0cb3
	pop	bc		; 0cb4
	inc	c		; 0cb5
	inc	c		; 0cb6
	dec	b		; 0cb7
	dec	b		; 0cb8
	jp	nz,L0c85		; 0cb9
	ret		; 0cbc
;----------------------------------------------------------------------------------------------
; dl_eeprom_erase_all  (0cbdh, 32 B)  C-callable (lock): lock == 0 -> EWEN (30h) then ERAL (20h); else EWDS (00h)
;----------------------------------------------------------------------------------------------
_dl_eeprom_erase_all::
	ld	a,l		; 0cbd
	and	a		; 0cbe
	jr	nz,L0cd4		; 0cbf
	ld	a,30h		; 0cc1
	ld	c,00h		; 0cc3
	call	_dl_eeprom_send_cmd		; 0cc5
	call	_dl_eeprom_deselect		; 0cc8
	ld	a,20h		; 0ccb
	ld	c,00h		; 0ccd
	call	_dl_eeprom_send_cmd		; 0ccf
	jr	_dl_eeprom_deselect		; 0cd2
L0cd4:
	ld	a,00h		; 0cd4
	ld	c,00h		; 0cd6
	call	_dl_eeprom_send_cmd		; 0cd8
	jr	_dl_eeprom_deselect		; 0cdb
;----------------------------------------------------------------------------------------------
; eeprom_write_word  (0cddh, 65 B)  C-callable (lock, buf, idx): lock == 0 -> EWEN then WRITE (40h) word idx from buf+idx; else EWDS
;----------------------------------------------------------------------------------------------
_eeprom_write_word::
	push	ix		; 0cdd
	ld	ix,00h		; 0cdf
	add	ix,sp		; 0ce3
	ld	e,(ix+6)		; 0ce5
	ld	d,(ix+7)		; 0ce8
	ld	c,(ix+8)		; 0ceb
	ld	b,(ix+9)		; 0cee
	pop	ix		; 0cf1
	ld	a,l		; 0cf3
	and	a		; 0cf4
	jr	nz,L0d17		; 0cf5
	ld	a,30h		; 0cf7
	push	bc		; 0cf9
	call	_dl_eeprom_send_cmd		; 0cfa
	call	_dl_eeprom_deselect		; 0cfd
	pop	bc		; 0d00
	ex	de,hl		; 0d01
	ld	b,00h		; 0d02
	add	hl,bc		; 0d04
	ld	d,(hl)		; 0d05
	inc	hl		; 0d06
	ld	e,(hl)		; 0d07
	ld	a,40h		; 0d08
	call	_dl_eeprom_send_cmd		; 0d0a
	ex	de,hl		; 0d0d
	call	_dl_eeprom_send_byte		; 0d0e
	ld	h,l		; 0d11
	call	_dl_eeprom_send_byte		; 0d12
	jr	_dl_eeprom_deselect		; 0d15
L0d17:
	ld	a,00h		; 0d17
	ld	c,00h		; 0d19
	call	_dl_eeprom_send_cmd		; 0d1b
;----------------------------------------------------------------------------------------------
; dl_eeprom_deselect  (0d1eh, 29 B)  DI low, CS low (port40_out_shadow bit6), clock pulse, dl_crit_exit
;----------------------------------------------------------------------------------------------
_dl_eeprom_deselect::
	di		; 0d1e
	ld	a,(_dl_p41_shadow)		; 0d1f
	and	0feh		; 0d22
	ld	(_dl_p41_shadow),a		; 0d24
	out0	(41h),a		; 0d27
	ld	a,(_port40_out_shadow)		; 0d2a
	and	0bfh		; 0d2d
	ld	(_port40_out_shadow),a		; 0d2f
	out0	(40h),a		; 0d32
	call	_dl_eeprom_clock_pulse		; 0d35
	jp	_dl_crit_exit		; 0d38
;----------------------------------------------------------------------------------------------
; dl_eeprom_clock_pulse  (0d3bh, 17 B)  CLK high then low (latch 42h bit7, shadow dl_p42_shadow)
;----------------------------------------------------------------------------------------------
_dl_eeprom_clock_pulse::
	di		; 0d3b
	ld	a,(_dl_p42_shadow)		; 0d3c
	or	80h		; 0d3f
	out0	(42h),a		; 0d41
	nop		; 0d44
	nop		; 0d45
	and	7fh		; 0d46
	out0	(42h),a		; 0d48
	ret		; 0d4b
;----------------------------------------------------------------------------------------------
; dl_eeprom_clock_low  (0d4ch, 15 B)  CLK low (also writes the shadow)
;----------------------------------------------------------------------------------------------
_dl_eeprom_clock_low::
	di		; 0d4c
	ld	a,(_dl_p42_shadow)		; 0d4d
	and	7fh		; 0d50
	ld	(_dl_p42_shadow),a		; 0d52
	out0	(42h),a		; 0d55
	nop		; 0d58
	nop		; 0d59
	ret		; 0d5a
;----------------------------------------------------------------------------------------------
; dl_eeprom_send_cmd  (0d5bh, 60 B)  A = opcode bits (7-6), C = address: CLK low, CS high, start bit, then 2 + 8 command bits (addr bits fall through)
;----------------------------------------------------------------------------------------------
_dl_eeprom_send_cmd::
	ld	h,a		; 0d5b
	xor	a		; 0d5c
	srl	c		; 0d5d
	srl	c		; 0d5f
	rra		; 0d61
	srl	c		; 0d62
	rra		; 0d64
	ld	l,a		; 0d65
	ld	a,h		; 0d66
	or	c		; 0d67
	ld	h,a		; 0d68
	di		; 0d69
	call	_dl_eeprom_clock_low		; 0d6a
	ld	a,(_port40_out_shadow)		; 0d6d
	or	40h		; 0d70
	ld	(_port40_out_shadow),a		; 0d72
	out0	(40h),a		; 0d75
	di		; 0d78
	ld	a,(_dl_p41_shadow)		; 0d79
	and	0feh		; 0d7c
	ld	(_dl_p41_shadow),a		; 0d7e
	out0	(41h),a		; 0d81
	call	_dl_eeprom_clock_pulse		; 0d84
	ld	a,01h		; 0d87
	ld	b,a		; 0d89
	call	L0d9d		; 0d8a
	call	_dl_eeprom_send_byte		; 0d8d
	ld	a,02h		; 0d90
	ld	b,a		; 0d92
	ld	h,l		; 0d93
	jp	L0d99		; 0d94
;----------------------------------------------------------------------------------------------
; dl_eeprom_send_byte  (0d97h, 27 B)  shift out 8 bits of H MSB first (B bits from 0d99h; 0d9dh = one bit with C = data)
;----------------------------------------------------------------------------------------------
_dl_eeprom_send_byte::
	ld	b,08h		; 0d97
L0d99:
	xor	a		; 0d99
	rl	h		; 0d9a
	adc	a,a		; 0d9c
L0d9d:
	ld	c,a		; 0d9d
	di		; 0d9e
	ld	a,(_dl_p41_shadow)		; 0d9f
	and	0feh		; 0da2
	or	c		; 0da4
	ld	(_dl_p41_shadow),a		; 0da5
	out0	(41h),a		; 0da8
	call	_dl_eeprom_clock_pulse		; 0dab
	dec	b		; 0dae
	jr	nz,L0d99		; 0daf
	ret		; 0db1
;----------------------------------------------------------------------------------------------
; dl_dtmf_code_tab  (0db2h, 16 B)  digit nibble -> DTMF generator code (0 -> 0Dh, 1-9, A-C, D -> 0Eh, E -> 0Fh, F -> 0)
;----------------------------------------------------------------------------------------------
_dl_dtmf_code_tab::
	.db	0dh,01h,02h,03h,04h,05h,06h,07h,08h,09h,0ah,0bh,0ch,0eh,0fh,00h	; 0db2
;----------------------------------------------------------------------------------------------
; dl_dial_start  (0dc2h, 10 B)  register entry HL -> digit string (one digit per byte, 0Dh = pause, 0 = end): arm the dial sequencer
;----------------------------------------------------------------------------------------------
_dl_dial_start::
	ld	(_dl_dial_ptr),hl		; 0dc2
	ld	hl,_dl_dial_step_digit		; 0dc5
	ld	(_dl_dial_step_fn),hl		; 0dc8
	ret		; 0dcb
;----------------------------------------------------------------------------------------------
; dl_dial_idle_set  (0dcch, 7 B)  dial sequencer step := idle
;----------------------------------------------------------------------------------------------
_dl_dial_idle_set::
	ld	hl,_dl_dial_step_idle		; 0dcc
	ld	(_dl_dial_step_fn),hl		; 0dcf
	ret		; 0dd2
;----------------------------------------------------------------------------------------------
; dl_dial_stop  (0dd3h, 10 B)  tone off, sequencer step := idle
;----------------------------------------------------------------------------------------------
_dl_dial_stop::
	call	_dl_dtmf_tone_off		; 0dd3
	ld	hl,_dl_dial_step_idle		; 0dd6
	ld	(_dl_dial_step_fn),hl		; 0dd9
	ret		; 0ddc
;----------------------------------------------------------------------------------------------
; dl_dial_step  (0dddh, 4 B)  INT2 hook: run the current sequencer step (dl_dial_step_fn)
;----------------------------------------------------------------------------------------------
_dl_dial_step::
	ld	hl,(_dl_dial_step_fn)		; 0ddd
	jp	(hl)		; 0de0
;----------------------------------------------------------------------------------------------
; dl_dial_step_idle  (0de1h, 1 B)  ret
;----------------------------------------------------------------------------------------------
_dl_dial_step_idle::
	ret		; 0de1
;----------------------------------------------------------------------------------------------
; dl_dial_step_digit  (0de2h, 46 B)  next digit: 0Dh -> pause of 200 ticks (gap wait); else tone on (code table) for dl_dial_tone_ticks
;----------------------------------------------------------------------------------------------
_dl_dial_step_digit::
	ld	hl,(_dl_dial_ptr)		; 0de2
	ld	a,(hl)		; 0de5
L0de6:
	cp	0dh		; 0de6
	jr	z,L0e03		; 0de8
	ld	e,a		; 0dea
	ld	d,00h		; 0deb
	ld	hl,_dl_dtmf_code_tab		; 0ded
	add	hl,de		; 0df0
	ld	l,(hl)		; 0df1
	call	_dl_dtmf_tone_on		; 0df2
	ld	hl,_dl_dial_step_tone_wait		; 0df5
	ld	(_dl_dial_step_fn),hl		; 0df8
	ld	a,(_dl_dial_tone_ticks)		; 0dfb
	ld	(_dl_dial_countdown),a		; 0dfe
	jr	L0e45		; 0e01
L0e03:
	ld	a,0c8h		; 0e03
	ld	(_dl_dial_countdown),a		; 0e05
	ld	hl,_dl_dial_step_gap_wait		; 0e08
	ld	(_dl_dial_step_fn),hl		; 0e0b
	jr	L0e45		; 0e0e
;----------------------------------------------------------------------------------------------
; dl_dial_step_tone_wait  (0e10h, 22 B)  tone duration countdown; at 0: tone off, gap wait for dl_dial_gap_ticks
;----------------------------------------------------------------------------------------------
_dl_dial_step_tone_wait::
	ld	hl,_dl_dial_countdown		; 0e10
	dec	(hl)		; 0e13
	jr	nz,L0e45		; 0e14
	ld	hl,_dl_dial_step_gap_wait		; 0e16
	ld	(_dl_dial_step_fn),hl		; 0e19
	ld	a,(_dl_dial_gap_ticks)		; 0e1c
	ld	(_dl_dial_countdown),a		; 0e1f
	call	_dl_dtmf_tone_off		; 0e22
	ret		; 0e25
;----------------------------------------------------------------------------------------------
; dl_dial_step_gap_wait  (0e26h, 32 B)  gap countdown; at 0 advance the pointer: more digits -> next digit, else idle + dl_dial_done = 1
;----------------------------------------------------------------------------------------------
_dl_dial_step_gap_wait::
	ld	hl,_dl_dial_countdown		; 0e26
	dec	(hl)		; 0e29
	jr	nz,L0e45		; 0e2a
	ld	hl,(_dl_dial_ptr)		; 0e2c
	inc	hl		; 0e2f
	ld	(_dl_dial_ptr),hl		; 0e30
	ld	hl,(_dl_dial_ptr)		; 0e33
	ld	a,(hl)		; 0e36
	and	a		; 0e37
	jr	nz,L0de6		; 0e38
	ld	hl,_dl_dial_step_idle		; 0e3a
	ld	(_dl_dial_step_fn),hl		; 0e3d
	ld	a,01h		; 0e40
	ld	(_dl_dial_done),a		; 0e42
L0e45:
	ret		; 0e45
;----------------------------------------------------------------------------------------------
; dl_modem_init_regs  (0e46h, 29 B)  modem/DTMF chip register set-up: r0 = 19h, r1 = 18h, r3 = 80h, r4 = 25h
;----------------------------------------------------------------------------------------------
_dl_modem_init_regs::
	ld	e,19h		; 0e46
	ld	l,00h		; 0e48
	call	_dl_modem_reg_write_le		; 0e4a
	ld	e,18h		; 0e4d
	ld	l,01h		; 0e4f
	call	_dl_modem_reg_write_le		; 0e51
	ld	e,80h		; 0e54
	ld	l,03h		; 0e56
	call	_dl_modem_reg_write_le		; 0e58
	ld	e,25h		; 0e5b
	ld	l,04h		; 0e5d
	call	_dl_modem_reg_write_le		; 0e5f
	ret		; 0e62
;----------------------------------------------------------------------------------------------
; dl_modem_r0_1b  (0e63h, 8 B)  r0 = 1Bh
;----------------------------------------------------------------------------------------------
_dl_modem_r0_1b::
	ld	e,1bh		; 0e63
	ld	l,00h		; 0e65
	call	_dl_modem_reg_write_le		; 0e67
	ret		; 0e6a
;----------------------------------------------------------------------------------------------
; dl_modem_r0_19  (0e6bh, 8 B)  r0 = 19h
;----------------------------------------------------------------------------------------------
_dl_modem_r0_19::
	ld	e,19h		; 0e6b
	ld	l,00h		; 0e6d
	call	_dl_modem_reg_write_le		; 0e6f
	ret		; 0e72
;----------------------------------------------------------------------------------------------
; dl_modem_r1_08_r0_1b  (0e73h, 15 B)  r1 = 08h, r0 = 1Bh
;----------------------------------------------------------------------------------------------
_dl_modem_r1_08_r0_1b::
	ld	e,08h		; 0e73
	ld	l,01h		; 0e75
	call	_dl_modem_reg_write_le		; 0e77
	ld	e,1bh		; 0e7a
	ld	l,00h		; 0e7c
	call	_dl_modem_reg_write_le		; 0e7e
	ret		; 0e81
;----------------------------------------------------------------------------------------------
; dl_modem_r1_88_r0_1b  (0e82h, 15 B)  r1 = 88h, r0 = 1Bh
;----------------------------------------------------------------------------------------------
_dl_modem_r1_88_r0_1b::
	ld	e,88h		; 0e82
	ld	l,01h		; 0e84
	call	_dl_modem_reg_write_le		; 0e86
	ld	e,1bh		; 0e89
	ld	l,00h		; 0e8b
	call	_dl_modem_reg_write_le		; 0e8d
	ret		; 0e90
;----------------------------------------------------------------------------------------------
; dl_modem_r3_00  (0e91h, 8 B)  r3 = 00h
;----------------------------------------------------------------------------------------------
_dl_modem_r3_00::
	ld	e,00h		; 0e91
	ld	l,03h		; 0e93
	call	_dl_modem_reg_write_le		; 0e95
	ret		; 0e98
;----------------------------------------------------------------------------------------------
; dl_modem_r3_80  (0e99h, 8 B)  r3 = 80h
;----------------------------------------------------------------------------------------------
_dl_modem_r3_80::
	ld	e,80h		; 0e99
	ld	l,03h		; 0e9b
	call	_dl_modem_reg_write_le		; 0e9d
	ret		; 0ea0
;----------------------------------------------------------------------------------------------
; dl_dtmf_tone_on  (0ea1h, 36 B)  register entry L = code: r3 = (r3 & F0h) | code | 10h & ~20h; r0 |= 02h & ~40h
;----------------------------------------------------------------------------------------------
_dl_dtmf_tone_on::
	push	hl		; 0ea1
	ld	l,03h		; 0ea2
	call	_dl_modem_reg_read		; 0ea4
	pop	hl		; 0ea7
	and	0f0h		; 0ea8
	or	l		; 0eaa
	set	4,a		; 0eab
	res	5,a		; 0ead
	ld	e,a		; 0eaf
	ld	l,03h		; 0eb0
	call	_dl_modem_reg_write_le		; 0eb2
	ld	l,00h		; 0eb5
	call	_dl_modem_reg_read		; 0eb7
	set	1,a		; 0eba
	res	6,a		; 0ebc
	ld	e,a		; 0ebe
	ld	l,00h		; 0ebf
	call	_dl_modem_reg_write_le		; 0ec1
	ret		; 0ec4
;----------------------------------------------------------------------------------------------
; dl_dtmf_tone_off  (0ec5h, 29 B)  r3 &= C0h; r0 &= ~(40h | 02h)
;----------------------------------------------------------------------------------------------
_dl_dtmf_tone_off::
	ld	l,03h		; 0ec5
	call	_dl_modem_reg_read		; 0ec7
	and	0c0h		; 0eca
	ld	e,a		; 0ecc
	ld	l,03h		; 0ecd
	call	_dl_modem_reg_write_le		; 0ecf
	ld	l,00h		; 0ed2
	call	_dl_modem_reg_read		; 0ed4
	res	6,a		; 0ed7
	res	1,a		; 0ed9
	ld	e,a		; 0edb
	ld	l,00h		; 0edc
	call	_dl_modem_reg_write_le		; 0ede
	ret		; 0ee1
;----------------------------------------------------------------------------------------------
; dl_modem_reg_read  (0ee2h, 69 B)  register entry L = register (0-7) -> A: bit-banged read through latch 41h (bit2 = strobe, bit1 = clock,
; bits 4-6 = register; data in on port 41h bit4; an extra clock per bit when dl_modem_probe_flags bit0 is set)
;----------------------------------------------------------------------------------------------
_dl_modem_reg_read::
	sla	l		; 0ee2
	sla	l		; 0ee4
	sla	l		; 0ee6
	sla	l		; 0ee8
	ld	a,(_dl_p41_shadow)		; 0eea
	set	2,a		; 0eed
	and	0efh		; 0eef
	and	0dfh		; 0ef1
	and	0bfh		; 0ef3
	or	l		; 0ef5
	set	1,a		; 0ef6
	out0	(41h),a		; 0ef8
	res	2,a		; 0efb
	ld	b,08h		; 0efd
	ld	hl,_dl_modem_probe_flags		; 0eff
	bit	0,(hl)		; 0f02
	jr	z,L0f10		; 0f04
L0f06:
	set	1,a		; 0f06
	out0	(41h),a		; 0f08
	res	1,a		; 0f0b
	out0	(41h),a		; 0f0d
L0f10:
	in0	l,(41h)		; 0f10
	bit	4,l		; 0f13
	scf		; 0f15
	jr	nz,L0f19		; 0f16
	ccf		; 0f18
L0f19:
	rr	h		; 0f19
	djnz	L0f06		; 0f1b
	ld	a,(_dl_p41_shadow)		; 0f1d
	set	2,a		; 0f20
	out0	(41h),a		; 0f22
	ld	a,h		; 0f25
	ret		; 0f26
;----------------------------------------------------------------------------------------------
; dl_modem_reg_write  (0f27h, 79 B)  C-callable (reg, value): reg in HL (arg1), value at (ix+6); 0f37h = register entry L = reg, E = value:
; DI, 8 data bits LSB first on latch 41h bit0 clocked by bit1, then bit3 low/high strobe, dl_crit_exit
;----------------------------------------------------------------------------------------------
_dl_modem_reg_write::
	push	ix		; 0f27
	ld	ix,00h		; 0f29
	add	ix,sp		; 0f2d
	ld	e,(ix+6)		; 0f2f
	ld	d,(ix+7)		; 0f32
	pop	ix		; 0f35
_dl_modem_reg_write_le::
	sla	l		; 0f37
	sla	l		; 0f39
	sla	l		; 0f3b
	sla	l		; 0f3d
	call	_dl_irq_disable		; 0f3f
	ld	a,(_dl_p41_shadow)		; 0f42
	set	2,a		; 0f45
	and	0efh		; 0f47
	and	0dfh		; 0f49
	and	0bfh		; 0f4b
	or	l		; 0f4d
	ld	b,08h		; 0f4e
L0f50:
	srl	e		; 0f50
	jr	nc,L0f58		; 0f52
	res	0,a		; 0f54
	jr	L0f5a		; 0f56
L0f58:
	set	0,a		; 0f58
L0f5a:
	set	1,a		; 0f5a
	out0	(41h),a		; 0f5c
	res	1,a		; 0f5f
	out0	(41h),a		; 0f61
	djnz	L0f50		; 0f64
	res	3,a		; 0f66
	set	1,a		; 0f68
	out0	(41h),a		; 0f6a
	set	3,a		; 0f6d
	out0	(41h),a		; 0f6f
	call	_dl_crit_exit		; 0f72
	ret		; 0f75
;----------------------------------------------------------------------------------------------
; dl_modem_probe  (0f76h, 53 B)  write 15h to r0 and read back; on mismatch set dl_modem_probe_flags bit0 and try r4 = 35h (mismatch -> 0); r1 = 04h
;----------------------------------------------------------------------------------------------
_dl_modem_probe::
	xor	a		; 0f76
	ld	(_dl_modem_probe_flags),a		; 0f77
	ld	e,15h		; 0f7a
	ld	l,00h		; 0f7c
	call	_dl_modem_reg_write_le		; 0f7e
	ld	l,00h		; 0f81
	call	_dl_modem_reg_read		; 0f83
	cp	15h		; 0f86
	jr	z,L0fa3		; 0f88
	set	0,a		; 0f8a
	ld	(_dl_modem_probe_flags),a		; 0f8c
	ld	e,35h		; 0f8f
	ld	l,04h		; 0f91
	call	_dl_modem_reg_write_le		; 0f93
	ld	l,04h		; 0f96
	call	_dl_modem_reg_read		; 0f98
	cp	35h		; 0f9b
	jr	z,L0fa3		; 0f9d
	xor	a		; 0f9f
	ld	(_dl_modem_probe_flags),a		; 0fa0
L0fa3:
	ld	e,04h		; 0fa3
	ld	l,01h		; 0fa5
	call	_dl_modem_reg_write_le		; 0fa7
	ret		; 0faa
;----------------------------------------------------------------------------------------------
; dl_debounce_tick  (0fabh, 118 B)  INT2 hook: when dl_debounce_active, read modem r2 and run the 8 debounce slots selected by
; dl_debounce_mask (slot: countdown, state, bitmask, count, -, reload, on-threshold, off-threshold; IX -> slot)
;----------------------------------------------------------------------------------------------
_dl_debounce_tick::
	ld	a,(_dl_debounce_active)		; 0fab
	or	a		; 0fae
	jp	z,L1020		; 0faf
	ld	l,02h		; 0fb2
	call	_dl_modem_reg_read		; 0fb4
	ld	(_dl_modem_reg2),a		; 0fb7
	ld	b,00h		; 0fba
	ld	hl,_dl_debounce_slots		; 0fbc
	push	hl		; 0fbf
	pop	ix		; 0fc0
	ld	a,(_dl_debounce_mask)		; 0fc2
	ld	c,a		; 0fc5
L0fc6:
	srl	c		; 0fc6
	jp	nc,L1011		; 0fc8
	dec	(hl)		; 0fcb
	jr	nz,L1011		; 0fcc
	ld	a,(ix+5)		; 0fce
	ld	(hl),a		; 0fd1
	inc	hl		; 0fd2
	push	hl		; 0fd3
	ld	a,(hl)		; 0fd4
	cp	00h		; 0fd5
	inc	hl		; 0fd7
	jr	z,L0ff6		; 0fd8
	ld	a,(_dl_modem_reg2)		; 0fda
	and	(hl)		; 0fdd
	cp	(hl)		; 0fde
	inc	hl		; 0fdf
	jr	z,L0ff1		; 0fe0
	inc	(hl)		; 0fe2
	ld	a,(ix+6)		; 0fe3
	cp	(hl)		; 0fe6
	pop	hl		; 0fe7
	jr	z,L0fec		; 0fe8
	jr	nc,L1011		; 0fea
L0fec:
	ld	a,00h		; 0fec
	ld	(hl),a		; 0fee
	jr	L1011		; 0fef
L0ff1:
	ld	(hl),00h		; 0ff1
	pop	hl		; 0ff3
	jr	L1011		; 0ff4
L0ff6:
	ld	a,(_dl_modem_reg2)		; 0ff6
	and	(hl)		; 0ff9
	cp	(hl)		; 0ffa
	inc	hl		; 0ffb
	inc	hl		; 0ffc
	jr	nz,L100e		; 0ffd
	inc	(hl)		; 0fff
	ld	a,(ix+7)		; 1000
	cp	(hl)		; 1003
	pop	hl		; 1004
	jr	z,L1009		; 1005
	jr	nc,L1011		; 1007
L1009:
	ld	a,01h		; 1009
	ld	(hl),a		; 100b
	jr	L1011		; 100c
L100e:
	ld	(hl),00h		; 100e
	pop	hl		; 1010
L1011:
	ld	de,08h		; 1011
	add	ix,de		; 1014
	push	ix		; 1016
	pop	hl		; 1018
	inc	b		; 1019
	ld	a,b		; 101a
	cp	08h		; 101b
	jp	nz,L0fc6		; 101d
L1020:
	ret		; 1020
;----------------------------------------------------------------------------------------------
; dl_p40_sel_bits_set7  (1021h, 12 B)  latch 40h bits 0-2 := 7 (through port40_out_shadow)
;----------------------------------------------------------------------------------------------
_dl_p40_sel_bits_set7::
	ld	a,(_port40_out_shadow)		; 1021
	or	07h		; 1024
	ld	(_port40_out_shadow),a		; 1026
	out0	(40h),a		; 1029
	ret		; 102c
;----------------------------------------------------------------------------------------------
; dl_p40_sel_bits_set2  (102dh, 14 B)  latch 40h bits 0-2 := 2
;----------------------------------------------------------------------------------------------
_dl_p40_sel_bits_set2::
	ld	a,(_port40_out_shadow)		; 102d
	and	0fah		; 1030
	or	02h		; 1032
	ld	(_port40_out_shadow),a		; 1034
	out0	(40h),a		; 1037
	ret		; 103a
;----------------------------------------------------------------------------------------------
; dl_status_default  (103bh, 33 B)  default contents of the application dl status block (8005h, 33 B; struct copy by dl_status_block_check)
;----------------------------------------------------------------------------------------------
_dl_status_default::
	.db	0ah,0ah,14h,45h,01h,0f4h,01h,00h,3ch,06h,0ch,00h,01h,0ah,0ah,01h	; 103b
	.db	0ah,0ah,01h,05h,0ah,01h,0ah,0ah,01h,03h,14h,01h,0ah,05h,01h,0ah	; 104b
	.db	05h	; 105b
;----------------------------------------------------------------------------------------------
; dl_debounce_bit_tab  (105ch, 4 B)  slot index -> dl_debounce_mask bit (slots 0-3)
;----------------------------------------------------------------------------------------------
_dl_debounce_bit_tab::
	.db	01h,02h,04h,08h	; 105c

;==============================================================================================
; Output latch shadows and the dial sequencer state: RAM e016-e03b (after the ISR state of dlb_crt0.asm;
; dl_agent.c continues at e03c with the debounce slots)
;==============================================================================================
	.seg	RAM_E000
_dl_p41_shadow::	.ds	1			; e016  output latch 41h shadow
_dl_p42_shadow::	.ds	1			; e017  output latch 42h shadow
_dl_p43_shadow::	.ds	1			; e018  output latch 43h shadow
ram_gap_e019:		.ds	1			; e019  not referenced
_dl_p63_shadow::	.ds	1			; e01a  output latch 63h shadow
_dl_c0_shadow::		.ds	1			; e01b  port C0 (reset-window flash sector select) shadow
_dl_dial_step_fn::	.ds	2			; e01c  current sequencer step, run by dl_dial_step every INT2
_dl_dial_tone_ticks::	.ds	1			; e01e  tone length in INT2 ticks (from dl_nv_body)
_dl_dial_gap_ticks::	.ds	1			; e01f  gap length in INT2 ticks (from dl_nv_body)
_dl_dial_done::		.ds	1			; e020  set when the digit string has been dialled
_dl_modem_probe_flags::	.ds	1			; e021  bit0: an extra clock per bit on the modem register interface
_dl_cell_e022::		.ds	1			; e022  cleared by dl_agent_init
_dl_callback_digits::	.ds	21			; e023-e037  callback digit string built by dl_agent.c, dialled by dl_dial_start
_dl_dial_ptr::		.ds	2			; e038  next digit to dial
_dl_dial_countdown::	.ds	1			; e03a  INT2 ticks left in the current tone / gap
_dl_modem_reg2::	.ds	1			; e03b  last modem register 2 value read

;==============================================================================================
; RAM image of the serial EEPROM contents (f55b-f5f6, 9ch bytes), read and written by the shared EEPROM module
; through the bit-bang primitives above
;==============================================================================================
	.seg	RAM_F559
_eeprom_image_buf::	.ds	09ch			; f55b-f5f6
