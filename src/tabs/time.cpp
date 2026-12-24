#include "tabs/tabs.hpp"

#include "features/time_ctrl.hpp"
#include "ui/widgets.hpp"

namespace il2cpp_base::tabs {

void time() {
    namespace t = features::time_ctrl;

    ui::section("Run clock", [] {
        const t::Reading now = t::reading();
        ui::value("Ready", "%s", now.ready ? "yes" : "waiting");
        ui::value("Session time", "%.2f", now.session_time);
        ui::value("Elapsed", "%.2f", now.session_elapsed);
        ui::value("Remaining", "%.2f", now.run_remaining);
        ui::hint("There is no day/night clock. Time control uses Time.timeScale, TimeSystem and GameManager timers.");
    });

    ui::section("Simulation", [] {
        if (ui::matches("Time speed")) {
            ui::toggle("Time speed multiplier", &t::speed_enabled);
            ui::slider("Speed", &t::speed, 0.05f, 8.0f, "%.2fx");
        }
        if (ui::matches("Slow motion")) {
            ui::toggle("Slow motion", &t::slow_motion);
            ui::slider("Slow scale", &t::slow_scale, 0.05f, 1.0f, "%.2fx");
        }
        if (ui::matches("Fast forward")) {
            ui::toggle("Fast forward", &t::fast_forward);
            ui::slider("Fast scale", &t::fast_scale, 1.0f, 8.0f, "%.2fx");
        }
        if (ui::matches("Pause world")) {
            ui::toggle("Pause world", &t::pause_world);
            ui::hint("Sets time scale to 0. The trainer overlay keeps drawing.");
        }
    });

    ui::section("Timers", [] {
        if (ui::matches("Freeze time")) {
            ui::toggle("Freeze time", &t::freeze_time);
            ui::hint("Holds GameManager.sessionTime and sessionElapsed.");
        }
        if (ui::matches("Freeze timers")) {
            ui::toggle("Freeze timers", &t::freeze_timers);
            ui::hint("Also holds fullClearTimer, tutorialPhaseTime and levelRespawnTimer.");
        }
    });
}

} // namespace il2cpp_base::tabs
