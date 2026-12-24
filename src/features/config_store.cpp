#include "features/config_store.hpp"

#include <Windows.h>

#include <filesystem>
#include <fstream>
#include <cstring>
#include <sstream>
#include <string>
#include <unordered_map>

#include "config.hpp"
#include "core/logger.hpp"
#include "features/catalog.hpp"
#include "features/growth.hpp"
#include "features/hotkeys.hpp"
#include "features/leaderboard_name.hpp"
#include "features/online_join.hpp"
#include "features/player_ctrl.hpp"
#include "features/points.hpp"
#include "features/time_ctrl.hpp"
#include "features/troll.hpp"
#include "features/visual_ctrl.hpp"
#include "features/world.hpp"

namespace il2cpp_base::features::config_store {
namespace {

std::filesystem::path config_path() {
    wchar_t module_path[MAX_PATH]{};
    GetModuleFileNameW(GetModuleHandleW(nullptr), module_path, MAX_PATH);
    return std::filesystem::path(module_path).parent_path() / config::kConfigFileName;
}

void write_bool(std::ostream& out, const char* key, bool value) {
    out << key << '=' << (value ? 1 : 0) << '\n';
}
void write_int(std::ostream& out, const char* key, int value) {
    out << key << '=' << value << '\n';
}
void write_float(std::ostream& out, const char* key, float value) {
    out << key << '=' << value << '\n';
}

bool as_bool(const std::unordered_map<std::string, std::string>& map, const char* key, bool fallback) {
    const auto it = map.find(key);
    return it == map.end() ? fallback : it->second != "0";
}
int as_int(const std::unordered_map<std::string, std::string>& map, const char* key, int fallback) {
    const auto it = map.find(key);
    return it == map.end() ? fallback : std::atoi(it->second.c_str());
}
float as_float(const std::unordered_map<std::string, std::string>& map, const char* key, float fallback) {
    const auto it = map.find(key);
    return it == map.end() ? fallback : static_cast<float>(std::atof(it->second.c_str()));
}

} // namespace

void install() {
    load();
}

void save() {
    std::ofstream out(config_path());
    if (!out) {
        LOG_WARN("Config", "could not write %s", config_path().string().c_str());
        return;
    }
    write_bool(out, "growth.multiplier_enabled", growth::multiplier_enabled);
    write_float(out, "growth.multiplier", growth::multiplier);
    write_bool(out, "growth.freeze", growth::freeze);
    write_bool(out, "growth.lock", growth::lock_enabled);
    write_int(out, "growth.lock_level", growth::lock_level);
    write_int(out, "growth.custom_level", growth::custom_level);
    write_int(out, "growth.add_xp", growth::add_xp_amount);
    write_bool(out, "growth.unlimited_levels", growth::unlimited_levels);
    write_bool(out, "growth.force_height", growth::force_height_enabled);
    write_float(out, "growth.forced_size", growth::forced_size);
    write_bool(out, "growth.sync_hud_regions", growth::sync_hud_all_regions);
    write_bool(out, "growth.extend_cap", growth::extend_past_progression_cap);
    write_float(out, "growth.progression_cap_m", growth::progression_cap_meters);
    write_int(out, "growth.level_cap", growth::unlocked_level_cap);

    write_bool(out, "points.multiplier_enabled", points::multiplier_enabled);
    write_float(out, "points.multiplier", points::multiplier);
    write_bool(out, "points.infinite", points::infinite);
    write_bool(out, "points.lock", points::lock_enabled);
    write_int(out, "points.lock_amount", points::lock_amount);
    write_int(out, "points.add_amount", points::add_amount);
    write_bool(out, "points.infinite_stars", points::infinite_stars);
    write_bool(out, "points.stars_lock", points::stars_lock_enabled);
    write_int(out, "points.stars_lock_amount", points::stars_lock_amount);

    write_bool(out, "catalog.unlock_all", catalog::unlock_all);
    write_bool(out, "catalog.unlock_dress_up", catalog::unlock_dress_up);
    write_bool(out, "catalog.free_purchases", catalog::free_purchases);

    write_bool(out, "troll.silly_names", troll::silly_names);
    write_bool(out, "troll.continuous_tiny", troll::continuous_tiny);
    write_bool(out, "troll.lock_abilities", troll::lock_chomp_run);
    write_float(out, "troll.prank_scale", troll::prank_scale);
    write_float(out, "troll.giant_scale", troll::giant_scale);
    write_float(out, "troll.upward_impulse", troll::upward_impulse);
    write_int(out, "troll.xp_drain", troll::xp_drain_amount);
    write_int(out, "troll.shrink_level", troll::shrink_level);

    write_bool(out, "online.bypass_friends", online_join::bypass_friend_checks);
    out << "online.lobby_id=" << online_join::lobby_id << '\n';
    out << "online.user_id=" << online_join::product_user_id << '\n';
    out << "online.connect=" << online_join::connect_token << '\n';

    write_bool(out, "time.speed_enabled", time_ctrl::speed_enabled);
    write_float(out, "time.speed", time_ctrl::speed);
    write_bool(out, "time.slow", time_ctrl::slow_motion);
    write_float(out, "time.slow_scale", time_ctrl::slow_scale);
    write_bool(out, "time.fast", time_ctrl::fast_forward);
    write_float(out, "time.fast_scale", time_ctrl::fast_scale);
    write_bool(out, "time.freeze", time_ctrl::freeze_time);
    write_bool(out, "time.pause", time_ctrl::pause_world);
    write_bool(out, "time.freeze_timers", time_ctrl::freeze_timers);

    write_bool(out, "player.god", player_ctrl::god_mode);
    write_bool(out, "player.no_fall", player_ctrl::no_fall);
    write_bool(out, "player.speed_enabled", player_ctrl::speed_enabled);
    write_float(out, "player.speed", player_ctrl::speed);
    write_bool(out, "player.jump_enabled", player_ctrl::jump_enabled);
    write_float(out, "player.jump", player_ctrl::jump);
    write_bool(out, "player.super_jump", player_ctrl::super_jump);
    write_float(out, "player.super_jump_force", player_ctrl::super_jump_force);
    write_bool(out, "player.noclip", player_ctrl::noclip);
    write_float(out, "player.noclip_speed", player_ctrl::noclip_speed);
    write_bool(out, "player.fly", player_ctrl::fly);
    write_float(out, "player.fly_speed", player_ctrl::fly_speed);
    write_bool(out, "player.freeze", player_ctrl::freeze_player);
    write_bool(out, "player.unlock", player_ctrl::unlock_abilities);
    write_bool(out, "player.instant_interact", player_ctrl::instant_interact);
    write_bool(out, "player.freeze_leash", player_ctrl::freeze_leash);
    write_bool(out, "player.gravity_enabled", player_ctrl::gravity_enabled);
    write_float(out, "player.gravity", player_ctrl::gravity);
    write_bool(out, "player.recoil_enabled", player_ctrl::recoil_enabled);
    write_float(out, "player.recoil", player_ctrl::recoil);

    write_bool(out, "visual.fov_enabled", visual_ctrl::fov_enabled);
    write_float(out, "visual.fov", visual_ctrl::fov);
    write_bool(out, "visual.zoom_enabled", visual_ctrl::zoom_enabled);
    write_float(out, "visual.zoom", visual_ctrl::zoom);
    write_bool(out, "visual.no_shake", visual_ctrl::no_shake);
    write_bool(out, "visual.saturation_enabled", visual_ctrl::saturation_enabled);
    write_float(out, "visual.saturation", visual_ctrl::saturation);
    write_bool(out, "visual.brightness_enabled", visual_ctrl::brightness_enabled);
    write_float(out, "visual.brightness", visual_ctrl::brightness);
    write_bool(out, "world.no_fog", world::no_fog);

    write_bool(out, "leaderboard.enabled", leaderboard_name::enabled);
    write_bool(out, "leaderboard.rename_others", leaderboard_name::rename_other_players);
    write_bool(out, "leaderboard.rename_everyone", leaderboard_name::rename_everyone);
    write_bool(out, "leaderboard.broadcast", leaderboard_name::broadcast_to_others);
    write_bool(out, "leaderboard.per_slot", leaderboard_name::use_per_slot_names);
    write_bool(out, "leaderboard.fill_top10", leaderboard_name::fill_top_ten_with_self);
    write_bool(out, "leaderboard.steam_global", leaderboard_name::push_steam_display_name);
    write_int(out, "leaderboard.fill_rows", leaderboard_name::fill_top_ten_rows);
    out << "leaderboard.name=" << leaderboard_name::custom_name << '\n';
    out << "leaderboard.steam_name=" << leaderboard_name::steam_global_name << '\n';
    out << "leaderboard.everyone=" << leaderboard_name::everyone_name << '\n';
    for (int i = 0; i < 4; ++i) {
        out << "leaderboard.slot" << i << '=' << leaderboard_name::slot_names[i] << '\n';
    }

    for (int i = 0; i < static_cast<int>(hotkeys::Action::Count); ++i) {
        const auto action = static_cast<hotkeys::Action>(i);
        write_int(out, ("hotkey." + std::to_string(i)).c_str(), hotkeys::bind(action));
    }
    LOG_INFO("Config", "saved %s", config_path().string().c_str());
}

void load() {
    std::ifstream in(config_path());
    if (!in) {
        return;
    }
    std::unordered_map<std::string, std::string> map;
    std::string line;
    while (std::getline(in, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        map[line.substr(0, eq)] = line.substr(eq + 1);
    }

    growth::multiplier_enabled = as_bool(map, "growth.multiplier_enabled", growth::multiplier_enabled);
    growth::multiplier = as_float(map, "growth.multiplier", growth::multiplier);
    growth::freeze = as_bool(map, "growth.freeze", growth::freeze);
    growth::lock_enabled = as_bool(map, "growth.lock", growth::lock_enabled);
    growth::lock_level = as_int(map, "growth.lock_level", growth::lock_level);
    growth::custom_level = as_int(map, "growth.custom_level", growth::custom_level);
    growth::add_xp_amount = as_int(map, "growth.add_xp", growth::add_xp_amount);
    growth::unlimited_levels = as_bool(map, "growth.unlimited_levels", growth::unlimited_levels);
    growth::force_height_enabled = as_bool(map, "growth.force_height", growth::force_height_enabled);
    growth::forced_size = as_float(map, "growth.forced_size", growth::forced_size);
    growth::sync_hud_all_regions = as_bool(map, "growth.sync_hud_regions", growth::sync_hud_all_regions);
    growth::extend_past_progression_cap = as_bool(map, "growth.extend_cap", growth::extend_past_progression_cap);
    growth::progression_cap_meters = as_float(map, "growth.progression_cap_m", growth::progression_cap_meters);
    growth::unlocked_level_cap = as_int(map, "growth.level_cap", growth::unlocked_level_cap);

    points::multiplier_enabled = as_bool(map, "points.multiplier_enabled", points::multiplier_enabled);
    points::multiplier = as_float(map, "points.multiplier", points::multiplier);
    points::infinite = as_bool(map, "points.infinite", points::infinite);
    points::lock_enabled = as_bool(map, "points.lock", points::lock_enabled);
    points::lock_amount = as_int(map, "points.lock_amount", points::lock_amount);
    points::add_amount = as_int(map, "points.add_amount", points::add_amount);
    points::infinite_stars = as_bool(map, "points.infinite_stars", points::infinite_stars);
    points::stars_lock_enabled = as_bool(map, "points.stars_lock", points::stars_lock_enabled);
    points::stars_lock_amount = as_int(map, "points.stars_lock_amount", points::stars_lock_amount);

    catalog::unlock_all = as_bool(map, "catalog.unlock_all", catalog::unlock_all);
    catalog::unlock_dress_up = as_bool(map, "catalog.unlock_dress_up", catalog::unlock_dress_up);
    catalog::free_purchases = as_bool(map, "catalog.free_purchases", catalog::free_purchases);

    troll::silly_names = as_bool(map, "troll.silly_names", troll::silly_names);
    troll::continuous_tiny = as_bool(map, "troll.continuous_tiny", troll::continuous_tiny);
    troll::lock_chomp_run = as_bool(map, "troll.lock_abilities", troll::lock_chomp_run);
    troll::prank_scale = as_float(map, "troll.prank_scale", troll::prank_scale);
    troll::giant_scale = as_float(map, "troll.giant_scale", troll::giant_scale);
    troll::upward_impulse = as_float(map, "troll.upward_impulse", troll::upward_impulse);
    if (map.find("troll.upward_impulse") == map.end()) {
        troll::upward_impulse = as_float(map, "troll.yeet_force", troll::upward_impulse);
    }
    troll::xp_drain_amount = as_int(map, "troll.xp_drain", troll::xp_drain_amount);
    troll::shrink_level = as_int(map, "troll.shrink_level", troll::shrink_level);

    online_join::bypass_friend_checks =
        as_bool(map, "online.bypass_friends", online_join::bypass_friend_checks);
    if (const auto it = map.find("online.lobby_id"); it != map.end()) {
        strncpy_s(online_join::lobby_id, it->second.c_str(), sizeof(online_join::lobby_id) - 1);
    }
    if (const auto it = map.find("online.user_id"); it != map.end()) {
        strncpy_s(online_join::product_user_id, it->second.c_str(), sizeof(online_join::product_user_id) - 1);
    }
    if (const auto it = map.find("online.connect"); it != map.end()) {
        strncpy_s(online_join::connect_token, it->second.c_str(), sizeof(online_join::connect_token) - 1);
    }

    time_ctrl::speed_enabled = as_bool(map, "time.speed_enabled", time_ctrl::speed_enabled);
    time_ctrl::speed = as_float(map, "time.speed", time_ctrl::speed);
    time_ctrl::slow_motion = as_bool(map, "time.slow", time_ctrl::slow_motion);
    time_ctrl::slow_scale = as_float(map, "time.slow_scale", time_ctrl::slow_scale);
    time_ctrl::fast_forward = as_bool(map, "time.fast", time_ctrl::fast_forward);
    time_ctrl::fast_scale = as_float(map, "time.fast_scale", time_ctrl::fast_scale);
    time_ctrl::freeze_time = as_bool(map, "time.freeze", time_ctrl::freeze_time);
    time_ctrl::pause_world = as_bool(map, "time.pause", time_ctrl::pause_world);
    time_ctrl::freeze_timers = as_bool(map, "time.freeze_timers", time_ctrl::freeze_timers);

    player_ctrl::god_mode = as_bool(map, "player.god", player_ctrl::god_mode);
    player_ctrl::no_fall = as_bool(map, "player.no_fall", player_ctrl::no_fall);
    player_ctrl::speed_enabled = as_bool(map, "player.speed_enabled", player_ctrl::speed_enabled);
    player_ctrl::speed = as_float(map, "player.speed", player_ctrl::speed);
    player_ctrl::jump_enabled = as_bool(map, "player.jump_enabled", player_ctrl::jump_enabled);
    player_ctrl::jump = as_float(map, "player.jump", player_ctrl::jump);
    player_ctrl::super_jump = as_bool(map, "player.super_jump", player_ctrl::super_jump);
    player_ctrl::super_jump_force = as_float(map, "player.super_jump_force", player_ctrl::super_jump_force);
    player_ctrl::noclip = as_bool(map, "player.noclip", player_ctrl::noclip);
    player_ctrl::noclip_speed = as_float(map, "player.noclip_speed", player_ctrl::noclip_speed);
    player_ctrl::fly = as_bool(map, "player.fly", player_ctrl::fly);
    player_ctrl::fly_speed = as_float(map, "player.fly_speed", player_ctrl::fly_speed);
    player_ctrl::freeze_player = as_bool(map, "player.freeze", player_ctrl::freeze_player);
    player_ctrl::unlock_abilities = as_bool(map, "player.unlock", player_ctrl::unlock_abilities);
    player_ctrl::instant_interact = as_bool(map, "player.instant_interact", player_ctrl::instant_interact);
    player_ctrl::freeze_leash = as_bool(map, "player.freeze_leash", player_ctrl::freeze_leash);
    player_ctrl::gravity_enabled = as_bool(map, "player.gravity_enabled", player_ctrl::gravity_enabled);
    player_ctrl::gravity = as_float(map, "player.gravity", player_ctrl::gravity);
    player_ctrl::recoil_enabled = as_bool(map, "player.recoil_enabled", player_ctrl::recoil_enabled);
    player_ctrl::recoil = as_float(map, "player.recoil", player_ctrl::recoil);

    visual_ctrl::fov_enabled = as_bool(map, "visual.fov_enabled", visual_ctrl::fov_enabled);
    visual_ctrl::fov = as_float(map, "visual.fov", visual_ctrl::fov);
    visual_ctrl::zoom_enabled = as_bool(map, "visual.zoom_enabled", visual_ctrl::zoom_enabled);
    visual_ctrl::zoom = as_float(map, "visual.zoom", visual_ctrl::zoom);
    visual_ctrl::no_shake = as_bool(map, "visual.no_shake", visual_ctrl::no_shake);
    visual_ctrl::saturation_enabled = as_bool(map, "visual.saturation_enabled", visual_ctrl::saturation_enabled);
    visual_ctrl::saturation = as_float(map, "visual.saturation", visual_ctrl::saturation);
    visual_ctrl::brightness_enabled = as_bool(map, "visual.brightness_enabled", visual_ctrl::brightness_enabled);
    visual_ctrl::brightness = as_float(map, "visual.brightness", visual_ctrl::brightness);
    world::no_fog = as_bool(map, "world.no_fog", world::no_fog);

    leaderboard_name::enabled = as_bool(map, "leaderboard.enabled", leaderboard_name::enabled);
    leaderboard_name::rename_other_players =
        as_bool(map, "leaderboard.rename_others", leaderboard_name::rename_other_players);
    leaderboard_name::rename_everyone =
        as_bool(map, "leaderboard.rename_everyone", leaderboard_name::rename_everyone);
    leaderboard_name::broadcast_to_others =
        as_bool(map, "leaderboard.broadcast", leaderboard_name::broadcast_to_others);
    leaderboard_name::use_per_slot_names =
        as_bool(map, "leaderboard.per_slot", leaderboard_name::use_per_slot_names);
    leaderboard_name::fill_top_ten_with_self =
        as_bool(map, "leaderboard.fill_top10", leaderboard_name::fill_top_ten_with_self);
    leaderboard_name::fill_top_ten_rows = as_int(map, "leaderboard.fill_rows", leaderboard_name::fill_top_ten_rows);
    leaderboard_name::push_steam_display_name =
        as_bool(map, "leaderboard.steam_global", leaderboard_name::push_steam_display_name);
    if (const auto it = map.find("leaderboard.name"); it != map.end() && !it->second.empty()) {
        strncpy_s(leaderboard_name::custom_name, it->second.c_str(), sizeof(leaderboard_name::custom_name) - 1);
    }
    if (const auto it = map.find("leaderboard.steam_name"); it != map.end() && !it->second.empty()) {
        strncpy_s(leaderboard_name::steam_global_name, it->second.c_str(),
                  sizeof(leaderboard_name::steam_global_name) - 1);
    }
    if (const auto it = map.find("leaderboard.everyone"); it != map.end() && !it->second.empty()) {
        strncpy_s(leaderboard_name::everyone_name, it->second.c_str(), sizeof(leaderboard_name::everyone_name) - 1);
    }
    for (int i = 0; i < 4; ++i) {
        const std::string key = "leaderboard.slot" + std::to_string(i);
        if (const auto it = map.find(key); it != map.end()) {
            strncpy_s(leaderboard_name::slot_names[i], it->second.c_str(),
                      sizeof(leaderboard_name::slot_names[i]) - 1);
        }
    }

    for (int i = 0; i < static_cast<int>(hotkeys::Action::Count); ++i) {
        const std::string key = "hotkey." + std::to_string(i);
        if (map.contains(key)) {
            hotkeys::set_bind(static_cast<hotkeys::Action>(i), as_int(map, key.c_str(), 0));
        }
    }
    LOG_INFO("Config", "loaded %s", config_path().string().c_str());
}

void apply_preset(int preset) {
    growth::multiplier_enabled = false;
    points::multiplier_enabled = false;
    time_ctrl::speed_enabled = false;
    time_ctrl::slow_motion = false;
    time_ctrl::fast_forward = false;
    time_ctrl::freeze_time = false;
    time_ctrl::pause_world = false;
    player_ctrl::speed_enabled = false;
    player_ctrl::jump_enabled = false;
    player_ctrl::god_mode = false;
    visual_ctrl::fov_enabled = false;
    visual_ctrl::no_shake = false;

    if (preset == 1) { // Movement
        player_ctrl::speed_enabled = true;
        player_ctrl::speed = 2.0f;
        player_ctrl::jump_enabled = true;
        player_ctrl::jump = 1.5f;
    } else if (preset == 2) { // Growth
        growth::multiplier_enabled = true;
        growth::multiplier = 5.0f;
        points::multiplier_enabled = true;
        points::multiplier = 5.0f;
    } else if (preset == 3) { // Cinematic
        visual_ctrl::fov_enabled = true;
        visual_ctrl::fov = 60.0f;
        visual_ctrl::no_shake = true;
        time_ctrl::slow_motion = true;
        time_ctrl::slow_scale = 0.4f;
    }
}

const char* path() {
    static std::string cached;
    cached = config_path().string();
    return cached.c_str();
}

} // namespace il2cpp_base::features::config_store
