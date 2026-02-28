# Quest XR Camera GDExtension

This addon bridges the Quest Camera2 seethrough stack with Godot by exposing a high-level `XRCamera` class that:

- Starts/stops headset RGB camera streams.
- Delivers CPU NV12 frames through `CameraFrame`.
- Reports camera intrinsics/extrinsics and timestamps gathered from Android Camera2 metadata.

## Building

1. Initialize/update the bundled `godot-cpp` submodule:

```bash
git submodule update --init --recursive
```

2. Build `godot-cpp` for your target (example: Android arm64 template release):

```bash
cd thirdparty/godot-cpp
scons platform=android arch=arm64 target=template_release
scons platform=android arch=arm64 target=template_debug
cd -
```

3. Build the XR camera library itself:

```bash
scons platform=android arch=arm64 target=template_release
scons platform=android arch=arm64 target=template_debug
```

Artifacts are placed under `addons/quest_pico_camera/bin/<platform>/<debug|release>/<arch>/`.

## Using in Godot

1. Copy the `addons/quest_pico_camera` folder into your project.
2. Ensure `res://addons/quest_pico_camera/quest_pico_camera.gdextension` is listed in your project (Godot auto-detects `.gdextension` files inside `addons`).
3. From GDScript:

```gdscript
var xr_camera := XRCamera.new()
xr_camera.start({
    "eye": XRCamera.Eye.LEFT,
    "prefer_gpu": false,
    "enable_depth_mesh": true
})
xr_camera.connect("frame_ready", Callable(self, "_on_frame"))

func _process(_delta):
    xr_camera.poll()

func _on_frame(frame: CameraFrame):
    var image := Image.create_from_data(frame.get_width(), frame.get_height(),
        false, Image.FORMAT_R8, frame.get_y_plane())
```

Quest builds rely on Android Camera2 and return CPU NV12 buffers. Ensure your project holds the `android.permission.CAMERA` permission so capture can start successfully.
