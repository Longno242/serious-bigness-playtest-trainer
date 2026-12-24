#include "features/teleport.hpp"

#include "game/runtime.hpp"

namespace il2cpp_base::features::teleport {
namespace {

bool saved_valid = false;
unity::Vector3 saved_position{};
game::Quaternion saved_rotation{};
unity::Vector3 reset_position{};
game::Quaternion reset_rotation{};
bool reset_valid = false;
unity::Vector3 live_position{};

} // namespace

void update() {
    if (!reset_valid && game::local_controller()) {
        reset_position = game::player_position();
        reset_rotation = game::player_rotation();
        reset_valid = true;
    }
    if (!game::local_controller()) {
        reset_valid = false;
        live_position = {};
        return;
    }
    live_position = game::player_position();
}

void save() {
    if (!game::local_controller()) {
        return;
    }
    saved_position = game::player_position();
    saved_rotation = game::player_rotation();
    saved_valid = true;
}

void load() {
    if (saved_valid) {
        game::teleport_player(saved_position, saved_rotation);
    }
}

void reset() {
    if (reset_valid) {
        game::teleport_player(reset_position, reset_rotation);
    }
}

void nudge(float x, float y, float z) {
    if (!game::local_controller()) {
        return;
    }
    const unity::Vector3 next = game::player_position() + unity::Vector3{ x, y, z };
    game::teleport_player(next, game::player_rotation());
}

bool has_saved() {
    return saved_valid;
}

unity::Vector3 saved() {
    return saved_position;
}

unity::Vector3 current() {
    return live_position;
}

} // namespace il2cpp_base::features::teleport
