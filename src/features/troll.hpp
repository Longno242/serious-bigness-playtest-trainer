#pragma once

namespace il2cpp_base::features::troll {

inline bool silly_names = false;
inline bool continuous_tiny = false;
inline bool lock_chomp_run = false;
inline float prank_scale = 0.15f;
inline float giant_scale = 80.0f;
inline float upward_impulse = 120.0f;
inline int xp_drain_amount = 5000;
inline int shrink_level = 1;

void install();
void update();
void shutdown();

void ragdoll_all_remotes();
void shrink_all_remotes();
void giant_all_remotes();
void impulse_all_remotes();
void teleport_remotes_to_me();
void drain_xp_all_remotes();
void reset_level_all_remotes();

int remote_count();

} // namespace il2cpp_base::features::troll