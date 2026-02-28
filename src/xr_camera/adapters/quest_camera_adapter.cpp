#include "quest_camera_adapter.h"

#include <algorithm>
#include <array>
#include <cstring>

#include <godot_cpp/variant/basis.hpp>
#include <godot_cpp/variant/quaternion.hpp>
#include <godot_cpp/variant/transform3d.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace xr_camera {

namespace {

constexpr int64_t kDefaultFrameDurationNs = 33333333;  // 30 fps

bool get_metadata_entry(const ACameraMetadata *p_metadata, acamera_metadata_tag_t p_tag,
		ACameraMetadata_const_entry *r_entry) {
	if (!p_metadata) {
		return false;
	}
	const camera_status_t status = ACameraMetadata_getConstEntry(p_metadata, p_tag, r_entry);
	return status == ACAMERA_OK && r_entry->count > 0;
}

CameraEye infer_eye_from_pose(const ACameraMetadata_const_entry &p_translation_entry) {
	if (p_translation_entry.count < 3) {
		return CameraEye::MONO;
	}
	const float x = p_translation_entry.data.f[0];
	if (x < 0.f) {
		return CameraEye::LEFT;
	}
	if (x > 0.f) {
		return CameraEye::RIGHT;
	}
	return CameraEye::MONO;
}

}  // namespace

QuestCameraAdapter::QuestCameraAdapter() {
	ensure_camera_manager();
	refresh_camera_configs();
}

QuestCameraAdapter::~QuestCameraAdapter() {
	stop();
	destroy_resources();
	if (camera_manager_) {
		ACameraManager_delete(camera_manager_);
		camera_manager_ = nullptr;
	}
}

bool QuestCameraAdapter::ensure_camera_manager() {
	if (camera_manager_) {
		return true;
	}
	camera_manager_ = ACameraManager_create();
	return camera_manager_ != nullptr;
}

void QuestCameraAdapter::refresh_camera_configs() {
	camera_configs_.clear();
	if (!ensure_camera_manager()) {
		return;
	}

	ACameraIdList *id_list = nullptr;
	if (ACameraManager_getCameraIdList(camera_manager_, &id_list) != ACAMERA_OK || id_list == nullptr) {
		return;
	}

	for (int i = 0; i < id_list->numCameras; ++i) {
		const char *camera_id = id_list->cameraIds[i];
		ACameraMetadata *metadata = nullptr;
		if (ACameraManager_getCameraCharacteristics(camera_manager_, camera_id, &metadata) != ACAMERA_OK || !metadata) {
			continue;
		}

		CameraConfig config;
		config.camera_id = camera_id;
		config.desc.prefer_gpu = false;
		config.desc.buffer_count = 3;
		config.desc.target_fps = 30;

		ACameraMetadata_const_entry pixel_array_entry;
		if (get_metadata_entry(metadata, ACAMERA_SENSOR_INFO_PIXEL_ARRAY_SIZE, &pixel_array_entry) && pixel_array_entry.count >= 2) {
			config.desc.width = pixel_array_entry.data.i32[0];
			config.desc.height = pixel_array_entry.data.i32[1];
			config.intrinsics.width = config.desc.width;
			config.intrinsics.height = config.desc.height;
		}

		ACameraMetadata_const_entry translation_entry;
		if (get_metadata_entry(metadata, ACAMERA_LENS_POSE_TRANSLATION, &translation_entry)) {
			config.desc.eye = infer_eye_from_pose(translation_entry);
		} else {
			config.desc.eye = CameraEye::MONO;
		}

		config.extrinsics = extract_pose(metadata);
		fill_intrinsics(metadata, config);

		camera_configs_.push_back(config);

		ACameraMetadata_free(metadata);
	}

	ACameraManager_deleteCameraIdList(id_list);
}

