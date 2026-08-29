# Rerun navigation viewer

This directory owns the optional native viewer used by the validation
laboratory. It is deliberately outside `native`: shipping or embedding
BeyondTheStars never requires Rerun, Apache Arrow, Foxglove or a graphics
runtime.

The source-integrated Rerun C++ SDK always writes `telemetry.rrd`. Live mode
also starts a native viewer and streams the same recording to it. The viewer
binary is intentionally not committed; install the pinned, checksum-verified
release once for the platform that runs the laboratory.
The installers also disable the viewer's anonymous usage analytics so the
laboratory is private by default.

## WSL or Linux

```sh
./tools/rerun/install_viewer.sh
./build/lab/test/lab/beyond-the-stars.lab \
  --scenario test/lab/scenarios/procedural_hills.json \
  --output test/artifacts/live \
  --live
```

## Windows

```powershell
./tools/rerun/install_viewer.ps1
./build/lab/test/lab/Release/beyond-the-stars.lab.exe `
  --scenario test/lab/scenarios/procedural_hills.json `
  --output test/artifacts/live `
  --live
```

The viewer provides a native 3D camera, a simulation timeline, entity
inspection and scalar plots. A completed `.rrd` remains replayable with
`tools/rerun/bin/rerun path/to/telemetry.rrd`.

When both installers have been run, a WSL laboratory automatically launches
the Windows viewer. This keeps the C++ simulation in Linux while rendering on
the native Windows GPU. Pure Linux keeps using the Linux binary.
