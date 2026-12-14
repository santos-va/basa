"""Build mono 24 kHz native cues from BASA's curated audio sources."""
from array import array
from pathlib import Path
import json
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "Content/StreetCue"
RATE = 24000
tracks = {item["id"]: item for item in json.loads((ROOT / "audio/catalog.json").read_text())}
effects = {item["id"]: item for item in json.loads((ROOT / "audio/sfx/manifest.json").read_text())}


def excerpt(item, start, duration, peak_db, fade=0.014):
    """Resample, soften the boundaries and set per-cue headroom."""
    raw = subprocess.check_output([
        "ffmpeg", "-nostdin", "-v", "error", "-ss", str(start), "-i",
        str(ROOT / "audio" / item["file"]), "-t", str(duration), "-ac", "1",
        "-ar", str(RATE), "-af", f"afade=t=in:d={min(.004,fade)},afade=t=out:st={duration-fade}:d={fade}",
        "-f", "s16le", "-"
    ])
    samples = array("h", raw)
    if sys.byteorder != "little":
        samples.byteswap()
    peak = max(map(abs, samples))
    if peak == 0:
        raise ValueError(f'Silent clip: {item["file"]}')
    gain = 32767 * 10**(peak_db/20) / peak
    scaled = array("h", (round(s * gain) for s in samples))
    if sys.byteorder != "little":
        scaled.byteswap()
    return scaled.tobytes()


def build():
    OUT.mkdir(exist_ok=True)
    # The music cabinet alternates two excerpts. The deck challenge takes over
    # its speaker with the existing three-track score.
    speaker = excerpt(tracks["381"], 65.55, 32*60/97, -6, .08)
    speaker += excerpt(tracks["395"], 22.75, 32*60/169, -6, .08)
    (OUT / "cabinet.pcm").write_bytes(speaker)
    for name, source, start, duration, peak, fade in [
        ("yard-crowd","crowd_01",0,18,-8,.035),
        ("menu-move","latch_01",0,.12,-8,.018),
        ("menu-accept","wood_knock_03",0,.21,-7,.025),
        ("mill-grain-a","stone_fall_03",.03,.22,-7,.03),
        ("mill-grain-b","stone_fall_09",0,.25,-7,.035),
        ("mill-jam","wood_creak_05",0,.35,-5,.035)
    ]:
        (OUT / f"{name}.pcm").write_bytes(excerpt(effects[source],start,duration,peak,fade))


if __name__ == "__main__":
    build()
