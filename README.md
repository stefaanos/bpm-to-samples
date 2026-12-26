# bpm-to-samples
Sample-accurate BPM to Samples calculator for music producers (44.1kHz, 48kHz, 96kHz) — built to prevent loop drift and off-by-one export bugs in MPC &amp; DAWs. and to quickly calculate the perfect sample lenght in profesional samplers

# BPM → Samples Calculator

A lightweight, offline-ready studio utility for music producers and audio engineers to calculate exact sample lengths from BPM, note values, and bar multipliers across **44.1 kHz**, **48 kHz**, and **96 kHz**.

🔗 **Live Tool:** [https://github.io](https://stefaanos.github.io/bpm-to-samples/)

## Why this tool exists
Digital audio operates in discrete integer samples. At **44.1 kHz**, tempos like **120 BPM** (88,200 samples per bar), **140 BPM** (75,600), and **90 BPM** (117,600) divide into exact whole numbers—resulting in zero loop drift on hardware samplers and MPCs. 

Other tempos produce fractional sample counts that get rounded during export, causing gradual phase/loop drift over long repetitions. Additionally, off-by-one boundary behavior in certain DAWs and samplers can truncate loops by 1 sample unless you know the exact target length.

## Features
- **Multi-Sample Rate:** Instant switching between `44.1 kHz`, `48 kHz`, and `96 kHz`.
- **Flexible Note Values & Multipliers:** Calculate whole bars, half, quarter, eighth, or sixteenth notes with custom multipliers (`×1` up to `×512`).
- **Zero-Drift Indicator:** Instantly shows whether a tempo yields an exact integer sample count or requires rounding.
- **One-Tap Copy:** Copy the raw sample count straight to your clipboard for fast entry in MPC Sample Edit or DAWs.
- **Zero Dependencies:** Single-file HTML/CSS/JS that works on iOS, Android, macOS, and Windows.
