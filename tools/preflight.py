"""Read-only inventory for the Ubuntu handoff. No installation, network or file writes."""
import json
import os
import platform
import shutil
import subprocess
from pathlib import Path


def report(args):
    if not shutil.which(args[0]):
        return "команду не знайдено"
    try:
        result = subprocess.run(args, capture_output=True, text=True, timeout=8)
        return result.stdout.strip() if result.returncode == 0 else f"помилка {result.returncode}"
    except (OSError, subprocess.TimeoutExpired):
        return "не вдалося перевірити"


def main():
    print("Тільки інвентаризація. Готовність до запуску й FPS перевіряються окремо.")
    print("ОС", platform.system(), platform.machine(), platform.release())
    print("Python", platform.python_version())
    if platform.system() == "Linux":
        if Path("/etc/os-release").exists():
            for line in Path("/etc/os-release").read_text().splitlines():
                if line.startswith("PRETTY_NAME="):
                    print(line.split("=", 1)[1].strip('"'))
        if Path("/proc/meminfo").exists():
            print(Path("/proc/meminfo").read_text().splitlines()[0])
        print("GPU, MiB VRAM, драйвер", report(["nvidia-smi",
              "--query-gpu=name,memory.total,driver_version", "--format=csv,noheader,nounits"]))
        print("Vulkan", report(["vulkaninfo", "--summary"]))
    print("Вільно на диску проєкту, GiB", shutil.disk_usage(Path(__file__).resolve().parents[1]).free // 2**30)
    for tool in ["git", "codex", "blender", "clang", "game-dev"]:
        print(tool, "є у PATH" if shutil.which(tool) else "поза PATH або відсутній")
    engine = os.environ.get("UE_ROOT")
    if not engine:
        print("UE_ROOT не задано. Вкажи корінь UE, що містить Engine, для перевірки.")
        return
    root = Path(engine).expanduser() / "Engine"
    print("UnrealEditor", "є" if os.access(root / "Binaries/Linux/UnrealEditor", os.X_OK) else "не знайдено або не виконуваний")
    try:
        version = json.loads((root / "Build/Build.version").read_text())
        print("UE", ".".join(str(version[key]) for key in ["MajorVersion", "MinorVersion", "PatchVersion"]))
    except (OSError, ValueError, KeyError, TypeError):
        print("Версію UE не підтверджено")


if __name__ == "__main__":
    main()
