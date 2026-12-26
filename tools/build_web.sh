#!/bin/bash
# Regenera docs/firmware/tamapoke.bin (firmware combinado) para el instalador web.
# Uso: bash tools/build_web.sh
set -e
cd "$(dirname "$0")/.."
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"

echo "Compilando..."
arduino-cli compile --fqbn "$FQBN" --export-binaries .

B=build/esp32.esp32.esp32s3
echo "Fusionando binarios..."
# esptool is not on PATH; the Arduino core ships one and that is the version
# that matches the build we just made.
ESPTOOL="$(ls ~/Library/Arduino15/packages/esp32/tools/esptool_py/*/esptool ~/.arduino15/packages/esp32/tools/esptool_py/*/esptool 2>/dev/null | head -1)"
[ -z "$ESPTOOL" ] && ESPTOOL="$(command -v esptool.py || command -v esptool)"
[ -z "$ESPTOOL" ] && { echo "no esptool found"; exit 1; }

# THE FOUR PARTS ARE WHAT THE INSTALLER SHIPS, and that is not a detail.
# A single merged image starts at offset 0 and merge-bin PADS THE GAPS with
# 0xFF, so it writes blank flash straight over the NVS partition at 0x9000 --
# which is the player's save. Every web update destroyed the pet, silently, and
# new_install_prompt_erase:false does not prevent it (that flag only governs the
# extra full-chip erase prompt). Shipping the parts at their own offsets leaves
# 0x9000..0xE000 alone, exactly as arduino-cli's USB upload always has.
cp "$B/TamaPoke-Duo.ino.bootloader.bin" docs/firmware/bootloader.bin
cp "$B/TamaPoke-Duo.ino.partitions.bin" docs/firmware/partitions.bin
cp "$B/boot_app0.bin"               docs/firmware/boot_app0.bin
cp "$B/TamaPoke-Duo.ino.bin"            docs/firmware/app.bin

# Still merged for anyone flashing a BLANK board from the command line in one
# shot. It is deliberately NOT in the manifest: it would erase the save.
"$ESPTOOL" --chip esp32s3 merge-bin -o docs/firmware/tamapoke.bin \
  0x0     "$B/TamaPoke-Duo.ino.bootloader.bin" \
  0x8000  "$B/TamaPoke-Duo.ino.partitions.bin" \
  0xe000  "$B/boot_app0.bin" \
  0x10000 "$B/TamaPoke-Duo.ino.bin"

echo "OK -> docs/firmware/ (4 parts + tamapoke.bin for a blank board)"

# The manifest version is what the installer shows people; keeping it in step
# with FW_VERSION by hand is exactly the sort of thing that silently rots.
FW="$(grep -o '"[0-9.]*"' TamaPoke-Duo.ino | head -1 | tr -d '"')"
python3 - "$FW" <<'PYEOF'
import json, sys
m = json.load(open('docs/manifest.json'))
m['version'] = sys.argv[1]
# Four parts at their own offsets, never one image at 0 -- see the comment above
# the copies. The gap between 0x8000+partitions and 0xe000 is where NVS lives
# and nothing may be written there.
m['builds'] = [{
    'chipFamily': 'ESP32-S3',
    'parts': [
        {'path': 'firmware/bootloader.bin', 'offset': 0},
        {'path': 'firmware/partitions.bin', 'offset': 0x8000},
        {'path': 'firmware/boot_app0.bin',  'offset': 0xe000},
        {'path': 'firmware/app.bin',        'offset': 0x10000},
    ],
}]
# ALWAYS true, and the name is the exact opposite of what it does. In
# esp-web-tools' no-Improv path -- ours, since this firmware speaks no Improv --
# the Install button reads:
#
#   new_install_prompt_erase ? state = "ASK_ERASE" : _startInstall(true)
#
# So FALSE means "do not ask, just erase", and it calls eraseFlash(), a WHOLE
# CHIP erase that takes NVS with it no matter which parts the manifest lists.
# TRUE shows a screen with an "Erase device" checkbox that starts UNCHECKED, and
# leaving it unchecked installs without erasing -- which, with the four parts
# above, leaves the save untouched.
#
# This was set to False on purpose once, on the belief that the name meant what
# it says. It destroyed two real saves. Do not "fix" it back.
m['new_install_prompt_erase'] = True
json.dump(m, open('docs/manifest.json', 'w'), indent=2)
print('manifest version -> ' + sys.argv[1])
PYEOF

# Fails the build if anything the manifest writes would land on the save.
echo "Checking the installer cannot erase a save..."
python3 tools/check_installer.py || { echo "installer would wipe saves -- refusing"; exit 1; }

# The page links to these two, as .txt so that browsers show them
cp LICENSE docs/LICENSE.txt
cp CREDITS.md docs/CREDITS.txt

# Only when the sprites have been fetched. Without packs of its own the page
# uses the ones on DylanPDao's site.
if ls tools/sdcard/mons/*.bin >/dev/null 2>&1; then
  echo "Packing sprites..."
  python3 tools/pack_bundle.py
else
  echo "No sprites in tools/sdcard/mons, so no sprite packs were built."
fi
