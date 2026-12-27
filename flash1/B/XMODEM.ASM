; XMODEM.ASM -- from src/flash1/dl_b/dlb_xmodem.asm
; FLASH1 image B ("Download Appl 0.95"): serial block-transfer state machine on ASCI1 (3862-42ce).
; Hand-written assembly (register arguments, handler pointers run with jp (hl), shared tails): an XMODEM-style
; protocol -- 128-byte (SOH) / 1024-byte (STX) blocks, block number + complement, CRC-16 (dl_crc16_update),
; ACK 06h / NAK 15h / CAN 18h / EOT 04h, receiver start with 'C' (43h), 1Ah padding.  Three handler pointers
; drive it: dl_xm_rx_fn (byte received, E = byte), dl_xm_tx_fn (transmitter ready) and dl_xm_timeout_fn (run
; by dl_xm_tick when dl_xm_timer counts down to zero).  Received data goes to the 2014h-byte buffer at
; dl_xm_buf (wrapping at its end); dl_xm_buf_wr/_rd are the fill and drain pointers.
; dl_xm_state: 1 = transmit session, 2 = receive session, 3 = idle/finished.
	.z180
	.defseg	RAM_E000			; agent RAM: this module's cells e08e-e0cf follow the display cells of dlb_display.c
CNTLA1	.equ	01h		; ASCI channel 1 control A
CNTLB1	.equ	03h		; ASCI channel 1 control B
STAT1	.equ	05h		; ASCI channel 1 status (bit0 TIE, bit2 CTS1E, bit3 RIE, bits4-6 PE/FE/OVRN)
TDR1	.equ	07h		; ASCI channel 1 transmit data
DL_XM_BUF_SIZE	.equ	2014h	; receive buffer size (8 blocks of 1024 + 20)
XM_ACK	.equ	06h
XM_NAK	.equ	15h
XM_CAN	.equ	18h
XM_SUB	.equ	1ah		; block padding byte
XM_C	.equ	43h		; receiver-ready request (CRC mode)
	.extern	_dl_crc16_update

;---- dl_xm_init  (3862)  reset buffer pointers, handlers and state (idle)
_dl_xm_init::
	ld	hl,_dl_xm_buf
	ld	(_dl_xm_buf_wr),hl
	ld	(_dl_xm_buf_rd),hl
	ld	(_dl_xm_tx_acked),hl
	ld	(_dl_xm_tx_cur),hl
	ld	de,DL_XM_BUF_SIZE
	add	hl,de
	ld	(_dl_xm_buf_end),hl
	ld	hl,00h
	ld	(_dl_xm_crc),hl
	ld	(_dl_xm_u16_e0b4),hl
	ld	(_dl_rx_remaining),hl
	ld	hl,dl_xm_rx_ignore
	ld	(_dl_xm_rx_fn),hl
	ld	hl,dl_xm_tx_done
	ld	(_dl_xm_tx_fn),hl
	xor	a
	ld	(_dl_xm_blk_num),a
	ld	(_dl_xm_u8_e0c4),a
	ld	(_dl_xm_u8_e0b9),a
	ld	a,03h
	ld	(_dl_xm_state),a
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
_dl_xm_tmo_none::		; shared ret: timeout handler that does nothing
	ret

;---- dl_xm_rx_start  (38a6)  start a receive session: returns A=1 if a transmit is active, else sends 'C' and arms the receiver
_dl_xm_rx_start::
	ld	a,(_dl_xm_state)
	cp	01h
	jr	z,L_3907
	ld	a,02h
	ld	(_dl_xm_state),a
	ld	hl,_dl_xm_buf
	ld	(_dl_xm_buf_wr),hl
	ld	(_dl_xm_buf_rd),hl
	ld	hl,(_dl_xm_buf_wr)
	ld	(_dl_xm_pkt_wr),hl
	ld	(_dl_xm_blk_start),hl
	ld	hl,00h
	ld	(_dl_xm_u16_e0b4),hl
	ld	(_dl_rx_remaining),hl
	ld	(_dl_xm_u16_e0a8),hl
	ld	a,04h
	ld	(_dl_xm_retries),a
	xor	a
	ld	(_dl_xm_u8_e0c2),a
	ld	(_dl_xm_u8_e0c3),a
	ld	(_dl_xm_u8_e0b9),a
	ld	(_dl_xm_u8_e0b8),a
	ld	(_dl_xm_flags),a
L_38e5:
	di
	ld	a,XM_C
	out0	(TDR1),a
	ld	hl,dl_xm_rx_hdr
	ld	(_dl_xm_rx_fn),hl
	xor	a
	ld	(_dl_rx_status),a
	ld	(_dl_xm_blk_num),a
	ld	hl,03e8h
	ld	(_dl_xm_timer),hl
	ld	hl,dl_xm_rx_start_tmo
	ld	(_dl_xm_timeout_fn),hl
	xor	a
	ei
	ret
L_3907:
	ld	a,01h
	ret
dl_xm_rx_start_tmo:		; no header after 'C': retry up to dl_xm_retries times, then send CAN
	ld	a,(_dl_xm_retries)
	or	a
	jr	z,L_3916
	dec	a
	ld	(_dl_xm_retries),a
	jr	nz,L_38e5
L_3916:
	in0	a,(STAT1)
	or	01h
	and	0fbh
	out0	(STAT1),a
	ld	a,XM_CAN
	out0	(TDR1),a
	ld	hl,dl_xm_rx_abort_done
	ld	(_dl_xm_tx_fn),hl
	ret
dl_xm_tx_off_abort:		; (no reference found) disable TX interrupt, 300-tick wait, then dl_xm_rx_abort_done
	in0	a,(STAT1)
	and	0feh
	and	0fbh
	out0	(STAT1),a
	ld	hl,012ch
	ld	(_dl_xm_timer),hl
	ld	hl,dl_xm_rx_abort_done
	ld	(_dl_xm_timeout_fn),hl
	ret
dl_xm_rx_abort_done:		; after CAN: TX interrupt off, state idle(3), rx_status=4, evt_data_pending=2
	in0	a,(STAT1)
	and	0feh
	and	0fbh
	out0	(STAT1),a
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
	ld	a,03h
	ld	(_dl_xm_state),a
	ld	a,04h
	ld	(_dl_rx_status),a
	ld	a,02h
	ld	(_dl_evt_data_pending),a
	ret

;---- dl_xm_rx_isr  (3963)  ASCI1 receive interrupt body: E=STAT1, L=byte; error bits clear EFR, else dispatch to dl_xm_rx_fn with E=byte
_dl_xm_rx_isr::
	ld	a,e
	and	70h
	jr	z,L_3971
	in0	a,(CNTLA1)
	and	0f7h
	out0	(CNTLA1),a
	ret