std::vector<CameraDescriptor> QuestCameraAdapter::enumerate_cameras() {
	refresh_camera_configs();
	std::vector<CameraDescriptor> result;
	result.reserve(camera_configs_.size());
	for (const CameraConfig &config : camera_configs_) {
		result.push_back(config.desc);
	}
	return result;
}

bool QuestCameraAdapter::start(const CameraDescriptor &p_desc, FrameQueue *p_queue) {
	stop();
	frame_queue_ = p_queue;
	if (!frame_queue_) {
		return false;
	}
	if (camera_configs_.empty()) {
		refresh_camera_configs();
	}

	const CameraConfig *selected = nullptr;
	for (const CameraConfig &config : camera_configs_) {
		if (p_desc.eye != CameraEye::AUTO && config.desc.eye != p_desc.eye) {
			continue;
		}
		if (p_desc.width > 0 && config.desc.width != p_desc.width) {
			continue;
		}
		if (p_desc.height > 0 && config.desc.height != p_desc.height) {
			continue;
		}
		selected = &config;
		break;
	}

	if (!selected && !camera_configs_.empty()) {
		selected = &camera_configs_.front();
	}
	if (!selected) {
		return false;
	}

	active_config_ = *selected;
	const bool opened = open_camera(active_config_);
	if (!opened) {
		stop();
		return false;
	}

	running_.store(true);
	return true;
}

void QuestCameraAdapter::stop() {
	running_.store(false);
	close_camera();
}

bool QuestCameraAdapter::is_running() const {
	return running_.load();
}

AdapterInfo QuestCameraAdapter::get_info() const {
	return AdapterInfo{
		.kind = AdapterKind::kQuestCamera2,
		.name = "QuestCamera2",
		.runtime = "Meta Quest Camera2",
	};
}

void QuestCameraAdapter::destroy_resources() {
	close_camera();
}

void QuestCameraAdapter::close_camera() {
	std::lock_guard<std::mutex> lock(image_mutex_);

	if (capture_session_) {
		ACameraCaptureSession_stopRepeating(capture_session_);
		ACameraCaptureSession_close(capture_session_);
		capture_session_ = nullptr;
	}

	if (capture_request_) {
		ACaptureRequest_free(capture_request_);
		capture_request_ = nullptr;
	}

	if (output_target_) {
		ACameraOutputTarget_free(output_target_);
		output_target_ = nullptr;
	}

	if (session_output_) {
		ACaptureSessionOutput_free(session_output_);
		session_output_ = nullptr;
	}

	if (output_container_) {
		ACaptureSessionOutputContainer_free(output_container_);
		output_container_ = nullptr;
	}

	if (camera_device_) {
		ACameraDevice_close(camera_device_);
		camera_device_ = nullptr;
	}

	if (reader_window_) {
		ANativeWindow_release(reader_window_);
		reader_window_ = nullptr;
	}

	if (image_reader_) {
		AImageReader_delete(image_reader_);
		image_reader_ = nullptr;
	}
}

