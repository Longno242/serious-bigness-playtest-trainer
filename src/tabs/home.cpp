#include "tabs/tabs.hpp"

#include <imgui.h>

#include "core/main_thread.hpp"
#include "features/config_store.hpp"
#include "features/growth.hpp"
#include "features/player_ctrl.hpp"
#include "features/points.hpp"
#include "features/time_ctrl.hpp"
#include "features/visual_ctrl.hpp"
#include "features/world.hpp"
#include "game/runtime.hpp"
#include "il2cpp/resolver.hpp"
#include "ui/overlay.hpp"
#include "ui/widgets.hpp"

namespace il2cpp_base::tabs {

void home() {
    ui::section("Status", [] {
        const game::Status status = game::status();
        const features::world::Info info = features::world::info();
        ui::value("Game", "%s", info.product.empty() ? "Serious Bigness Playtest" : info.product.c_str());
        ui::value("Unity", "%s", info.unity_version.empty() ? "-" : info.unity_version.c_str());
        ui::value("IL2CPP", "%s", il2cpp::ready() ? "ready" : "waiting");
        ui::value("Attach", "%s", status.detail.c_str());
        ui::value("Player", "%s", status.player_found ? "local leader found" : "not in scene");
        ui::value("FPS", "%.0f", ImGui::GetIO().Framerate);
        ui::hint("Features stay unverified until they are exercised in kaiju.exe.");
    });

    ui::section("Quick toggles", [] {
        if (ui::matches("Ragdoll immunity")) ui::toggle("Ragdoll immunity", &features::player_ctrl::god_mode);
        if (ui::matches("Movement speed")) ui::toggle("Movement speed", &features::player_ctrl::speed_enabled);
        if (ui::matches("Growth multiplier")) ui::toggle("Growth multiplier", &features::growth::multiplier_enabled);
        if (ui::matches("Points multiplier")) ui::toggle("Points multiplier", &features::points::multiplier_enabled);
        if (ui::matches("Pause world")) ui::toggle("Pause world", &features::time_ctrl::pause_world);
        if (ui::matches("No clip")) ui::toggle("No clip", &features::player_ctrl::noclip);
        if (ui::matches("Custom FOV")) ui::toggle("Custom FOV", &features::visual_ctrl::fov_enabled);
        if (ui::matches("No fog")) ui::toggle("No fog", &features::world::no_fog);
    });

    ui::section("Presets", [] {
        ui::hint("Presets only change trainer settings. They do not write save data by themselves.");
        if (ui::button("Default")) {
            features::config_store::apply_preset(0);
        }
        if (ui::button("Movement")) {
            features::config_store::apply_preset(1);
        }
        if (ui::button("Growth and points")) {
            features::config_store::apply_preset(2);
        }
        if (ui::button("Cinematic")) {
            features::config_store::apply_preset(3);
        }
    });

    ui::section("Getting started", [] {
        ui::text("Delete opens and closes this menu.");
        ui::text("Growth, coins and timers talk to the live game objects.");
        ui::text("This game has no health, stamina or ammo pool.");
        ui::hint("Coin edits can persist through the game's own save path.");
        if (ui::button("Save config")) {
            features::config_store::save();
            ui::notify("Config saved");
        }
        if (ui::button("Load config")) {
            features::config_store::load();
            ui::notify("Config loaded");
        }
    });
}

} // namespace il2cpp_base::tabs
