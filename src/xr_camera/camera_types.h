#ifndef XR_CAMERA_CAMERA_TYPES_H
#define XR_CAMERA_CAMERA_TYPES_H

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/templates/vector.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/variant/transform3d.hpp>

namespace xr_camera {

enum class CameraEye : uint8_t {
	AUTO = 0,
	LEFT = 1,
	RIGHT = 2,
	MONO = 3,
};

enum class FrameFormat : uint8_t {
	YUV_NV12 = 0,
	YUV_NV21 = 1,
	RGBA8888 = 2,
	EXTERNAL_OES = 3,
};

struct CameraIntrinsics {
	float fx = 0.f;
	float fy = 0.f;
	float cx = 0.f;
	float cy = 0.f;
	std::array<float, 8> radial = {};
	std::array<float, 4> tangential = {};
	std::array<float, 12> fish_eye_62 = {};
	float fov = 0.f;
	int32_t width = 0;
	int32_t height = 0;
	bool has_valid_distortion() const;
	godot::Dictionary to_dictionary() const;
};

struct CameraDescriptor {
	CameraEye eye = CameraEye::AUTO;
	int32_t width = 0;
	int32_t height = 0;
	int32_t target_fps = 30;
	int32_t buffer_count = 3;
	bool prefer_gpu = true;
	bool enable_depth_mesh = false;

	static CameraDescriptor from_dictionary(const godot::Dictionary &p_dict);
	godot::Dictionary to_dictionary() const;
};

struct CpuFrameBuffer {
	std::vector<uint8_t> y_plane;
	std::vector<uint8_t> uv_plane;
	std::vector<uint8_t> rgba_plane;
	FrameFormat format = FrameFormat::YUV_NV12;
};

struct GpuFrameBuffer {
	uint32_t texture_name = 0;
	bool is_external_oes = true;
	uint64_t buffer_id = 0;  // AHardwareBuffer pointer or GL name depending on platform.
};

struct DepthMeshData {
	std::vector<float> vertices;  // xyz triplets
	std::vector<uint32_t> indices;
};

struct FramePayload {
	bool is_gpu_frame = false;
	CpuFrameBuffer cpu;
	GpuFrameBuffer gpu;
	godot::RID texture_rid;
	CameraIntrinsics intrinsics;
	godot::Transform3D pose;
	uint64_t timestamp_ns = 0;
	int32_t width = 0;
	int32_t height = 0;
	bool has_pose = false;
	bool has_intrinsics = false;
	bool has_depth_mesh = false;
	DepthMeshData depth_mesh;
};

class CameraFrame;

}  // namespace xr_camera

#endif  // XR_CAMERA_CAMERA_TYPES_H
