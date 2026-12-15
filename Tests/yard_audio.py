"""Check the staged runtime payload without installing Unreal or decoding MP3."""
import json
import re
import sys
from array import array
from pathlib import Path

root = Path(__file__).resolve().parents[1]
folder = root / "Content/StreetCue"
assert 'DirectoriesToAlwaysStageAsUFS=(Path="StreetCue")' in (root/"Config/DefaultGame.ini").read_text()
tracks = json.loads((root/"audio/catalog.json").read_text())
sounds = json.loads((root/"audio/sfx/manifest.json").read_text())
profile = json.loads((root/"audio/mix.json").read_text())
header = (root/"Source/Basa/YardPlaylist.h").read_text()
playlist = {key:int(ticks) for key,ticks in re.findall(r"\{(\d+), (\d+)\}",header)}
assert playlist == {t["id"]:round(t["cue_out_s"]*60) for t in tracks}
assert list(playlist)[:2]==["381","383"]
assert len(playlist)==9 and len(sounds)==73
for key,name in (("crowd_db","YardCrowdGain"),("effects_db","YardEffectsGain")):
    assert f'{name} = {10**(profile[key]/20):.7f}f' in header

def check(name, samples=None):
    raw = (folder/(name+".pcm")).read_bytes()
    assert len(raw) and len(raw)%2==0 and (samples is None or len(raw)==samples*2), name
    wave=array("h",raw)
    if sys.byteorder!="little":
        wave.byteswap()
    assert 20<max(map(abs,wave))<32767, name
    return wave

for key,ticks in playlist.items():
    waveform=check("beat-"+key,ticks*400)
    assert abs(waveform[-1])<50 and max(map(abs,waveform))<12000
for i in range(3):
    wave=check(f"guests-{i}")
    assert 35*24000<len(wave)<36*24000
    assert abs(wave[0]-wave[-1])<3000
effects={s["id"] for s in sounds if not s["loop"]}
triggers=set()
code=(root/"Source/Basa/YardSound.h").read_text()
for group,start,n in re.findall(r'YardHit\{"(\w+)",(\d+),(\d+),',code):
    triggers.update(f"{group}_{t:02}" for t in range(int(start),int(start)+int(n)))
assert effects==triggers, effects.symmetric_difference(triggers)
for s in sounds:
    if not s["loop"]:
        check(s["id"],round(s["duration_s"]*24000))
check("floor",17*24000)
for key in ("menu-accept","menu-move","mill-jam","mill-grain-a","mill-grain-b"):
    check(key)
print("Verified staged PCM: 9 songs, 3 crowd pairs, 67 routed effects, floor mission and 5 auxiliary cues")
