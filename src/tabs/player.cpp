#include "tabs/tabs.hpp"

#include "core/main_thread.hpp"
#include "features/leaderboard_name.hpp"
#include "features/player_ctrl.hpp"
#include "features/players.hpp"
#include "game/runtime.hpp"
#include "ui/widgets.hpp"

namespace il2cpp_base::tabs {

void player() {
    ui::section("Local player", [] {
        const features::players::Snapshot snap = features::players::snapshot();
        const features::players::Player* local = nullptr;
        for (const auto& p : snap.players) {
            if (p.local) {
                local = &p;
            }
        }
        if (!local) {
            ui::text("Waiting for Kaiju.PlayerController.LocalLeader.");
            return;
        }
        ui::value("Name", "%s", local->name.c_str());
        ui::value("Class", "%s", snap.class_name.c_str());
        ui::value("Position", "%.1f  %.1f  %.1f", local->position.x, local->position.y, local->position.z);
    });

    ui::section("Protection", [] {
        if (ui::matches("Ragdoll immunity")) {
            ui::toggle("Ragdoll immunity", &features::player_ctrl::god_mode);
            ui::hint("Cancels ragdoll and knockdowns. This game has no health pool.");
        }
        if (ui::matches("No fall ragdoll")) {
            ui::toggle("No fall ragdoll", &features::player_ctrl::no_fall);
            ui::hint("Raises RagdollSettings.fallHeight and skips BeginFallRagdoll.");
        }
        if (ui::matches("Freeze player")) {
            ui::toggle("Freeze player", &features::player_ctrl::freeze_player);
        }
        if (ui::matches("Pause physics")) {
            ui::toggle("Pause physics", &features::player_ctrl::pause_physics);
        }
    });

    ui::section("Leaderboard name", [] {
        ui::toggle("Custom leaderboard name", &features::leaderboard_name::enabled);
        if (!features::leaderboard_name::enabled) {
            return;
        }
        ui::input("Your in-game name", features::leaderboard_name::custom_name,
                  sizeof(features::leaderboard_name::custom_name));
        ui::hint("Local UI only. Steam profile name is a separate toggle.");
        if (features::leaderboard_name::push_steam_display_name) {
            ui::toggle("Change Steam profile name", &features::leaderboard_name::push_steam_display_name);
            ui::input("Steam profile name", features::leaderboard_name::steam_global_name,
                      sizeof(features::leaderboard_name::steam_global_name));
            ui::hint("Calls Steam SetPersonaName. This is not limited to the game UI.");
        } else if (ui::matches("Steam profile name") || ui::matches("Change Steam profile")) {
            ui::toggle("Change Steam profile name", &features::leaderboard_name::push_steam_display_name);
        }
        ui::toggle("Relabel other players on this screen", &features::leaderboard_name::rename_other_players);
        if (features::leaderboard_name::rename_other_players) {
            ui::input("Other players' label", features::leaderboard_name::everyone_name,
                      sizeof(features::leaderboard_name::everyone_name));
        }
        ui::toggle("Same label on every row", &features::leaderboard_name::rename_everyone);
        if (features::leaderboard_name::rename_everyone) {
            ui::input("Everyone's label", features::leaderboard_name::everyone_name,
                      sizeof(features::leaderboard_name::everyone_name));
        }
        ui::toggle("Label per session slot", &features::leaderboard_name::use_per_slot_names);
        if (features::leaderboard_name::use_per_slot_names) {
            ui::input("Rank slot 1", features::leaderboard_name::slot_names[0],
                      sizeof(features::leaderboard_name::slot_names[0]));
            ui::input("Rank slot 2", features::leaderboard_name::slot_names[1],
                      sizeof(features::leaderboard_name::slot_names[1]));
            ui::input("Rank slot 3", features::leaderboard_name::slot_names[2],
                      sizeof(features::leaderboard_name::slot_names[2]));
            ui::input("Rank slot 4", features::leaderboard_name::slot_names[3],
                      sizeof(features::leaderboard_name::slot_names[3]));
        }
        ui::toggle("Fill top 10 with your score", &features::leaderboard_name::fill_top_ten_with_self);
        ui::input_int("Rows to fill", &features::leaderboard_name::fill_top_ten_rows);
        ui::toggle("Write name to party slot", &features::leaderboard_name::broadcast_to_others);
        ui::hint("Party slot writes can be visible in session. Board relabeling stays on this client unless Steam is on.");
    });

    ui::section("Restrictions", [] {
        if (ui::matches("Unlock abilities")) {
            ui::toggle("Unlock chomp and run", &features::player_ctrl::unlock_abilities);
            ui::hint("Clears chompLocked/runLocked through SetAbilityLocked.");
        }
        if (ui::matches("Instant interaction")) {
            ui::toggle("Instant interaction", &features::player_ctrl::instant_interact);
            ui::hint("Marks interactPreviewCompleted while interact is held.");
        }
        if (ui::matches("Freeze leash")) {
            ui::toggle("Freeze leash timer", &features::player_ctrl::freeze_leash);
        }
    });
}

} // namespace il2cpp_base::tabs