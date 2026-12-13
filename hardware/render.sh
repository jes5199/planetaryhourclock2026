#!/bin/sh
# Render a board: design-rule check, SVG of the art layers, and a 3D image in its stackup colours.
# Usage: hardware/render.sh hardware/dial/dial.kicad_pcb   (writes into hardware/out/)
set -eu
. "$(dirname "$0")/kicad_env.sh"

FILE="${1:?usage: render.sh BOARD.kicad_pcb}"
OUT="$(dirname "$0")/out"
mkdir -p "$OUT"
stem="$(basename "$FILE" .kicad_pcb)"
nice -n 19 "$K" pcb drc --exit-code-violations --severity-error -o "$OUT/$stem-drc.txt" "$FILE"
"$K" pcb export svg --layers F.Cu,F.Mask,F.SilkS,Edge.Cuts --exclude-drawing-sheet --fit-page-to-board \
  -o "$OUT/$stem.svg" "$FILE" >/dev/null
nice -n 19 "$K" pcb render --use-board-stackup-colors --quality high --width 2000 --height 2000 --background opaque \
  -o "$OUT/$stem-render.png" "$FILE" >/dev/null
echo "rendered $OUT/$stem-render.png"
