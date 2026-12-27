; KIPC.ASM -- kernel inter-task messaging (resident, hand assembly)
;==============================================================================================
; kern_ipc.asm -- MTR2 (Nortel Millennium, Z180) NLA1X05 2.12 resident region
; event-flag IPC: task_set_flags/clear/signal and the TCB flag helpers (register-ABI entry-variant chains)
; Placement: CODE linked at 0603h (ROM 0x0603-0x0985, 899 B), logical == physical.
; Resident routine(s) at 0603; the source of record, byte-exact against the ROM.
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
	.extern	_evt_bcast_pending

;----------------------------------------------------------------------------------------------
; task_set_flags  (0603h, 32 B)  set event bits on task + arm deadline = os_tick+delay+1 (238 callers)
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
	jr	L0639

;----------------------------------------------------------------------------------------------
; task_set_flags_cur  (0623h, 63 B)  same as task_set_flags for cur_tcb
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
L0639:
	ld	a,l
	ld	h,0h
	call	_crit_enter
	jr	nz,L065e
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
L065e:
	ld	a,c
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; task_clear_flags_lo4_all  (0662h, 4 B)  entry E=0x0f into task_clear_flags_lo4
;----------------------------------------------------------------------------------------------
_task_clear_flags_lo4_all::
	ld	e,0fh
	jr	L0676

;----------------------------------------------------------------------------------------------
; task_clear_flags_lo4  (0666h, 28 B)  clear low-nibble bits of TCB flags(+0)/pending(+4)
;----------------------------------------------------------------------------------------------
_task_clear_flags_lo4::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
L0676:
	push	ix
	call	_task_check_id
	ld	a,0fh
	and	e
	ld	b,a
	di
	jr	L069d

;----------------------------------------------------------------------------------------------
; task_clear_flags  (0682h, 51 B)  clear event bits (pending+enabled) for a task (126 callers)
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
	jr	nz,L065e
L069d:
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
	jr	L065e

;----------------------------------------------------------------------------------------------
; crit_enter  (06b5h, 21 B)  DI (nest entry; arg variants fall in)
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
; task_flags_set40_notify  (06cah, 8 B)  flags|=0x40; if !(flags&0x20) wdog_kick_flag (bf46)=flags (batch3)
;----------------------------------------------------------------------------------------------
_task_flags_set40_notify::
	ld	a,(ix+0h)
	or	40h
	ld	(ix+0h),a

;----------------------------------------------------------------------------------------------
; task_flags_notify_c044  (06d2h, 3 B)  if !(flags&0x20) wdog_kick_flag (bf46)=flags (batch3)
;----------------------------------------------------------------------------------------------
_task_flags_notify_c044::
	ld	a,(ix+0h)

;----------------------------------------------------------------------------------------------
; task_val_notify_c044  (06d5h, 8 B)  if !(v&0x20) wdog_kick_flag (bf46)=v (batch3)
;----------------------------------------------------------------------------------------------
_task_val_notify_c044::
	tst	20h
	ret	nz
	ld	(_wdog_kick_flag),a
	ret

;----------------------------------------------------------------------------------------------
; task_flags_mask_sig_wrap  (06ddh, 4 B)  thin wrapper over FUN_ram_06ed (many bank callers) (batch3)
;----------------------------------------------------------------------------------------------
_task_flags_mask_sig_wrap::
	ld	b,7fh
	jr	_task_flags_and_mask_signal40

;----------------------------------------------------------------------------------------------
; task_block  (06e1h, 4 B)  set a task's BLOCKED bit (state 0x80) under a critical section
;----------------------------------------------------------------------------------------------
_task_block::
	ld	c,80h
	jr	L06ed

;----------------------------------------------------------------------------------------------
; task_flags_variant_06eb  (06e5h, 2 B)  LD B,0xBF entry variant of the mask/signal wrapper chain
;----------------------------------------------------------------------------------------------
_task_flags_variant_06eb::
	ld	b,0bfh

