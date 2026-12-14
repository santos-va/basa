"""Measure complete decodes, using a production tempo hint and a sample-based timeline."""
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import numpy as np
from scipy import signal

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "audio" / "analysis"
SR = 22050
HOP = 110
FPS = SR / HOP


def decode(path):
    return subprocess.check_output(["ffmpeg", "-v", "error", "-i", str(path),
        "-map", "0:a:0", "-af", "pan=mono|c0=0.5*c0+0.5*c1", "-ar", str(SR), "-f", "f32le", "-"])


def measure_grid(x, hint):
    # Positive log-spectral change. Use a short window to time attacks, not bass peaks.
    f, t, z = signal.stft(x, SR, nperseg=1024, noverlap=1024-HOP, boundary="zeros")
    bands = []
    for lo, hi in [(35, 155), (155, 2400), (2400, 10000)]:
        s = np.log1p(500 * np.abs(z[(f >= lo) & (f < hi)]))
        flux = np.maximum(0, np.diff(s, axis=1, prepend=s[:, :1])).mean(axis=0)
        bands.append(flux / max(1e-8, np.percentile(flux, 97)))
    flux = np.mean(bands, axis=0)
    peaks, _ = signal.find_peaks(flux, distance=int(FPS*.07), prominence=.25)
    ts = t[peaks]
    w = np.minimum(flux[peaks], 3.0)
    # Check period by autocorrelation over 8 bars. Half/double time is editorial.
    corr = signal.correlate(flux-flux.mean(), flux-flux.mean(), method="fft")
    corr = corr[len(flux)-1:] / max(1e-9, corr[len(flux)-1])
    tempi = np.arange(60, 221, .05)
    scores = sum(np.interp(FPS*60*n/tempi, np.arange(len(corr)), corr)
                 for n in (1, 2, 4, 8, 16, 32))
    near = np.where(abs(tempi-hint) < 3)[0]
    best = near[scores[near].argmax()]
    # Phase coherence at the nominal pulse, subdivisions and bars.
    def fit(b):
        phase = np.exp(2j*np.pi*ts*b/60)
        return sum(abs(w @ (phase**n)) for n in (1, 2, 4))
    scan = np.arange(hint-3, hint+3.001, .01)
    fitted = scan[np.argmax([fit(v) for v in scan])]
    beat = 60/hint
    offsets = np.arange(-beat/2,beat/2,.001)
    err = (ts[:,None]-offsets+beat/2)%beat-beat/2
    strength = (np.exp(-.5*(err/.016)**2)*w[:,None]).sum(axis=0)
    offset = offsets[strength.argmax()]
    if offset < -.05:
        offset += beat
    offset = max(offset, 0)
    hit = abs((ts-offset+beat/2)%beat-beat/2) < .035
    return dict(ac_global_bpm=round(float(tempi[scores.argmax()]),2),
                ac_near_bpm=round(float(tempi[best]),2), pulse_fit_bpm=round(float(fitted),2),
                pulse_offset_ms=round(float(offset)*1000),
                matched_attacks=int(hit.sum()), detected_attacks=len(ts))


def loudness(path):
    p = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-i", str(path),
        "-af", "ebur128=peak=true:framelog=verbose", "-f", "null", "-"],
        stderr=subprocess.PIPE, text=True, check=True)
    s = p.stderr.rsplit("Summary:",1)[1]
    return {key:float(re.search(pattern+r"\s+([-\d.]+)",s)[1])
            for key,pattern in (("lufs_i", "I:"), ("lra_lu", "LRA:"), ("true_peak_dbtp","Peak:"))}


def analyze(path):
    number, bpm = re.search(r'\+(\d+)@.*-(\d+)bpm', path.name).groups()
    pcm = decode(path)
    x = np.frombuffer(pcm, "<f4")
    grid = measure_grid(x, int(bpm))
    bass = signal.sosfiltfilt(signal.butter(4, [30,85], fs=SR, btype="bandpass", output="sos"), x)
    def rms(v):
        return np.sqrt(np.mean(v**2))
    def blocks(v, n):
        return np.sqrt(np.mean(np.pad(v, (0, -len(v)%n)).reshape(-1,n)**2,axis=1))
    # 20 Hz control data. Sample i covers [i*50, (i+1)*50) ms, in tenths of dBFS.
    def db(v):
        return 20*np.log10(np.maximum(1e-6,v))
    low = db(blocks(signal.resample_poly(bass, 2, 1),2205))
    full = db(blocks(signal.resample_poly(x, 2, 1),2205))
    active = np.where(full > -50)[0]
    window = 8*20
    start = int(np.argmax(np.convolve(10**(low/10),np.ones(window),mode="valid")))
    p = dict(id=number, source=path.name, sha256=hashlib.sha256(path.read_bytes()).hexdigest(),
        bpm=int(bpm), duration_s=round(len(x)/SR,4), **grid, **loudness(path),
        last_active_s=round(min(len(x)/SR, (active[-1]+1)*.05),3),
        bass_rms_dbfs=round(float(db(rms(bass))),2),
        bass_fraction_pct=round(float(100*(rms(bass)/rms(x))**2),1),
        bass_peak_window_s=round(start*.05,2), bass_p95_dbfs=round(float(np.percentile(low,95)),2),
        control_interval_ms=50, bass_30_85_dbfs_x10=np.rint(low*10).astype(int).tolist(),
        full_dbfs_x10=np.rint(full*10).astype(int).tolist())
    print(number, {k:v for k,v in p.items() if k not in ('source','sha256') and not isinstance(v,list)},flush=True)
    (OUT/f"{number}.json").write_text(json.dumps(p,ensure_ascii=False,indent=None)+"\n")


if __name__ == "__main__":
    OUT.mkdir(parents=True,exist_ok=True)
    for number in json.loads((ROOT / "audio/curation.json").read_text()):
        path, = Path(sys.argv[1]).glob(f"+{number}@*bpm.mp3")
        analyze(path)
