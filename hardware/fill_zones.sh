#!/bin/sh
# Fill a board's copper pours with KiCad's zone filler (KiCad's bundled Python has pcbnew).
set -eu
. "$(dirname "$0")/kicad_env.sh"

nice -n 19 "$PY" "$(dirname "$0")/fill_zones.py" "$1"
# pcbnew.Save leaves project files next to the board; the generators own everything here.
rm -f "${1%.kicad_pcb}.kicad_prl"
