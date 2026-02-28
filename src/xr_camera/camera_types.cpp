#include "camera_types.h"

#include <godot_cpp/variant/utility_functions.hpp>

using godot::Dictionary;
using godot::Variant;

namespace xr_camera {

bool CameraIntrinsics::has_valid_distortion() const {
	for (float coeff : radial) {
		if (coeff != 0.f) {
			return true;
		}
	}
	for (float coeff : tangential) {
		if (coeff != 0.f) {
			return true;
		}
	}
	for (float coeff : fish_eye_62) {
		if (coeff != 0.f) {
			return true;
		}
	}
	return false;
}

Dictionary CameraIntrinsics::to_dictionary() const {
	Dictionary dict;
	dict["fx"] = fx;
	dict["fy"] = fy;
	dict["cx"] = cx;
	dict["cy"] = cy;
	dict["width"] = width;
	dict["height"] = height;
	dict["fov"] = fov;

	godot::PackedFloat32Array radial_arr;
	radial_arr.resize(radial.size());
	for (int i = 0; i < radial_arr.size(); i++) {
		radial_arr.set(i, radial[i]);
	}
	dict["radial"] = radial_arr;

	godot::PackedFloat32Array tangential_arr;
	tangential_arr.resize(tangential.size());
	for (int i = 0; i < tangential_arr.size(); i++) {
		tangential_arr.set(i, tangential[i]);
	}
	dict["tangential"] = tangential_arr;

	godot::PackedFloat32Array fish_eye_arr;
	fish_eye_arr.resize(fish_eye_62.size());
	for (int i = 0; i < fish_eye_arr.size(); i++) {
		fish_eye_arr.set(i, fish_eye_62[i]);
	}
	dict["fish_eye_62"] = fish_eye_arr;

	return dict;
}

static CameraEye parse_eye(const godot::Variant &p_value) {
	if (p_value.get_type() == godot::Variant::INT) {
		const int val = p_value;
		if (val == static_cast<int>(CameraEye::LEFT)) {
			return CameraEye::LEFT;
		}
		if (val == static_cast<int>(CameraEye::RIGHT)) {
			return CameraEye::RIGHT;
		}
		if (val == static_cast<int>(CameraEye::MONO)) {
			return CameraEye::MONO;
		}
	}
	if (p_value.get_type() == godot::Variant::STRING) {
		const godot::String str = p_value;
		if (str == "left") {
			return CameraEye::LEFT;
		}
		if (str == "right") {
			return CameraEye::RIGHT;
		}
		if (str == "mono") {
			return CameraEye::MONO;
		}
	}
	return CameraEye::AUTO;
}

CameraDescriptor CameraDescriptor::from_dictionary(const Dictionary &p_dict) {
	CameraDescriptor desc;
	if (p_dict.has("eye")) {
		desc.eye = parse_eye(p_dict["eye"]);
	}
	if (p_dict.has("width")) {
		desc.width = int(p_dict["width"]);
	}
	if (p_dict.has("height")) {
		desc.height = int(p_dict["height"]);
	}
	if (p_dict.has("target_fps")) {
		desc.target_fps = int(p_dict["target_fps"]);
	}
	if (p_dict.has("buffer_count")) {
		desc.buffer_count = int(p_dict["buffer_count"]);
	}
	if (p_dict.has("prefer_gpu")) {
		desc.prefer_gpu = bool(p_dict["prefer_gpu"]);
	}
	if (p_dict.has("enable_depth_mesh")) {
		desc.enable_depth_mesh = bool(p_dict["enable_depth_mesh"]);
	}
	return desc;
}

Dictionary CameraDescriptor::to_dictionary() const {
	Dictionary dict;
	dict["width"] = width;
	dict["height"] = height;
	dict["target_fps"] = target_fps;
	dict["buffer_count"] = buffer_count;
	dict["prefer_gpu"] = prefer_gpu;
	dict["enable_depth_mesh"] = enable_depth_mesh;
	dict["eye"] = static_cast<int>(eye);
	return dict;
}

}  // namespace xr_camera
