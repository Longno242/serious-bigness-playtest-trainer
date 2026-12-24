#pragma once

namespace il2cpp_base::features::time_ctrl {

inline bool speed_enabled = false;
inline float speed = 1.0f;
inline bool slow_motion = false;
inline float slow_scale = 0.35f;
inline bool fast_forward = false;
inline float fast_scale = 2.5f;
inline bool freeze_time = false;
inline bool pause_world = false;
inline bool freeze_timers = false;

void install();
void update();
void shutdown();

bool override_active();
float desired_scale();
struct Reading {
    bool ready = false;
    float session_time = 0.0f;
    float session_elapsed = 0.0f;
    float run_remaining = 0.0f;
};

Reading reading();

float session_time();
float session_elapsed();
float run_remaining();
bool ready();

} // namespace il2cpp_base::features::time_ctrl
