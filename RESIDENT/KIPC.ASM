; KIPC.ASM -- kernel inter-task messaging (resident, hand assembly)
;==============================================================================================
; kern_ipc.asm -- MTR2 (Nortel Millennium, Z180) NKA1X02 2.11 resident region
; event-flag IPC: task_set_flags/clear/signal and the TCB flag helpers (register-ABI entry-variant chains)
; Placement: CODE linked at 0609h (ROM 0x0609-0x098b, 899 B), logical == physical.
; Resident routine(s) at 0609; the source of record, byte-exact against the ROM.
; Hand-written assembly (no SC180 codegen shapes: entries share tails / fall through into the next
; entry, IX frames are popped right after fetching stack args). C-callable entries follow the SC180
; ABI as observed here: arg1 in HL (its stack slot (ix+4) is not re-read), arg2.. at (ix+6),(ix+8);
; result in HL / A.  Register-ABI entry variants (L=task id, DE/BC=flag words, IX=TCB) are noted per fn.
; Names: _far_bBB_TTTT = the linker's __bank_entry veneer for bank BB:TTTT.
;==============================================================================================
	.z180
	.include	"ASM\TASKIDSA.INC"	; TASK_<role> kernel task ids + TASK_COUNT (generated per ROM)
	.extern	_crit_exit
	.extern	_crit_exit_keep_ix
	.extern	_cur_tcb
	.extern	_os_tick
	.extern	_task_check_id
	.extern	_wdog_kick_flag
	.extern	_task_table

;----------------------------------------------------------------------------------------------
; task_set_flags  (0609h, 32 B)  set event bits on task + arm deadline = os_tick+delay+1 (238 callers)
;----------------------------------------------------------------------------------------------
_task_set_flags::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	ld	c,(ix+8h)
	ld	b,(ix+9h)
	pop	ix
	push	ix
	call	_task_check_id
	ld	l,e
	ld	d,b
	ld	e,c
	jr	L063f

;----------------------------------------------------------------------------------------------
; task_set_flags_cur  (0629h, 63 B)  same as task_set_flags for cur_tcb
;----------------------------------------------------------------------------------------------
_task_set_flags_cur::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	push	ix
	ld	ix,(_cur_tcb)
L063f:
	ld	a,l
	ld	h,0h
	call	_crit_enter
	jr	nz,L0664
	ld	a,(ix+0h)
	and	b
	ld	c,a
	ld	a,(ix+0h)
	or	b
	ld	(ix+0h),a
	dec	hl
	add	hl,hl
	ex	de,hl
	add	ix,de
	ld	de,(_os_tick)
	add	hl,de
	inc	hl
	ld	(ix+0fh),l
	ld	(ix+10h),h
L0664:
	ld	a,c
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; task_clear_flags_lo4_all  (0668h, 4 B)  entry E=0x0f into task_clear_flags_lo4
;----------------------------------------------------------------------------------------------
_task_clear_flags_lo4_all::
	ld	e,0fh
	jr	L067c

;----------------------------------------------------------------------------------------------
; task_clear_flags_lo4  (066ch, 28 B)  clear low-nibble bits of TCB flags(+0)/pending(+4)
;----------------------------------------------------------------------------------------------
_task_clear_flags_lo4::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
L067c:
	push	ix
	call	_task_check_id
	ld	a,0fh
	and	e
	ld	b,a
	di
	jr	L06a3

;----------------------------------------------------------------------------------------------
; task_clear_flags  (0688h, 51 B)  clear event bits (pending+enabled) for a task (126 callers)
;----------------------------------------------------------------------------------------------
_task_clear_flags::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	push	ix
	call	_task_check_id
	ld	a,e
	call	_crit_enter
	jr	nz,L0664
L06a3:
	ld	a,(ix+0h)
	and	b
	ld	c,a
	ld	a,b
	cpl
	ld	b,a
	ld	a,(ix+0h)
	and	b
	ld	(ix+0h),a
	ld	a,(ix+4h)
	and	b
	ld	(ix+4h),a
	jr	L0664