L_3971:
	ld	e,l
	ld	hl,(_dl_xm_rx_fn)
	jp	(hl)
	ret
dl_xm_rx_hdr:		; rx handler: wait for SOH(1)/STX(2)/EOT(4)/CAN(18h)
	and	70h
	jp	nz,L_398f
	ld	a,e
	cp	02h
	jr	z,dl_xm_rx_stx
	cp	01h
	jr	z,dl_xm_rx_soh
	cp	04h
	jp	z,dl_xm_rx_eot
	cp	XM_CAN
	jp	z,dl_xm_rx_cancel
L_398f:
	ret
dl_xm_rx_cancel:		; CAN received: stop (state 3, rx_status=4, evt_data_pending=2)
	ld	hl,dl_xm_rx_ignore
	ld	(_dl_xm_rx_fn),hl
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
	ld	a,04h
	ld	(_dl_rx_status),a
	ld	a,03h
	ld	(_dl_xm_state),a
	ld	a,02h
	ld	(_dl_evt_data_pending),a
	ret
dl_xm_rx_soh:		; 128-byte block header
	ld	hl,80h
	ld	(_dl_xm_count),hl
	ld	de,(_dl_rx_remaining)
	add	hl,de
	ld	(_dl_rx_remaining_next),hl
	jr	L_39ca
dl_xm_rx_stx:		; 1024-byte block header
	ld	hl,0400h
	ld	(_dl_xm_count),hl
	ld	de,(_dl_rx_remaining)
	add	hl,de
	ld	(_dl_rx_remaining_next),hl
L_39ca:
	or	a
	ld	de,DL_XM_BUF_SIZE
	sbc	hl,de
	jr	c,L_39d4
	jr	dl_xm_rx_cancel
L_39d4:
	xor	a
	ld	(_dl_xm_crc),a
	ld	(_dl_xm_crc_hi),a
	ld	(_dl_rx_status),a
	ld	hl,0fah
	ld	(_dl_xm_timer),hl
	ld	hl,(_dl_xm_buf_wr)
	ld	(_dl_xm_pkt_wr),hl
	ld	hl,dl_xm_rx_blk_tmo
	ld	(_dl_xm_timeout_fn),hl
	ld	hl,dl_xm_rx_blknum
	ld	(_dl_xm_rx_fn),hl
	ret
dl_xm_rx_blk_tmo:		; block did not complete: NAK, 2000 ticks, then dl_xm_rx_tmo_cancel
	ld	e,XM_NAK
	call	_dl_xm_send_ctrl
	ld	hl,07d0h
	ld	(_dl_xm_timer),hl
	ld	hl,dl_xm_rx_tmo_cancel
	ld	(_dl_xm_timeout_fn),hl
	ld	hl,dl_xm_rx_hdr
	ld	(_dl_xm_rx_fn),hl
	ret
dl_xm_rx_blknum:		; rx handler: block number byte
	and	70h
	jp	nz,dl_xm_rx_blk_bad
	ld	hl,(_dl_xm_pkt_wr)
	ld	(hl),e
	ld	hl,dl_xm_rx_blknum_cpl
	ld	(_dl_xm_rx_fn),hl
	ld	hl,0fah
	ld	(_dl_xm_timer),hl
	ret
dl_xm_rx_blknum_chk:		; compare block number with the expected one (previous: resend ACK, expected: accept, else CAN)
	ld	a,(_dl_xm_flags)
	and	01h
	jr	z,L_3a31
	ld	hl,_dl_xm_blk_cand
	jr	L_3a34
L_3a31:
	ld	hl,_dl_xm_blk_num
L_3a34:
	ld	a,e
	dec	a
	cp	(hl)
	jp	z,dl_xm_rx_blk_repeat
	ld	a,e
	cp	(hl)
	jr	z,L_3a58
	jp	L_3a55
L_3a41:
	ld	a,(_dl_xm_flags)
	and	01h
	jp	nz,dl_xm_rx_blknum_chk
	ld	a,e
	ld	(_dl_xm_blk_cand),a
	ld	hl,0fah
	ld	(_dl_xm_timer),hl
	jr	dl_xm_rx_blknum_chk
L_3a55:
	jp	dl_xm_rx_seq_bad
L_3a58:
	ld	a,(_dl_xm_flags)
	or	01h
	ld	(_dl_xm_flags),a
	ld	hl,(_dl_xm_blk_start)
	ld	(_dl_xm_cmp_cur),hl
	ld	hl,dl_xm_rx_data_cmp
	ld	(_dl_xm_rx_fn),hl
	ret
dl_xm_rx_data_cmp:		; rx handler: data byte in compare mode (verify against the stored block)
	and	70h
	jp	nz,dl_xm_rx_blk_bad
	ld	hl,0fah
	ld	(_dl_xm_timer),hl
	ld	hl,(_dl_xm_cmp_cur)
	ld	a,e
	cp	(hl)
	inc	hl
	ld	(_dl_xm_cmp_cur),hl
	jp	nz,dl_xm_rx_blk_bad
	ex	de,hl
	ld	hl,_dl_xm_buf+DL_XM_BUF_SIZE
	xor	a
	sbc	hl,de
	jr	c,L_3a92
	jr	z,L_3a92
	jp	L_3a98
L_3a92:
	ld	hl,_dl_xm_buf
	ld	(_dl_xm_cmp_cur),hl
L_3a98:
	ld	hl,(_dl_xm_count)
	dec	hl
	ld	(_dl_xm_count),hl
	ld	a,l
	or	h
	jr	z,L_3aa4
	ret
L_3aa4:
	ld	hl,02h
	ld	(_dl_xm_count),hl
	ld	hl,3ab1h
	ld	(_dl_xm_rx_fn),hl
	ret
	and	70h
	jp	nz,L_3b32
	ld	hl,0fah
	ld	(_dl_xm_timer),hl
	ld	hl,(_dl_xm_count)
	dec	hl
	ld	(_dl_xm_count),hl
	ld	a,l
	or	h
	jr	z,L_3ac8
	ret
L_3ac8:
	ld	hl,(_dl_xm_cmp_cur)
	ex	de,hl
	ld	hl,(_dl_xm_buf_wr)
	xor	a
	sbc	hl,de
	jr	z,L_3ad7
	jp	_dl_xm_send_ack
L_3ad7:
	ld	a,(_dl_xm_blk_cand)
	ld	(_dl_xm_blk_num),a
	ld	a,(_dl_xm_flags)
	and	0feh
	ld	(_dl_xm_flags),a
	jp	_dl_xm_send_ack
