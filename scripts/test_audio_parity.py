#!/usr/bin/env python3
"""Compare loudness (RMS/Peak dBFS) and spectral band energy between two stereo WAV renders."""
from __future__ import annotations

import argparse
import math
import pathlib
import struct
import sys
import wave


def read_wav_mono(path: pathlib.Path) -> tuple[int, list[float]]:
    with wave.open(str(path), "rb") as wf:
        ch = wf.getnchannels()
        sw = wf.getsampwidth()
        sr = wf.getframerate()
        nframes = wf.getnframes()
        raw = wf.readframes(nframes)
    if sw != 2:
        raise ValueError(f"{path}: expected 16-bit PCM WAV, got {sw * 8}-bit")
    total = nframes * ch
    ints = struct.unpack(f"<{total}h", raw)
    mono = []
    for i in range(0, total, ch):
        mono.append(sum(ints[i : i + ch]) / (ch * 32768.0))
    return sr, mono


def dbfs(x: float) -> float:
    return 20.0 * math.log10(max(x, 1e-9))


def compute_stats(sr: int, samples: list[float]) -> dict:
    peak = max((abs(s) for s in samples), default=0.0)
    rms = math.sqrt(sum(s * s for s in samples) / max(1, len(samples)))
    dc = sum(samples) / max(1, len(samples))

    # Simple 4-band DFT energy using Hann window on first 4096 samples (zero external deps)
    n = min(4096, len(samples))
    win = [0.5 * (1.0 - math.cos(2.0 * math.pi * i / max(1, n - 1))) for i in range(n)]
    x = [samples[i] * win[i] for i in range(n)]

    # Use numpy if installed for fast FFT, else skip fine spectrum
    bands = {}
    try:
        import numpy as np  # type: ignore

        mag = np.abs(np.fft.rfft(np.array(x, dtype=np.float64)))
        freqs = np.fft.rfftfreq(n, 1.0 / sr)
        edges = [(20, 120), (120, 500), (500, 2500), (2500, 16000)]
        total_e = float(np.sum(mag ** 2)) + 1e-12
        for lo, hi in edges:
            mask = (freqs >= lo) & (freqs < hi)
            bands[f"{lo}-{hi}Hz"] = float(np.sum(mag[mask] ** 2)) / total_e
    except Exception:
        pass

    return {
        "rms_db": dbfs(rms),
        "peak_db": dbfs(peak),
        "dc_offset": dc,
        "bands": bands,
    }


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("cpp_wav", type=pathlib.Path)
    ap.add_argument("web_wav", nargs="?", type=pathlib.Path, default=None)
    ap.add_argument("--min-rms-db", type=float, default=-48.0, help="Sanity floor for silence detection")
    ap.add_argument("--max-rms-diff-db", type=float, default=6.0)
    args = ap.parse_args()

    sr_c, s_c = read_wav_mono(args.cpp_wav)
    st_c = compute_stats(sr_c, s_c)
    print(f"[C++] RMS: {st_c['rms_db']:.2f} dBFS | Peak: {st_c['peak_db']:.2f} dBFS | DC: {st_c['dc_offset']:.5f}")
    if st_c["bands"]:
        print("[C++] Bands:", " | ".join(f"{k}: {v*100:.1f}%" for k, v in st_c["bands"].items()))

    if st_c["rms_db"] < args.min_rms_db:
        print(f"FAIL: C++ render appears silent (RMS {st_c['rms_db']:.2f} < {args.min_rms_db} dBFS)")
        return 1
    if st_c["peak_db"] > 0.01:
        print(f"FAIL: C++ render clips above 0 dBFS ({st_c['peak_db']:.2f} dBFS)")
        return 1

    if args.web_wav and args.web_wav.exists():
        sr_w, s_w = read_wav_mono(args.web_wav)
        st_w = compute_stats(sr_w, s_w)
        print(f"[WEB] RMS: {st_w['rms_db']:.2f} dBFS | Peak: {st_w['peak_db']:.2f} dBFS | DC: {st_w['dc_offset']:.5f}")
        if st_w["bands"]:
            print("[WEB] Bands:", " | ".join(f"{k}: {v*100:.1f}%" for k, v in st_w["bands"].items()))
        diff = abs(st_c["rms_db"] - st_w["rms_db"])
        print(f"[DIFF] |RMS_cpp - RMS_web| = {diff:.2f} dB (limit {args.max_rms_diff_db:.2f} dB)")
        if diff > args.max_rms_diff_db:
            print("WARN/FAIL: Loudness drift exceeded threshold.")
            return 1
    else:
        print("OK: C++ render sanity check passed (no web reference WAV provided).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
