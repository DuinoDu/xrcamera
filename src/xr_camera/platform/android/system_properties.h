#ifndef XR_CAMERA_SYSTEM_PROPERTIES_H
#define XR_CAMERA_SYSTEM_PROPERTIES_H

#ifdef __ANDROID__

#include <string>

namespace xr_camera {

class AndroidSystemProperties {
public:
	static std::string get_property(const char *p_key);
	static bool is_quest_runtime();
	static std::string manufacturer();
};

}  // namespace xr_camera

#endif  // __ANDROID__

#endif  // XR_CAMERA_SYSTEM_PROPERTIES_H
