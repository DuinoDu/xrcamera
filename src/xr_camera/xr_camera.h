#ifndef XR_CAMERA_XR_CAMERA_H
#define XR_CAMERA_XR_CAMERA_H

#include <memory>
#include <optional>

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/array.hpp>

#include "camera_adapter.h"
#include "camera_frame.h"
#include "frame_queue.h"

namespace xr_camera {

class XRCamera : public godot::RefCounted {
	GDCLASS(XRCamera, godot::RefCounted);

public:
	XRCamera();
	~XRCamera() override;

	bool start(const godot::Dictionary &p_desc);
	void stop();
	bool is_running() const;
	void poll();
	godot::Dictionary get_adapter_info() const;
	godot::Array get_available_cameras() const;
	godot::Ref<CameraFrame> get_latest_frame();
	godot::Dictionary get_active_descriptor() const;

protected:
	static void _bind_methods();

private:
	void ensure_adapter();
	void update_latest_frame(const FramePayload &p_payload);
	void emit_error(const godot::String &p_code, const godot::String &p_message);

	std::unique_ptr<CameraAdapter> adapter_;
	FrameQueue frame_queue_;
	godot::Ref<CameraFrame> latest_frame_;
	bool running_ = false;
	CameraDescriptor active_desc_;
	std::vector<CameraDescriptor> cached_cameras_;
};

}  // namespace xr_camera

#endif  // XR_CAMERA_XR_CAMERA_H
