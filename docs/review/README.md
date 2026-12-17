# PLACEHOLDER rooftop | Phase 1 review

[Watch or download the silent MP4](video/placeholder-rooftop-guide.mp4) ·
[Render manifest](video/manifest.json) · [Run locally](../../README.md)

## 1. Scene and timing

[Source scene](../../scenes/placeholder.json) · [Machine-readable shot table](shots.json)

| Shot | Global frames | Time | Start | Middle |
| --- | --- | --- | --- | --- |
| 1. Wide establishing | 0-47 | 0-2 s | [0](still_sh01_start.png) | [24](still_sh01_middle.png) |
| 2. Tracking | 48-95 | 2-4 s | [48](still_sh02_start.png) | [72](still_sh02_middle.png) |
| 3. Two-shot | 96-131 | 4-5.5 s | [96](still_sh03_start.png) | [114](still_sh03_middle.png) |

## 2. Framing

![Guide pass: start, middle and end of each shot](sheet_guide.png)

[Wire](sheet_wire.png) · [Depth](sheet_depth.png) · [Object groups](sheet_ids.png)

**Review shot 2:** the hero is outside the picture at the cut and enters
from the right. The supplied camera's first local key aims at x=-3, while
the hero's global animation has already moved past x=0. The reference
scene preserves the supplied values. To track from the start, retarget
the second camera's first key near the hero at global frame 48.

## 3. Delivery checks

The movie is the full 132-frame guide pass: 1920x1080, 24 fps, 5.5 s,
H.264 yuv420p, no audio or overlay. The manifest identifies the renderer
commit before this media-only package. FFprobe decoded all frames.

Measured on an Apple M1 Pro, 32 GiB, macOS 26.7.3, Apple Clang 21,
FFmpeg 9.0.1:

| Check | Wall time |
| --- | ---: |
| Full rebuild (`make -B -j6`) | 2.72 s |
| `render --mp4 --no-png` | 2.73 s |
| `render --mp4 --threads 6` including 132 PNGs | 5.90 s |

The raw RGB and PNG-sequence paths produced identical MP4 SHA-256 hashes.
All 133 local output hashes matched the full render manifest. The package
ships the smaller video-only render and its own manifest. The 36 full-size
[golden frames](../../tests/golden) cover all four passes at the listed
starts, middles and shot ends, including both sides of each cut.
