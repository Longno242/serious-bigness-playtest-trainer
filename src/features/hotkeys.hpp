#pragma once

namespace il2cpp_base::features::hotkeys {

enum class Action {
    GodMode,
    Speed,
    Jump,
    SuperJump,
    Noclip,
    Fly,
    FreezePlayer,
    GrowthMultiplier,
    PointsMultiplier,
    FreezeTime,
    PauseWorld,
    SavePosition,
    LoadPosition,
    Count
};

void install();
void update();
int bind(Action action);
void set_bind(Action action, int vk);
const char* name(Action action);
const char* key_name(int vk);

} // namespace il2cpp_base::features::hotkeys