dl_xm_rx_blknum_cpl:		; rx handler: block number complement
	and	70h
	jp	nz,dl_xm_rx_blk_bad
	ld	a,e
	cpl
	ld	hl,(_dl_xm_pkt_wr)
	cp	(hl)
	ld	e,a
	jp	z,L_3a41
	ld	hl,(_dl_xm_count)
	inc	hl
	inc	hl
	jp	L_3b32
dl_xm_rx_blk_repeat:		; previous block repeated: swallow it (compare mode or store mode)
	xor	a
	ld	(_dl_xm_u8_e0b9),a
	ld	hl,0fah
	ld	(_dl_xm_timer),hl
	ld	a,(_dl_xm_flags)
	and	01h
	jr	z,L_3b24
	ld	hl,(_dl_xm_cmp_cur)
	ld	(_dl_xm_blk_start),hl
	ld	a,e
	ld	(_dl_xm_blk_cand),a
	ld	(_dl_xm_blk_num),a
	ld	hl,dl_xm_rx_data_cmp
	ld	(_dl_xm_rx_fn),hl
	ret
L_3b24:
	ld	hl,dl_xm_rx_data
	ld	(_dl_xm_rx_fn),hl
	ret
dl_xm_rx_blk_bad:		; bad byte: count the error, resync to the block start
	ld	hl,(_dl_xm_count)
	inc	hl
	ld	(_dl_xm_count),hl
L_3b32:
	ld	hl,(_dl_xm_buf_wr)
	ld	(_dl_xm_pkt_wr),hl
	ld	hl,(_dl_xm_blk_start)
	ld	(_dl_xm_cmp_cur),hl
	ld	hl,(_dl_xm_count)
	ld	h,a
	or	l
	jr	z,dl_xm_rx_nak_wait
	ld	hl,dl_xm_rx_drain
	ld	(_dl_xm_rx_fn),hl
	ret
dl_xm_rx_drain:		; rx handler: swallow the rest of the bad block, then NAK
	ld	hl,0fah
	ld	(_dl_xm_timer),hl
	ld	hl,(_dl_xm_count)
	dec	hl
	ld	(_dl_xm_count),hl
	ld	a,l
	or	h
	jr	z,dl_xm_rx_nak_wait
	ret
dl_xm_rx_nak_wait:		; send NAK, 2000 ticks, then dl_xm_rx_tmo_nak_cancel
	ld	e,XM_NAK
	call	_dl_xm_send_ctrl
	ld	hl,07d0h
	ld	(_dl_xm_timer),hl
	ld	hl,dl_xm_rx_tmo_nak_cancel
	ld	(_dl_xm_timeout_fn),hl
	ld	hl,dl_xm_rx_hdr
	ld	(_dl_xm_rx_fn),hl
	ret
dl_xm_rx_data:		; rx handler: data byte in store mode (buffer + CRC)
	and	70h
	jp	nz,dl_xm_rx_blk_bad
	ld	hl,(_dl_xm_pkt_wr)
	ld	(hl),e
	inc	hl
	ld	(_dl_xm_pkt_wr),hl
	ld	ix,_dl_xm_crc
	call	_dl_crc16_update
	ld	hl,0fah
	ld	(_dl_xm_timer),hl
	ld	de,(_dl_xm_pkt_wr)
	ld	hl,_dl_xm_buf+DL_XM_BUF_SIZE
	or	a
	sbc	hl,de
	jr	c,L_3ba1
	jr	z,L_3ba1
	jp	L_3ba7
L_3ba1:
	ld	hl,_dl_xm_buf
	ld	(_dl_xm_pkt_wr),hl
L_3ba7:
	ld	hl,(_dl_xm_count)
	dec	hl
	ld	(_dl_xm_count),hl
	ld	a,l
	or	h
	jr	z,L_3bb3
	ret
L_3bb3:
	ld	hl,dl_xm_rx_crc_hi
	ld	(_dl_xm_rx_fn),hl
	ret
dl_xm_rx_crc_hi:		; rx handler: CRC high byte
	and	70h
	jp	nz,dl_xm_rx_blk_bad
	ld	hl,(_dl_xm_pkt_wr)
	ld	(hl),e
	ld	hl,dl_xm_rx_crc_lo
	ld	(_dl_xm_rx_fn),hl
	ld	hl,0fah
	ld	(_dl_xm_timer),hl
	ret
dl_xm_rx_crc_lo:		; rx handler: CRC low byte: accept the block or NAK
	and	70h
	jp	nz,dl_xm_rx_blk_bad
	ld	ix,_dl_xm_crc
	ld	l,(ix+00h)
	ld	h,(ix+01h)
	ld	ix,(_dl_xm_pkt_wr)
	ld	b,(ix+00h)
	ld	c,e
	xor	a
	sbc	hl,bc
	jp	nz,dl_xm_rx_crc_bad
	ld	hl,(_dl_rx_remaining_next)
	ld	(_dl_rx_remaining),hl
	ld	hl,(_dl_xm_buf_wr)
	ld	(_dl_xm_blk_start),hl
	ld	hl,(_dl_xm_pkt_wr)
	ld	(_dl_xm_buf_wr),hl
	ld	hl,dl_xm_rx_nak_blk
	ld	(_dl_xm_timeout_fn),hl
	xor	a
	ld	(_dl_rx_status),a
	ld	a,(_dl_xm_blk_cand)
	ld	(_dl_xm_blk_num),a
	ld	a,02h
	ld	(_dl_evt_data_pending),a
	ld	a,07h
	ld	(_dl_xm_u8_e0b8),a
	ret
dl_xm_rx_nak_blk:		; NAK the block
	ld	e,XM_NAK
	jr	L_3c20

;---- dl_xm_send_ack  (3c1e)  send ACK (E=6 / E=15h NAK at dl_xm_rx_nak_blk), 2000 ticks, then dl_xm_rx_tmo_nak_cancel
_dl_xm_send_ack::
	ld	e,XM_ACK
L_3c20:
	call	_dl_xm_send_ctrl
	ld	hl,dl_xm_rx_hdr
	ld	(_dl_xm_rx_fn),hl
	ld	hl,(_dl_xm_u16_e0b4)
	ld	d,00h
	ld	a,(_dl_xm_u8_e0b9)
	ld	e,a
	add	hl,de
	ld	(_dl_xm_u16_e0b4),hl
	ld	hl,07d0h
	ld	(_dl_xm_timer),hl
	ld	hl,dl_xm_rx_tmo_nak_cancel
	ld	(_dl_xm_timeout_fn),hl
	ret