;----------------------------------------------------------------------------------------------
; crit_enter  (06bbh, 21 B)  DI (nest entry; arg variants fall in)
;----------------------------------------------------------------------------------------------
_crit_enter::
	di
	ld	b,1h
	cp	b
	ret	z
	ld	b,2h
	cp	b
	ret	z
	ld	b,4h
	cp	3h
	ret	z
	ld	b,8h
	ld	c,0ffh
	cp	4h
	ret

;----------------------------------------------------------------------------------------------
; task_flags_set40_notify  (06d0h, 8 B)  flags|=0x40; if !(flags&0x20) c044=flags (batch3)
;----------------------------------------------------------------------------------------------
_task_flags_set40_notify::
	ld	a,(ix+0h)
	or	40h
	ld	(ix+0h),a

;----------------------------------------------------------------------------------------------
; task_flags_notify_c044  (06d8h, 3 B)  if !(flags&0x20) c044=flags (batch3)
;----------------------------------------------------------------------------------------------
_task_flags_notify_c044::
	ld	a,(ix+0h)

;----------------------------------------------------------------------------------------------
; task_val_notify_c044  (06dbh, 8 B)  if !(v&0x20) c044=v (batch3)
;----------------------------------------------------------------------------------------------
_task_val_notify_c044::
	tst	20h
	ret	nz
	ld	(_wdog_kick_flag),a
	ret

;----------------------------------------------------------------------------------------------
; task_flags_mask_sig_wrap  (06e3h, 4 B)  thin wrapper over FUN_ram_06ed (many bank callers) (batch3)
;----------------------------------------------------------------------------------------------
_task_flags_mask_sig_wrap::
	ld	b,7fh
	jr	_task_flags_and_mask_signal40

;----------------------------------------------------------------------------------------------
; task_block  (06e7h, 4 B)  set a task's BLOCKED bit (state 0x80) under a critical section
;----------------------------------------------------------------------------------------------
_task_block::
	ld	c,80h
	jr	L06f3

;----------------------------------------------------------------------------------------------
; task_flags_variant_06eb  (06ebh, 2 B)  LD B,0xBF entry variant of the mask/signal wrapper chain
;----------------------------------------------------------------------------------------------
_task_flags_variant_06eb::
	ld	b,0bfh

;----------------------------------------------------------------------------------------------
; task_flags_and_mask_signal40  (06edh, 4 B)  task_check_id; flags&=mask; if 0x40 set -> notify; crit_exit (batch3)
;----------------------------------------------------------------------------------------------
_task_flags_and_mask_signal40::
	ld	c,0h
	jr	L06f5

;----------------------------------------------------------------------------------------------
; task_set_flag40  (06f1h, 27 B)  flags |= 0x40 on task (id via task_check_id); wakes via 06db if changed
;----------------------------------------------------------------------------------------------
_task_set_flag40::
	ld	c,40h
L06f3:
	ld	b,0ffh
L06f5:
	push	ix
	call	_task_check_id
	di
	ld	a,(ix+0h)
	and	b
	or	c
	ld	(ix+0h),a
	tst	40h
	call	nz,_task_val_notify_c044
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; task_signal_grp  (070ch, 16 B)  atomically OR a 4-byte event-flag group into a task (variant)
;----------------------------------------------------------------------------------------------
_task_signal_grp::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix

;----------------------------------------------------------------------------------------------
; task_post_data_noevt  (071ch, 7 B)  BC=DE, DE=0 variant of task_post_evt entry
;----------------------------------------------------------------------------------------------
_task_post_data_noevt::
	push	de
	pop	bc
	ld	de,0h
	jr	L0736

;----------------------------------------------------------------------------------------------
; task_signal  (0723h, 16 B)  atomically OR a 4-byte event-flag group into a task
;----------------------------------------------------------------------------------------------
_task_signal::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix

