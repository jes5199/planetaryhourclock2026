#!/bin/bash
# Run from any directory. Host .venv needs hardware/requirements.txt; Docker supplies KiCad.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(dirname "$HERE")
cd "$REPO"
IMAGE=kicad/kicad@sha256:e638b79b0321f29395a5b783e94bb9f3c73303e8da15da27b8f5cb4b67a37729
LIBS=$(mktemp -d "${TMPDIR:-/tmp}/clock-kicad9.XXXXXX")
trap 'python3 -c "import shutil,sys; shutil.rmtree(sys.argv[1], ignore_errors=True)" "$LIBS"' EXIT
container() {
    docker run --rm -u "$(id -u):$(id -g)" -v "$REPO:$REPO" -w "$REPO" \
        --entrypoint nice "$IMAGE" -n 19 "$@"
}
# Only the six standard libraries used by this board; local footprints stay in hardware/.
container tar -C /usr/share/kicad/footprints -cf - \
    Capacitor_SMD.pretty Resistor_SMD.pretty Package_TO_SOT_SMD.pretty \
    Package_SO.pretty Diode_SMD.pretty Connector_JST.pretty | tar -xf - -C "$LIBS"
export KICAD_FOOTPRINT_DIR="$LIBS"
PY="$HERE/.venv/bin/python"
nice -n 19 "$PY" "$HERE/check_led_power.py"
nice -n 19 "$PY" "$HERE/gen_leds.py"
BOARD=hardware/leds/leds.kicad_pcb
OUT=hardware/out/leds-jlc
python3 -c 'import shutil; shutil.rmtree("hardware/out/leds-jlc", ignore_errors=True)'
mkdir -p "$OUT/gerbers"
container python3 hardware/fill_zones.py "$BOARD"
container kicad-cli pcb drc --severity-all -o hardware/leds/drc-report.txt "$BOARD"
container kicad-cli pcb drc --severity-error --exit-code-violations -o "$OUT/drc.txt" "$BOARD"
container kicad-cli pcb export gerbers \
    --layers F.Cu,B.Cu,F.Paste,B.Paste,F.SilkS,B.SilkS,F.Mask,B.Mask,Edge.Cuts \
    --no-protel-ext --subtract-soldermask -o "$OUT/gerbers/" "$BOARD"
container kicad-cli pcb export drill --format excellon --excellon-separate-th \
    -o "$OUT/gerbers/" "$BOARD"
nice -n 19 "$PY" hardware/jlc_ref.py hardware/leds/leds-bom.csv "$OUT/jlc_ref.json"
container python3 hardware/cpl.py "$BOARD" "$OUT/jlc_ref.json" "$OUT/cpl.csv"
cp hardware/leds/leds-bom.csv "$OUT/bom.csv"
cp hardware/leds/led-chain.csv "$OUT/led-chain.csv"
python3 - "$OUT" <<'PY'
import pathlib, sys, zipfile
out = pathlib.Path(sys.argv[1])
with zipfile.ZipFile(out / 'gerbers.zip', 'w', zipfile.ZIP_DEFLATED) as z:
    for p in sorted((out / 'gerbers').iterdir()):
        z.write(p, p.name)
PY
printf 'Wrote %s; review all warnings and the JLC placement preview before ordering.\n' "$OUT"