dl_xm_rx_crc_bad:		; CRC mismatch: NAK, 250 ticks
	ld	e,XM_NAK
	call	_dl_xm_send_ctrl
	ld	hl,0fah
	ld	(_dl_xm_timer),hl
	ld	hl,dl_xm_rx_tmo_nak_cancel
	ld	(_dl_xm_timeout_fn),hl
	ld	hl,dl_xm_rx_hdr
	ld	(_dl_xm_rx_fn),hl
	ret
dl_xm_rx_seq_bad:		; block sequence error: CAN, 300 ticks, then stop
	ld	e,XM_CAN
	call	_dl_xm_send_ctrl
	ld	hl,012ch
	ld	(_dl_xm_timer),hl
	ld	hl,dl_xm_rx_cancel_done
	ld	(_dl_xm_timeout_fn),hl
	ld	hl,dl_xm_rx_hdr
	ld	(_dl_xm_rx_fn),hl
	ret
dl_xm_rx_cancel_done:		; after CAN: state 3, rx_status=4, evt_data_pending=2
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
	ld	a,03h
	ld	(_dl_xm_state),a
	ld	a,04h
	ld	(_dl_rx_status),a
	ld	a,02h
	ld	(_dl_evt_data_pending),a
	ret
dl_xm_rx_ignore:		; rx handler: drop the byte
	ret
dl_xm_rx_eot:		; EOT received: ACK it, then dl_xm_tx_eot_ack_done
	in0	a,(STAT1)
	or	01h
	and	0fbh
	out0	(STAT1),a
	ld	a,XM_ACK
	out0	(TDR1),a
	ld	hl,dl_xm_tx_eot_ack_done
	ld	(_dl_xm_tx_fn),hl
	ret
dl_xm_tx_eot_ack_done:		; final ACK sent: ASCI1 interrupts off, 300 ticks, then dl_xm_rx_finish
	in0	a,(STAT1)
	and	0feh
	and	0fbh
	out0	(STAT1),a
	ld	hl,dl_xm_rx_ignore
	ld	(_dl_xm_rx_fn),hl
	ld	hl,dl_xm_tx_done
	ld	(_dl_xm_tx_fn),hl
	xor	a
	out0	(STAT1),a
	ld	hl,012ch
	ld	(_dl_xm_timer),hl
	ld	hl,dl_xm_rx_finish
	ld	(_dl_xm_timeout_fn),hl
	ret
dl_xm_rx_finish:		; receive complete: evt_data_pending=4, state 3
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
	ld	a,04h
	ld	(_dl_evt_data_pending),a
	ld	a,03h
	ld	(_dl_xm_state),a
	ret
dl_xm_rx_tmo_cancel:		; timeout: send CAN, 300 ticks, then dl_xm_rx_cancel_fin
	in0	a,(STAT1)
	or	01h
	and	0fbh
	out0	(STAT1),a
	ld	a,XM_CAN
	out0	(TDR1),a
	ld	hl,dl_xm_rx_cancel_fin
	ld	(_dl_xm_tx_fn),hl
	ld	hl,012ch
	ld	(_dl_xm_timer),hl
	ld	hl,dl_xm_rx_cancel_fin
	ld	(_dl_xm_timeout_fn),hl
	ret
dl_xm_rx_cancel_fin:		; after CAN: TX interrupt off, state 3, rx_status=4, evt_data_pending=2
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
	in0	a,(STAT1)
	and	0feh
	and	0fbh
	out0	(STAT1),a
	ld	a,03h
	ld	(_dl_xm_state),a
	ld	a,04h
	ld	(_dl_rx_status),a
	ld	a,02h
	ld	(_dl_evt_data_pending),a
	ret
dl_xm_rx_tmo_nak_cancel:		; timeout after NAK/ACK: NAK again, 2000 ticks, then dl_xm_rx_tmo_cancel
	ld	e,XM_NAK
	call	_dl_xm_send_ctrl
	ld	hl,07d0h
	ld	(_dl_xm_timer),hl
	ld	hl,dl_xm_rx_tmo_cancel
	ld	(_dl_xm_timeout_fn),hl
	ret

;---- dl_xm_send_ctrl  (3d2c)  E=control byte: enable TX interrupt, send it, tx handler dl_xm_tx_ctrl_done
_dl_xm_send_ctrl::
	in0	a,(STAT1)
	or	01h
	and	0fbh
	out0	(STAT1),a
	ld	a,e
	out0	(TDR1),a
	ld	hl,dl_xm_tx_ctrl_done
	ld	(_dl_xm_tx_fn),hl
	ret
dl_xm_tx_ctrl_done:		; control byte out: TX interrupt off, tx handler dl_xm_tx_done
	in0	a,(STAT1)
	and	0feh
	and	0fbh
	out0	(STAT1),a
	ld	hl,dl_xm_tx_done
	ld	(_dl_xm_tx_fn),hl
	ret

;---- dl_xm_tx_start  (3d52)  start a transmit session: A=1 if a receive is active, else wait for 'C' (3000 ticks)
_dl_xm_tx_start::
	ld	a,(_dl_xm_state)
	cp	02h
	jr	z,L_3d8c
	ld	a,01h
	ld	(_dl_xm_state),a
	ld	hl,_dl_xm_buf
	ld	(_dl_dial_pos),hl
	ld	(_dl_xm_tx_acked),hl
	ld	de,DL_XM_BUF_SIZE
	add	hl,de
	ld	(_dl_xm_buf_end),hl
	ld	hl,00h
	ld	(_dl_xm_tx_remain),hl
	ld	hl,dl_xm_rx_wait_c
	ld	(_dl_xm_rx_fn),hl
	ld	hl,0bb8h
	ld	(_dl_xm_timer),hl
	ld	hl,dl_xm_tx_start_tmo
	ld	(_dl_xm_timeout_fn),hl
	ld	a,01h
	ld	(_dl_xm_blk_num),a
	ret
L_3d8c:
	ld	a,01h
	ret

;---- dl_xm_tx_block  (3d8f)  HL=block length: send the block at dl_xm_tx_acked (SOH/STX chosen by length, padded with 1Ah)
_dl_xm_tx_block::
	ld	(_dl_xm_count),hl
	ld	(_dl_xm_tx_len),hl
	ex	de,hl
	ld	hl,(_dl_xm_tx_acked)
	ld	(_dl_xm_tx_cur),hl
	xor	a
	ld	(_dl_link_status),a
	ld	a,03h
	ld	(_dl_xm_retries),a
	call	_dl_xm_tx_hdr_select
	di
	call	_dl_xm_tx_kick
	ei
	ret

