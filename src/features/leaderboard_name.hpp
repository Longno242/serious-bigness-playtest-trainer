#pragma once

#include <cstddef>

namespace il2cpp_base::features::leaderboard_name {

inline bool enabled = false;
inline bool rename_other_players = false;
inline bool rename_everyone = false;
inline bool use_per_slot_names = false;
inline bool broadcast_to_others = false;
inline bool fill_top_ten_with_self = false;
inline int fill_top_ten_rows = 10;
inline bool push_steam_display_name = false;

inline char custom_name[48] = "Longno";
inline char steam_global_name[48] = "Longno";
inline char everyone_name[48] = "Guest";
inline char slot_names[4][48] = {};

void install();
void update();
void shutdown();

} // namespace il2cpp_base::features::leaderboard_name