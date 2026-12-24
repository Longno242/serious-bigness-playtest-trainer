#include "features/hotkeys.hpp"

#include <Windows.h>

#include "features/growth.hpp"
#include "features/player_ctrl.hpp"
#include "features/points.hpp"
#include "features/teleport.hpp"
#include "features/time_ctrl.hpp"
#include "ui/overlay.hpp"

namespace il2cpp_base::features::hotkeys {
namespace {

int binds[static_cast<int>(Action::Count)] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, VK_F6, VK_F7,
};
bool was_down[static_cast<int>(Action::Count)]{};

void toggle_action(Action action) {
    switch (action) {
    case Action::GodMode: player_ctrl::god_mode = !player_ctrl::god_mode; break;
    case Action::Speed: player_ctrl::speed_enabled = !player_ctrl::speed_enabled; break;
    case Action::Jump: player_ctrl::jump_enabled = !player_ctrl::jump_enabled; break;
    case Action::SuperJump: player_ctrl::super_jump = !player_ctrl::super_jump; break;
    case Action::Noclip: player_ctrl::noclip = !player_ctrl::noclip; break;
    case Action::Fly: player_ctrl::fly = !player_ctrl::fly; break;
    case Action::FreezePlayer: player_ctrl::freeze_player = !player_ctrl::freeze_player; break;
    case Action::GrowthMultiplier: growth::multiplier_enabled = !growth::multiplier_enabled; break;
    case Action::PointsMultiplier: points::multiplier_enabled = !points::multiplier_enabled; break;
    case Action::FreezeTime: time_ctrl::freeze_time = !time_ctrl::freeze_time; break;
    case Action::PauseWorld: time_ctrl::pause_world = !time_ctrl::pause_world; break;
    case Action::SavePosition: teleport::save(); break;
    case Action::LoadPosition: teleport::load(); break;
    default: break;
    }
}

} // namespace

void install() {}

void update() {
    if (ui::overlay::menu_open()) {
        return;
    }
    for (int i = 0; i < static_cast<int>(Action::Count); ++i) {
        const int vk = binds[i];
        if (vk <= 0) {
            was_down[i] = false;
            continue;
        }
        const bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
        if (down && !was_down[i]) {
            toggle_action(static_cast<Action>(i));
        }
        was_down[i] = down;
    }
}

int bind(Action action) {
    return binds[static_cast<int>(action)];
}

void set_bind(Action action, int vk) {
    binds[static_cast<int>(action)] = vk;
}

const char* name(Action action) {
    switch (action) {
    case Action::GodMode: return "Ragdoll immunity";
    case Action::Speed: return "Movement speed";
    case Action::Jump: return "Jump height";
    case Action::SuperJump: return "Super jump";
    case Action::Noclip: return "No clip";
    case Action::Fly: return "Fly mode";
    case Action::FreezePlayer: return "Freeze player";
    case Action::GrowthMultiplier: return "Growth multiplier";
    case Action::PointsMultiplier: return "Points multiplier";
    case Action::FreezeTime: return "Freeze time";
    case Action::PauseWorld: return "Pause world";
    case Action::SavePosition: return "Save position";
    case Action::LoadPosition: return "Load position";
    default: return "Unknown";
    }
}

const char* key_name(int vk) {
    static char buf[32];
    if (vk <= 0) {
        return "None";
    }
    UINT scan = MapVirtualKeyW(static_cast<UINT>(vk), MAPVK_VK_TO_VSC);
    LONG lparam = static_cast<LONG>(scan << 16);
    if (GetKeyNameTextA(lparam, buf, sizeof(buf)) > 0) {
        return buf;
    }
    buf[0] = static_cast<char>(vk);
    buf[1] = 0;
    return buf;
}

} // namespace il2cpp_base::features::hotkeys