;---- dl_xm_tx_hdr_select  (3dae)  length<=128: SOH, no pad; else STX with 400h-length pad bytes
_dl_xm_tx_hdr_select::
	ld	de,(_dl_xm_count)
	ld	hl,80h
	or	a
	sbc	hl,de
	jr	nc,L_3dd0
	jr	z,L_3dd0
	ld	hl,dl_xm_tx_stx
	ld	(_dl_xm_tx_fn),hl
	ld	hl,0400h
	ld	de,(_dl_xm_count)
	xor	a
	sbc	hl,de
	ld	(_dl_xm_tx_pad),hl
	ret
L_3dd0:
	ld	(_dl_xm_tx_pad),hl
	ld	hl,dl_xm_tx_soh
	ld	(_dl_xm_tx_fn),hl
	ret
dl_xm_tx_start_tmo:		; no 'C' received: CAN, 300 ticks, then dl_xm_tx_start_fail
	ld	a,03h
	ld	(_dl_xm_state),a
	ld	hl,dl_xm_rx_ignore
	ld	(_dl_xm_rx_fn),hl
	in0	a,(STAT1)
	or	01h
	and	0fbh
	out0	(STAT1),a
	ld	a,XM_CAN
	out0	(TDR1),a
	ld	hl,dl_xm_tx_start_fail2
	ld	(_dl_xm_tx_fn),hl
	ret
dl_xm_tx_start_fail2:		; CAN out: TX interrupt off, 300 ticks
	in0	a,(STAT1)
	and	0feh
	and	0fbh
	out0	(STAT1),a
	ld	hl,012ch
	ld	(_dl_xm_timer),hl
	ld	hl,dl_xm_tx_start_fail
	ld	(_dl_xm_timeout_fn),hl
	ret
dl_xm_tx_start_fail:		; result 1, evt_link_pending=20h
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
	ld	a,01h
	ld	(_dl_link_status),a
	ld	a,20h
	ld	(_dl_evt_link_pending),a
	ret
dl_xm_rx_wait_c:		; rx handler: 'C' starts the transmit
	and	70h
	jp	nz,L_3e43
	ld	a,e
	cp	XM_C
	jr	z,L_3e2e
	ret
L_3e2e:
	ld	hl,dl_xm_rx_ignore
	ld	(_dl_xm_rx_fn),hl
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
	xor	a
	ld	(_dl_link_status),a
	ld	a,20h
	ld	(_dl_evt_link_pending),a
L_3e43:
	ret

;---- dl_xm_tx_kick  (3e44)  enable TX interrupt, CRC=0, run the tx handler
_dl_xm_tx_kick::
	in0	a,(STAT1)
	or	01h
	and	0fbh
	out0	(STAT1),a
	xor	a
	ld	(_dl_xm_crc),a
	ld	(_dl_xm_crc_hi),a
	ld	hl,(_dl_xm_tx_fn)
	jp	(hl)
dl_xm_tx_done:		; tx handler: TX interrupt off
	in0	a,(STAT1)
	and	0feh
	and	0fbh
	out0	(STAT1),a
	ret

;---- dl_xm_tx_isr  (3e64)  ASCI1 transmit-ready interrupt body: dispatch to dl_xm_tx_fn
_dl_xm_tx_isr::
	ld	hl,(_dl_xm_tx_fn)
	jp	(hl)
dl_xm_tx_soh:		; tx handler chain: SOH, STX, block number, complement, data, pad, CRC
	ld	a,01h
	out0	(TDR1),a
	ld	hl,dl_xm_tx_blknum
	ld	(_dl_xm_tx_fn),hl
	ret
dl_xm_tx_stx:		; 
	ld	a,02h
	out0	(TDR1),a
	ld	hl,dl_xm_tx_blknum
	ld	(_dl_xm_tx_fn),hl
	ret
dl_xm_tx_blknum:		; 
	ld	a,(_dl_xm_blk_num)
	out0	(TDR1),a
	ld	hl,dl_xm_tx_blknum_cpl
	ld	(_dl_xm_tx_fn),hl
	ret
dl_xm_tx_blknum_cpl:		; 
	ld	a,(_dl_xm_blk_num)
	cpl
	ld	a,a
	out0	(TDR1),a
	ld	hl,dl_xm_tx_data
	ld	(_dl_xm_tx_fn),hl
	ret
dl_xm_tx_data:		; 
	ld	hl,(_dl_xm_tx_cur)
	ld	a,(hl)
	out0	(TDR1),a
	inc	hl
	ld	(_dl_xm_tx_cur),hl
	ld	b,a
	ex	de,hl
	ld	hl,(_dl_xm_buf_end)
	or	a
	sbc	hl,de
	jr	c,L_3eb8
	jr	z,L_3eb8
	ld	hl,(_dl_xm_tx_cur)
	jr	L_3ebe
L_3eb8:
	ld	hl,_dl_xm_buf
	ld	(_dl_xm_tx_cur),hl
L_3ebe:
	ld	e,b
	ld	ix,_dl_xm_crc
	call	_dl_crc16_update
	ld	hl,(_dl_xm_count)
	dec	hl
	ld	(_dl_xm_count),hl
	ld	a,l
	or	h
	jr	z,L_3ed2
	ret
L_3ed2:
	ld	hl,(_dl_xm_tx_pad)
	ld	a,l
	or	h
	jr	z,L_3ee0
	ld	hl,dl_xm_tx_pad
	ld	(_dl_xm_tx_fn),hl
	ret
L_3ee0:
	ld	hl,dl_xm_tx_crc_hi
	ld	(_dl_xm_tx_fn),hl
	ret
dl_xm_tx_pad:		; 
	ld	a,XM_SUB
	out0	(TDR1),a
	ld	a,XM_SUB
	ld	e,a
	ld	ix,_dl_xm_crc
	call	_dl_crc16_update
	ld	hl,(_dl_xm_tx_pad)
	dec	hl
	ld	(_dl_xm_tx_pad),hl
	ld	a,l
	or	h
	jr	z,L_3ee0
	ret
dl_xm_tx_crc_hi:		; 
	ld	a,(_dl_xm_crc_hi)
	out0	(TDR1),a
	ld	hl,dl_xm_tx_crc_lo
	ld	(_dl_xm_tx_fn),hl
	ret
dl_xm_tx_crc_lo:		; 
	ld	a,(_dl_xm_crc)
	out0	(TDR1),a
	ld	hl,dl_xm_tx_blk_sent
	ld	(_dl_xm_tx_fn),hl
	ret
