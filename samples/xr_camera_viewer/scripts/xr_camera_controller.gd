extends Node3D

const CAMERA_PANEL_HEIGHT = 0.8
const MAX_BRIGHTNESS_SAMPLES = 200000
const LABEL_FLOAT_FORMAT = "%.3f"

@onready var camera_surface: MeshInstance3D = $XROrigin3D/UIRoot/CameraSurface
@onready var adapter_label: Label3D = $XROrigin3D/UIRoot/CameraStats/AdapterLabel
@onready var camera_label: Label3D = $XROrigin3D/UIRoot/CameraStats/CameraLabel
@onready var pose_label: Label3D = $XROrigin3D/UIRoot/CameraStats/PoseLabel
@onready var rotation_label: Label3D = $XROrigin3D/UIRoot/CameraStats/RotationLabel
@onready var brightness_label: Label3D = $XROrigin3D/UIRoot/CameraStats/BrightnessLabel
@onready var intrinsics_label: Label3D = $XROrigin3D/UIRoot/CameraStats/IntrinsicsLabel
@onready var instructions_label: Label3D = $XROrigin3D/UIRoot/CameraStats/Instructions
@onready var status_label: Label3D = $XROrigin3D/UIRoot/CameraStats/StatusLabel

var xr_camera
var frame_texture: ImageTexture
var camera_descriptors: Array = []
var camera_index = 0
var prefer_gpu = false
var last_aspect = 0.0
var last_frame_timestamp_ns = 0
var fps_timer = 0.0
var frame_counter = 0
var xr_ready = false

func _ready() -> void:
	_configure_input_actions()
	if DisplayServer.get_name().to_lower() == "headless":
		return
	_bootstrap_openxr()
	_create_camera()
	_refresh_adapter_info()
	_refresh_camera_list()
	_update_camera_summary()
	instructions_label.text = "A/Space: Start-Stop | B/Tab: Cycle | X/Q: GPU"

func _configure_input_actions() -> void:
	_ensure_action_with_key("camera_toggle", KEY_SPACE)
	_ensure_action_with_key("camera_toggle", KEY_ENTER)
	_ensure_action_with_joy_button("camera_toggle", JOY_BUTTON_A)

	_ensure_action_with_key("camera_cycle", KEY_TAB)
	_ensure_action_with_joy_button("camera_cycle", JOY_BUTTON_B)

	_ensure_action_with_key("camera_toggle_gpu", KEY_Q)
	_ensure_action_with_joy_button("camera_toggle_gpu", JOY_BUTTON_X)

func _ensure_action_with_key(action: StringName, key: int) -> void:
	if not InputMap.has_action(action):
		InputMap.add_action(action)
	var event = InputEventKey.new()
	event.physical_keycode = key
	InputMap.action_add_event(action, event)

func _ensure_action_with_joy_button(action: StringName, button: int) -> void:
	if not InputMap.has_action(action):
		InputMap.add_action(action)
	var event = InputEventJoypadButton.new()
	event.button_index = button
	InputMap.action_add_event(action, event)

func _bootstrap_openxr() -> void:
	var openxr = XRServer.find_interface("OpenXR")
	if openxr == null:
		push_error("OpenXR interface not found. Install/enable the Godot OpenXR plugin before exporting.")
		return
	if not openxr.is_initialized():
		if not openxr.initialize():
			push_error("Failed to initialize OpenXR interface.")
			return
	XRServer.primary_interface = openxr
	get_viewport().use_xr = true
	xr_ready = true

func _create_camera() -> void:
	if not ClassDB.class_exists("XRCamera"):
		push_error("XRCamera extension not found. Build the native plugin and include it in the project.")
		xr_camera = null
		return
	xr_camera = ClassDB.instantiate("XRCamera")
	xr_camera.connect("frame_ready", Callable(self, "_on_frame_ready"))
	xr_camera.connect("camera_error", Callable(self, "_on_camera_error"))

