# Godot XR Camera Extension

This repository hosts a Godot 4 GDExtension that exposes the Quest Camera2 seethrough pipeline through `XRCamera`. Instantiate it from GDScript to start/stop headset RGB cameras, consume frames, and inspect per-frame metadata.

## Layout

- `src/` – C++ sources for the GDExtension (`register_types`, `XRCamera`, adapters, pose/queue utilities).
- `addons/quest_pico_camera/` – distributable Godot addon (GDExtension manifest, editor plugin stub, README).
- `thirdparty/godot-cpp` – `godot-cpp` submodule used for headers, bindings, and SCons tooling.
- `samples/xr_camera_viewer/` – Godot XR sample that mirrors Quest's native camera demo using the `XRCamera` plugin.
- `SConstruct` – build script that reuses `thirdparty/godot-cpp/SConstruct` (same flow as `godot_openxr_vendors`).

## Building

This repository now vendors `godot-cpp` as `thirdparty/godot-cpp` (mirroring the layout used in `godot_openxr_vendors`). Make sure the submodule is present or clone it if you are not using Git:

```bash
git submodule update --init --recursive
```

Build `godot-cpp` for the desired platform/architecture:

```bash
cd thirdparty/godot-cpp
scons platform=android arch=arm64 target=template_release
# (repeat for template_debug or other platforms as needed)
cd -
```

Then build the XR camera extension itself:

```bash
# From the repository root
scons platform=android arch=arm64 target=template_release
```

Outputs are organized under `addons/quest_pico_camera/bin/<platform>/<debug|release>/<arch>/`.

## Runtime Notes

- **Quest**: Uses Android Camera2 (YUV_420_888) with NV12/NV21 decoding, delivering CPU NV12 buffers. Requires the app to hold `android.permission.CAMERA`.
- `XRCamera` provides a queue-driven API: call `start()`, poll or listen to the `frame_ready` signal, and inspect `CameraFrame` for NV12 planes and per-frame pose/intrinsics.

See `addons/quest_pico_camera/README.md` for Godot integration details.
