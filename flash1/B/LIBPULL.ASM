; LIBPULL.ASM -- from src/flash1/dl_b/dlb_libpull.asm
; dlb_libpull.asm -- reference-only object: pulls the SC180.LIB members this image carries (0400h-06bch) in the
; library's own order while parts of the image are still byte transcriptions that reference nothing.
; Removable once every member below is referenced by real source. Contributes no image bytes: the
; reference words sit in the LIBREFS segment, placed in RAM by MODULES and never loaded.
	.z180
	.defseg	LIBREFS,data
	.extern	__ucdiv
	.extern	__icmp
	.extern	__ishl
	.extern	__uimlt
	.extern	__uishr
	.extern	__land
	.extern	__lneg
	.extern	__lsubr
	.extern	__lsub
	.extern	__ladd
	.extern	__ldec
	.extern	__lmlt
	.extern	__lshl
	.extern	__ulmlt
	.extern	__ulmlti
	.extern	__ulmod
	.extern	__ulmodr
	.extern	__uldiv
	.extern	__uldivr
	.extern	__uldivi
	.extern	__ulshr
	.extern	_memcmp
	.extern	_memcpy
	.extern	_strlen
	.extern	_strncmp
	.extern	_strtok
	.extern	__fent
	.extern	__callhl
	.seg	LIBREFS
	.dw	__ucdiv
	.dw	__icmp
	.dw	__ishl
	.dw	__uimlt
	.dw	__uishr
	.dw	__land
	.dw	__lneg
	.dw	__lsubr
	.dw	__lsub
	.dw	__ladd
	.dw	__ldec
	.dw	__lmlt
	.dw	__lshl
	.dw	__ulmlt
	.dw	__ulmlti
	.dw	__ulmod
	.dw	__ulmodr
	.dw	__uldiv
	.dw	__uldivr
	.dw	__uldivi
	.dw	__ulshr
	.dw	_memcmp
	.dw	_memcpy
	.dw	_strlen
	.dw	_strncmp
	.dw	_strtok
	.dw	__fent
	.dw	__callhl
	.end
