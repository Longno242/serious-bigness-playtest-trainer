#pragma once

namespace il2cpp_base::features::player_ctrl {

inline bool god_mode = false;
inline bool no_fall = false;
inline bool speed_enabled = false;
inline float speed = 1.5f;
inline bool jump_enabled = false;
inline float jump = 1.5f;
inline bool super_jump = false;
inline float super_jump_force = 18.0f;
inline bool noclip = false;
inline float noclip_speed = 12.0f;
inline bool fly = false;
inline float fly_speed = 10.0f;
inline bool freeze_player = false;
inline bool unlock_abilities = false;
inline bool instant_interact = false;
inline bool freeze_leash = false;
inline bool gravity_enabled = false;
inline float gravity = 9.81f;
inline bool recoil_enabled = false;
inline float recoil = 1.0f;
inline bool pause_physics = false;

void install();
void update();
void shutdown();

bool ready();

} // namespace il2cpp_base::features::player_ctrl
