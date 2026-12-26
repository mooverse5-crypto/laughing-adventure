#include "mansion_illusion_controller.h"

#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/vector3.hpp>

using namespace godot;

void MansionIllusionController::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_player_path", "path"), &MansionIllusionController::set_player_path);
    ClassDB::bind_method(D_METHOD("get_player_path"), &MansionIllusionController::get_player_path);
    ClassDB::bind_method(D_METHOD("set_loop_start_z", "value"), &MansionIllusionController::set_loop_start_z);
    ClassDB::bind_method(D_METHOD("get_loop_start_z"), &MansionIllusionController::get_loop_start_z);
    ClassDB::bind_method(D_METHOD("set_loop_end_z", "value"), &MansionIllusionController::set_loop_end_z);
    ClassDB::bind_method(D_METHOD("get_loop_end_z"), &MansionIllusionController::get_loop_end_z);
    ClassDB::bind_method(D_METHOD("set_require_multiplayer_authority", "value"), &MansionIllusionController::set_require_multiplayer_authority);
    ClassDB::bind_method(D_METHOD("get_require_multiplayer_authority"), &MansionIllusionController::get_require_multiplayer_authority);
    ClassDB::bind_method(D_METHOD("set_loop_enabled", "value"), &MansionIllusionController::set_loop_enabled);
    ClassDB::bind_method(D_METHOD("get_loop_enabled"), &MansionIllusionController::get_loop_enabled);
    ClassDB::bind_method(D_METHOD("get_loop_count"), &MansionIllusionController::get_loop_count);

    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "player_path"), "set_player_path", "get_player_path");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "loop_start_z"), "set_loop_start_z", "get_loop_start_z");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "loop_end_z"), "set_loop_end_z", "get_loop_end_z");
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "require_multiplayer_authority"), "set_require_multiplayer_authority", "get_require_multiplayer_authority");
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "loop_enabled"), "set_loop_enabled", "get_loop_enabled");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "loop_count", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_READ_ONLY), "", "get_loop_count");
}

void MansionIllusionController::_ready() {
    player = Object::cast_to<CharacterBody3D>(get_node_or_null(player_path));
}

void MansionIllusionController::_physics_process(double delta) {
    (void)delta;
    if (!loop_enabled) return;
    if (player == nullptr || !Object::is_instance_valid(player)) {
        player = Object::cast_to<CharacterBody3D>(get_node_or_null(player_path));
        if (player == nullptr) return;
    }
    if (require_multiplayer_authority && !player->is_multiplayer_authority()) return;

    Vector3 pos = player->get_global_position();
    if (pos.z <= loop_end_z) {
        pos.z = loop_start_z;
        player->set_global_position(pos);
        player->set_velocity(Vector3());
        loop_count += 1;
    }
}

void MansionIllusionController::set_player_path(const NodePath &path) { player_path = path; }
NodePath MansionIllusionController::get_player_path() const { return player_path; }
void MansionIllusionController::set_loop_start_z(double value) { loop_start_z = value; }
double MansionIllusionController::get_loop_start_z() const { return loop_start_z; }
void MansionIllusionController::set_loop_end_z(double value) { loop_end_z = value; }
double MansionIllusionController::get_loop_end_z() const { return loop_end_z; }
void MansionIllusionController::set_require_multiplayer_authority(bool value) { require_multiplayer_authority = value; }
bool MansionIllusionController::get_require_multiplayer_authority() const { return require_multiplayer_authority; }
void MansionIllusionController::set_loop_enabled(bool value) { loop_enabled = value; }
bool MansionIllusionController::get_loop_enabled() const { return loop_enabled; }
int64_t MansionIllusionController::get_loop_count() const { return loop_count; }
