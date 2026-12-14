#!/usr/bin/env bash
# Linux Development build and optional editor-side art import.
set -euo pipefail
cd "$(dirname "$0")/../.."
project="$PWD/Basa.uproject"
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
