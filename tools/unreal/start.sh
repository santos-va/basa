#!/usr/bin/env bash
# Linux UE 5.6 Development build and optional editor-side art import.
set -euo pipefail
cd "$(dirname "$0")/../.."
: "${UE_ROOT:?Set UE_ROOT to the directory containing Engine}"
root=$(realpath "$UE_ROOT")
editor="$root/Engine/Binaries/Linux/UnrealEditor"
build="$root/Engine/Build/BatchFiles/Linux/Build.sh"
project="$PWD/Basa.uproject"
test -x "$editor" && test -f "$build" || { echo "Missing Linux editor or Build.sh in $root" >&2; exit 1; }
python3 - "$root/Engine/Build/Build.version" <<'PY'
import sys,json
v=json.load(open(sys.argv[1]))
if (v['MajorVersion'],v['MinorVersion']) != (5,6):
    raise SystemExit('Configured for UE 5.6. Retarget the .uproject and Target.cs files for another version.')
PY
bash "$build" BasaEditor Linux Development -Project="$project" -WaitMutex
if [[ ${1:-} == --build-only ]]; then exit 0; fi
if [[ ${1:-} != --basic ]]; then
    if [[ ! -s Art/Generated/SM_Sproot.fbx ]]; then
        blender -b --factory-startup --python-exit-code 1 -P Art/build.py
    fi
    mkdir -p Saved/Logs
    "$editor" "$project" -run=pythonscript -script="$PWD/tools/unreal/import_kit.py" \
      -unattended -nullrhi -NoSound -stdout -FullStdOutLogOutput \
      -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False | tee Saved/Logs/BasaKit.log
    grep -q BASA_KIT_READY Saved/Logs/BasaKit.log
fi
exec "$editor" "$project" -game -windowed -ResX=1600 -ResY=900 -log
