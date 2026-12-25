#!/bin/sh
# Regenerate the FAT test image + config file, build & run the fat_ro host test.
# Usage: ./build_img.sh [total_sectors]   (16384 ~ FAT12, 98304 ~ FAT16)
set -e
cd "$(dirname "$0")"
SIZE="${1:-98304}"

python3 -c "
b=bytearray(range(256))
b[0]=0xC4;b[1]=0xA5;b[0x18]=0x2E;b[0x19]=0x1F;b[0x90]=0x3B;b[0x91]=0x5A
open('MILLENNI.CFG','wb').write(bytes(b))
# flat EEPROM image: 512 words = 1 KB, pattern byte[i] = i & 0xFF
open('EEPROM.BIN','wb').write(bytes((i & 0xFF) for i in range(1024)))"

export MTOOLS_SKIP_CHECK=1
dd if=/dev/zero of=test.img bs=512 count="$SIZE" 2>/dev/null
mformat -i test.img -t $((SIZE/64)) -h 4 -s 16 ::
mcopy -i test.img MILLENNI.CFG ::/MILLENNI.CFG
mcopy -i test.img EEPROM.BIN ::/EEPROM.BIN

gcc -std=c89 -Wall -Wextra -pedantic -DSD_HOST_TEST -I../src ../src/fat_ro.c test_fat.c -o test_fat
./test_fat

# write path: overwrite MILLENNI.CFG in place, re-read, verify byte-exact (modifies test.img)
gcc -std=c89 -Wall -Wextra -pedantic -DSD_HOST_TEST -I../src ../src/fat_ro.c test_fatwr.c -o test_fatwr
./test_fatwr

# EEPROM-replacement shadow: mount EEPROM.BIN, write words, flush, re-mount, verify persisted
gcc -std=c89 -Wall -Wextra -pedantic -DSD_HOST_TEST -I../src ../src/fat_ro.c ../src/sd_eeprom.c test_eeprom.c -o test_eeprom
./test_eeprom