;----------------------------------------------------------------------------------------------
; task_post_evt_nodata  (0733h, 8 B)  L=task id, DE=event bits, BC=0 (H=2) -> signal path; used by ISRs/drivers
;----------------------------------------------------------------------------------------------
_task_post_evt_nodata::
	ld	bc,0h
L0736:
	ld	h,2h
	jp	L08ad

;----------------------------------------------------------------------------------------------
; task_flag_arg_variants_073b  (073bh, 14 B)  entry variants loading BC/DE/HL constants (0xFFFF/0) for the post/clear helpers
;----------------------------------------------------------------------------------------------
_task_flag_arg_variants_073b::
	ld	hl,0ffffh
	ld	de,0ffffh
	jr	L074c
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ex	de,hl
	ld	hl,0h
	jr	L074c

;----------------------------------------------------------------------------------------------
; cur_task_clr_ev_bits_exit  (0749h, 14 B)  clear bits in cur_tcb via 0794, crit_exit (batch3)
;----------------------------------------------------------------------------------------------
_cur_task_clr_ev_bits_exit::
	ld	de,0h
L074c:
	push	de
	pop	bc
	ex	de,hl
	push	ix
	ld	ix,(_cur_tcb)
	jr	L078e

;----------------------------------------------------------------------------------------------
; task_evt_clear_locked  (0757h, 8 B)  task event-word op (via 0794) inside a critical section [tentative]
;----------------------------------------------------------------------------------------------
_task_evt_clear_locked::
	ld	de,0ffffh
	ld	bc,0ffffh
	jr	L0789

;----------------------------------------------------------------------------------------------
; task_clr_ev_bits_by_id_exit  (075fh, 23 B)  task_check_id then 0794, crit_exit
;----------------------------------------------------------------------------------------------
_task_clr_ev_bits_by_id_exit::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	push	de
	pop	bc
	ld	de,0h
	jr	L0789

;----------------------------------------------------------------------------------------------
; task_clear_flags4_locked  (0776h, 30 B)  task_check_id + clear TCB flags in a critical section (twin of task_or_flags4_locked) [tentative]
;----------------------------------------------------------------------------------------------
_task_clear_flags4_locked::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	bc,0h
L0789:
	push	ix
	call	_task_check_id
L078e:
	call	_tcb_clear_bits_w2_then_w4
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; tcb_clear_bits_w2_then_w4  (0794h, 9 B)  calls 079d then clears bits in tcb+4/+5 (batch3)
;----------------------------------------------------------------------------------------------
_tcb_clear_bits_w2_then_w4::
	call	_tcb_clear_bits_w2
	inc	ix
	inc	ix
	push	bc
	pop	de

;----------------------------------------------------------------------------------------------
; tcb_clear_bits_w2  (079dh, 18 B)  clears mask bits in tcb+2/+3 (batch3)
;----------------------------------------------------------------------------------------------
_tcb_clear_bits_w2::
	di
	ld	a,e
	cpl
	and	(ix+2h)
	ld	(ix+2h),a
	ld	a,d
	cpl
	and	(ix+3h)
	ld	(ix+3h),a
	ret

;----------------------------------------------------------------------------------------------
; task_flags_sync_variants_07af  (07afh, 119 B)  block of 5 entry variants of task_clear/set 4-byte flag ops (task_check_id; DI; tcb_or_flags4 / AND-mask; sets 0x10 AND-wait bit from +7..+0xa)
;----------------------------------------------------------------------------------------------
_task_flags_sync_variants_07af::
	push	de
	pop	bc
	ld	de,0h
	jr	L07b9
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ld	bc,0h
L07b9:
	ld	h,7h
	push	ix
	call	_task_check_id
	di
	push	ix
	call	_tcb_or_flags4
L07c6:
	pop	ix
	ld	a,(ix+0h)
	and	0efh
	ld	b,a
	ld	a,(ix+7h)
	or	(ix+8h)
	or	(ix+9h)
	or	(ix+0ah)
	ld	a,b
	jr	z,L07df
	or	10h