;----------------------------------------------------------------------------------------------
; task_flags_and_mask_signal40  (06e7h, 4 B)  task_check_id; flags&=mask; if 0x40 set -> notify; crit_exit (batch3)
;----------------------------------------------------------------------------------------------
_task_flags_and_mask_signal40::
	ld	c,0h
	jr	L06ef

;----------------------------------------------------------------------------------------------
; task_set_flag40  (06ebh, 27 B)  flags |= 0x40 on task (id via task_check_id); wakes via 06d5 if changed
;----------------------------------------------------------------------------------------------
_task_set_flag40::
	ld	c,40h
L06ed:
	ld	b,0ffh
L06ef:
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
; task_signal_grp  (0706h, 16 B)  atomically OR a 4-byte event-flag group into a task (variant)
;----------------------------------------------------------------------------------------------
_task_signal_grp::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix

;----------------------------------------------------------------------------------------------
; task_post_data_noevt  (0716h, 7 B)  BC=DE, DE=0 variant of task_post_evt entry
;----------------------------------------------------------------------------------------------
_task_post_data_noevt::
	push	de
	pop	bc
	ld	de,0h
	jr	L0730

;----------------------------------------------------------------------------------------------
; task_signal  (071dh, 16 B)  atomically OR a 4-byte event-flag group into a task
;----------------------------------------------------------------------------------------------
_task_signal::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix

;----------------------------------------------------------------------------------------------
; task_post_evt_nodata  (072dh, 8 B)  L=task id, DE=event bits, BC=0 (H=2) -> signal path; used by ISRs/drivers
;----------------------------------------------------------------------------------------------
_task_post_evt_nodata::
	ld	bc,0h
L0730:
	ld	h,2h
	jp	L08a7

;----------------------------------------------------------------------------------------------
; task_flag_arg_variants_073b  (0735h, 14 B)  entry variants loading BC/DE/HL constants (0xFFFF/0) for the post/clear helpers
;----------------------------------------------------------------------------------------------
_task_flag_arg_variants_073b::
	ld	hl,0ffffh
	ld	de,0ffffh
	jr	L0746
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ex	de,hl
	ld	hl,0h
	jr	L0746

;----------------------------------------------------------------------------------------------
; cur_task_clr_ev_bits_exit  (0743h, 14 B)  clear bits in cur_tcb via 078e, crit_exit (batch3)
;----------------------------------------------------------------------------------------------
_cur_task_clr_ev_bits_exit::
	ld	de,0h
L0746:
	push	de
	pop	bc
	ex	de,hl
	push	ix
	ld	ix,(_cur_tcb)
	jr	L0788

;----------------------------------------------------------------------------------------------
; task_evt_clear_locked  (0751h, 8 B)  task event-word op (via 078e) inside a critical section [tentative]
;----------------------------------------------------------------------------------------------
_task_evt_clear_locked::
	ld	de,0ffffh
	ld	bc,0ffffh
	jr	L0783

;----------------------------------------------------------------------------------------------
; task_clr_ev_bits_by_id_exit  (0759h, 23 B)  task_check_id then 078e, crit_exit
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
	jr	L0783

;----------------------------------------------------------------------------------------------
; task_clear_flags4_locked  (0770h, 30 B)  task_check_id + clear TCB flags in a critical section (twin of task_or_flags4_locked) [tentative]
;----------------------------------------------------------------------------------------------
_task_clear_flags4_locked::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	bc,0h
L0783:
	push	ix
	call	_task_check_id
L0788:
	call	_tcb_clear_bits_w2_then_w4
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; tcb_clear_bits_w2_then_w4  (078eh, 9 B)  calls 0797 then clears bits in tcb+4/+5 (batch3)
;----------------------------------------------------------------------------------------------
_tcb_clear_bits_w2_then_w4::
	call	_tcb_clear_bits_w2
	inc	ix
	inc	ix
	push	bc
	pop	de

