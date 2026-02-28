#include "register_types.h"

#include <godot_cpp/godot.hpp>

#include "xr_camera/camera_frame.h"
#include "xr_camera/xr_camera.h"

using namespace godot;

void initialize_xr_camera_module(ModuleInitializationLevel p_level) {
	switch (p_level) {
		case MODULE_INITIALIZATION_LEVEL_CORE:
			break;
		case MODULE_INITIALIZATION_LEVEL_SCENE:
			ClassDB::register_class<xr_camera::CameraFrame>();
			ClassDB::register_class<xr_camera::XRCamera>();
			break;
		default:
			break;
	}
}

void uninitialize_xr_camera_module(ModuleInitializationLevel p_level) {
	switch (p_level) {
		case MODULE_INITIALIZATION_LEVEL_CORE:
			// OpenXR owns and cleans up registered wrappers as part of its shutdown sequence.
			break;
		default:
			break;
	}
}

extern "C" {
GDExtensionBool GDE_EXPORT xr_camera_library_init(GDExtensionInterfaceGetProcAddress p_get_proc_address,
		const GDExtensionClassLibraryPtr p_library, GDExtensionInitialization *r_initialization) {
	godot::GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);

	init_obj.register_initializer(initialize_xr_camera_module);
	init_obj.register_terminator(uninitialize_xr_camera_module);
	init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);

	return init_obj.init();
}
}