L07df:
	ld	(ix+0h),a
	jp	_crit_exit
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ld	hl,0ffffh
	ld	de,0ffffh
	jr	L07f6
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ex	de,hl
	ld	hl,0h
	jr	L07f6
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ld	de,0h
L07f6:
	push	de
	pop	bc
	ex	de,hl
	push	ix
	ld	ix,(_cur_tcb)
	jr	L0818
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ld	de,0ffffh
	ld	bc,0ffffh
	jr	L0813
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	push	de
	pop	bc
	ld	de,0h
	jr	L0813
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ld	bc,0h
L0813:
	push	ix
	call	_task_check_id
L0818:
	push	ix
	push	bc
	ld	bc,5h
	add	ix,bc
	pop	bc
	call	_tcb_clear_bits_w2_then_w4
	jr	L07c6

;----------------------------------------------------------------------------------------------
; task_or_byte6  (0826h, 16 B)  atomically OR bits into TCB field +6
;----------------------------------------------------------------------------------------------
_task_or_byte6::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix

;----------------------------------------------------------------------------------------------
; tcb_or_flags6_by_id  (0836h, 17 B)  task_check_id; tcb+6|=mask; crit_exit (batch3)
;----------------------------------------------------------------------------------------------
_tcb_or_flags6_by_id::
	push	ix
	call	_task_check_id
	di
	ld	a,(ix+6h)
	or	e
	ld	(ix+6h),a
	jp	_crit_exit
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ld	l,0ffh

;----------------------------------------------------------------------------------------------
; cur_tcb_clear_flags6  (0848h, 9 B)  cur_tcb+6 &= ~mask (batch3)
;----------------------------------------------------------------------------------------------
_cur_tcb_clear_flags6::
	push	ix
	ld	ix,(_cur_tcb)
	ex	de,hl
	jr	L086a

;----------------------------------------------------------------------------------------------
; cur_tcb_clear_all_flags6  (0851h, 4 B)  0865(0xff) (batch3)
;----------------------------------------------------------------------------------------------
_cur_tcb_clear_all_flags6::
	ld	e,0ffh
	jr	_tcb_clear_flags6_by_id

;----------------------------------------------------------------------------------------------
; task_clear_byte6  (0855h, 16 B)  clear bits in TCB field +6 (counterpart of task_or_byte6)
;----------------------------------------------------------------------------------------------
_task_clear_byte6::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix

;----------------------------------------------------------------------------------------------
; tcb_clear_flags6_by_id  (0865h, 17 B)  task_check_id; tcb+6 &= ~mask (batch3)
;----------------------------------------------------------------------------------------------
_tcb_clear_flags6_by_id::
	push	ix
	call	_task_check_id
L086a:
	di
	ld	a,e
	cpl
	and	(ix+6h)
	ld	(ix+6h),a
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; evt_bcast_pending_set  (0876h, 11 B)  atomically OR a mask into evt_bcast_pending (c035: pending broadcast-event mask, fanned out to every TCB by sysflag_c035_fanout_to_tasks) [tentative]
;----------------------------------------------------------------------------------------------
; c035 = pending broadcast-event mask: this ORs bits in; the fan-out (095e) ORs each bit into TCB+5 of every task whose TCB+6 subscribes to it, then clears the delivered bits
_evt_bcast_pending_set::
	di
	ld	a,(0c035h)
	or	l
	ld	(0c035h),a
	jp	_crit_exit_keep_ix

;----------------------------------------------------------------------------------------------
; tcb_or_flags4_by_id_locked  (0881h, 23 B)  task_check_id; di; tcb_or_flags4 (batch3)
;----------------------------------------------------------------------------------------------
_tcb_or_flags4_by_id_locked::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	push	de
	pop	bc
	ld	de,0h
	jr	L08ab

;----------------------------------------------------------------------------------------------
; task_or_flags4_locked  (0898h, 33 B)  task_check_id + tcb_or_flags4 inside a critical section (~8) [tentative]
;----------------------------------------------------------------------------------------------
_task_or_flags4_locked::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	bc,0h
L08ab:
	ld	h,0bh