dl_xm_tx_blk_sent:		; block out: wait for ACK/NAK (2000 ticks)
	in0	a,(STAT1)
	and	0feh
	and	0fbh
	out0	(STAT1),a
	ld	hl,dl_xm_tx_done
	ld	(_dl_xm_tx_fn),hl
	ld	hl,dl_xm_rx_ack_nak
	ld	(_dl_xm_rx_fn),hl
	ld	hl,07d0h
	ld	(_dl_xm_timer),hl
	ld	hl,_dl_xm_tx_abort
	ld	(_dl_xm_timeout_fn),hl
	ret

;---- dl_xm_tx_abort  (3f3f)  send CAN, result 5, evt_link_pending=8
_dl_xm_tx_abort::
	in0	a,(STAT1)
	or	01h
	and	0fbh
	out0	(STAT1),a
	ld	a,XM_CAN
	out0	(TDR1),a
	ld	hl,dl_xm_tx_abort_done
	ld	(_dl_xm_tx_fn),hl
	ld	hl,012ch
	ld	(_dl_xm_timer),hl
	ld	hl,dl_xm_tx_abort_done
	ld	(_dl_xm_timeout_fn),hl
	ret
dl_xm_tx_abort_done:		; 
	in0	a,(STAT1)
	and	0feh
	and	0fbh
	out0	(STAT1),a
	ld	hl,dl_xm_tx_done
	ld	(_dl_xm_tx_fn),hl
	ld	a,03h
	ld	(_dl_xm_state),a
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
	ld	a,05h
	ld	(_dl_link_status),a
	ld	a,08h
	ld	(_dl_evt_link_pending),a
	ret
dl_xm_rx_ack_nak:		; rx handler after a block: ACK advances, NAK retries, CAN stops
	and	70h
	jp	nz,L_3f9d
	ld	a,e
	cp	XM_ACK
	jr	z,dl_xm_tx_acked
	ld	a,e
	cp	XM_NAK
	jp	z,dl_xm_tx_nak
	ld	a,e
	cp	XM_CAN
	jp	z,dl_xm_tx_cancelled
L_3f9d:
	ret
dl_xm_tx_cancelled:		; 
	ld	hl,dl_xm_rx_ignore
	ld	(_dl_xm_rx_fn),hl
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
	ld	a,03h
	ld	(_dl_xm_state),a
	ld	a,05h
	ld	(_dl_link_status),a
	ld	a,08h
	ld	(_dl_evt_link_pending),a
	ret
dl_xm_tx_acked:		; 
	ld	hl,dl_xm_rx_ignore
	ld	(_dl_xm_rx_fn),hl
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
	ld	hl,(_dl_xm_tx_remain)
	ld	de,(_dl_xm_tx_len)
	xor	a
	sbc	hl,de
	ld	(_dl_xm_tx_remain),hl
	ld	a,(_dl_xm_blk_num)
	inc	a
	ld	(_dl_xm_blk_num),a
	ld	hl,(_dl_xm_tx_cur)
	ld	(_dl_xm_tx_acked),hl
	ld	a,08h
	ld	(_dl_evt_link_pending),a
	ret
dl_xm_tx_nak:		; 
	ld	a,(_dl_xm_retries)
	or	a
	jr	z,dl_xm_tx_retries_out
	dec	a
	ld	(_dl_xm_retries),a
	jr	z,dl_xm_tx_retries_out
	ld	hl,(_dl_xm_tx_len)
	ld	(_dl_xm_count),hl
	ld	hl,(_dl_xm_tx_acked)
	ld	(_dl_xm_tx_cur),hl
	xor	a
	ld	(_dl_link_status),a
	ld	(_dl_xm_crc),a
	ld	(_dl_xm_crc_hi),a
	ld	hl,dl_xm_rx_ignore
	ld	(_dl_xm_rx_fn),hl
	ld	hl,03e8h
	ld	(_dl_xm_timer),hl
	call	_dl_xm_tx_hdr_select
	call	_dl_xm_tx_kick
	ret
dl_xm_tx_retries_out:		; 
	ld	de,(_dl_xm_tx_len)
	ld	hl,80h
	or	a
	sbc	hl,de
	jr	nc,dl_xm_tx_fail_can
	jr	z,dl_xm_tx_fail_can
dl_xm_tx_fail:		; result 2, evt_link_pending=8
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
	ld	hl,dl_xm_tx_done
	ld	(_dl_xm_tx_fn),hl
	ld	a,03h
	ld	(_dl_xm_state),a
	ld	a,02h
	ld	(_dl_link_status),a
	ld	a,08h
	ld	(_dl_evt_link_pending),a
	ret
dl_xm_tx_fail_can:		; 
	in0	a,(STAT1)
	or	01h
	and	0fbh
	out0	(STAT1),a
	ld	a,XM_CAN
	out0	(TDR1),a
	ld	hl,dl_xm_tx_fail_can_done
	ld	(_dl_xm_tx_fn),hl
	ret
dl_xm_tx_fail_can_done:		; 
	in0	a,(STAT1)
	and	0feh
	and	0fbh
	out0	(STAT1),a
	ld	hl,012ch
	ld	(_dl_xm_timer),hl
	ld	hl,dl_xm_tx_fail
	ld	(_dl_xm_timeout_fn),hl
	ret
dl_xm_tx_fail_tmo:		; (no reference found)
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
	jp	dl_xm_tx_fail

;---- dl_xm_send_eot  (407b)  send EOT, up to 3 tries, wait for ACK (2000 ticks)
_dl_xm_send_eot::
	ld	a,03h
	ld	(_dl_xm_retries),a
	di
	in0	a,(STAT1)
	or	01h
	and	0fbh
	out0	(STAT1),a
	ld	a,04h
	out0	(TDR1),a
	ld	hl,dl_xm_eot_sent
	ld	(_dl_xm_tx_fn),hl
	ld	hl,dl_xm_rx_eot_ack
	ld	(_dl_xm_rx_fn),hl
	ld	hl,07d0h
	ld	(_dl_xm_timer),hl
	ld	hl,dl_xm_eot_tmo
	ld	(_dl_xm_timeout_fn),hl
	ei
	ret
dl_xm_eot_sent:		; 
	in0	a,(STAT1)
	and	0feh
	and	0fbh
	out0	(STAT1),a
	ld	hl,dl_xm_tx_done
	ld	(_dl_xm_tx_fn),hl
	ret
dl_xm_rx_eot_ack:		; rx handler after EOT: ACK done (evt_link_pending=80h), NAK resend, CAN fail
	ld	a,e
	cp	XM_ACK
	jr	z,dl_xm_eot_done
	ld	a,e
	cp	XM_NAK
	jr	z,dl_xm_eot_nak
	ld	a,e
	cp	XM_CAN
	jr	z,dl_xm_eot_cancelled
	ret
