#include "camera_frame.h"

#include <cstring>

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

namespace xr_camera {

void CameraFrame::populate_from_payload(const FramePayload &p_payload) {
	width_ = p_payload.width;
	height_ = p_payload.height;
	timestamp_ns_ = static_cast<double>(p_payload.timestamp_ns);
	pose_ = p_payload.pose;
	intrinsics_ = p_payload.intrinsics;

	is_gpu_frame_ = p_payload.is_gpu_frame;
	if (is_gpu_frame_) {
		texture_rid_ = p_payload.texture_rid;
		has_cpu_frame_ = false;
		y_plane_.resize(0);
		uv_plane_.resize(0);
		rgba_plane_.resize(0);
	} else {
		const size_t y_size = p_payload.cpu.y_plane.size();
		const size_t uv_size = p_payload.cpu.uv_plane.size();
		const size_t rgba_size = p_payload.cpu.rgba_plane.size();

		if (p_payload.cpu.format == FrameFormat::RGBA8888) {
			y_plane_.resize(0);
			uv_plane_.resize(0);
			if (rgba_size > 0) {
				rgba_plane_.resize(rgba_size);
				std::memcpy(rgba_plane_.ptrw(), p_payload.cpu.rgba_plane.data(), rgba_size);
			} else {
				rgba_plane_.resize(0);
			}
			has_cpu_frame_ = rgba_size > 0;
		} else {
			if (y_size > 0) {
				y_plane_.resize(y_size);
				std::memcpy(y_plane_.ptrw(), p_payload.cpu.y_plane.data(), y_size);
			} else {
				y_plane_.resize(0);
			}
			if (uv_size > 0) {
				uv_plane_.resize(uv_size);
				std::memcpy(uv_plane_.ptrw(), p_payload.cpu.uv_plane.data(), uv_size);
			} else {
				uv_plane_.resize(0);
			}
			rgba_plane_.resize(0);
			has_cpu_frame_ = (y_size > 0);
		}
		texture_rid_ = RID();
	}

	has_depth_mesh_ = p_payload.has_depth_mesh;
	if (has_depth_mesh_) {
		const size_t vert_count = p_payload.depth_mesh.vertices.size();
		depth_vertices_.resize(vert_count);
		for (int i = 0; i < depth_vertices_.size(); i++) {
			depth_vertices_.set(i, p_payload.depth_mesh.vertices[i]);
		}
		const size_t index_count = p_payload.depth_mesh.indices.size();
		depth_indices_.resize(index_count);
		for (int i = 0; i < depth_indices_.size(); i++) {
			depth_indices_.set(i, static_cast<int32_t>(p_payload.depth_mesh.indices[i]));
		}
	} else {
		depth_vertices_.resize(0);
		depth_indices_.resize(0);
	}
}

PackedByteArray CameraFrame::get_y_plane() const {
	return y_plane_;
}

PackedByteArray CameraFrame::get_uv_plane() const {
	return uv_plane_;
}

PackedByteArray CameraFrame::get_rgba() const {
	return rgba_plane_;
}

RID CameraFrame::get_texture_rid() const {
	return texture_rid_;
}

Transform3D CameraFrame::get_pose() const {
	return pose_;
}

Dictionary CameraFrame::get_intrinsics() const {
	return intrinsics_.to_dictionary();
}

double CameraFrame::get_timestamp_ns() const {
	return timestamp_ns_;
}

int32_t CameraFrame::get_width() const {
	return width_;
}

int32_t CameraFrame::get_height() const {
	return height_;
}

bool CameraFrame::has_cpu_frame() const {
	return has_cpu_frame_;
}

bool CameraFrame::is_gpu_frame() const {
	return is_gpu_frame_;
}

bool CameraFrame::has_depth_mesh() const {
	return has_depth_mesh_;
}

PackedFloat32Array CameraFrame::get_depth_vertices() const {
	return depth_vertices_;
}

PackedInt32Array CameraFrame::get_depth_indices() const {
	return depth_indices_;
}

void CameraFrame::_bind_methods() {
	ClassDB::bind_method(D_METHOD("get_y_plane"), &CameraFrame::get_y_plane);
	ClassDB::bind_method(D_METHOD("get_uv_plane"), &CameraFrame::get_uv_plane);
	ClassDB::bind_method(D_METHOD("get_rgba"), &CameraFrame::get_rgba);
	ClassDB::bind_method(D_METHOD("get_texture_rid"), &CameraFrame::get_texture_rid);
	ClassDB::bind_method(D_METHOD("get_pose"), &CameraFrame::get_pose);
	ClassDB::bind_method(D_METHOD("get_intrinsics"), &CameraFrame::get_intrinsics);
	ClassDB::bind_method(D_METHOD("get_timestamp_ns"), &CameraFrame::get_timestamp_ns);
	ClassDB::bind_method(D_METHOD("get_width"), &CameraFrame::get_width);
	ClassDB::bind_method(D_METHOD("get_height"), &CameraFrame::get_height);
	ClassDB::bind_method(D_METHOD("has_cpu_frame"), &CameraFrame::has_cpu_frame);
	ClassDB::bind_method(D_METHOD("is_gpu_frame"), &CameraFrame::is_gpu_frame);
	ClassDB::bind_method(D_METHOD("has_depth_mesh"), &CameraFrame::has_depth_mesh);
	ClassDB::bind_method(D_METHOD("get_depth_vertices"), &CameraFrame::get_depth_vertices);
	ClassDB::bind_method(D_METHOD("get_depth_indices"), &CameraFrame::get_depth_indices);
}

}  // namespace xr_camera
