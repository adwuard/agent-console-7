#!/usr/bin/env bash
# Regenerates the LVGL bitmap fonts used by the CES demo UI.
# Requires HarfBuzz (hb-subset) and Node.js (lv_font_conv via npx).
# Usage: [SDK_ROOT=/path/to/TuyaOpenSDK] tools/fonts/gen_fonts.sh [--ui-only]
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
TTF="$HERE/ttf"
OUT="$HERE/../../source/embedded/src/ces_ui/fonts"
CONV="${LV_FONT_CONV:-npx --yes lv_font_conv}"
WORK="$(mktemp -d)"
trap 'rm -f "$WORK"/{Manrope-640,Lora-580}.ttf "$WORK"/NotoUI.otf "$WORK"/glyphs.txt; rmdir "$WORK"' EXIT
# Explicitly pin the variable fonts. FreeType otherwise picks Manrope ExtraLight.
hb-subset "$TTF/Manrope.ttf" --variations=wght=640 --unicodes='*' -o "$WORK/Manrope-640.ttf"
hb-subset "$TTF/Lora.ttf" --variations=wght=580 --unicodes='*' -o "$WORK/Lora-580.ttf"
# Use the SDK's medium weight for interface strings, keeping full regular
# CJK fallbacks for free-form text, future translations and Agent replies.
SDK_ROOT="${SDK_ROOT:-$HERE/../../../../TuyaOpenSDK}"
MEDIUM="$SDK_ROOT/src/third_party/liblvgl/v9/lvgl/demos/multilang/assets/fonts/NotoSansSC-Medium.otf"
python3 - "$OUT/../ces_i18n.c" > "$WORK/glyphs.txt" <<'PY'
import pathlib, sys
print("".join(sorted({ch for ch in pathlib.Path(sys.argv[1]).read_text() if ord(ch) >= 0x3000})))
PY
hb-subset "$MEDIUM" --text-file="$WORK/glyphs.txt" -o "$WORK/NotoUI.otf"
generated=()

LATIN=(-r 0x20-0x7E -r 0xA0-0xFF -r 0x2010-0x2027 -r 0x2030-0x2033 -r 0x2044 -r 0x20AC -r 0x2122)
CJK=(-r 0x3000-0x30FF -r 0x4E00-0x9FFF -r 0xFF00-0xFFEF)

mkdir -p "$OUT"

# gen <name> <size> <bpp> <font file> [extra args...]
gen() {
    local name=$1 size=$2 bpp=$3 font=$4
    shift 4
    echo "[fonts] $name ($size px, ${bpp} bpp)"
    local dir="$WORK"
    if [[ "$font" == NotoSansCJKsc-Regular.otf ]]; then dir="$TTF"; fi
    (cd "$dir" && $CONV --font "$font" "$@" --size "$size" --bpp "$bpp" --format lvgl -o "$OUT/$name.c")
    generated+=("$name")
}

gen manrope_16 16 4 Manrope-640.ttf "${LATIN[@]}" --no-compress --lv-fallback lv_font_noto_ui_16
gen manrope_20 20 4 Manrope-640.ttf "${LATIN[@]}" --no-compress --lv-fallback lv_font_noto_ui_22
gen manrope_24 24 4 Manrope-640.ttf "${LATIN[@]}" --no-compress --lv-fallback lv_font_noto_ui_22
gen weather_132 132 4 Manrope-640.ttf --symbols '0123456789-°' --no-compress
gen lora_30    30 4 Lora-580.ttf    "${LATIN[@]}" --no-compress --lv-fallback lv_font_noto_ui_30
gen lora_42    42 4 Lora-580.ttf    "${LATIN[@]}" --no-compress --lv-fallback lv_font_noto_ui_30

for px in 16 22 30; do
    gen "noto_ui_$px" "$px" 4 NotoUI.otf "${CJK[@]}" --lv-fallback "lv_font_noto_cjk_$px"
done

if [[ "${1:-}" != --ui-only ]]; then
    for px in 16 22 30; do
        gen "noto_cjk_$px" "$px" 2 NotoSansCJKsc-Regular.otf "${CJK[@]}"
    done
fi

# lv_font_conv exports the font under the output basename (e.g. manrope_16);
# the UI references the lv_font_<name> declared in ces_fonts.h, so prefix the
# exported struct.
for name in "${generated[@]}"; do
    perl -pi -e "s/^const lv_font_t ${name} =/const lv_font_t lv_font_${name} =/; s/^lv_font_t ${name} =/lv_font_t lv_font_${name} =/" "$OUT/$name.c"
    python3 "$HERE/shrink_bitmap.py" "$OUT/$name.c"
done