dl_xm_eot_done:		; 
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
	ld	hl,dl_xm_rx_ignore
	ld	(_dl_xm_rx_fn),hl
	ld	a,03h
	ld	(_dl_xm_state),a
	ld	a,80h
	ld	(_dl_evt_link_pending),a
	ret
dl_xm_eot_nak:		; 
	ld	a,(_dl_xm_retries)
	dec	a
	or	a
	jr	z,dl_xm_eot_done
	ld	(_dl_xm_retries),a
	in0	a,(STAT1)
	or	01h
	and	0fbh
	out0	(STAT1),a
	ld	a,04h
	out0	(TDR1),a
	ld	hl,dl_xm_eot_sent
	ld	(_dl_xm_tx_fn),hl
	ld	hl,dl_xm_rx_eot_ack
	ld	(_dl_xm_rx_fn),hl
	ld	hl,07d0h
	ld	(_dl_xm_timer),hl
	ld	hl,dl_xm_eot_tmo
	ld	(_dl_xm_timeout_fn),hl
	ret
dl_xm_eot_cancelled:		; 
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
	ld	a,02h
	ld	(_dl_link_status),a
	ld	a,03h
	ld	(_dl_xm_state),a
	ld	a,80h
	ld	(_dl_evt_link_pending),a
	ret
dl_xm_eot_tmo:		; 
	in0	a,(STAT1)
	or	01h
	and	0fbh
	out0	(STAT1),a
	ld	a,XM_CAN
	out0	(TDR1),a
	ld	hl,dl_xm_eot_tmo_can_done
	ld	(_dl_xm_tx_fn),hl
	ret
dl_xm_eot_tmo_can_done:		; 
	in0	a,(STAT1)
	and	0feh
	and	0fbh
	out0	(STAT1),a
	ld	hl,012ch
	ld	(_dl_xm_timer),hl
	ld	hl,dl_xm_eot_failed
	ld	(_dl_xm_timeout_fn),hl
	ret
dl_xm_eot_failed:		; 
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
	ld	hl,dl_xm_rx_ignore
	ld	(_dl_xm_rx_fn),hl
	ld	a,03h
	ld	(_dl_xm_state),a
	ld	a,02h
	ld	(_dl_link_status),a
	ld	a,80h
	ld	(_dl_evt_link_pending),a
	ret

;---- dl_xm_tick  (4173)  timer tick: count dl_xm_timer down, run dl_xm_timeout_fn at zero
_dl_xm_tick::
	ld	hl,(_dl_xm_timer)
	ld	a,l
	or	h
	jr	z,L_4186
	ld	hl,(_dl_xm_timer)
	dec	hl
	ld	(_dl_xm_timer),hl
	ld	a,l
	or	h
	jr	z,L_4186
	ret
L_4186:
	ld	hl,(_dl_xm_timeout_fn)
	jp	(hl)

;---- dl_xm_buf_rd_advance  (418a)  HL=n: advance the read pointer by n (wrap at buffer end); HL=0,A=0 if the buffer is empty
_dl_xm_buf_rd_advance::
	push	hl
	ld	de,(_dl_xm_buf_rd)
	ld	hl,(_dl_xm_buf_wr)
	or	a
	sbc	hl,de
	jr	z,L_41b6
	ld	de,(_dl_xm_buf_rd)
	pop	hl
	push	de
	add	hl,de
	ld	(_dl_xm_buf_rd),hl
	ex	de,hl
	ld	hl,_dl_xm_buf+DL_XM_BUF_SIZE
	or	a
	sbc	hl,de
	jr	c,L_41ae
	jr	z,L_41ae
	pop	hl
	ret
L_41ae:
	ld	hl,_dl_xm_buf
	ld	(_dl_xm_buf_rd),hl
	pop	hl
	ret
L_41b6:
	pop	hl
	ld	hl,00h
	ld	a,00h
	ret

;---- dl_xm_buf_copy_out  (41bd)  (no reference found) HL=dst, stack arg=count: copy count buffered bytes out, HL=0/A=0 if empty or short
_dl_xm_buf_copy_out::
	push	hl
	ld	de,(_dl_xm_buf_rd)
	ld	hl,(_dl_xm_buf_wr)
	or	a
	sbc	hl,de
	jr	z,L_4209
	pop	hl
	push	ix
	ld	ix,00h
	add	ix,sp
	ld	c,(ix+06h)
	ld	b,(ix+07h)
	ld	hl,(_dl_rx_remaining)
	or	a
	sbc	hl,bc
	jr	c,L_4210
	pop	ix
	ld	de,(_dl_xm_buf_rd)
L_41e7:
	ld	a,(hl)
	inc	hl
	push	hl
	ex	de,hl
	ld	(hl),a
	inc	hl
	ex	de,hl
	ld	hl,_dl_xm_buf+DL_XM_BUF_SIZE
	or	a
	sbc	hl,de
	jr	c,L_41fb
	jr	z,L_41fb
	jp	L_4202
L_41fb:
	ld	hl,_dl_xm_buf
	ld	(_dl_xm_buf_rd),hl
	ex	de,hl
L_4202:
	pop	hl
	dec	bc
	ld	a,c
	or	b
	jr	nz,L_41e7
	ret
L_4209:
	pop	hl
L_420a:
	ld	hl,00h
	ld	a,00h
	ret
L_4210:
	pop	ix
	jr	L_420a

;---- dl_xm_stop  (4214)  (no reference found) handlers idle, state 3, ASCI1 interrupts off
_dl_xm_stop::
	di
	ld	hl,dl_xm_rx_ignore
	ld	(_dl_xm_rx_fn),hl
	ld	a,03h
	ld	(_dl_xm_state),a
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
	xor	a
	out0	(STAT1),a
	ei
	ret

;---- dl_xm_idle  (422c)  handlers idle (timeout none, rx ignore, tx done)
_dl_xm_idle::
	di
	ld	hl,_dl_xm_tmo_none
	ld	(_dl_xm_timeout_fn),hl
	ld	hl,dl_xm_rx_ignore
	ld	(_dl_xm_rx_fn),hl
	ld	hl,dl_xm_tx_done
	ld	(_dl_xm_tx_fn),hl
	ei
	ret

;---- dl_ret_h  (4241)  A=H
_dl_ret_h::
	ld	a,h
	ret

;---- dl_ret_l  (4243)  A=L
_dl_ret_l::
	ld	a,l
	ret

