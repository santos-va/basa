#!/usr/bin/env bash
# Linux Development build and optional editor-side art import.
set -euo pipefail
cd "$(dirname "$0")/../.."
project="$PWD/Basa.uproject"
game_args=()
basic=false
build_only=false
for opt in "$@"; do
    case "$opt" in
        --yard) game_args+=(-BasaYard) ;;
        --basic) basic=true ;;
        --build-only) build_only=true ;;
        *) echo "Usage: $0 [--yard] [--basic] [--build-only]" >&2; exit 2 ;;
    esac
done
root=$(python3 - "$project" <<'PY'
import configparser
import json
import os
from pathlib import Path
import sys

expected = json.loads(Path(sys.argv[1]).read_text())['EngineAssociation']
if os.environ.get('UE_ROOT'):
    candidates = [os.environ['UE_ROOT']]
else:
    config = configparser.ConfigParser(interpolation=None)
    config_dir = Path(os.environ.get('XDG_CONFIG_HOME', Path.home() / '.config'))
    config.read(config_dir / 'Epic/UnrealEngine/Install.ini')
    candidates = config['Installations'].values() if config.has_section('Installations') else []
for candidate in candidates:
    engine = Path(candidate).expanduser().resolve() / 'Engine'
    try:
        version = json.loads((engine / 'Build/Build.version').read_text())
        series = f"{version['MajorVersion']}.{version['MinorVersion']}"
    except (OSError, ValueError, KeyError):
        continue
    if (series == expected and os.access(engine / 'Binaries/Linux/UnrealEditor', os.X_OK)
            and (engine / 'Build/BatchFiles/Linux/Build.sh').is_file()):
        print(engine.parent)
        break
else:
    sys.exit(f'Set UE_ROOT to the Linux Unreal Engine {expected}.x directory containing Engine.')
PY
)
editor="$root/Engine/Binaries/Linux/UnrealEditor"
build="$root/Engine/Build/BatchFiles/Linux/Build.sh"
bash "$build" BasaEditor Linux Development -Project="$project" -WaitMutex
if "$build_only"; then exit 0; fi
if ! "$basic"; then
    if [[ ! -s Art/Generated/SM_Sproot.fbx ]]; then
        blender -b --factory-startup --python-exit-code 1 -P Art/build.py
    fi
    mkdir -p Saved/Logs
    "$editor" "$project" -run=pythonscript -script="$PWD/tools/unreal/import_kit.py" \
      -unattended -nullrhi -NoSound -stdout -FullStdOutLogOutput \
      -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False | tee Saved/Logs/BasaKit.log
    grep -q BASA_KIT_READY Saved/Logs/BasaKit.log
    if [[ -f Art/NightStudio/build.py ]]; then
        blender_bin="${BLENDER_BIN:-blender}"
        manifest=Art/Generated/studio_manifest.json
        rebuild=false
        for mesh in LookMigill LookSproot StudioRoom StreetFacade StreetGuestA StreetGuestB StreetGuestC; do
            [[ -s "Art/Generated/SM_${mesh}.fbx" ]] || rebuild=true
        done
        for source in Art/NightStudio/*.py Art/export_studio.py; do
            [[ "$source" -nt "$manifest" ]] && rebuild=true
        done
        if [[ ! -s "$manifest" || "$rebuild" == true ]]; then
            "$blender_bin" -b --python-exit-code 1 -P Art/NightStudio/build.py -- --assets-only
            "$blender_bin" -b Art/NightStudio/NightStudio.blend --python-exit-code 1 -P Art/export_studio.py -- "$PWD/Art/Generated"
        fi
        "$editor" "$project" -run=pythonscript -script="$PWD/tools/unreal/import_studio.py" \
          -unattended -nullrhi -NoSound -stdout -FullStdOutLogOutput \
          -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False | tee Saved/Logs/BasaStudio.log
        grep -q STUDIO_KIT_READY Saved/Logs/BasaStudio.log
    fi
fi
exec "$editor" "$project" -game -windowed -ResX=1600 -ResY=900 -log "${game_args[@]}"
