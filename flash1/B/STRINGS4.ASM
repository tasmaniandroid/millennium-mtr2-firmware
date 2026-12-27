; STRINGS4.ASM -- from src/flash1/dl_b/dlb_strings_42cf.asm
; FLASH1 image B ("Download Appl 0.95"): message strings (42cf-43bd), NUL-terminated, in the order the code
; first uses them (1e11 .. 3839).  Referenced by the display/report calls of the download application.
	.z180
_dl_str_call_back::
	.db	"Call back:  ",0
_dl_str_dla1_active::
	.db	"DLA 1 active ver 7",0
_dl_str_dla2_active::
	.db	"DLA 2 active ver 7",0
_dl_str_calc::
	.db	"Calc ",0
_dl_str_comp::
	.db	"Comp ",0
_dl_str_ver::
	.db	"Ver ",0
_dl_str_corrupted::
	.db	"Corrupted:",0
_dl_str_crc_diff::
	.db	"CRC diff:",0
_dl_str_recover_flash::
	.db	"  Recover flash",0
_dl_str_restore_block::
	.db	"Restore block ",0
_dl_str_write_crc_tbl::
	.db	"Write CRC tbl",0
_dl_str_updt_crc_tbl::
	.db	"Updt CRC tbl ",0
_dl_str_write_clean_seg::
	.db	"Write clean seg ",0
_dl_str_check_n_write_segm::
	.db	"check n write segm",0
_dl_str_write_block::
	.db	"Write block ",0
_dl_str_write_failed::
	.db	"Write FAILED ",0
_dl_str_erase_sector::
	.db	"Erase sector ",0
_dl_str_erase_failed::
	.db	"Erase FAILED ",0
	.end
