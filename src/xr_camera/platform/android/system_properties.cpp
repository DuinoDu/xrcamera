#ifdef __ANDROID__

#include "system_properties.h"

#include <sys/system_properties.h>

#include <algorithm>

namespace xr_camera {

std::string AndroidSystemProperties::get_property(const char *p_key) {
	char buffer[PROP_VALUE_MAX] = {0};
	__system_property_get(p_key, buffer);
	return std::string(buffer);
}

std::string AndroidSystemProperties::manufacturer() {
	return get_property("ro.product.manufacturer");
}

static bool contains_ci(const std::string &p_haystack, const std::string &p_needle) {
	if (p_needle.empty()) {
		return false;
	}
	auto lower = [](const std::string &s) {
		std::string copy = s;
		std::transform(copy.begin(), copy.end(), copy.begin(), ::tolower);
		return copy;
	};
	const std::string hay = lower(p_haystack);
	const std::string need = lower(p_needle);
	return hay.find(need) != std::string::npos;
}

bool AndroidSystemProperties::is_quest_runtime() {
	const std::string manufacturer = AndroidSystemProperties::manufacturer();
	if (contains_ci(manufacturer, "oculus") || contains_ci(manufacturer, "meta")) {
		return true;
	}
	const std::string product = get_property("ro.product.name");
	if (contains_ci(product, "hollywood") || contains_ci(product, "eureka")) {
		return true;
	}
	return false;
}

}  // namespace xr_camera

#endif  // __ANDROID__
