#include "features/player_ctrl.hpp"

#include <Windows.h>

#include <algorithm>
#include <cmath>

#include "core/hooks.hpp"
#include "core/logger.hpp"
#include "features/restore.hpp"
#include "game/offsets.hpp"
#include "game/runtime.hpp"
#include "ui/overlay.hpp"
#include "unity/unity.hpp"

namespace il2cpp_base::features::player_ctrl {
namespace {

using fall_fn = void (*)(void* self, float fallen, void* when, const void* method);
using jump_fn = bool (*)(void* self, float latency, const void* method);

fall_fn original_fall = nullptr;
jump_fn original_jump = nullptr;

il2cpp::Method* cancel_ragdoll = nullptr;
il2cpp::Method* is_ragdolling = nullptr;
il2cpp::Method* set_ability = nullptr;
il2cpp::Method* is_interact_held = nullptr;
il2cpp::Method* impulse = nullptr;
il2cpp::Method* pause_physics_method = nullptr;
il2cpp::Method* resume_physics_method = nullptr;
il2cpp::Method* get_rigidbody = nullptr;
il2cpp::Method* get_collider = nullptr;
il2cpp::Method* set_motor_gravity = nullptr;

Restorable<float> motor_gravity;
Restorable<float> default_speed;
Restorable<float> level_speed;
Restorable<float> overworld_speed;
Restorable<float> jump_min;
Restorable<float> jump_max;
Restorable<float> recoil_value;
Restorable<float> fall_value;

bool noclip_armed = false;
bool fly_armed = false;
bool freeze_armed = false;
bool physics_paused = false;
int pause_handle = 0;
bool collider_was_enabled = true;
bool kinematic_was = false;
unity::Vector3 frozen_position{};
game::Quaternion frozen_rotation{};
float held_leash = 0.0f;
bool leash_armed = false;

void* movement_object(std::size_t which) {
    void* config = game::player_config();
    void* movement = game::read_ref(config, game::offsets::player_config::movement);
    return game::read_ref(movement, which);
}

void restore_motion_flags() {
    void* motor = game::local_motor();
    void* body = motor && get_rigidbody ? game::invoke(get_rigidbody, motor) : nullptr;
    void* collider = motor && get_collider ? game::invoke(get_collider, motor) : nullptr;
    if (noclip_armed || fly_armed) {
        if (collider) {
            unity::set_collider_enabled(collider, collider_was_enabled);
        }
        if (body) {
            unity::set_kinematic(body, kinematic_was);
            unity::set_detect_collisions(body, true);
            unity::set_use_gravity(body, true);
        }
    }
    noclip_armed = false;
    fly_armed = false;
}

void apply_free_move(bool flying) {
    void* motor = game::local_motor();
    void* transform = game::local_transform();
    void* camera = game::local_camera();
    if (!motor || !transform) {
        return;
    }
    void* body = get_rigidbody ? game::invoke(get_rigidbody, motor) : nullptr;
    void* collider = get_collider ? game::invoke(get_collider, motor) : nullptr;

    if (!noclip_armed && !fly_armed) {
        collider_was_enabled = collider ? unity::collider_enabled(collider) : true;
        kinematic_was = body ? unity::is_kinematic(body) : false;
    }
    noclip_armed = !flying;
    fly_armed = flying;

    if (collider) {
        unity::set_collider_enabled(collider, flying);
    }
    if (body) {
        unity::set_kinematic(body, true);
        unity::set_detect_collisions(body, flying);
        unity::set_use_gravity(body, false);
        unity::set_linear_velocity(body, {});
    }

    if (ui::overlay::menu_open()) {
        return;
    }

    unity::Vector3 move{};
    void* basis = camera ? unity::transform(camera) : transform;
    const unity::Vector3 fwd = unity::normalize(unity::forward(basis));
    const unity::Vector3 right = unity::normalize(unity::right(basis));
    const unity::Vector3 up{ 0.0f, 1.0f, 0.0f };
    if (GetAsyncKeyState('W') & 0x8000) move = move + fwd;
    if (GetAsyncKeyState('S') & 0x8000) move = move - fwd;
    if (GetAsyncKeyState('D') & 0x8000) move = move + right;
    if (GetAsyncKeyState('A') & 0x8000) move = move - right;
    if (GetAsyncKeyState(VK_SPACE) & 0x8000) move = move + up;
    if (GetAsyncKeyState(VK_CONTROL) & 0x8000) move = move - up;

    const float move_speed = flying ? fly_speed : noclip_speed;
    const float dt = std::max(0.0f, unity::unscaled_delta_time());
    if (unity::length(move) > 0.0f && dt > 0.0f) {
        const unity::Vector3 next = unity::position(transform) + unity::normalize(move) * (move_speed * dt);
        game::teleport_player(next, game::player_rotation());
    }
}

void hk_fall(void* self, float fallen, void* when, const void* method) {
    if ((god_mode || no_fall) && self == game::local_character()) {
        return;
    }
    if (original_fall) {
        original_fall(self, fallen, when, method);
    }
}

bool hk_jump(void* self, float latency, const void* method) {
    const bool started = original_jump ? original_jump(self, latency, method) : false;
    if (started && super_jump && self == game::local_character() && impulse) {
        void* motor = game::local_motor();
        if (motor) {
            unity::Vector3 force{ 0.0f, super_jump_force, 0.0f };
            int mode = 0; // Additive
            int type = 0; // Jump
            bool use_mass = false;
            void* args[] = { &force, &mode, &type, &use_mass };
            impulse->invoke(motor, args);
        }
    }
    return started;
}

void apply_physics_pause() {
    void* motor = game::local_motor();
    if (!motor) {
        physics_paused = false;
        return;
    }
    if ((pause_physics || freeze_player) && !physics_paused && pause_physics_method) {
        bool clear_all = false;
        pause_handle = 0;
        void* args[] = { &clear_all, &pause_handle };
        pause_physics_method->invoke(motor, args);
        physics_paused = true;
    } else if (!pause_physics && !freeze_player && physics_paused && resume_physics_method) {
        void* args[] = { &pause_handle };
        resume_physics_method->invoke(motor, args);
        physics_paused = false;
        pause_handle = 0;
    }
}

} // namespace

void install() {
    hooks::init();
    il2cpp::Class* character = game::klass("Assembly-CSharp.dll", "CharacterActor", "Kaiju");
    il2cpp::Class* player = game::klass("Assembly-CSharp.dll", "PlayerController", "Kaiju");
    il2cpp::Class* motor = game::klass("Gutsy.Core.dll", "CharacterMotor", "Gutsy.Core");

    cancel_ragdoll = game::method_at(character, game::offsets::character::cancel_ragdoll, 0);
    is_ragdolling = game::method_at(character, game::offsets::character::get_is_ragdolling, 0);
    set_ability = game::method_at(player, game::offsets::player::set_ability_locked, 2);
    is_interact_held = game::method_at(player, game::offsets::player::get_is_interact_held, 0);
    impulse = game::method_at(motor, game::offsets::motor::impulse, 4);
    pause_physics_method = game::method_at(motor, game::offsets::motor::pause_physics, 2);
    resume_physics_method = game::method_at(motor, game::offsets::motor::resume_physics, 1);
    get_rigidbody = game::method_at(motor, game::offsets::motor::get_rigidbody, 0);
    get_collider = game::method_at(motor, game::offsets::motor::get_collider, 0);
    set_motor_gravity = game::method_at(motor, game::offsets::motor::set_gravity, 1);

    if (void* fall = game::native(game::offsets::character::begin_fall_ragdoll)) {
        hooks::install("Player.BeginFallRagdoll", fall, &hk_fall, &original_fall);
    } else {
        LOG_WARN("Player", "CharacterActor.BeginFallRagdoll RVA not available");
    }
    if (void* jump_method = game::native(game::offsets::character::try_start_jump)) {
        hooks::install("Player.TryStartJump", jump_method, &hk_jump, &original_jump);
    }
}

void update() {
    void* player = game::local_controller();
    void* character = game::local_character();
    void* motor = game::local_motor();

    // Physics.set_gravity is stripped in this Unity 6000 build. CharacterMotor.SetGravity is the live path.
    if (motor && set_motor_gravity) {
        if (gravity_enabled) {
            if (!motor_gravity.active) {
                motor_gravity.original = game::read_float(motor, game::offsets::motor::gravity_magnitude, 9.81f);
                motor_gravity.active = true;
            }
            float magnitude = std::fabs(gravity);
            void* args[] = { &magnitude };
            set_motor_gravity->invoke(motor, args);
        } else if (motor_gravity.active) {
            float magnitude = motor_gravity.original;
            void* args[] = { &magnitude };
            set_motor_gravity->invoke(motor, args);
            motor_gravity.active = false;
        }
    } else if (!gravity_enabled) {
        motor_gravity.active = false;
    }

    void* speeds = game::default_movement();
    void* level_speeds = movement_object(game::offsets::movement_settings::level);
    void* overworld_speeds = movement_object(game::offsets::movement_settings::overworld);

    auto apply_speed = [&](Restorable<float>& slot, void* object) {
        if (!object) {
            if (!speed_enabled && slot.active) {
                slot.active = false;
            }
            return;
        }
        if (speed_enabled) {
            if (!slot.active) {
                slot.original = game::read_float(object, game::offsets::movement_speeds::max_walk_speed);
                slot.active = true;
            }
            game::write_float(object, game::offsets::movement_speeds::max_walk_speed, slot.original * speed);
        } else if (slot.active) {
            game::write_float(object, game::offsets::movement_speeds::max_walk_speed, slot.original);
            slot.active = false;
        }
    };
    apply_speed(default_speed, speeds);
    apply_speed(level_speed, level_speeds);
    apply_speed(overworld_speed, overworld_speeds);

    void* jump_cfg = game::jump_config();
    auto apply_jump = [&](Restorable<float>& slot, std::size_t member) {
        if (!jump_cfg) {
            return;
        }
        if (jump_enabled) {
            if (!slot.active) {
                slot.original = game::read_float(jump_cfg, member);
                slot.active = true;
            }
            game::write_float(jump_cfg, member, slot.original * jump);
        } else if (slot.active) {
            game::write_float(jump_cfg, member, slot.original);
            slot.active = false;
        }
    };
    apply_jump(jump_min, game::offsets::jump_config::min_jump_height);
    apply_jump(jump_max, game::offsets::jump_config::max_jump_height);

    void* recoil_obj = game::recoil_settings();
    if (recoil_obj) {
        if (recoil_enabled) {
            if (!recoil_value.active) {
                recoil_value.original = game::read_float(recoil_obj, game::offsets::recoil_settings::speed);
                recoil_value.active = true;
            }
            game::write_float(recoil_obj, game::offsets::recoil_settings::speed, recoil_value.original * recoil);
        } else if (recoil_value.active) {
            game::write_float(recoil_obj, game::offsets::recoil_settings::speed, recoil_value.original);
            recoil_value.active = false;
        }
    }

    void* ragdoll = game::ragdoll_settings();
    const bool no_fall_active = god_mode || no_fall;
    if (ragdoll) {
        if (no_fall_active) {
            if (!fall_value.active) {
                fall_value.original = game::read_float(ragdoll, game::offsets::ragdoll_settings::fall_height);
                fall_value.active = true;
            }
            game::write_float(ragdoll, game::offsets::ragdoll_settings::fall_height, 100000.0f);
        } else if (fall_value.active) {
            game::write_float(ragdoll, game::offsets::ragdoll_settings::fall_height, fall_value.original);
            fall_value.active = false;
        }
    }
    if (god_mode && character && game::invoke_bool(is_ragdolling, character, false) && cancel_ragdoll) {
        cancel_ragdoll->invoke(character);
    }

    if (unlock_abilities && player) {
        game::write_bool(player, game::offsets::player::chomp_locked, false);
        game::write_bool(player, game::offsets::player::run_locked, false);
        if (set_ability) {
            int chomp = 1;
            int run = 2;
            bool locked = false;
            void* a[] = { &chomp, &locked };
            void* b[] = { &run, &locked };
            set_ability->invoke(player, a);
            set_ability->invoke(player, b);
        }
    }

    if (instant_interact && player && game::invoke_bool(is_interact_held, player, false)) {
        game::write_bool(player, game::offsets::player::interact_preview_completed, true);
    }

    if (freeze_leash && player) {
        if (!leash_armed) {
            held_leash = game::read_float(player, game::offsets::player::level_respawn_timer);
            leash_armed = true;
        } else {
            game::write_float(player, game::offsets::player::level_respawn_timer, held_leash);
        }
    } else {
        leash_armed = false;
    }

    if (freeze_player && game::local_transform()) {
        if (!freeze_armed) {
            frozen_position = game::player_position();
            frozen_rotation = game::player_rotation();
            freeze_armed = true;
        } else {
            game::teleport_player(frozen_position, frozen_rotation);
        }
    } else {
        freeze_armed = false;
    }

    apply_physics_pause();

    if (noclip) {
        apply_free_move(false);
    } else if (fly) {
        apply_free_move(true);
    } else if (noclip_armed || fly_armed) {
        restore_motion_flags();
    }
}

void shutdown() {
    god_mode = false;
    no_fall = false;
    speed_enabled = false;
    jump_enabled = false;
    noclip = false;
    fly = false;
    freeze_player = false;
    gravity_enabled = false;
    recoil_enabled = false;
    pause_physics = false;
    update();
    restore_motion_flags();
    hooks::remove("Player.BeginFallRagdoll");
    hooks::remove("Player.TryStartJump");
}

bool ready() {
    return game::local_controller() != nullptr;
}

} // namespace il2cpp_base::features::player_ctrl
