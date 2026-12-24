#include "tabs/tabs.hpp"

#include "core/main_thread.hpp"
#include "features/leaderboard_name.hpp"
#include "features/troll.hpp"
#include "ui/widgets.hpp"

namespace il2cpp_base::tabs {

void troll() {
    namespace tr = features::troll;
    namespace lb = features::leaderboard_name;

    ui::section("Session", [] {
        ui::value("Remote players", "%d", tr::remote_count());
        ui::hint("Walks non-local PlayerController objects. Host authority decides what other clients see.");
    });

    ui::section("Local labels", [] {
        ui::toggle("Override other player labels", &tr::silly_names);
        ui::hint("Changes names on this client's UI only.");
        if (ui::button("Fill top 10 with local score")) {
            lb::enabled = true;
            lb::fill_top_ten_with_self = true;
        }
        if (ui::button("Use one label for every row")) {
            lb::enabled = true;
            lb::rename_everyone = true;
            strncpy_s(lb::everyone_name, "Player", sizeof(lb::everyone_name) - 1);
        }
    });

    ui::section("Remote character", [] {
        ui::slider("Small scale (m)", &tr::prank_scale, 0.05f, 5.0f, "%.2f");
        ui::slider("Large scale (m)", &tr::giant_scale, 10.0f, 200.0f, "%.0f");
        ui::slider("Upward impulse", &tr::upward_impulse, 20.0f, 400.0f, "%.0f");
        if (ui::button("Ragdoll remotes")) {
            main_thread::post([] { tr::ragdoll_all_remotes(); });
        }
        if (ui::button("Set remotes small")) {
            main_thread::post([] { tr::shrink_all_remotes(); });
        }
        if (ui::button("Set remotes large")) {
            main_thread::post([] { tr::giant_all_remotes(); });
        }
        if (ui::button("Impulse remotes up")) {
            main_thread::post([] { tr::impulse_all_remotes(); });
        }
        if (ui::button("Teleport remotes here")) {
            main_thread::post([] { tr::teleport_remotes_to_me(); });
        }
    });

    ui::section("Remote growth", [] {
        ui::input_int("XP to subtract", &tr::xp_drain_amount);
        ui::input_int("Level", &tr::shrink_level);
        if (ui::button("Subtract XP from remotes")) {
            main_thread::post([] { tr::drain_xp_all_remotes(); });
        }
        if (ui::button("Set remote level")) {
            main_thread::post([] { tr::reset_level_all_remotes(); });
        }
        ui::hint("Calls PartyGrowth on this client. Reliable when this process is the host.");
    });

    ui::section("Hold", [] {
        ui::toggle("Keep remotes small", &tr::continuous_tiny);
        ui::toggle("Lock chomp and run on remotes", &tr::lock_chomp_run);
    });
}

} // namespace il2cpp_base::tabs
