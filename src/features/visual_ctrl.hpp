#pragma once

namespace il2cpp_base::features::visual_ctrl {

inline bool fov_enabled = false;
inline float fov = 70.0f;
inline bool zoom_enabled = false;
inline float zoom = 1.0f;
inline bool no_shake = false;
inline bool saturation_enabled = false;
inline float saturation = 1.0f;
inline bool brightness_enabled = false;
inline float brightness = 1.0f;

void install();
void update();
void shutdown();

} // namespace il2cpp_base::features::visual_ctrl
