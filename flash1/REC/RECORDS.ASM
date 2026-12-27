; records.asm -- FLASH1 record table at chip 0x3F000: the download agent's page CRC table of the downloaded content
; (tools/gen_flash1_records.py). 256 words = CRC-16/XMODEM (poly 1021h, init 0) of each 4 KB page of the 1 MB physical
; space: pages 0-127 the application chip, pages 0D0h-0D7h / 0E0h-0E7h the download agent (sectors D and E), every other
; page erased (0E03Eh); then the same CRC over the 512 table bytes. Linked at 0000 (the gate lays it at chip 0x3F000).
; Application image consumed: sha256 4e05f977940f64de... (the FLASH0 of record; the generator refuses any other).
	.z180
_flash1_records::
_page_crc_tab::
	.dw	2836h,8e02h,0c445h,7e40h,0a3ebh,0f141h,3fa9h,0e78dh		; pages 00h-07h (application)
	.dw	4801h,0394h,0ce40h,792bh,37a0h,0cda5h,0ceb5h,0bae5h		; pages 08h-0fh (application)
	.dw	6e8eh,13b5h,8de3h,0d96ch,0317h,0f1c4h,0952h,81b9h		; pages 10h-17h (application)
	.dw	72e4h,8464h,0c7bah,0b636h,0000h,094ah,0b1eeh,9350h		; pages 18h-1fh (application)
	.dw	5ec2h,2c91h,9a14h,92b8h,92edh,0ba0fh,654ah,17bch		; pages 20h-27h (application)
	.dw	6605h,0a9d8h,7a40h,0c711h,5dc2h,0c70h,0ba64h,0f840h		; pages 28h-2fh (application)
	.dw	8a3ch,815bh,4cffh,0a9a6h,0a9b2h,0f43ah,0c2e9h,0a7eeh		; pages 30h-37h (application)
	.dw	0b313h,0ce7h,0a13eh,7fd1h,9081h,0bceh,76a5h,0a30bh		; pages 38h-3fh (application)
	.dw	85e9h,3fe3h,02c0h,7ff6h,0c2f9h,3648h,0ed6fh,0ca22h		; pages 40h-47h (application)
	.dw	0dceeh,0b1b4h,0cb44h,0e129h,0ea32h,5f7ch,0f435h,49f1h		; pages 48h-4fh (application)
	.dw	7840h,7570h,0000h,628ch,0a97ah,58c7h,265bh,50feh		; pages 50h-57h (application)
	.dw	905fh,3e48h,0a8f7h,1c78h,0e646h,91e8h,0000h,8221h		; pages 58h-5fh (application)
	.dw	0000h,0000h,556ch,7aa4h,0000h,4fd9h,901ch,0fc7ah		; pages 60h-67h (application)
	.dw	608ah,7cach,3e91h,0b91h,3016h,0eb3ch,151eh,0a2a7h		; pages 68h-6fh (application)
	.dw	0000h,0f51bh,0e2b0h,0000h,0a913h,0a5ceh,1b10h,0c684h		; pages 70h-77h (application)
	.dw	0b46h,1e74h,0bdf7h,0b2ceh,0c320h,0f74ah,1990h,1698h		; pages 78h-7fh (application)
	.dw	0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh		; pages 80h-87h (erased)
	.dw	0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh		; pages 88h-8fh (erased)
	.dw	0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh		; pages 90h-97h (erased)
	.dw	0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh		; pages 98h-9fh (erased)
	.dw	0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh		; pages a0h-a7h (erased)
	.dw	0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh		; pages a8h-afh (erased)
	.dw	0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh		; pages b0h-b7h (erased)
	.dw	0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh		; pages b8h-bfh (erased)
	.dw	0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh		; pages c0h-c7h (erased)
	.dw	0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh		; pages c8h-cfh (erased)
	.dw	0aca3h,1e9bh,752ah,0e4bdh,317dh,0fba8h,0c3a5h,0b223h		; pages d0h-d7h (download agent)
	.dw	0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh		; pages d8h-dfh (erased)
	.dw	0aca3h,1e9bh,752ah,0e4bdh,317dh,0fba8h,0c3a5h,0b223h		; pages e0h-e7h (download agent)
	.dw	0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh		; pages e8h-efh (erased)
	.dw	0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh		; pages f0h-f7h (erased)
	.dw	0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh,0e03eh		; pages f8h-ffh (erased)
_page_crc_tab_crc::
	.dw	0ffa9h		; CRC of the table above
	.end