;----------------------------------------------------------------------------------------------
; tcb_clear_bits_w2  (0797h, 18 B)  clears mask bits in tcb+2/+3 (batch3)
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
; task_flags_sync_variants_07af  (07a9h, 119 B)  block of 5 entry variants of task_clear/set 4-byte flag ops (task_check_id; DI; tcb_or_flags4 / AND-mask; sets 0x10 AND-wait bit from +7..+0xa)
;----------------------------------------------------------------------------------------------
_task_flags_sync_variants_07af::
	push	de
	pop	bc
	ld	de,0h
	jr	L07b3
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ld	bc,0h
L07b3:
	ld	h,7h
	push	ix
	call	_task_check_id
	di
	push	ix
	call	_tcb_or_flags4
L07c0:
	pop	ix
	ld	a,(ix+0h)
	and	0efh
	ld	b,a
	ld	a,(ix+7h)
	or	(ix+8h)
	or	(ix+9h)
	or	(ix+0ah)
	ld	a,b
	jr	z,L07d9
	or	10h
L07d9:
	ld	(ix+0h),a
	jp	_crit_exit
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ld	hl,0ffffh
	ld	de,0ffffh
	jr	L07f0
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ex	de,hl
	ld	hl,0h
	jr	L07f0
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ld	de,0h
L07f0:
	push	de
	pop	bc
	ex	de,hl
	push	ix
	ld	ix,(_cur_tcb)
	jr	L0812
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ld	de,0ffffh
	ld	bc,0ffffh
	jr	L080d
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	push	de
	pop	bc
	ld	de,0h
	jr	L080d
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ld	bc,0h
L080d:
	push	ix
	call	_task_check_id
L0812:
	push	ix
	push	bc
	ld	bc,5h
	add	ix,bc
	pop	bc
	call	_tcb_clear_bits_w2_then_w4
	jr	L07c0

;----------------------------------------------------------------------------------------------
; task_or_byte6  (0820h, 16 B)  atomically OR bits into TCB field +6
;----------------------------------------------------------------------------------------------
_task_or_byte6::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix

;----------------------------------------------------------------------------------------------
; tcb_or_flags6_by_id  (0830h, 17 B)  task_check_id; tcb+6|=mask; crit_exit (batch3)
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
; cur_tcb_clear_flags6  (0842h, 9 B)  cur_tcb+6 &= ~mask (batch3)
;----------------------------------------------------------------------------------------------
_cur_tcb_clear_flags6::
	push	ix
	ld	ix,(_cur_tcb)
	ex	de,hl
	jr	L0864

;----------------------------------------------------------------------------------------------
; cur_tcb_clear_all_flags6  (084bh, 4 B)  085f(0xff) (batch3)
;----------------------------------------------------------------------------------------------
_cur_tcb_clear_all_flags6::
	ld	e,0ffh
	jr	_tcb_clear_flags6_by_id

;----------------------------------------------------------------------------------------------
; task_clear_byte6  (084fh, 16 B)  clear bits in TCB field +6 (counterpart of task_or_byte6)
;----------------------------------------------------------------------------------------------
_task_clear_byte6::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix

;----------------------------------------------------------------------------------------------
; tcb_clear_flags6_by_id  (085fh, 17 B)  task_check_id; tcb+6 &= ~mask (batch3)
;----------------------------------------------------------------------------------------------
_tcb_clear_flags6_by_id::
	push	ix
	call	_task_check_id
