#!/bin/sh
# Sourced by release scripts. Override KICAD_CLI / KICAD_PYTHON for a custom install.
# Keep the CLI, pcbnew Python module and footprint library from the same KiCad release.
if [ -z "${KICAD_CLI:-}" ]; then
    if command -v kicad-cli >/dev/null 2>&1; then
        KICAD_CLI=$(command -v kicad-cli)
    else
        KICAD_CLI=/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli
    fi
fi
K=$KICAD_CLI
KICAD_RELEASE=${KICAD_RELEASE:-9.0.6}
actual_release=$("$K" version)
if [ "$actual_release" != "$KICAD_RELEASE" ]; then
    echo "Expected KiCad $KICAD_RELEASE, found $actual_release. Use the pinned release and matching footprints." >&2
    echo "A deliberate toolchain upgrade requires setting KICAD_RELEASE and revalidating the output." >&2
    exit 1
fi
if [ -n "${KICAD_PYTHON:-}" ]; then
    PY=$KICAD_PYTHON
elif [ -x /Applications/KiCad/KiCad.app/Contents/Frameworks/Python.framework/Versions/Current/bin/python3 ]; then
    PY=/Applications/KiCad/KiCad.app/Contents/Frameworks/Python.framework/Versions/Current/bin/python3
else
    PY=/usr/bin/python3
fi
"$PY" -c 'import pcbnew,sys; actual=pcbnew.GetBuildVersion().split("-")[0]; expected=sys.argv[1]; sys.exit(0 if actual == expected else "pcbnew version mismatch: " + actual)' "$KICAD_RELEASE"