L08ad:
	push	ix
	call	_task_check_id
	di
	call	_tcb_or_flags4
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; tcb_or_flags4  (08b9h, 36 B)  OR 4 flag bytes into a TCB (inner helper of task_signal)
;----------------------------------------------------------------------------------------------
_tcb_or_flags4::
	ex	de,hl
	ld	e,d
	ld	d,0h
	add	ix,de
	ex	de,hl
	ld	a,(ix+0h)
	or	e
	ld	(ix+0h),a
	ld	a,(ix+1h)
	or	d
	ld	(ix+1h),a
	ld	a,(ix+2h)
	or	c
	ld	(ix+2h),a
	ld	a,(ix+3h)
	or	b
	ld	(ix+3h),a
	ret

;----------------------------------------------------------------------------------------------
; tcb_flags4_variants_08dd  (08ddh, 36 B)  entry variants (HL/DE/BC=0xFFFF or 0) of tcb flag4 ops
;----------------------------------------------------------------------------------------------
_tcb_flags4_variants_08dd::
	ld	hl,0ffffh
	ld	de,0ffffh
	jr	L08ee
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ex	de,hl
	ld	hl,0h
	jr	L08ee
; cur_tcb_flags4_variant_zero (08ebh): flags4 variant on the current TCB with a zero mask
_cur_tcb_flags4_variant_zero::
	ld	de,0h
L08ee:
	push	de
	pop	bc
	ex	de,hl
	push	ix
	ld	ix,(_cur_tcb)
	jr	L0930
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ld	de,0ffffh
	ld	bc,0ffffh
	jr	L092b

;----------------------------------------------------------------------------------------------
; tcb_clear_bits_ix9_by_id  (0901h, 23 B)  task_check_id; 0794(mask, ix+9) (batch3)
;----------------------------------------------------------------------------------------------
_tcb_clear_bits_ix9_by_id::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	push	de
	pop	bc
	ld	de,0h
	jr	L092b

;----------------------------------------------------------------------------------------------
; task_clear_evt_bits  (0918h, 34 B)  clear a 16-bit mask in a task's TCB event word (~17) [tentative]
;----------------------------------------------------------------------------------------------
_task_clear_evt_bits::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	bc,0h
L092b:
	push	ix
	call	_task_check_id
L0930:
	push	bc
	ld	bc,9h
	add	ix,bc
	pop	bc
	jp	L078e

;----------------------------------------------------------------------------------------------
; task_flags_reset_clr_slots  (093ah, 36 B)  keeps flag hi bits, clears flags low bits and 13 slot bytes of the TCB
;----------------------------------------------------------------------------------------------
_task_flags_reset_clr_slots::
	push	ix
	call	_task_check_id
	di
	ld	a,(ix+0h)
	and	0f0h
	and	0bfh
	and	7fh
	and	0efh
	ld	(ix+0h),a
	ld	b,0h
	xor	a
L0951:
	ld	(ix+2h),b
	inc	ix
	inc	a
	cp	0dh
	jr	c,L0951
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; sysflag_c035_fanout_to_tasks  (095eh, 46 B)  for each of 0x36 TCBs, ORs mask into byte5 if byte6 matches; clears bit in c035
;----------------------------------------------------------------------------------------------
_sysflag_c035_fanout_to_tasks::
	ld	l,a
	cpl
	ld	h,a
	ld	b,0h
	ld	ix,_task_table
	ld	de,18h
L096a:
	ld	a,l
	and	(ix+6h)
	jr	z,L0978
	di
	or	(ix+5h)
	ld	(ix+5h),a
	ei
L0978:
	add	ix,de
	inc	b
	ld	a,b
	cp	TASK_COUNT		; task id < number of TCBs
	jr	c,L096a
	di
	ld	a,(0c035h)
	and	h
	ld	(0c035h),a
	ei
	jr	nz,_sysflag_c035_fanout_to_tasks
	ret
	.end