;---- dl_asci1_config  (4245)  L=0: ASCI1 off (STAT1=0); L=1: CNTLB1=0ch else 0bh; STAT1=8 (RIE), CNTLA1=64h (RE+TE, 8N1)
_dl_asci1_config::
	di
	ld	a,l
	and	a
	jr	z,L_4266
	cp	01h
	jr	z,L_4255
	ld	a,0bh
	out0	(CNTLB1),a
	jr	L_425a
L_4255:
	ld	a,0ch
	out0	(CNTLB1),a
L_425a:
	ld	a,08h
	out0	(STAT1),a
	ld	a,64h
	out0	(CNTLA1),a
	ei
	ret
L_4266:
	xor	a
	out0	(STAT1),a
	ei
	ret

;---- dl_xm_is_idle  (426c)  A=1 when the receiver ignores bytes or the final ACK went out
_dl_xm_is_idle::
	ld	hl,(_dl_xm_rx_fn)
	ld	de,dl_xm_rx_ignore
	or	a
	sbc	hl,de
	jr	z,L_4285
	ld	hl,(_dl_xm_tx_fn)
	ld	de,dl_xm_tx_eot_ack_done
	or	a
	sbc	hl,de
	jr	z,L_4285
	ld	a,00h
	ret
L_4285:
	ld	a,01h
	ret

;---- dl_xm_tx_is_idle  (4288)  A=1 when the transmitter is done or the final ACK went out
_dl_xm_tx_is_idle::
	ld	hl,(_dl_xm_tx_fn)
	ld	de,dl_xm_tx_done
	or	a
	sbc	hl,de
	jr	z,L_42a1
	ld	hl,(_dl_xm_tx_fn)
	ld	de,dl_xm_tx_eot_ack_done
	or	a
	sbc	hl,de
	jr	z,L_42a1
	ld	a,00h
	ret
L_42a1:
	ld	a,01h
	ret

;---- dl_ver_x13  (42a4)  4-byte version tag copied out by dl_ver_x13_copy
dl_ver_x13:
	.db	"X1.3"

;---- dl_ver_x13_copy  (42a8)  copy the 4-byte "X1.3" tag to (HL)
_dl_ver_x13_copy::
	ld	de,42a4h
	ld	a,(de)
	ld	(hl),a
	inc	hl
	inc	de
	ld	a,(de)
	ld	(hl),a
	inc	hl
	inc	de
	ld	a,(de)
	ld	(hl),a
	inc	hl
	inc	de
	ld	a,(de)
	ld	(hl),a
	ret

;---- dl_delay_2000  (42ba)  2000 iterations of dl_delay_loop under DI
_dl_delay_2000::
	di
	ld	hl,07d0h
	call	_dl_delay_loop
	ei
	ret

;---- dl_delay_loop  (42c3)  HL iterations of a short busy loop
_dl_delay_loop::
	nop
	nop
	nop
	push	hl
	pop	hl
	dec	hl
	ld	a,h
	or	l
	jr	nz,_dl_delay_loop
	ret
_dl_str_empty::		; 42ce: the protocol module's "" literal (one 00 byte)
	.db	0

;---- RAM of the state machine
	.bseg					; 817c: the first cell after the library's BSS (strtok, __bank_sp, __bank_stack)
_dl_xm_buf::		.ds	DL_XM_BUF_SIZE		; 817c-a18f  block buffer (receive fill / transmit drain, wraps at its end)
	.seg	RAM_E000			; e08e-e0cf: after the display cells of dlb_display.c; dlb_flashprog.asm continues at e0d0
_dl_xm_timeout_fn::	.ds	2			; e08e  handler run by dl_xm_tick when dl_xm_timer reaches zero
_dl_xm_rx_fn::		.ds	2			; e090  byte-received handler (E = byte)
_dl_xm_buf_wr::		.ds	2			; e092  buffer fill pointer
_dl_xm_buf_rd::		.ds	2			; e094  buffer drain pointer
_dl_xm_tx_fn::		.ds	2			; e096  transmitter-ready handler
_dl_dial_pos::		.ds	2			; e098  session cell (dl_session.c), reset here
_dl_xm_tx_acked::	.ds	2			; e09a  start of the block being sent (dl_xm_tx_block)
_dl_xm_pkt_wr::		.ds	2			; e09c
_dl_xm_tx_cur::		.ds	2			; e09e
_dl_xm_crc::		.ds	1			; e0a0  CRC-16 accumulator, low byte (dl_crc16_update takes IX = this pair)
_dl_xm_crc_hi::		.ds	1			; e0a1  CRC-16 accumulator, high byte
_dl_xm_count::		.ds	2			; e0a2
_dl_rx_remaining::	.ds	2			; e0a4  session cell (dl_session.c)
_dl_rx_remaining_next::	.ds	2			; e0a6
_dl_xm_u16_e0a8::	.ds	2			; e0a8
_dl_xm_tx_pad::		.ds	2			; e0aa
_dl_xm_tx_remain::	.ds	2			; e0ac
_dl_xm_tx_len::		.ds	2			; e0ae
_dl_xm_timer::		.ds	2			; e0b0  timeout countdown (dl_xm_tick)
ram_gap_e0b2:		.ds	2			; e0b2-e0b3  not referenced
_dl_xm_u16_e0b4::	.ds	2			; e0b4
_dl_xm_buf_end::	.ds	2			; e0b6
_dl_xm_u8_e0b8::	.ds	1			; e0b8
_dl_xm_u8_e0b9::	.ds	1			; e0b9
_dl_xm_state::		.ds	1			; e0ba  1 = transmit session, 2 = receive session, 3 = idle/finished
ram_gap_e0bb:		.ds	2			; e0bb-e0bc  not referenced
_dl_link_status::	.ds	1			; e0bd  reported to the session (dl_session.c)
_dl_xm_retries::	.ds	1			; e0be
_dl_xm_blk_num::	.ds	1			; e0bf  expected block number
_dl_xm_blk_cand::	.ds	1			; e0c0  block number of the packet being received
_dl_rx_status::		.ds	1			; e0c1  reported to the session (dl_session.c)
_dl_xm_u8_e0c2::	.ds	1			; e0c2
_dl_xm_u8_e0c3::	.ds	1			; e0c3
_dl_xm_u8_e0c4::	.ds	1			; e0c4
_dl_evt_data_pending::	.ds	1			; e0c5  data event for the session (dl_session.c)
_dl_evt_link_pending::	.ds	1			; e0c6  link event for the session (dl_session.c)
ram_gap_e0c7:		.ds	4			; e0c7-e0ca  not referenced
_dl_xm_flags::		.ds	1			; e0cb
_dl_xm_blk_start::	.ds	2			; e0cc
_dl_xm_cmp_cur::	.ds	2			; e0ce
	.end
