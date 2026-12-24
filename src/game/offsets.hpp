#pragma once

#include <cstdint>

// Dump-backed offsets for Serious Bigness Playtest.
// Source: GameDump 2026-12-23 07:42, GameAssembly stamp 0x6B280F94.
// Field offsets include the IL2CPP object header. Method values are RVAs vs GameAssembly.dll.
// SingletonMonoBehaviour.get_Instance is a generic method with RVA 0x0 in the dump, so that
// accessor still resolves at runtime.
namespace il2cpp_base::game::offsets {

inline constexpr std::uint32_t kGameAssemblyStamp = 0x6B280F94;

namespace object {
inline constexpr std::size_t cached_ptr = 0x10; // UnityEngine.Object.m_CachedPtr
}

namespace player {
inline constexpr std::size_t this_character = 0x20;
inline constexpr std::size_t this_camera = 0x28;
inline constexpr std::size_t config = 0x50;
inline constexpr std::size_t active_orbit = 0x88;
inline constexpr std::size_t interact_preview_completed = 0x109;
inline constexpr std::size_t level_respawn_timer = 0x128;
inline constexpr std::size_t growth = 0x318;
inline constexpr std::size_t own_growth = 0x320;
inline constexpr std::size_t chomp_locked = 0x474;
inline constexpr std::size_t run_locked = 0x475;

inline constexpr std::uint64_t get_local_leader = 0x72E190;
inline constexpr std::uint64_t get_slot = 0x72E600;
inline constexpr std::uint64_t resolve_seat_name = 0x721F70;
inline constexpr std::uint64_t get_is_local = 0x72DD90;
inline constexpr std::uint64_t get_growth = 0x72DBB0;
inline constexpr std::uint64_t get_own_growth = 0x72E4E0;
inline constexpr std::uint64_t get_character = 0x586F70;
inline constexpr std::uint64_t get_hud = 0x587220;
inline constexpr std::uint64_t get_game_camera = 0x586630;
inline constexpr std::uint64_t get_is_interact_held = 0x72DC10;
inline constexpr std::uint64_t update = 0x72C130;
inline constexpr std::uint64_t set_ability_locked = 0x723280;
}

namespace character {
inline constexpr std::size_t motor = 0x20;
inline constexpr std::size_t rest_height = 0x234;
inline constexpr std::size_t height_field = 0x318;
inline constexpr std::size_t size_field = 0x31C;
inline constexpr std::size_t default_movement = 0x148;
inline constexpr std::size_t jump_config = 0x168;
inline constexpr std::size_t ragdoll_settings = 0x468;
inline constexpr std::size_t recoil_settings = 0x488;

inline constexpr std::uint64_t get_motor = 0x586F70;
inline constexpr std::uint64_t get_is_ragdolling = 0x586A70;
inline constexpr std::uint64_t get_height = 0x586720;
inline constexpr std::uint64_t set_size = 0x588010;
inline constexpr std::uint64_t set_rest_height = 0x57A5D0;
inline constexpr std::uint64_t try_start_jump = 0x57FB40;
inline constexpr std::uint64_t cancel_ragdoll = 0x56A3C0;
inline constexpr std::uint64_t begin_fall_ragdoll = 0x569830;
}

namespace movement_speeds {
inline constexpr std::size_t max_walk_speed = 0x10;
}

namespace recoil_settings {
inline constexpr std::size_t speed = 0x1C;
}

namespace ragdoll_settings {
inline constexpr std::size_t fall_height = 0x3C;
}

namespace player_growth {
inline constexpr std::size_t xp = 0x10;
inline constexpr std::size_t level = 0x14;

inline constexpr std::uint64_t get_xp = 0x5A5290;
inline constexpr std::uint64_t get_level = 0x69B170;
inline constexpr std::uint64_t get_size = 0x706330;
}

namespace party_growth {
inline constexpr std::size_t level = 0x38;
inline constexpr std::size_t max_level = 0x3C;
inline constexpr std::size_t pending_level = 0x40;
inline constexpr std::size_t pending_max_level = 0x44;

inline constexpr std::uint64_t get_level = 0x612930;
inline constexpr std::uint64_t get_max_level = 0x5C8640;
inline constexpr std::uint64_t get_pending_max_level = 0x5D4A90;
inline constexpr std::uint64_t add_orb_xp = 0x6F6590;
inline constexpr std::uint64_t add_xp = 0x6F6860;
inline constexpr std::uint64_t try_apply_pending_level_up = 0x6F8E10;
inline constexpr std::uint64_t jump_to_level_player = 0x6F73E0;
inline constexpr std::uint64_t jump_to_level = 0x6F74A0;
inline constexpr std::uint64_t invoke_level_applied = 0x6F72E0;
}

namespace game_manager {
inline constexpr std::size_t tutorial_phase_time = 0x484;
inline constexpr std::size_t party = 0x508;
inline constexpr std::size_t growth = 0x510;
inline constexpr std::size_t session_time = 0x530;
inline constexpr std::size_t session_elapsed = 0x534;
inline constexpr std::size_t full_clear_timer = 0x564;

inline constexpr std::uint64_t get_run_time_remaining = 0x65C550;
inline constexpr std::uint64_t get_growth = 0x7A3D30;
inline constexpr std::uint64_t get_session_elapsed = 0x65C580;
}

namespace progression {
inline constexpr std::size_t owned_cosmetics_field = 0x28;
inline constexpr std::size_t toppled_props_field = 0x30;
inline constexpr std::size_t catalog_field = 0x40;

inline constexpr std::uint64_t get_earned_coins = 0x5CC580;
inline constexpr std::uint64_t get_banked_coins = 0x5CC510;
inline constexpr std::uint64_t add_earned_coins = 0x5C8B40;
inline constexpr std::uint64_t add_banked_coins = 0x5C8A40;
inline constexpr std::uint64_t debug_add_banked_coins = 0x5C9FF0;
inline constexpr std::uint64_t get_spendable_stars = 0x5CC920;
inline constexpr std::uint64_t get_stars_spent = 0x5CC9D0;
inline constexpr std::uint64_t has_star = 0x5CA370;
inline constexpr std::uint64_t owns_cosmetic = 0x5CAD30;
inline constexpr std::uint64_t try_buy_cosmetic = 0x5CBA00;
inline constexpr std::uint64_t has_toppled_prop = 0x5CA400;
inline constexpr std::uint64_t store_toppled_props = 0x5CB950;
inline constexpr std::uint64_t save_now = 0x5CB490;
inline constexpr std::uint64_t prop_catalog_instance = 0x6D2B10;
}

namespace pickup {
inline constexpr std::uint64_t get_local_coins_collected = 0x705130;
}

namespace world_scale {
inline constexpr std::size_t min_dynamic_size = 0x20;
inline constexpr std::size_t max_dynamic_size = 0x24;
inline constexpr std::size_t large_dynamic_size = 0x28;
inline constexpr std::size_t vanish_size = 0x2C;
inline constexpr std::size_t canonical_size = 0x30;
inline constexpr std::size_t level = 0x34;
inline constexpr std::size_t pending_level = 0x38;
inline constexpr std::size_t max_level_field = 0x3C;

inline constexpr std::uint64_t get_level = 0x612910;
inline constexpr std::uint64_t get_max_level = 0x5C8640;
inline constexpr std::uint64_t get_world_scale = 0x62DD20;
inline constexpr std::uint64_t get_canonical_size = 0x62DCD0;
}

namespace player_config {
inline constexpr std::size_t movement = 0x18;
}

namespace movement_settings {
inline constexpr std::size_t level = 0x10;
inline constexpr std::size_t overworld = 0x18;
}

namespace jump_config {
inline constexpr std::size_t min_jump_height = 0x18;
inline constexpr std::size_t max_jump_height = 0x1C;
}

namespace motor {
inline constexpr std::size_t gravity_magnitude = 0x18C;

inline constexpr std::uint64_t get_pivot_position = 0x74AAE0;
inline constexpr std::uint64_t get_rigidbody = 0x586F70;
inline constexpr std::uint64_t get_collider = 0x586630;
inline constexpr std::uint64_t pause_physics = 0x19D5DA0;
inline constexpr std::uint64_t resume_physics = 0x19D65A0;
inline constexpr std::uint64_t set_gravity = 0x19D7280;
inline constexpr std::uint64_t impulse = 0x19D58A0;
inline constexpr std::uint64_t teleport_to = 0x19D7550;
}

namespace time_system {
inline constexpr std::uint64_t update = 0x19F8CB0;
}

namespace screen_shake {
inline constexpr std::uint64_t play_one_shot = 0x19F6FE0;
inline constexpr std::uint64_t start_looping = 0x19F6FF0;
inline constexpr std::uint64_t late_update = 0x19F6840;
}

namespace orbit_config {
inline constexpr std::size_t field_of_view = 0x18;
}

namespace atmosphere {
inline constexpr std::uint64_t set_saturation_override = 0x64A8D0;
inline constexpr std::uint64_t clear_saturation_override = 0x646C30;
}

namespace saturation_settings {
inline constexpr std::size_t enabled = 0x10;
inline constexpr std::size_t saturation_min = 0x18;
inline constexpr std::size_t saturation_max = 0x1C;
inline constexpr std::size_t saturation_start = 0x28;
inline constexpr std::size_t saturation_end = 0x2C;
inline constexpr std::uint64_t ctor = 0x667E90;
}

namespace unity {
inline constexpr std::uint64_t find_objects_by_type = 0x2A9E700;
inline constexpr std::uint64_t object_get_name = 0x2AA0300;
inline constexpr std::uint64_t component_get_transform = 0x2A94B00;
inline constexpr std::uint64_t component_get_game_object = 0x2A94A20;
inline constexpr std::uint64_t transform_get_position = 0x2AAD670;
inline constexpr std::uint64_t transform_set_position = 0x2AAE1A0;
inline constexpr std::uint64_t transform_get_forward = 0x2AACE90;
inline constexpr std::uint64_t transform_get_right = 0x2AAD710;
inline constexpr std::uint64_t transform_get_up = 0x2AAD910;
inline constexpr std::uint64_t transform_get_rotation = 0x2AAD880;
inline constexpr std::uint64_t transform_set_rotation = 0x2AAE280;
inline constexpr std::uint64_t camera_get_main = 0x2A44230;
inline constexpr std::uint64_t camera_get_field_of_view = 0x2A440B0;
inline constexpr std::uint64_t camera_set_field_of_view = 0x2A455D0;
inline constexpr std::uint64_t camera_world_to_screen_point = 0x2A431E0;
inline constexpr std::uint64_t screen_get_width = 0x2A576C0;
inline constexpr std::uint64_t screen_get_height = 0x2A57590;
inline constexpr std::uint64_t application_get_product_name = 0x2A3CA70;
inline constexpr std::uint64_t application_get_unity_version_maj = 0x2A3CDF0;
inline constexpr std::uint64_t application_get_target_frame_rate = 0x2A3CCA0;
inline constexpr std::uint64_t application_set_target_frame_rate = 0x2A3D2C0;
inline constexpr std::uint64_t quality_get_vsync = 0x2A6F590;
inline constexpr std::uint64_t quality_set_vsync = 0x2A6F8B0;
inline constexpr std::uint64_t time_get_time_scale = 0x2AA9D60;
inline constexpr std::uint64_t time_set_time_scale = 0x2AA9E90;
inline constexpr std::uint64_t time_get_unscaled_delta_time = 0x2AA9DF0;
inline constexpr std::uint64_t time_get_delta_time = 0x2AA9AD0;
inline constexpr std::uint64_t physics_get_gravity = 0x2B54B60;
inline constexpr std::uint64_t rigidbody_get_linear_velocity = 0x2B55DA0;
inline constexpr std::uint64_t rigidbody_set_linear_velocity = 0x2B569B0;
inline constexpr std::uint64_t rigidbody_get_is_kinematic = 0x2B55CD0;
inline constexpr std::uint64_t rigidbody_set_is_kinematic = 0x2B567F0;
inline constexpr std::uint64_t rigidbody_set_detect_collisions = 0x2B56640;
inline constexpr std::uint64_t rigidbody_get_use_gravity = 0x2B56110;
inline constexpr std::uint64_t rigidbody_set_use_gravity = 0x2B56EF0;
inline constexpr std::uint64_t collider_get_enabled = 0x2B4BDB0;
inline constexpr std::uint64_t collider_set_enabled = 0x2B4C1C0;
inline constexpr std::uint64_t render_get_fog = 0x2A6FFC0;
inline constexpr std::uint64_t render_set_fog = 0x2A704C0;
inline constexpr std::uint64_t render_get_ambient_sky = 0x2A6FE40;
inline constexpr std::uint64_t render_set_ambient_sky = 0x2A70300;
inline constexpr std::uint64_t render_get_ambient_equator = 0x2A6FCA0;
inline constexpr std::uint64_t render_set_ambient_equator = 0x2A70200;
inline constexpr std::uint64_t render_get_ambient_ground = 0x2A6FD20;
inline constexpr std::uint64_t render_set_ambient_ground = 0x2A70280;
inline constexpr std::uint64_t cursor_get_lock_state = 0x2A83920;
inline constexpr std::uint64_t cursor_set_lock_state = 0x2A83950;
inline constexpr std::uint64_t cursor_set_visible = 0x2A83990;
}

} // namespace il2cpp_base::game::offsets
