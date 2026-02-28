#ifndef XR_CAMERA_FRAME_QUEUE_H
#define XR_CAMERA_FRAME_QUEUE_H

#include <condition_variable>
#include <mutex>
#include <optional>

#include "camera_types.h"

namespace xr_camera {

class FrameQueue {
public:
	FrameQueue() = default;
	~FrameQueue() = default;

	void push(FramePayload &&p_payload);
	bool consume(FramePayload &r_payload);
	bool wait_for_frame(FramePayload &r_payload, uint64_t p_timeout_ms);
	bool has_pending() const;

private:
	mutable std::mutex mutex_;
	mutable std::condition_variable cv_;
	std::optional<FramePayload> pending_;
};

}  // namespace xr_camera

#endif  // XR_CAMERA_FRAME_QUEUE_H
