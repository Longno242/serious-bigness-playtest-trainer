#include "tabs/tabs.hpp"

#include "core/main_thread.hpp"
#include "features/teleport.hpp"
#include "ui/widgets.hpp"

namespace il2cpp_base::tabs {

void teleport() {
    namespace tp = features::teleport;

    ui::section("Position", [] {
        const auto pos = tp::current();
        ui::value("Current", "%.2f  %.2f  %.2f", pos.x, pos.y, pos.z);
        if (tp::has_saved()) {
            const auto saved = tp::saved();
            ui::value("Saved", "%.2f  %.2f  %.2f", saved.x, saved.y, saved.z);
        } else {
            ui::value("Saved", "%s", "none");
        }
        ui::hint("Uses CharacterMotor.TeleportTo when the motor is available.");
    });

    ui::section("Actions", [] {
        if (ui::button("Save position")) {
            main_thread::post([] { tp::save(); ui::notify("Position saved"); });
        }
        if (ui::button("Load position")) {
            main_thread::post([] { tp::load(); });
        }
        if (ui::button("Reset position")) {
            main_thread::post([] { tp::reset(); });
        }
        ui::slider("Nudge step", &tp::step, 0.5f, 50.0f, "%.1f");
        if (ui::button("Forward")) {
            main_thread::post([] { tp::nudge(0.0f, 0.0f, tp::step); });
        }
        if (ui::button("Back")) {
            main_thread::post([] { tp::nudge(0.0f, 0.0f, -tp::step); });
        }
        if (ui::button("Up")) {
            main_thread::post([] { tp::nudge(0.0f, tp::step, 0.0f); });
        }
        if (ui::button("Down")) {
            main_thread::post([] { tp::nudge(0.0f, -tp::step, 0.0f); });
        }
    });
}

} // namespace il2cpp_base::tabs
