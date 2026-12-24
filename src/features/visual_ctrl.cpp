#include "features/visual_ctrl.hpp"

#include <algorithm>

#include "core/hooks.hpp"
#include "core/logger.hpp"
#include "features/restore.hpp"
#include "game/offsets.hpp"
#include "game/runtime.hpp"
#include "unity/unity.hpp"

namespace il2cpp_base::features::visual_ctrl {
namespace {

using shake_fn = void (*)(void* self, void* config, const void* method);
using shake_loop_fn = void* (*)(void* self, void* config, const void* method);
using late_fn = void (*)(void* self, const void* method);

shake_fn original_oneshot = nullptr;
shake_loop_fn original_loop = nullptr;
late_fn original_late = nullptr;

il2cpp::Method* set_saturation = nullptr;
il2cpp::Method* clear_saturation = nullptr;
il2cpp::Method* sat_ctor = nullptr;
il2cpp::Class* sat_class = nullptr;

Restorable<float> camera_fov;
Restorable<unity::Color> sky;
Restorable<unity::Color> equator;
Restorable<unity::Color> ground;
void* fov_camera = nullptr;
float orbit_original = 0.0f;
bool orbit_armed = false;
bool saturation_armed = false;
void* sat_a = nullptr;
void* sat_b = nullptr;

void hk_oneshot(void* self, void* config, const void* method) {
    if (no_shake) {
        return;
    }
    if (original_oneshot) {
        original_oneshot(self, config, method);
    }
}

void* hk_loop(void* self, void* config, const void* method) {
    if (no_shake) {
        return nullptr;
    }
    return original_loop ? original_loop(self, config, method) : nullptr;
}

void hk_late(void* self, const void* method) {
    if (no_shake) {
        return;
    }
    if (original_late) {
        original_late(self, method);
    }
}

void* make_saturation(float value) {
    if (!sat_class) {
        return nullptr;
    }
    void* object = game::new_object(sat_class);
    if (!object) {
        return nullptr;
    }
    if (sat_ctor) {
        sat_ctor->invoke(object);
    }
    game::write_bool(object, game::offsets::saturation_settings::enabled, true);
    game::write_float(object, game::offsets::saturation_settings::saturation_min, value);
    game::write_float(object, game::offsets::saturation_settings::saturation_max, value);
    game::write_float(object, game::offsets::saturation_settings::saturation_start, value);
    game::write_float(object, game::offsets::saturation_settings::saturation_end, value);
    return object;
}

float target_fov() {
    float value = fov_enabled ? fov : 0.0f;
    if (zoom_enabled) {
        const float base = fov_enabled ? fov : (fov_camera ? unity::field_of_view(fov_camera) : 70.0f);
        value = base / std::max(0.2f, zoom);
    }
    return std::clamp(value, 20.0f, 140.0f);
}

} // namespace

void install() {
    hooks::init();
    if (void* oneshot = game::native(game::offsets::screen_shake::play_one_shot)) {
        hooks::install("Visual.PlayOneShot", oneshot, &hk_oneshot, &original_oneshot);
    }
    if (void* loop = game::native(game::offsets::screen_shake::start_looping)) {
        hooks::install("Visual.StartLooping", loop, &hk_loop, &original_loop);
    }
    if (void* late = game::native(game::offsets::screen_shake::late_update)) {
        hooks::install("Visual.ShakeLateUpdate", late, &hk_late, &original_late);
    }

    il2cpp::Class* atmosphere = game::klass("Assembly-CSharp.dll", "AtmosphereDriver", "Kaiju.Rendering");
    set_saturation = game::method_at(atmosphere, game::offsets::atmosphere::set_saturation_override, 4);
    clear_saturation = game::method_at(atmosphere, game::offsets::atmosphere::clear_saturation_override, 0);
    sat_class = game::klass("Assembly-CSharp.dll", "KaijuSaturationSettings", "Kaiju.Rendering");
    sat_ctor = game::method_at(sat_class, game::offsets::saturation_settings::ctor, 0);
}

void update() {
    void* camera = game::local_camera();
    if (!camera) {
        camera = unity::main_camera();
    }
    if (camera != fov_camera) {
        fov_camera = camera;
        camera_fov = {};
        orbit_armed = false;
    }

    const bool fov_on = (fov_enabled || zoom_enabled) && camera;
    camera_fov.apply(fov_on, target_fov(),
        [&] { return unity::field_of_view(camera); },
        [&](float value) { unity::set_field_of_view(camera, value); });

    if (void* orbit = game::orbit_config()) {
        if (fov_on) {
            if (!orbit_armed) {
                orbit_original = game::read_float(orbit, game::offsets::orbit_config::field_of_view, 70.0f);
                orbit_armed = true;
            }
            game::write_float(orbit, game::offsets::orbit_config::field_of_view, target_fov());
        } else if (orbit_armed) {
            game::write_float(orbit, game::offsets::orbit_config::field_of_view, orbit_original);
            orbit_armed = false;
        }
    }

    sky.apply(brightness_enabled, unity::ambient_sky() * brightness,
        unity::ambient_sky, unity::set_ambient_sky);
    // Restorable captures original on enable, then writes original * brightness from the live getter.
    // Re-apply from stored originals so the multiplier stays stable.
    if (brightness_enabled) {
        if (!sky.active) {
            sky.original = unity::ambient_sky();
            equator.original = unity::ambient_equator();
            ground.original = unity::ambient_ground();
            sky.active = equator.active = ground.active = true;
        }
        unity::set_ambient_sky(sky.original * brightness);
        unity::set_ambient_equator(equator.original * brightness);
        unity::set_ambient_ground(ground.original * brightness);
    } else if (sky.active) {
        unity::set_ambient_sky(sky.original);
        unity::set_ambient_equator(equator.original);
        unity::set_ambient_ground(ground.original);
        sky.active = equator.active = ground.active = false;
    }

    void* driver = game::atmosphere();
    if (saturation_enabled && driver && set_saturation) {
        if (!sat_a) {
            sat_a = make_saturation(saturation);
            sat_b = make_saturation(saturation);
        } else {
            game::write_float(sat_a, game::offsets::saturation_settings::saturation_min, saturation);
            game::write_float(sat_a, game::offsets::saturation_settings::saturation_max, saturation);
            game::write_float(sat_a, game::offsets::saturation_settings::saturation_start, saturation);
            game::write_float(sat_a, game::offsets::saturation_settings::saturation_end, saturation);
            game::write_float(sat_b, game::offsets::saturation_settings::saturation_min, saturation);
            game::write_float(sat_b, game::offsets::saturation_settings::saturation_max, saturation);
            game::write_float(sat_b, game::offsets::saturation_settings::saturation_start, saturation);
            game::write_float(sat_b, game::offsets::saturation_settings::saturation_end, saturation);
        }
        if (sat_a && sat_b) {
            float blend = 0.0f;
            float weight = 0.0f;
            void* args[] = { sat_a, sat_b, &blend, &weight };
            set_saturation->invoke(driver, args);
            saturation_armed = true;
        }
    } else if (saturation_armed && driver && clear_saturation) {
        clear_saturation->invoke(driver);
        saturation_armed = false;
    }
}

void shutdown() {
    fov_enabled = false;
    zoom_enabled = false;
    saturation_enabled = false;
    brightness_enabled = false;
    no_shake = false;
    update();
    hooks::remove("Visual.PlayOneShot");
    hooks::remove("Visual.StartLooping");
    hooks::remove("Visual.ShakeLateUpdate");
}

} // namespace il2cpp_base::features::visual_ctrl
