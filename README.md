# GStream practice

Multimedia C++ project using GStreamer.

Converts `.webm` files (VP9 video + Opus audio) to `.avi` (JPEG video + PCM audio) with real-time preview.

## Build

```bash
mkdir build && cd build
cmake ..
make
```

Requires GStreamer 1.0 development libraries (`libgstreamer1.0-dev`, `gstreamer1.0-plugins-base`, `gstreamer1.0-plugins-good`).

## Usage

```bash
./gstreamtest <input.webm> <output.avi>
```

Example:

```bash
./gstreamtest temp/some_video.webm temp/output.avi
```
