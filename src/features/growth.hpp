#pragma once

namespace il2cpp_base::features::growth {

inline bool multiplier_enabled = false;
inline float multiplier = 2.0f;
inline bool freeze = false;
inline bool lock_enabled = false;
inline bool unlimited_levels = false;
inline bool force_height_enabled = false;
inline bool sync_hud_all_regions = false;
inline bool extend_past_progression_cap = true;
inline float progression_cap_meters = 100.0f;
inline int unlocked_level_cap = 2'000'000'000;
inline int lock_level = 1;
inline int custom_level = 1;
inline int add_xp_amount = 100;
inline float forced_size = 500.0f;

void install();
void update();
void shutdown();

void apply_pending();
void jump_to_max();
void jump_to_custom();
void add_xp();
void add_xp_and_apply();

struct Reading {
    bool ready = false;
    int level = 0;
    int xp = 0;
    int max_level = 0;
    float size = 0.0f;
    float height = 0.0f;
};

// Cached on the Unity main thread. The menu draws from this.
Reading reading();

int level();
int xp();
int max_level();
float size();
float height();
bool ready();

} // namespace il2cpp_base::features::growth
