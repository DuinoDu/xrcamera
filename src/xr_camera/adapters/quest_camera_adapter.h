#ifndef XR_CAMERA_QUEST_CAMERA_ADAPTER_H
#define XR_CAMERA_QUEST_CAMERA_ADAPTER_H

#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include <android/native_window.h>
#include <camera/NdkCameraDevice.h>
#include <camera/NdkCameraManager.h>
#include <media/NdkImage.h>
#include <media/NdkImageReader.h>

#include <godot_cpp/variant/transform3d.hpp>

#include "../camera_adapter.h"

namespace xr_camera {

class QuestCameraAdapter : public CameraAdapter {
public:
	QuestCameraAdapter();
	~QuestCameraAdapter() override;

	bool start(const CameraDescriptor &p_desc, FrameQueue *p_queue) override;
	void stop() override;
	bool is_running() const override;
	std::vector<CameraDescriptor> enumerate_cameras() override;
	AdapterInfo get_info() const override;

private:
	struct CameraConfig {
		std::string camera_id;
		CameraDescriptor desc;
		CameraIntrinsics intrinsics;
		godot::Transform3D extrinsics;
	};

	static void on_image_available(void *p_context, AImageReader *p_reader);

	void destroy_resources();
	bool ensure_camera_manager();
	void refresh_camera_configs();
	void handle_image(AImageReader *p_reader);
	bool open_camera(const CameraConfig &p_config);
	void close_camera();
	void fill_intrinsics(const ACameraMetadata *p_metadata, CameraConfig &r_config);
	godot::Transform3D extract_pose(const ACameraMetadata *p_metadata);

	ACameraManager *camera_manager_ = nullptr;
	ACameraDevice *camera_device_ = nullptr;
	ACameraCaptureSession *capture_session_ = nullptr;
	ACaptureRequest *capture_request_ = nullptr;
	ACaptureSessionOutputContainer *output_container_ = nullptr;
	ACaptureSessionOutput *session_output_ = nullptr;
	AImageReader *image_reader_ = nullptr;
	ANativeWindow *reader_window_ = nullptr;
	ACameraOutputTarget *output_target_ = nullptr;

	std::vector<CameraConfig> camera_configs_;
	std::mutex image_mutex_;
	std::atomic<bool> running_{false};
	FrameQueue *frame_queue_ = nullptr;
	CameraConfig active_config_;
};

}  // namespace xr_camera

#endif  // XR_CAMERA_QUEST_CAMERA_ADAPTER_H
