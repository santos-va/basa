"""Validate the public beat catalog and ID3 metadata using Python and FFprobe."""
import csv
import hashlib
import json
import math
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[1] / "audio"
tracks = json.loads((root / "catalog.json").read_text())
approved = {"367", "369", "381", "383", "385", "387", "395", "396", "409"}
assert len(tracks) == len(approved) and {t["id"] for t in tracks} == approved
assert {p.stem for p in (root/"analysis").glob("*.json")} == approved
# The optional local audition is not a library track.
preview = root / "yard-preview.mp3"
assert set(root.rglob("*.mp3")) - {preview} == {root/t["file"] for t in tracks}
assert {r["id"] for r in csv.DictReader((root/"catalog.csv").read_text().splitlines())} == approved
for t in tracks:
    p = root / t["file"]
    assert t["tagged_sha256"] == hashlib.sha256(p.read_bytes()).hexdigest()
    a = json.loads((root/t["analysis"]).read_text())
    assert a["id"] == t["id"] and a["sha256"] == t["sha256"]
    assert abs(t["bpm"]-a["pulse_fit_bpm"]) < .1
    assert t["bpm"]/t["motion_bpm"] in (1,2)
    assert 0 < t["preview_s"] < t["cue_out_s"] <= t["duration_s"]
    assert 0 <= t["bass_peak_window_s"] <= t["duration_s"]-7.95
    for key in ["bass_30_85_dbfs_x10","full_dbfs_x10"]:
        assert len(a[key]) == math.ceil(t["duration_s"]*1000/a["control_interval_ms"])
    info = json.loads(subprocess.check_output(["ffprobe","-v","error","-show_format",
          "-show_streams","-of","json",str(p)]))
    stream, = info["streams"]
    assert (stream["codec_name"],stream["channels"],stream["sample_rate"],stream["bit_rate"]) == ("mp3",2,"44100","192000")
    assert abs(float(info["format"]["duration"])-t["duration_s"]) < .03
    tags = info["format"]["tags"]
    assert tags["BASA_ID"] == t["id"] and float(tags["TBPM"]) == t["bpm"]
    assert tags["MOOD"] == ", ".join(t["moods"])
    assert tags["artist"] == t["artist"] and t["title"] in tags["title"]
    assert float(tags["MOTION_BPM"]) == t["motion_bpm"] and tags["BASA_ZONE"] == t["zone"]
print("Verified 9 tracks, stream formats, ID3 tags, hashes, durations and timelines")