bool QuestCameraAdapter::open_camera(const CameraConfig &p_config) {
	if (!ensure_camera_manager()) {
		return false;
	}

	const int buffer_count = std::max(2, p_config.desc.buffer_count);
	if (AImageReader_new(p_config.desc.width, p_config.desc.height, AIMAGE_FORMAT_YUV_420_888, buffer_count, &image_reader_) != AMEDIA_OK) {
		return false;
	}

	AImageReader_ImageListener listener{};
	listener.context = this;
	listener.onImageAvailable = &QuestCameraAdapter::on_image_available;
	AImageReader_setImageListener(image_reader_, &listener);

	if (AImageReader_getWindow(image_reader_, &reader_window_) != AMEDIA_OK) {
		return false;
	}

	ACameraDevice_StateCallbacks device_callbacks{};
	device_callbacks.context = this;
	device_callbacks.onDisconnected = [](void *ctx, ACameraDevice *) {
		auto *self = static_cast<QuestCameraAdapter *>(ctx);
		self->stop();
	};
	device_callbacks.onError = [](void *ctx, ACameraDevice *, int) {
		auto *self = static_cast<QuestCameraAdapter *>(ctx);
		self->stop();
	};

	if (ACameraManager_openCamera(camera_manager_, p_config.camera_id.c_str(), &device_callbacks, &camera_device_) != ACAMERA_OK) {
		return false;
	}

	if (ACameraDevice_createCaptureRequest(camera_device_, TEMPLATE_RECORD, &capture_request_) != ACAMERA_OK) {
		return false;
	}

	const int64_t frame_duration = kDefaultFrameDurationNs;
	ACaptureRequest_setEntry_i64(capture_request_, ACAMERA_SENSOR_FRAME_DURATION, 1, &frame_duration);

	if (ACameraOutputTarget_create(reader_window_, &output_target_) != ACAMERA_OK) {
		return false;
	}
	ACaptureRequest_addTarget(capture_request_, output_target_);

	if (ACaptureSessionOutput_create(reader_window_, &session_output_) != ACAMERA_OK) {
		return false;
	}
	if (ACaptureSessionOutputContainer_create(&output_container_) != ACAMERA_OK) {
		return false;
	}
	ACaptureSessionOutputContainer_add(output_container_, session_output_);

	ACameraCaptureSession_stateCallbacks session_callbacks{};
	session_callbacks.context = this;
	session_callbacks.onReady = [](void *, ACameraCaptureSession *) {};
	session_callbacks.onActive = [](void *, ACameraCaptureSession *) {};
	session_callbacks.onClosed = [](void *, ACameraCaptureSession *) {};

	if (ACameraDevice_createCaptureSession(camera_device_, output_container_, &session_callbacks, &capture_session_) != ACAMERA_OK) {
		return false;
	}

	if (ACameraCaptureSession_setRepeatingRequest(capture_session_, nullptr, 1, &capture_request_, nullptr) != ACAMERA_OK) {
		return false;
	}

	return true;
}

void QuestCameraAdapter::fill_intrinsics(const ACameraMetadata *p_metadata, CameraConfig &r_config) {
	ACameraMetadata_const_entry calibration_entry;
	if (get_metadata_entry(p_metadata, ACAMERA_LENS_INTRINSIC_CALIBRATION, &calibration_entry) && calibration_entry.count >= 4) {
		r_config.intrinsics.fx = calibration_entry.data.f[0];
		r_config.intrinsics.fy = calibration_entry.data.f[1];
		r_config.intrinsics.cx = calibration_entry.data.f[2];
		r_config.intrinsics.cy = calibration_entry.data.f[3];
	}

	ACameraMetadata_const_entry distortion_entry;
	if (get_metadata_entry(p_metadata, ACAMERA_LENS_DISTORTION, &distortion_entry)) {
		const int count = std::min(static_cast<int>(r_config.intrinsics.radial.size()), static_cast<int>(distortion_entry.count));
		for (int i = 0; i < count; ++i) {
			r_config.intrinsics.radial[i] = distortion_entry.data.f[i];
		}
	}
}

godot::Transform3D QuestCameraAdapter::extract_pose(const ACameraMetadata *p_metadata) {
	godot::Transform3D transform;
	ACameraMetadata_const_entry rotation_entry;
	ACameraMetadata_const_entry translation_entry;
	if (get_metadata_entry(p_metadata, ACAMERA_LENS_POSE_ROTATION, &rotation_entry) && rotation_entry.count >= 4) {
		const godot::Quaternion q(rotation_entry.data.f[0], rotation_entry.data.f[1], rotation_entry.data.f[2], rotation_entry.data.f[3]);
		transform.basis = godot::Basis(q);
	} else {
		transform.basis = godot::Basis();
	}
	if (get_metadata_entry(p_metadata, ACAMERA_LENS_POSE_TRANSLATION, &translation_entry) && translation_entry.count >= 3) {
		transform.origin = godot::Vector3(translation_entry.data.f[0], translation_entry.data.f[1], translation_entry.data.f[2]);
	} else {
		transform.origin = godot::Vector3();
	}
	return transform;
}

