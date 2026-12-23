#include "car.h"
#include "life.h"
#include <gdextension_interface.h>
#include <godot_cpp/godot.hpp>
using namespace godot;
static void start(ModuleInitializationLevel l) { if (l != MODULE_INITIALIZATION_LEVEL_SCENE) return; GDREGISTER_CLASS(ghasaq::City); GDREGISTER_CLASS(ghasaq::MeshBin); GDREGISTER_CLASS(ghasaq::Motes); GDREGISTER_CLASS(ghasaq::RaceCar); GDREGISTER_CLASS(ghasaq::Traffic); GDREGISTER_CLASS(ghasaq::Crowd); GDREGISTER_CLASS(ghasaq::Scatter); }
static void stop(ModuleInitializationLevel) {}
extern "C" GDExtensionBool GDE_EXPORT ghasaq_init(GDExtensionInterfaceGetProcAddress p, GDExtensionClassLibraryPtr lib, GDExtensionInitialization *r) { godot::GDExtensionBinding::InitObject o(p, lib, r); o.register_initializer(start); o.register_terminator(stop); o.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE); return o.init(); }
