#ifndef XR_CAMERA_CAMERA_ADAPTER_H
#define XR_CAMERA_CAMERA_ADAPTER_H

#include <memory>
#include <string>
#include <vector>

#include "camera_types.h"
#include "frame_queue.h"

namespace xr_camera {

enum class AdapterKind {
	kUnknown = 0,
	kQuestCamera2 = 1,
};

struct AdapterInfo {
	AdapterKind kind = AdapterKind::kUnknown;
	std::string name;
	std::string runtime;
};

class CameraAdapter {
public:
	virtual ~CameraAdapter() = default;

	virtual bool start(const CameraDescriptor &p_desc, FrameQueue *p_queue) = 0;
	virtual void stop() = 0;
	virtual bool is_running() const = 0;
	virtual std::vector<CameraDescriptor> enumerate_cameras() = 0;
	virtual AdapterInfo get_info() const = 0;
};

std::unique_ptr<CameraAdapter> create_adapter_for_runtime();

}  // namespace xr_camera

#endif  // XR_CAMERA_CAMERA_ADAPTER_H
