# Flow Spout Viewer

Spout senders and virtual screens for Flow, on Windows.

- **Senders**: every Spout sender of this computer (Flow, TouchDesigner, Resolume, OBS...), with a live
  thumbnail, its size, format and frame rate. As a list or as a grid.
- **Viewer**: fit, fill or pixel for pixel; one channel at a time (R, G, B, alpha); alpha over a
  checkerboard; safe areas; freeze; snapshot to PNG (Pictures\Flow Spout Viewer); pixel picker;
  histogram; received frame rate, jitter and the frames lost (from the sender's own counter).
- **Virtual screens**: screens that exist only here. Flow lists them among its outputs
  (Output > connector > *Spout · virtual screen*) and sends the output there through Spout, on the
  graphics card, at the screen's size. Look at them in the window or put them full screen on a
  monitor (F11); the ones left full screen come back on their monitor at the next start.
- **Full screen** of any sender on any monitor: black around the picture, no cursor; Esc or a double
  click closes it.

Spout is built in (Spout 2 SDK, BSD licence, `third_party/spout2`): nothing else to install.

## How Flow finds the virtual screens

The viewer keeps them in a JSON file of the user, which Flow reads:

    %LOCALAPPDATA%\Flow Spout Viewer\virtual-screens.json

    { "version": 1,
      "screens": [ { "name": "LED Wall", "width": 3840, "height": 1080, "fps": 50 } ] }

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
