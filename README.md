# graybox

Render a JSON shot list on the CPU. Get a still, a contact sheet, numbered
RGB PNGs or a silent H.264 MP4. No GPU, editor, network service or third-party
C++ libraries are needed.

## Build

Use an isolated Linux cloud VM or an authorized Mac, **not the shared box**.
On a Debian/Ubuntu VM install `git`, `make`, `g++` and `ffmpeg`. On macOS use
the Xcode Command Line Tools (`g++` invokes Apple Clang) and FFmpeg with
libx264. The renderer, JSON, PNG and SHA-256 implementations use C++17;
shell-free FFmpeg launching and the write-access probe use POSIX OS APIs.
Tests also use `ffprobe` and `shasum` or `sha256sum`.

```sh
git clone -b task-14 https://github.com/benforcapita/cpp-graybox-renderer.git
cd cpp-graybox-renderer
make
./graybox --version
./graybox doctor
```

During draft review `task-14` contains the complete CLI; `task-15` adds the
review package. `doctor` returns 6 without a usable FFmpeg/libx264 installation.
Validation, stills, sheets and PNG-only renders work without FFmpeg.

## Review the placeholder

Run these commands from the repository root, in order. The rooftop is a
technical fixture, not a production scene.

```sh
scene=scenes/placeholder.json
./graybox validate "$scene" --strict
./graybox info "$scene"
./graybox still "$scene" --shot 1 --at middle --out renders/wide.png
./graybox sheet "$scene" --out renders/sheet.png
./graybox render "$scene" --mp4 --no-png --out renders/preview
ffprobe -v error -show_streams renders/preview/placeholder-rooftop-guide.mp4
```

Expected: 132 frames, 1920x1080, 24 fps, 5.5 seconds, one video stream
and no audio. See `renders/preview/manifest.json` for the source hash, build
commit and video checksum. Omit `--out` to get a fresh numbered directory
each time. Omit `--no-png` to keep the 132 PNGs as well (about 784 MiB).

Run `make test` for unit tests, invalid inputs, 36 byte-exact reference
frames, deterministic serial and threaded renders, partial renders, failure
handling and FFprobe checks. Allow about 300 MiB temporary space. The
goldens were generated on arm64 macOS with Apple Clang 21; investigate
floating-point differences before updating any hashes on other platforms.

[Scene format](docs/SCENE_FORMAT.md) | [Commands and exit codes](docs/CLI.md)
