#!/usr/bin/env bash
# Regenerates aura/src/aura_*.c. Run after adding a character to translations.h.
# Needs Node and the LVGL sources that `platformio run` downloads (for the symbol font).
set -euo pipefail
cd "$(dirname "$0")/.."
SYMBOLS=.pio/libdeps/esp32dev/lvgl/scripts/built_in_font/FontAwesome5-Solid+Brands+Regular.woff
# Every non-ASCII character of the UI strings
CHARS=$(node -e 'const s=require("fs").readFileSync("aura/translations.h","utf8");
  process.stdout.write([...new Set(s.match(/[^\x00-\x7f]/g))].sort().join(""))')

# Fonts are converted in parallel; each line below is one file.
# conv <name> <ttf> <size> <bpp> <options...>
conv() {
  local name=$1 ttf=$2 size=$3 bpp=$4
  shift 4
  npx --yes lv_font_conv@1.5.3 --format lvgl --lv-include lvgl.h --no-kerning \
    --font "$ttf" "$@" --size "$size" --bpp "$bpp" -o "aura/src/aura_$name.c"
}
# The Latin-1 letters are for city names
text() { conv "$@" -r 0x20-0x7E,0xC0-0xFF --symbols "$CHARS" --no-compress --lv-fallback aura_symbols; }
labels() { conv "$@" -r 0x20-0x7E --symbols "$CHARS" --no-compress; }
# RLE-compressed: big flat glyphs shrink to about a third
digits() { conv "$@" --symbols "0123456789-°"; }

# Dropdown arrow and keyboard keys, shared by every style: close, left, right, down, keyboard,
# backspace
conv symbols "$SYMBOLS" 16 4 -r 0xF00D,0xF053,0xF054,0xF078,0xF11C,0xF55A --no-compress

text sky_16 fonts/Figtree-Medium.ttf 16 4 &
digits sky_bold_16 fonts/Figtree-SemiBold.ttf 16 4 &
digits sky_68 fonts/Figtree-Light.ttf 68 4 &

text almanac_16 fonts/SourceSerif4-Regular.ttf 16 4 &
text almanac_bold_16 fonts/SourceSerif4-Bold.ttf 16 4 &
digits almanac_84 fonts/SourceSerif4-SemiBold.ttf 84 4 &

text gauge_16 fonts/SairaSemiCondensed-Medium.ttf 16 4 &
labels gauge_13 fonts/SairaSemiCondensed-Medium.ttf 13 4 &
digits gauge_56 fonts/SairaSemiCondensed-SemiBold.ttf 56 4 &

# Jersey 10 is drawn on a grid of 75 units. With 1200 units per em instead of 1400 that grid lands
# on whole pixels at size 16, so one bit per pixel is enough.
PIXEL=.pio/Jersey10-grid.ttf
node -e 'const fs=require("fs"),b=fs.readFileSync("fonts/Jersey10-Regular.ttf");
  for(let i=12;;i+=16)if(b.toString("latin1",i,i+4)==="head"){b.writeUInt16BE(1200,b.readUInt32BE(i+8)+18);break}
  fs.writeFileSync(process.argv[1],b)' "$PIXEL"
text pixel_16 "$PIXEL" 16 1 &
digits pixel_80 "$PIXEL" 80 1 &

text hills_15 fonts/Outfit-Medium.ttf 15 4 &
labels hills_12 fonts/Outfit-Medium.ttf 12 4 &
digits hills_bold_16 fonts/Outfit-SemiBold.ttf 16 4 &
digits hills_76 fonts/Outfit-Medium.ttf 76 4 &
wait
