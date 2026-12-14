"""Tag approved exports without re-encoding. Verify every audio packet against the original."""
import csv
import hashlib
import json
from pathlib import Path
import subprocess
import sys

AUDIO = Path(__file__).resolve().parents[1] / "audio"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def packets(path):
    return subprocess.check_output(["ffmpeg","-v","error","-i",str(path),"-map","0:a:0",
                                    "-c:a","copy","-f","hash","-hash","sha256","-"])


def build(folder):
    tracks = []
    (AUDIO/"tracks").mkdir(exist_ok=True)
    for number, item in json.loads((AUDIO/"curation.json").read_text()).items():
        analysis = json.loads((AUDIO/f"analysis/{number}.json").read_text())
        source = folder / analysis["source"]
        if digest(source) != analysis["sha256"]:
            raise ValueError(f"Different source {number}")
        credit = source.name.split("@")[1].split("-")[0]
        dest = AUDIO/f"tracks/BASA_{number}_{analysis['bpm']}bpm.mp3"
        if source.resolve() == dest.resolve():
            raise ValueError("Source must be separate")
        meta = dict(title=f"+{number} · {item['title']}", artist="@"+credit, album="basa",
                    genre=item["genre"], TBPM=analysis["bpm"], MOOD=", ".join(item["moods"]),
                    BASA_ZONE=item["zone"], MOTION_BPM=item["motion_bpm"], BASA_ID=number,
                    comment=item["use"])
        args = [v for k,val in meta.items() for v in ("-metadata",f"{k}={val}")]
        subprocess.run(["ffmpeg","-v","error","-y","-i",str(source),"-map","0:a:0",
                        "-c:a","copy","-write_xing","0","-id3v2_version","3",*args,str(dest)], check=True)
        if packets(source) != packets(dest):
            raise ValueError(f"Different audio packets {number}")
        row = {k:v for k,v in analysis.items() if not isinstance(v,list)}
        row.update(item, artist=meta["artist"], file=dest.relative_to(AUDIO).as_posix(),
                   tagged_sha256=digest(dest), analysis=f"analysis/{number}.json",
                   gain_db=round(min(-18-analysis["lufs_i"],-2-analysis["true_peak_dbtp"]),1),
                   cue_out_s=round(min(analysis["duration_s"],analysis["last_active_s"]+.55),4))
        tracks.append(row)
    (AUDIO/"catalog.json").write_text(json.dumps(tracks, ensure_ascii=False, indent=2)+"\n")
    with (AUDIO/"catalog.csv").open("w",encoding="utf-8",newline="") as out:
        cols = ["id","title","artist","file","genre","zone","moods","energy","bpm","motion_bpm",
                "pulse_offset_ms","duration_s","cue_out_s","lufs_i","true_peak_dbtp","gain_db",
                "bass_rms_dbfs","bass_peak_window_s","preview_s","analysis","motion","use"]
        writer = csv.DictWriter(out,cols,extrasaction="ignore",lineterminator="\n")
        writer.writeheader()
        for row in tracks:
            writer.writerow(dict(row, moods="|".join(row["moods"])))
    print("Audio stream hashes match for",len(tracks),"tracks")


if __name__ == "__main__":
    build(Path(sys.argv[1]))
