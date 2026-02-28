#ifndef XR_CAMERA_CAMERA_FRAME_H
#define XR_CAMERA_CAMERA_FRAME_H

#include "camera_types.h"

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/templates/vector.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>

namespace xr_camera {

class CameraFrame : public godot::RefCounted {
	GDCLASS(CameraFrame, godot::RefCounted);

public:
	CameraFrame() = default;
	~CameraFrame() override = default;

	void populate_from_payload(const FramePayload &p_payload);

	godot::PackedByteArray get_y_plane() const;
	godot::PackedByteArray get_uv_plane() const;
	godot::PackedByteArray get_rgba() const;
	godot::RID get_texture_rid() const;
	godot::Transform3D get_pose() const;
	godot::Dictionary get_intrinsics() const;
	double get_timestamp_ns() const;
	int32_t get_width() const;
	int32_t get_height() const;
	bool has_cpu_frame() const;
	bool is_gpu_frame() const;
	bool has_depth_mesh() const;
	godot::PackedFloat32Array get_depth_vertices() const;
	godot::PackedInt32Array get_depth_indices() const;

protected:
	static void _bind_methods();

private:
	godot::PackedByteArray y_plane_;
	godot::PackedByteArray uv_plane_;
	godot::PackedByteArray rgba_plane_;
	godot::PackedFloat32Array depth_vertices_;
	godot::PackedInt32Array depth_indices_;
	godot::RID texture_rid_;
	godot::Transform3D pose_;
	CameraIntrinsics intrinsics_;
	double timestamp_ns_ = 0.0;
	int32_t width_ = 0;
	int32_t height_ = 0;
	bool has_cpu_frame_ = false;
	bool is_gpu_frame_ = false;
	bool has_depth_mesh_ = false;
};

}  // namespace xr_camera

#endif  // XR_CAMERA_CAMERA_FRAME_H