func _refresh_adapter_info() -> void:
	if xr_camera == null:
		return
	var info = xr_camera.get_adapter_info()
	var adapter_name = info.get("name", "none")
	var runtime_name = info.get("runtime", "unknown")
	adapter_label.text = "Adapter: %s (%s)" % [adapter_name, runtime_name]

func _refresh_camera_list() -> void:
	if xr_camera == null:
		return
	camera_descriptors.clear()
	var cameras = xr_camera.get_available_cameras()
	for desc in cameras:
		camera_descriptors.append(desc)
	if camera_descriptors.is_empty():
		camera_label.text = "Camera: waiting for runtime"
	else:
		camera_index = clamp(camera_index, 0, camera_descriptors.size() - 1)
		_update_camera_summary()

func _update_camera_summary() -> void:
	if camera_descriptors.is_empty():
		camera_label.text = "Camera: auto"
	else:
		var desc: Dictionary = camera_descriptors[camera_index]
		camera_label.text = "Camera: %s" % _describe_descriptor(desc)
	status_label.text = "Status: idle (GPU=%s)" % ("on" if prefer_gpu else "off")

func _describe_descriptor(desc: Dictionary) -> String:
	var eye = _eye_to_string(int(desc.get("eye", 0)))
	var width = int(desc.get("width", 0))
	var height = int(desc.get("height", 0))
	var fps = int(desc.get("target_fps", 0))
	return "%s %dx%d@%d" % [eye, width, height, fps]

func _eye_to_string(value: int) -> String:
	match value:
		1:
			return "Left"
		2:
			return "Right"
		3:
			return "Mono"
		_:
			return "Auto"

func _process(delta: float) -> void:
	if xr_camera != null:
		xr_camera.poll()
	if Input.is_action_just_pressed("camera_toggle"):
		if xr_camera != null and xr_camera.is_running():
			_stop_camera()
		else:
			_start_camera()
	if Input.is_action_just_pressed("camera_cycle"):
		_cycle_camera()
	if Input.is_action_just_pressed("camera_toggle_gpu"):
		prefer_gpu = not prefer_gpu
		status_label.text = "Status: %s (GPU=%s)" % [
			"running" if xr_camera.is_running() else "idle",
			"on" if prefer_gpu else "off",
		]
		if xr_camera.is_running():
			_restart_camera()
	fps_timer += delta

func _start_camera() -> void:
	if xr_camera == null:
		return
	var desc = _build_descriptor()
	if not xr_ready:
		push_warning("XR interface not ready yet; camera start might fail.")
	var started = xr_camera.start(desc)
	if started:
		status_label.text = "Status: running (%s)" % _describe_descriptor(desc)
	else:
		status_label.text = "Status: failed to start"

func _restart_camera() -> void:
	_stop_camera()
	_start_camera()

func _stop_camera() -> void:
	if xr_camera == null:
		return
	xr_camera.stop()
	status_label.text = "Status: stopped"

func _cycle_camera() -> void:
	if camera_descriptors.is_empty():
		return
	camera_index = (camera_index + 1) % camera_descriptors.size()
	_update_camera_summary()
	if xr_camera.is_running():
		_restart_camera()

func _build_descriptor() -> Dictionary:
	var descriptor: Dictionary = {}
	if not camera_descriptors.is_empty():
		descriptor = camera_descriptors[camera_index].duplicate(true)
	descriptor["prefer_gpu"] = prefer_gpu
	descriptor["buffer_count"] = descriptor.get("buffer_count", 3)
	descriptor["target_fps"] = descriptor.get("target_fps", 30)
	descriptor["enable_depth_mesh"] = false
	return descriptor

func _on_frame_ready(frame) -> void:
	last_frame_timestamp_ns = int(frame.get_timestamp_ns())
	frame_counter += 1
	_update_camera_surface(frame)
	_update_pose_labels(frame)
	_update_intrinsics(frame)
	_update_brightness(frame)
	_refresh_camera_list()
	if fps_timer >= 1.0:
		status_label.text = "Status: running (%d fps)" % frame_counter
		frame_counter = 0
		fps_timer = 0.0

