"""Generate one self-contained offline HTML with the approved music and controls."""
from pathlib import Path
import base64
import json

root = Path(__file__).resolve().parents[1]
audio = root / "audio"
tracks = json.loads((audio / "catalog.json").read_text())
bundle = {"catalog.json": tracks}
for path in ("mix.json", "sfx/manifest.json"):
    bundle[path] = json.loads((audio / path).read_text())
for clip in bundle["sfx/manifest.json"]:
    wav = base64.b64encode((audio / clip["file"]).read_bytes()).decode("ascii")
    bundle[clip["file"]] = "data:audio/wav;base64," + wav
for track in tracks:
    bundle[track["analysis"]] = json.loads((audio / track["analysis"]).read_text())
    mp3 = base64.b64encode((audio / track["file"]).read_bytes()).decode("ascii")
    bundle[track["file"]] = "data:audio/mpeg;base64," + mp3
data = json.dumps(bundle,ensure_ascii=False).replace("<",r"\u003c")
script = "<script>window.bundled=" + data + ";</script><script>" + (audio/"player.js").read_text() + "</script>"
(root/"basa-player.html").write_text((audio/"index.html").read_text().replace('<script src="player.js"></script>',script))
