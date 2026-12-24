#include "features/time_ctrl.hpp"

#include <algorithm>
#include <mutex>

#include "core/hooks.hpp"
#include "core/logger.hpp"
#include "game/offsets.hpp"
#include "game/runtime.hpp"
#include "il2cpp/helpers.hpp"
#include "unity/unity.hpp"

namespace il2cpp_base::features::time_ctrl {
namespace {

using set_scale_fn = void (*)(float scale, const void* method);
using time_update_fn = void (*)(void* self, const void* method);

set_scale_fn original_set_scale = nullptr;
time_update_fn original_time_update = nullptr;

il2cpp::Method* get_session_elapsed = nullptr;
il2cpp::Method* get_run_remaining = nullptr;

float held_session = 0.0f;
float held_elapsed = 0.0f;
float held_clear = 0.0f;
float held_tutorial = 0.0f;
float held_leash = 0.0f;
bool timers_armed = false;
float original_scale = 1.0f;
bool scale_armed = false;

void apply_scale() {
    if (override_active()) {
        if (!scale_armed) {
            original_scale = unity::time_scale();
            if (original_scale <= 0.0f) {
                original_scale = 1.0f;
            }
            scale_armed = true;
        }
        unity::set_time_scale(desired_scale());
    } else if (scale_armed) {
        scale_armed = false;
        unity::set_time_scale(original_scale > 0.0f ? original_scale : 1.0f);
    }
}

void hk_set_scale(float scale, const void* method) {
    if (override_active()) {
        scale = desired_scale();
    }
    if (original_set_scale) {
        original_set_scale(scale, method);
    }
}

void hk_time_update(void* self, const void* method) {
    if (original_time_update) {
        original_time_update(self, method);
    }
    if (override_active()) {
        unity::set_time_scale(desired_scale());
    }
}

void hold_timers() {
    void* manager = game::game_manager();
    void* player = game::local_controller();
    if (!freeze_time && !freeze_timers) {
        timers_armed = false;
        return;
    }
    if (!timers_armed) {
        held_session = game::read_float(manager, game::offsets::game_manager::session_time);
        held_elapsed = game::read_float(manager, game::offsets::game_manager::session_elapsed);
        held_clear = game::read_float(manager, game::offsets::game_manager::full_clear_timer);
        held_tutorial = game::read_float(manager, game::offsets::game_manager::tutorial_phase_time);
        held_leash = game::read_float(player, game::offsets::player::level_respawn_timer);
        timers_armed = true;
        return;
    }
    if (manager) {
        game::write_float(manager, game::offsets::game_manager::session_time, held_session);
        game::write_float(manager, game::offsets::game_manager::session_elapsed, held_elapsed);
        if (freeze_timers) {
            game::write_float(manager, game::offsets::game_manager::full_clear_timer, held_clear);
            game::write_float(manager, game::offsets::game_manager::tutorial_phase_time, held_tutorial);
        }
    }
    if (freeze_timers && player) {
        game::write_float(player, game::offsets::player::level_respawn_timer, held_leash);
    }
}

} // namespace

std::mutex reading_mutex;
Reading shared_reading;

void install() {
    hooks::init();
    if (void* setter = game::native(game::offsets::unity::time_set_time_scale)) {
        hooks::install("Time.set_timeScale", setter, &hk_set_scale, &original_set_scale);
    } else {
        LOG_WARN("Time", "Time.set_timeScale RVA not available");
    }

    if (void* update_method = game::native(game::offsets::time_system::update)) {
        hooks::install("TimeSystem.Update", update_method, &hk_time_update, &original_time_update);
    }

    il2cpp::Class* manager = game::klass("Assembly-CSharp.dll", "GameManager", "Kaiju");
    get_session_elapsed = game::method_at(manager, game::offsets::game_manager::get_session_elapsed, 0);
    get_run_remaining = game::method_at(manager, game::offsets::game_manager::get_run_time_remaining, 0);
}

void update() {
    apply_scale();
    hold_timers();

    Reading next;
    next.ready = ready();
    next.session_time = session_time();
    next.session_elapsed = session_elapsed();
    next.run_remaining = run_remaining();
    std::lock_guard lock(reading_mutex);
    shared_reading = next;
}

Reading reading() {
    std::lock_guard lock(reading_mutex);
    return shared_reading;
}

void shutdown() {
    freeze_time = false;
    pause_world = false;
    freeze_timers = false;
    speed_enabled = false;
    slow_motion = false;
    fast_forward = false;
    apply_scale();
    hooks::remove("Time.set_timeScale");
    hooks::remove("TimeSystem.Update");
}

bool override_active() {
    return pause_world || slow_motion || fast_forward || speed_enabled;
}

float desired_scale() {
    if (pause_world) {
        return 0.0f;
    }
    float scale = speed_enabled ? std::max(0.0f, speed) : 1.0f;
    if (slow_motion) {
        scale *= std::clamp(slow_scale, 0.01f, 1.0f);
    }
    if (fast_forward) {
        scale *= std::max(1.0f, fast_scale);
    }
    return scale;
}

float session_time() {
    return game::read_float(game::game_manager(), game::offsets::game_manager::session_time);
}

float session_elapsed() {
    if (get_session_elapsed && game::game_manager()) {
        return game::invoke_float(get_session_elapsed, game::game_manager(), session_time());
    }
    return game::read_float(game::game_manager(), game::offsets::game_manager::session_elapsed);
}

float run_remaining() {
    void* manager = game::game_manager();
    return manager ? game::invoke_float(get_run_remaining, manager, 0.0f) : 0.0f;
}

bool ready() {
    return game::game_manager() != nullptr;
}

} // namespace il2cpp_base::features::time_ctrl
