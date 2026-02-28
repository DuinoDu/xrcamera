# XR Camera Viewer Example

This Godot project mirrors the behavior of Meta's `quest_native_camera` sample but drives the headset cameras through the `XRCamera` GDExtension that lives in this repository. It demonstrates how to:

- Initialize the OpenXR interface so the sample can coexist with other XR features.
- Enumerate the cameras exposed by the runtime (Quest Camera2).
- Start/stop streams, switch between left/right eyes, and toggle GPU/CPU delivery at runtime.
- Consume `CameraFrame` data to compute an average brightness value, visualize the RGB/NV12 feed, and display pose + intrinsics metadata much like the native Quest sample.

## Layout

```
samples/xr_camera_viewer/
├── addons/quest_pico_camera -> ../../addons/quest_pico_camera
├── default_env.tres
├── icon.svg
├── project.godot
├── README.md
├── scenes/xr_camera_viewer.tscn
└── scripts/xr_camera_controller.gd
```

The `addons/quest_pico_camera` symlink keeps the project pointed at the plugin you build at the repo root, so rebuilding the GDExtension immediately shows up inside the sample project.

## Controls

The app renders a floating debug panel inside an `XROrigin3D`. Interactions are button-driven so it can run the same way on Quest (Touch) controllers and in the editor:

- `A` (or `Space`/`Enter` in the editor): start/stop the active camera.
- `B` (or `Tab`): cycle through the enumerated camera descriptors (Left/Right/Mono, resolutions, FPS).
- `X` (or `Q`): toggle the `prefer_gpu` flag and immediately restart the stream if it is running.

When a stream is active the panel shows

- Adapter/runtime info (Quest Camera2).
- Active descriptor summary.
- Average brightness (computed from the Y plane).
- Pose (position + quaternion) resolved for every frame.
- Intrinsics (fx/fy/fov) matching what the plugin receives from the runtime.
- Live texture preview that keeps the correct aspect ratio for each camera configuration.

## Building & Running

1. **Build the plugin binaries** following the instructions in the repository root (`thirdparty/godot-cpp`, then `scons platform=android ...`). The example project references the outputs under `addons/quest_pico_camera/bin/...`.
2. Open `samples/xr_camera_viewer` with Godot 4.2 or newer. Enable the official OpenXR plugin if the editor prompts you.
3. For **Quest** exports, set the Android minimum API level to 33, enable the OpenXR feature set, and ensure the `android.permission.CAMERA` permission is granted. You can reuse the `quest_native_camera` workflow: `adb shell pm grant org.godotengine.xrcameraviewer android.permission.CAMERA` after installing the APK.
4. Deploy the resulting APK to the headset and launch it from the headset shell. The floating panel appears ~1.5 m in front of the user; use the controller buttons listed above to drive the capture session.

### Desktop Testing

The scene can be previewed in the Godot editor to verify UI wiring, but the camera stream only works on-device:

- Quest path requires Android Camera2 hardware + permissions.

If you run the scene on a non-Android platform the labels will stay on `Adapter: None` and the camera start call will fail gracefully.

## Extending the Sample

This project is intentionally lightweight so you can copy it into your own XR app:

- The controller script (`scripts/xr_camera_controller.gd`) is self-contained; drop it onto any `Node3D` inside a project that already boots OpenXR, update the node paths, and wire the signals you care about.
- To match the `quest_native_camera` UI even more closely, add additional `Label3D`s for exposure, shoulder buttons for gain, or build an interactive 3D UI surface that responds to ray casting. The camera feed material already exposes the `ImageTexture`, so you can redirect it to any mesh (e.g., a quad in front of your controller or a skybox for passthrough-style visuals).