func _on_camera_error(code: String, message: String) -> void:
	status_label.text = "Status: error (%s)" % code
	push_error("[XRCamera] %s: %s" % [code, message])

func _update_camera_surface(frame) -> void:
	var width = frame.get_width()
	var height = frame.get_height()
	if width <= 0 or height <= 0:
		return
	var image = _frame_to_image(frame)
	if image == null:
		return
	if frame_texture == null:
		frame_texture = ImageTexture.create_from_image(image)
	else:
		frame_texture.update(image)
	var material = camera_surface.material_override
	if material is StandardMaterial3D:
		material.albedo_texture = frame_texture
		material.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	_update_surface_aspect(width, height)

func _update_surface_aspect(width: int, height: int) -> void:
	var aspect = float(width) / float(height)
	if abs(aspect - last_aspect) < 0.01:
		return
	last_aspect = aspect
	var quad = QuadMesh.new()
	quad.size = Vector2(CAMERA_PANEL_HEIGHT * aspect, CAMERA_PANEL_HEIGHT)
	camera_surface.mesh = quad

func _frame_to_image(frame) -> Image:
	var width = frame.get_width()
	var height = frame.get_height()
	var rgba = frame.get_rgba()
	if rgba.size() > 0:
		return Image.create_from_data(width, height, false, Image.FORMAT_RGBA8, rgba)
	var y_plane = frame.get_y_plane()
	if y_plane.size() > 0:
		return Image.create_from_data(width, height, false, Image.FORMAT_L8, y_plane)
	return null

func _update_pose_labels(frame) -> void:
	var pose = frame.get_pose()
	var origin = pose.origin
	pose_label.text = "Pose: (%s, %s, %s) m" % [
		LABEL_FLOAT_FORMAT % origin.x,
		LABEL_FLOAT_FORMAT % origin.y,
		LABEL_FLOAT_FORMAT % origin.z
	]
	var quat = pose.basis.get_rotation_quaternion()
	rotation_label.text = "Rotation: (%s, %s, %s, %s)" % [
		LABEL_FLOAT_FORMAT % quat.x,
		LABEL_FLOAT_FORMAT % quat.y,
		LABEL_FLOAT_FORMAT % quat.z,
		LABEL_FLOAT_FORMAT % quat.w
	]

func _update_intrinsics(frame) -> void:
	var intr = frame.get_intrinsics()
	if intr.is_empty():
		intrinsics_label.text = "Intrinsics: n/a"
		return
	var fx = float(intr.get("fx", 0.0))
	var fy = float(intr.get("fy", 0.0))
	var fov = float(intr.get("fov", 0.0))
	intrinsics_label.text = "Intrinsics: fx=%.1f fy=%.1f fov=%.1f" % [fx, fy, fov]

func _update_brightness(frame) -> void:
	var avg = _compute_average_luma(frame)
	if avg < 0:
		brightness_label.text = "Brightness: n/a"
		return
	brightness_label.text = "Brightness: %.1f / 255" % avg

func _compute_average_luma(frame) -> float:
	var y_plane = frame.get_y_plane()
	if y_plane.size() > 0:
		return _sample_bytes_average(y_plane, 1)
	var rgba = frame.get_rgba()
	if rgba.size() > 0:
		return _sample_bytes_average(rgba, 4)
	return -1.0

func _sample_bytes_average(data: PackedByteArray, stride: int) -> float:
	if data.is_empty():
		return -1.0
	var length = data.size() / stride
	if length == 0:
		return -1.0
	var step_pixels = max(1, length / MAX_BRIGHTNESS_SAMPLES)
	var step_bytes = max(stride, step_pixels * stride)
	var limit = data.size() - stride
	var total = 0.0
	var samples = 0
	var index = 0
	while index <= limit:
		if stride == 1:
			total += float(data[index])
		else:
			var r = float(data[index])
			var g = float(data[index + 1])
			var b = float(data[index + 2])
			total += 0.2126 * r + 0.7152 * g + 0.0722 * b
		samples += 1
		index += step_bytes
	if samples == 0:
		return -1.0
	return total / samples
