# graybox CLI

From the checkout use `./graybox`. Shots are 1-based, frames 0-based.
Frame ranges are inclusive. Flags take separate values; no repeated flags.

```text
graybox --version
graybox doctor
graybox validate SCENE [--json] [--strict]
graybox info SCENE [--json] [--strict]
graybox still SCENE (--shot N [--at start|middle|end] | --frame F) [IMAGE] [--scale S] [--out FILE.png]
graybox sheet SCENE [IMAGE] [--out FILE.png]
graybox render SCENE [--shot N | --start F --frames K] [IMAGE] [--scale S]
                     [--threads N] [--png | --no-png] [--mp4 | --no-mp4] [--out DIR]
graybox encode FRAMES_DIR --fps N --out FILE.mp4 [--force]

IMAGE = [--pass guide|wire|depth|ids] [--overlay] [--strict] [--force]
```

## Inspect

- `--version` prints the Git commit embedded at build time.
- `doctor` checks the build compiler, current directory write access, FFmpeg
  on PATH and the exact `libx264` encoder. Write access is informational.
- `validate` reports errors with field paths, or line and column for JSON
  syntax. `--json` returns a list of `{path,message,warning}`; `[]` is clean.
  `--strict` makes unknown fields errors for every scene command.
- `info` reports shot index, name, start, end, frames, seconds and notes.
  `--json` returns `shots`, `total_frames` and `seconds` for a valid scene.

## Select images

- `still --shot` defaults to `start`. `middle` selects the start plus the
  integer part of half the shot length. `--frame` selects a global frame.
- `sheet` renders a row per shot, with labeled start, middle and end images
  in that order. Tiles fit 480x320; sheet height is capped at 16384 pixels.
- `render` defaults to the whole film. `--start` and `--frames` must be
  given together. K is positive and the selection must fit the timeline.
  `--threads` is 1-16 (default 1) for PNG batches; raw video streams in order.
- `--scale` is 1 (default), 0.5 or 0.25; scaled dimensions round down.
  For 4:2:0 video choose even output dimensions.
- `guide` shades triangles with the scene sun and fog. `wire` highlights
  triangle edges on dark faces. `depth` maps positive camera distance z
  to `255/(1+z/10)` with black sky. `ids` uses one flat color per group.
- `--overlay` adds the shot name, global frame number and HH:MM:SS:FF.
  Defaults off. Bitmap labels use uppercase ASCII; unsupported glyphs show `?`.

## Outputs

Without `--out`, still, sheet and render each reserve a new
`renders/<scene>/vNNN/` directory. Explicit outputs cannot already exist
unless `--force` is given. Force replaces matching files, not unrelated
files or stale frames from older ranges. Prefer a new directory per render.

| Output | Default name |
| --- | --- |
| RGB8 still | `still_sh02_middle.png` or `still_f000072.png` |
| Contact sheet | `sheet_<pass>.png` |
| PNGs | `frames/<pass>/frame_000000.png` (global numbering) |
| Silent video | `<scene>-<pass>[-shNN].mp4` |
| Render record | `manifest.json` |

PNG output is on and MP4 off by default. `--mp4` adds H.264 (libx264,
CRF 18, yuv420p, constant fps, faststart). `--mp4 --no-png` streams raw
RGB to FFmpeg without creating PNGs. Disabling both is invalid.
`encode` reads an existing contiguous sequence of `frame_NNNNNN.png`
starting at its lowest number, at `--fps` 1-120.

```sh
./graybox render scenes/placeholder.json --start 45 --frames 6 --threads 3 --out renders/cut
./graybox encode renders/cut/frames/guide --fps 24 --out renders/cut.mp4
./graybox still scenes/placeholder.json --frame 96 --overlay --pass wire --scale 0.5
```

The manifest records scene name and SHA-256 of the original bytes, tool
commit, effective settings (RGB triplets), scale, overlay, pass, inclusive
range, full shot table, selected frame count, relative outputs with SHA-256,
FFmpeg version or null, elapsed seconds and UTC creation time. It starts
`INCOMPLETE` and changes to `COMPLETE` after all outputs succeed. On encoding
failure, inspect stderr and reuse the retained PNGs with `encode`.

## Exit codes

| Code | Meaning |
| --- | --- |
| 0 | Success |
| 2 | Invalid command, flags or frame/shot selection |
| 3 | Invalid JSON, scene, evaluated geometry or camera |
| 4 | Unreadable input or missing/gapped frame sequence |
| 5 | Output exists, cannot be written or cannot be verified |
| 6 | Missing or failed FFmpeg/libx264 |
| 7 | Unexpected internal error |
