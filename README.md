# Flow Spout Viewer

Spout senders and virtual screens for Flow, on Windows.

- **Senders**: every Spout sender of this computer (Flow, TouchDesigner, Resolume, OBS...), with a live
  thumbnail, its size, format and frame rate. As a list or as a grid.
- **Viewer**: fit, fill or pixel for pixel; one channel at a time (R, G, B, alpha); alpha over a
  checkerboard; safe areas; freeze; snapshot to PNG (Pictures\Flow Spout Viewer); pixel picker;
  histogram; received frame rate, jitter and the frames lost (from the sender's own counter).
- **Virtual screens**: screens that exist only here. Flow lists them among its outputs
  (Output > connector > *Spout · virtual screen*) and sends the output there through Spout, on the
  graphics card, at the screen's size. Each has a **frame rate lock**: *Auto* shows the picture at
  the rate Flow sends (a project at 50 fps: exactly 50), or a fixed rate (23.976 to 240).
- **Outputs**: any sender or virtual screen in a window of its own (as many as you like, anywhere:
  Ctrl+W or right click in the list) or full screen on a monitor (F11). F11 or a double click
  switches between the two; Esc leaves full screen; right click for fit, fill, 1:1, always on top.
  Virtual screens come back in their window or on their monitor at the next start.
- **On the graphics card**: the outputs draw with DirectX 11, from the sender's shared texture
  straight to the window, never through the CPU (also RGBA16F and 32F senders). Without DirectX 11
  they fall back to the CPU.

Spout is built in (Spout 2 SDK, BSD licence, `third_party/spout2`): nothing else to install.

## How Flow finds the virtual screens

The viewer keeps them in a JSON file of the user, which Flow reads:

    %LOCALAPPDATA%\Flow Spout Viewer\virtual-screens.json

    { "version": 1,
      "screens": [ { "name": "LED Wall", "width": 3840, "height": 1080, "fps": 50 } ] }

`fps` 0 (or missing) is *Auto*. `windowed`, `window`, `fullscreen` and `monitor` are the viewer's own.

A virtual screen is a Spout receiver waiting for a sender with its name: Flow (with the Spout output
patch) makes that sender. Any other Spout program can send to it too, with the same name.

## Build

Qt 6.4 or later (6.8 on Windows), CMake 3.21, a C++20 compiler.

    cmake -S . -B build
    cmake --build build --config Release
    ctest --test-dir build -C Release

Outside Windows the program runs with made-up senders (`--demo` on Windows), for trying it and for the
pictures of the documentation: `flow-spout-viewer --screenshot window.png`.

The Windows installer and portable zip come from `.github/workflows/windows-build.yml` (by hand, on a
`v*` tag or a push of the `build/windows` branch) or `tools\windows\package.ps1`.

© 2026 Luca Zanutto x FLOW. Proprietary software; see `licenses/THIRD_PARTY_NOTICES.txt` for the
components and their licences.