L0864:
	di
	ld	a,e
	cpl
	and	(ix+6h)
	ld	(ix+6h),a
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; evt_bcast_pending_set  (0870h, 11 B)  atomically OR a mask into evt_bcast_pending (bf37: pending broadcast-event mask, fanned out to every TCB by sysflag_c035_fanout_to_tasks) [tentative]
;----------------------------------------------------------------------------------------------
; bf37 = pending broadcast-event mask: this ORs bits in; the fan-out (0958) ORs each bit into TCB+5 of every task whose TCB+6 subscribes to it, then clears the delivered bits
_evt_bcast_pending_set::
	di
	ld	a,(_evt_bcast_pending)
	or	l
	ld	(_evt_bcast_pending),a
	jp	_crit_exit_keep_ix

;----------------------------------------------------------------------------------------------
; tcb_or_flags4_by_id_locked  (087bh, 23 B)  task_check_id; di; tcb_or_flags4 (batch3)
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
	jr	L08a5

;----------------------------------------------------------------------------------------------
; task_or_flags4_locked  (0892h, 33 B)  task_check_id + tcb_or_flags4 inside a critical section (~8) [tentative]
;----------------------------------------------------------------------------------------------
_task_or_flags4_locked::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	bc,0h
L08a5:
	ld	h,0bh
L08a7:
	push	ix
	call	_task_check_id
	di
	call	_tcb_or_flags4
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; tcb_or_flags4  (08b3h, 36 B)  OR 4 flag bytes into a TCB (inner helper of task_signal)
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
; tcb_flags4_variants_08dd  (08d7h, 36 B)  entry variants (HL/DE/BC=0xFFFF or 0) of tcb flag4 ops
;----------------------------------------------------------------------------------------------
_tcb_flags4_variants_08dd::
	ld	hl,0ffffh
	ld	de,0ffffh
	jr	L08e8
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ex	de,hl
	ld	hl,0h
	jr	L08e8
; cur_tcb_flags4_variant_zero (08e5h): flags4 variant on the current TCB with a zero mask
_cur_tcb_flags4_variant_zero::
	ld	de,0h
L08e8:
	push	de
	pop	bc
	ex	de,hl
	push	ix
	ld	ix,(_cur_tcb)
	jr	L092a
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ld	de,0ffffh
	ld	bc,0ffffh
	jr	L0925

;----------------------------------------------------------------------------------------------
; tcb_clear_bits_ix9_by_id  (08fbh, 23 B)  task_check_id; 078e(mask, ix+9) (batch3)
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
	jr	L0925

;----------------------------------------------------------------------------------------------
; task_clear_evt_bits  (0912h, 34 B)  clear a 16-bit mask in a task's TCB event word (~17) [tentative]
;----------------------------------------------------------------------------------------------
_task_clear_evt_bits::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	bc,0h
L0925:
	push	ix
	call	_task_check_id
L092a:
	push	bc
	ld	bc,9h
	add	ix,bc
	pop	bc
	jp	L0788

;----------------------------------------------------------------------------------------------
; task_flags_reset_clr_slots  (0934h, 36 B)  keeps flag hi bits, clears flags low bits and 13 slot bytes of the TCB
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
L094b:
	ld	(ix+2h),b
	inc	ix
	inc	a
	cp	0dh
	jr	c,L094b
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; sysflag_c035_fanout_to_tasks  (0958h, 46 B)  for each of 0x2e TCBs, ORs mask into byte5 if byte6 matches; clears bit in bf37
;----------------------------------------------------------------------------------------------
_sysflag_c035_fanout_to_tasks::
	ld	l,a
	cpl
	ld	h,a
	ld	b,0h
	ld	ix,_task_table
	ld	de,18h
L0964:
	ld	a,l
	and	(ix+6h)
	jr	z,L0972
	di
	or	(ix+5h)
	ld	(ix+5h),a
	ei
L0972:
	add	ix,de
	inc	b
	ld	a,b
	cp	TASK_COUNT		; task id < number of TCBs
	jr	c,L0964
	di
	ld	a,(_evt_bcast_pending)
	and	h
	ld	(_evt_bcast_pending),a
	ei
	jr	nz,_sysflag_c035_fanout_to_tasks
	ret
	.end
