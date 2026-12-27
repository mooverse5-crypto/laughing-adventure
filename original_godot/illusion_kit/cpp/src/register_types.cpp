#include "register_types.h"
#include "mansion_illusion_controller.h"
#include <godot_cpp/godot.hpp>

using namespace godot;

void initialize_pink_manor_illusion(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) return;
    ClassDB::register_class<MansionIllusionController>();
}

void uninitialize_pink_manor_illusion(ModuleInitializationLevel p_level) {
    (void)p_level;
}

extern "C" {
GDExtensionBool GDE_EXPORT pink_manor_illusion_library_init(
    GDExtensionInterfaceGetProcAddress p_get_proc_address,
    const GDExtensionClassLibraryPtr p_library,
    GDExtensionInitialization *r_initialization) {
    GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);
    init_obj.register_initializer(initialize_pink_manor_illusion);
    init_obj.register_terminator(uninitialize_pink_manor_illusion);
    init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
    return init_obj.init();
}
}
