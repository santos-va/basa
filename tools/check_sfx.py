"""Verify local PCM, metadata, source ledger and mixer routing."""
import hashlib
import json
import wave
from collections import Counter
from pathlib import Path
from array import array
import sys

audio = Path(__file__).resolve().parents[1] / "audio"
pack = audio / "sfx"
sources = json.loads((pack/"sources.json").read_text())
rows = json.loads((pack/"manifest.json").read_text())
mix = json.loads((audio/"mix.json").read_text())
assert len(rows) == len({r["id"] for r in rows}) == len({r["sha256"] for r in rows})
assert set(sources) == {r["source"] for r in rows}
assert set(mix["events"]) | {"crowd"} == {r["group"] for r in rows}
assert set(pack.rglob("*.wav")) == {audio/r["file"] for r in rows}
for source in sources.values():
    assert source["author"] and source["license"] in {"CC0-1.0", "Public domain"}
    assert source["page"].startswith("https://") and len(source["sha256"]) == 64
for r in rows:
    file = audio/r["file"]
    assert file.stem == r["id"] and file.parent.name == r["group"]
    assert hashlib.sha256(file.read_bytes()).hexdigest() == r["sha256"]
    assert r["loop"] == (r["group"]=="crowd")
    with wave.open(str(file)) as f:
        assert f.getframerate() == 48000 and f.getsampwidth() == 2
        assert f.getnchannels() == r["channels"] == (2 if r["loop"] else 1)
        assert abs(f.getnframes()/48000-r["duration_s"]) < .00001
        samples = array("h",f.readframes(f.getnframes()))
        if sys.byteorder == "big":
            samples.byteswap()
        assert 100 < max(map(abs,samples)) < 32767
        if r["loop"]:
            assert abs(r["duration_s"]-18)<.01
            assert max(abs(samples[c]-samples[-2+c]) for c in range(2)) < 2500
print(len(rows), "verified sounds from", len(sources), "sources")
print(Counter(r["group"] for r in rows))
