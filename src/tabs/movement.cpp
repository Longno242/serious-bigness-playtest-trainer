#include "tabs/tabs.hpp"

#include "features/player_ctrl.hpp"
#include "ui/widgets.hpp"

namespace il2cpp_base::tabs {

void movement() {
    namespace mv = features::player_ctrl;

    ui::section("Locomotion", [] {
        if (ui::matches("Movement speed")) {
            ui::toggle("Movement speed", &mv::speed_enabled);
            ui::slider("Speed multiplier", &mv::speed, 0.2f, 8.0f, "%.2fx");
            ui::hint("Scales MovementSpeeds.maxWalkSpeed and restores the original when disabled.");
        }
        if (ui::matches("Jump height")) {
            ui::toggle("Jump height", &mv::jump_enabled);
            ui::slider("Jump multiplier", &mv::jump, 0.2f, 6.0f, "%.2fx");
            ui::hint("Scales JumpConfig.minJumpHeight and maxJumpHeight.");
        }
        if (ui::matches("Super jump")) {
            ui::toggle("Super jump", &mv::super_jump);
            ui::slider("Super jump force", &mv::super_jump_force, 4.0f, 60.0f, "%.1f");
        }
    });

    ui::section("Free movement", [] {
        if (ui::matches("No clip")) {
            ui::toggle("No clip", &mv::noclip);
            ui::slider("No clip speed", &mv::noclip_speed, 2.0f, 40.0f, "%.1f");
            ui::hint("WASD, Space and Ctrl. Uses unscaled time so it still works while paused.");
        }
        if (ui::matches("Fly mode")) {
            ui::toggle("Fly mode", &mv::fly);
            ui::slider("Fly speed", &mv::fly_speed, 2.0f, 40.0f, "%.1f");
        }
        if (ui::matches("Freeze player")) {
            ui::toggle("Freeze player", &mv::freeze_player);
        }
    });

    ui::section("Physics", [] {
        if (ui::matches("Custom gravity")) {
            ui::toggle("Custom gravity", &mv::gravity_enabled);
            ui::slider("Gravity magnitude", &mv::gravity, 0.0f, 40.0f, "%.2f");
            ui::hint("Uses CharacterMotor.SetGravity. Physics.set_gravity is stripped in this build.");
        }
        if (ui::matches("Recoil")) {
            ui::toggle("Collision recoil scale", &mv::recoil_enabled);
            ui::slider("Recoil", &mv::recoil, 0.0f, 3.0f, "%.2fx");
            ui::hint("This is CharacterActor.RecoilSettings.speed, not firearm recoil.");
        }
    });
}

} // namespace il2cpp_base::tabs
