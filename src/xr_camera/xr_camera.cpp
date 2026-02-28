#include "xr_camera.h"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/memory.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace xr_camera {

using godot::Array;
using godot::Dictionary;
using godot::String;
using godot::Variant;

XRCamera::XRCamera() {
	ensure_adapter();
}

XRCamera::~XRCamera() {
	stop();
}

void XRCamera::ensure_adapter() {
	if (adapter_) {
		return;
	}
	adapter_ = create_adapter_for_runtime();
	if (!adapter_) {
		godot::UtilityFunctions::printerr("Failed to create camera adapter for runtime.");
		return;
	}
	cached_cameras_ = adapter_->enumerate_cameras();
}

bool XRCamera::start(const Dictionary &p_desc) {
	ensure_adapter();
	if (!adapter_) {
		emit_error("adapter_missing", "No camera adapter available for this runtime.");
		return false;
	}

	active_desc_ = CameraDescriptor::from_dictionary(p_desc);
	if (active_desc_.eye == CameraEye::AUTO && !cached_cameras_.empty()) {
		active_desc_ = cached_cameras_.front();
	}

	if (!adapter_->start(active_desc_, &frame_queue_)) {
		emit_error("start_failed", "Failed to start headset camera stream.");
		return false;
	}
	running_ = true;
	return true;
}

void XRCamera::stop() {
	if (adapter_ && running_) {
		adapter_->stop();
	}
	running_ = false;
}

bool XRCamera::is_running() const {
	return running_;
}

void XRCamera::poll() {
	bool updated = false;
	FramePayload payload;
	while (frame_queue_.consume(payload)) {
		update_latest_frame(payload);
		updated = true;
	}
	if (updated && latest_frame_.is_valid()) {
		emit_signal("frame_ready", latest_frame_);
	}
}

Dictionary XRCamera::get_adapter_info() const {
	Dictionary info;
	if (!adapter_) {
		info["name"] = "none";
		info["kind"] = static_cast<int>(AdapterKind::kUnknown);
		info["runtime"] = "unknown";
		return info;
	}
	const AdapterInfo adapter_info = adapter_->get_info();
	info["name"] = adapter_info.name.c_str();
	info["runtime"] = adapter_info.runtime.c_str();
	info["kind"] = static_cast<int>(adapter_info.kind);
	return info;
}

Array XRCamera::get_available_cameras() const {
	Array arr;
	for (const CameraDescriptor &desc : cached_cameras_) {
		arr.append(desc.to_dictionary());
	}
	return arr;
}

Dictionary XRCamera::get_active_descriptor() const {
	return active_desc_.to_dictionary();
}

godot::Ref<CameraFrame> XRCamera::get_latest_frame() {
	poll();
	return latest_frame_;
}

void XRCamera::update_latest_frame(const FramePayload &p_payload) {
	if (latest_frame_.is_null()) {
		latest_frame_ = godot::Ref<CameraFrame>(memnew(CameraFrame));
	}
	latest_frame_->populate_from_payload(p_payload);
}

void XRCamera::emit_error(const String &p_code, const String &p_message) {
	emit_signal("camera_error", p_code, p_message);
}

void XRCamera::_bind_methods() {
	godot::ClassDB::bind_method(godot::D_METHOD("start", "desc"), &XRCamera::start);
	godot::ClassDB::bind_method(godot::D_METHOD("stop"), &XRCamera::stop);
	godot::ClassDB::bind_method(godot::D_METHOD("is_running"), &XRCamera::is_running);
	godot::ClassDB::bind_method(godot::D_METHOD("poll"), &XRCamera::poll);
	godot::ClassDB::bind_method(godot::D_METHOD("get_available_cameras"), &XRCamera::get_available_cameras);
	godot::ClassDB::bind_method(godot::D_METHOD("get_active_descriptor"), &XRCamera::get_active_descriptor);
	godot::ClassDB::bind_method(godot::D_METHOD("get_latest_frame"), &XRCamera::get_latest_frame);
	godot::ClassDB::bind_method(godot::D_METHOD("get_adapter_info"), &XRCamera::get_adapter_info);

	ADD_SIGNAL(godot::MethodInfo("frame_ready", godot::PropertyInfo(godot::Variant::OBJECT, "frame", godot::PROPERTY_HINT_RESOURCE_TYPE, "CameraFrame")));
	ADD_SIGNAL(godot::MethodInfo("camera_error",
			godot::PropertyInfo(godot::Variant::STRING, "code"),
			godot::PropertyInfo(godot::Variant::STRING, "message")));
}

}  // namespace xr_camera
