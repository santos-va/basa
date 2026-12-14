"""Render a short stereo audition of the dry mix. Requires FFmpeg."""
from pathlib import Path
import json
import subprocess

root = Path(__file__).resolve().parents[1] / "audio"
mix = json.loads((root / "mix.json").read_text())
track = next(t for t in json.loads((root/"catalog.json").read_text()) if t["id"]=="383")
sounds = {r["id"]:r["file"] for r in json.loads((root/"sfx/manifest.json").read_text())}
args = ["ffmpeg","-v","error","-y","-ss","26.65","-t","18","-i",track["file"]]
cues = [("crowd_02",0),("door_open_01",1550),("wood_creak_01",4400),
        ("stone_fall_01",7650),("glass_hit_03",10100),("glass_break_07",12000),
        ("door_close_04",15500)]
filters = [f"[0:a]aresample=48000,volume={track['gain_db']+mix['music_db']}dB[m0]"]
for i,(name,offset) in enumerate(cues,1):
    args.extend(["-i",sounds[name]])
    level=mix["crowd_db"] if name.startswith("crowd_") else mix["effects_db"]
    filters.append(f"[{i}:a]aformat=channel_layouts=stereo,volume={level}dB,adelay={offset}:all=1[m{i}]")
count=len(cues)+1
filters.append("".join(f"[m{i}]" for i in range(count))+
               f"amix=inputs={count}:duration=first:normalize=0,volume=0.46,afade=t=in:d=0.35,afade=t=out:st=16.8:d=1.2[out]")
subprocess.run(args+["-filter_complex",";".join(filters),"-map","[out]","-b:a","192k",
                    "-metadata","title=basa · Двір · +383","-metadata","artist="+track["artist"],
                    "yard-preview.mp3"],check=True,cwd=root)
