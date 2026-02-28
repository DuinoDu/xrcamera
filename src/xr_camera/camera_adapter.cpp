#include "camera_adapter.h"

#include <memory>

#ifdef __ANDROID__
#include "platform/android/system_properties.h"
#endif

#include "adapters/quest_camera_adapter.h"

namespace xr_camera {

namespace {

class NullCameraAdapter : public CameraAdapter {
public:
	bool start(const CameraDescriptor &, FrameQueue *) override {
		return false;
	}

	void stop() override {}

	bool is_running() const override {
		return false;
	}

	std::vector<CameraDescriptor> enumerate_cameras() override {
		return {};
	}

	AdapterInfo get_info() const override {
		return AdapterInfo{
			.kind = AdapterKind::kUnknown,
			.name = "NullAdapter",
			.runtime = "Unsupported",
		};
	}
};

}  // namespace

std::unique_ptr<CameraAdapter> create_adapter_for_runtime() {
#ifdef __ANDROID__
	if (AndroidSystemProperties::is_quest_runtime()) {
		return std::make_unique<QuestCameraAdapter>();
	}
	return std::make_unique<NullCameraAdapter>();
#else
	return std::make_unique<NullCameraAdapter>();
#endif
}

}  // namespace xr_camera
