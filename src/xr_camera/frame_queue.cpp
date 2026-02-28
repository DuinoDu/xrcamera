#include "frame_queue.h"

#include <chrono>

namespace xr_camera {

void FrameQueue::push(FramePayload &&p_payload) {
	{
		std::lock_guard<std::mutex> lock(mutex_);
		pending_ = std::move(p_payload);
	}
	cv_.notify_all();
}

bool FrameQueue::consume(FramePayload &r_payload) {
	std::lock_guard<std::mutex> lock(mutex_);
	if (!pending_.has_value()) {
		return false;
	}
	r_payload = std::move(pending_.value());
	pending_.reset();
	return true;
}

bool FrameQueue::wait_for_frame(FramePayload &r_payload, uint64_t p_timeout_ms) {
	std::unique_lock<std::mutex> lock(mutex_);
	if (!pending_.has_value()) {
		if (p_timeout_ms == 0) {
			return false;
		}
		cv_.wait_for(lock, std::chrono::milliseconds(p_timeout_ms), [&]() { return pending_.has_value(); });
		if (!pending_.has_value()) {
			return false;
		}
	}
	r_payload = std::move(pending_.value());
	pending_.reset();
	return true;
}

bool FrameQueue::has_pending() const {
	std::lock_guard<std::mutex> lock(mutex_);
	return pending_.has_value();
}

}  // namespace xr_camera
