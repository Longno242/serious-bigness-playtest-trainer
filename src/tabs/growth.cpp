#include "tabs/tabs.hpp"

#include <algorithm>

#include "core/main_thread.hpp"
#include "features/growth.hpp"
#include "ui/widgets.hpp"

namespace il2cpp_base::tabs {

void growth() {
    namespace g = features::growth;

    ui::section("Current growth", [] {
        const g::Reading now = g::reading();
        ui::value("Ready", "%s", now.ready ? "yes" : "waiting");
        ui::value("Level", "%d", now.level);
        ui::value("XP", "%d", now.xp);
        ui::value("Max level", "%d", now.max_level);
        ui::value("Size", "%.2f", now.size);
        ui::value("Height (m)", "%.2f", now.height);
        ui::hint("Growth is XP, level and size on PlayerGrowth / PartyGrowth.");
    });

    ui::section("Awards", [] {
        ui::hint("Stable height: turn on multiplier, earn or add XP, then apply pending growth.");
        if (ui::matches("Growth multiplier")) {
            ui::toggle("Growth multiplier", &g::multiplier_enabled);
            ui::slider("Multiplier", &g::multiplier, 1.0f, 500.0f, "%.1fx");
            ui::input_float("Exact multiplier", &g::multiplier, "%.2f");
            ui::hint("Hooks PartyGrowth.AddXp and AddOrbXp (same path as picking up growth orbs).");
            ui::toggle("Grow past ~100m cap", &g::extend_past_progression_cap);
            ui::input_float("Height boost starts near (m)", &g::progression_cap_meters, "%.0f");
            ui::hint("Visual height boost kicks in above ~85% of this (default ~100m sheet cap).");
            ui::input_int("Level cap target", &g::unlocked_level_cap);
            ui::hint("Patches PartyGrowth/WorldScale max & pending max (not stuck at 500k). Use 2,000,000,000 for max.");
        }
        ui::input_int("XP to add", &g::add_xp_amount);
        if (ui::button("Add XP")) {
            main_thread::post([] { g::add_xp(); });
        }
        if (ui::button("Apply pending growth")) {
            main_thread::post([] { g::apply_pending(); });
        }
        if (ui::button("Add XP and apply")) {
            main_thread::post([] { g::add_xp_and_apply(); });
        }
    });

    ui::section("Level control", [] {
        if (ui::matches("Freeze growth")) {
            ui::toggle("Freeze growth", &g::freeze);
            ui::hint("Restores XP and level if they drop.");
        }
        ui::toggle("Unlimited level cap", &g::unlimited_levels);
        ui::hint("Experimental: raises level caps before JumpToLevel; prefer Awards for height.");
        if (ui::matches("Growth lock")) {
            ui::toggle("Growth lock", &g::lock_enabled);
            if (g::unlimited_levels) {
                ui::input_int("Locked level", &g::lock_level);
            } else {
                const int cap = std::max(200, g::reading().max_level);
                ui::slider("Locked level", &g::lock_level, 0, cap);
            }
        }
        ui::input_int("Custom level", &g::custom_level);
        if (ui::button("Set custom level")) {
            main_thread::post([] { g::jump_to_custom(); });
        }
        if (ui::button("Maximum growth")) {
            main_thread::post([] { g::jump_to_max(); });
        }
        ui::hint("Level jumps use PartyGrowth.JumpToLevel; unlimited mode also patches level caps.");
    });

    ui::section("Advanced height (may break)", [] {
        ui::toggle("Force height / size", &g::force_height_enabled);
        ui::slider("Forced size", &g::forced_size, 1.0f, 10000.0f, "%.0f");
        ui::input_float("Exact size", &g::forced_size, "%.1f");
        ui::toggle("Aggressive HUD sync", &g::sync_hud_all_regions);
        ui::hint("Bypasses normal growth; can glitch physics and the height bar. Use Awards first.");
    });
}

} // namespace il2cpp_base::tabs