void QuestCameraAdapter::on_image_available(void *p_context, AImageReader *p_reader) {
	auto *self = static_cast<QuestCameraAdapter *>(p_context);
	if (self) {
		self->handle_image(p_reader);
	}
}

void QuestCameraAdapter::handle_image(AImageReader *p_reader) {
	if (!running_.load() || !frame_queue_) {
		return;
	}

	std::lock_guard<std::mutex> lock(image_mutex_);
	if (!image_reader_ || image_reader_ != p_reader) {
		return;
	}

	AImage *image = nullptr;
	if (AImageReader_acquireLatestImage(p_reader, &image) != AMEDIA_OK || !image) {
		return;
	}

	int32_t width = 0;
	int32_t height = 0;
	AImage_getWidth(image, &width);
	AImage_getHeight(image, &height);

	FramePayload payload;
	payload.width = width;
	payload.height = height;
	int64_t timestamp = 0;
	AImage_getTimestamp(image, &timestamp);
	payload.timestamp_ns = static_cast<uint64_t>(timestamp);
	payload.pose = active_config_.extrinsics;
	payload.intrinsics = active_config_.intrinsics;
	payload.is_gpu_frame = false;

	uint8_t *plane_data = nullptr;
	int plane_len = 0;
	int row_stride = 0;

	const size_t y_size = static_cast<size_t>(width * height);
	payload.cpu.y_plane.resize(y_size);
	if (AImage_getPlaneData(image, 0, &plane_data, &plane_len) == AMEDIA_OK &&
			AImage_getPlaneRowStride(image, 0, &row_stride) == AMEDIA_OK) {
		for (int y = 0; y < height; ++y) {
			const uint8_t *src_row = plane_data + y * row_stride;
			uint8_t *dst_row = payload.cpu.y_plane.data() + y * width;
			std::memcpy(dst_row, src_row, width);
		}
	}

	uint8_t *plane_u = nullptr;
	uint8_t *plane_v = nullptr;
	int u_len = 0;
	int v_len = 0;
	int u_row_stride = 0;
	int v_row_stride = 0;
	int u_pixel_stride = 0;
	int v_pixel_stride = 0;

	AImage_getPlaneData(image, 1, &plane_u, &u_len);
	AImage_getPlaneRowStride(image, 1, &u_row_stride);
	AImage_getPlanePixelStride(image, 1, &u_pixel_stride);
	AImage_getPlaneData(image, 2, &plane_v, &v_len);
	AImage_getPlaneRowStride(image, 2, &v_row_stride);
	AImage_getPlanePixelStride(image, 2, &v_pixel_stride);

	const int chroma_width = width / 2;
	const int chroma_height = height / 2;
	if (plane_u && plane_v) {
		payload.cpu.uv_plane.resize(static_cast<size_t>(width * chroma_height));
		for (int y = 0; y < chroma_height; ++y) {
			uint8_t *dst_row = payload.cpu.uv_plane.data() + y * width;
			const uint8_t *src_u = plane_u + y * u_row_stride;
			const uint8_t *src_v = plane_v + y * v_row_stride;
			for (int x = 0; x < chroma_width; ++x) {
				const uint8_t u = src_u[x * std::max(1, u_pixel_stride)];
				const uint8_t v = src_v[x * std::max(1, v_pixel_stride)];
				dst_row[2 * x] = u;
				dst_row[2 * x + 1] = v;
			}
		}
	} else {
		payload.cpu.uv_plane.clear();
	}

	frame_queue_->push(std::move(payload));

	AImage_delete(image);
}

}  // namespace xr_camera
