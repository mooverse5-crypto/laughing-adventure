#pragma once

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/character_body3d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>

namespace godot {

class MansionIllusionController : public Node3D {
    GDCLASS(MansionIllusionController, Node3D)

    NodePath player_path;
    double loop_start_z = 48.0;
    double loop_end_z = -48.0;
    bool require_multiplayer_authority = true;
    bool loop_enabled = true;
    int64_t loop_count = 0;
    CharacterBody3D *player = nullptr;

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _physics_process(double delta) override;

    void set_player_path(const NodePath &path);
    NodePath get_player_path() const;
    void set_loop_start_z(double value);
    double get_loop_start_z() const;
    void set_loop_end_z(double value);
    double get_loop_end_z() const;
    void set_require_multiplayer_authority(bool value);
    bool get_require_multiplayer_authority() const;
    void set_loop_enabled(bool value);
    bool get_loop_enabled() const;
    int64_t get_loop_count() const;
};

} // namespace godot
