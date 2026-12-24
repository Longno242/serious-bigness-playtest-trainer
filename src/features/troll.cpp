#include "features/troll.hpp"

#include <cmath>
#include <cstring>
#include <vector>

#include "core/logger.hpp"
#include "features/leaderboard_name.hpp"
#include "game/offsets.hpp"
#include "game/runtime.hpp"
#include "il2cpp/helpers.hpp"
#include "unity/unity.hpp"

namespace il2cpp_base::features::troll {
namespace {

il2cpp::Class* player_class = nullptr;
il2cpp::Class* character_class = nullptr;
il2cpp::Method* get_is_local = nullptr;
il2cpp::Method* get_character = nullptr;
il2cpp::Method* get_own_growth = nullptr;
il2cpp::Method* set_ability_locked = nullptr;
il2cpp::Method* begin_fall_ragdoll = nullptr;
il2cpp::Method* set_size_method = nullptr;
il2cpp::Method* set_rest_height_method = nullptr;
il2cpp::Method* motor_impulse = nullptr;
il2cpp::Method* motor_teleport = nullptr;
il2cpp::Method* get_motor_on_character = nullptr;
il2cpp::Method* party_add_xp = nullptr;
il2cpp::Method* party_jump_level = nullptr;
static const char* kOverrideLabels[] = {
    "Player A", "Player B", "Player C", "Player D",
};

void apply_silly_names() {
    leaderboard_name::enabled = true;
    leaderboard_name::rename_other_players = true;
    leaderboard_name::rename_everyone = false;
    static int frame = 0;
    static int name_index = 0;
    if ((frame++ % 180) == 0) {
        name_index = (name_index + 1) % static_cast<int>(sizeof(kOverrideLabels) / sizeof(kOverrideLabels[0]));
        const char* label = kOverrideLabels[name_index];
        strncpy_s(leaderboard_name::everyone_name, label, sizeof(leaderboard_name::everyone_name) - 1);
    }
}

void for_each_remote(const auto& fn) {
    if (!player_class || !get_is_local) {
        return;
    }
    for (void* controller : unity::find_objects(player_class)) {
        if (!controller || !game::alive(controller)) {
            continue;
        }
        if (game::invoke_bool(get_is_local, controller, false)) {
            continue;
        }
        fn(controller);
    }
}

void* character_of(void* controller) {
    if (!controller || !get_character) {
        return nullptr;
    }
    return game::invoke(get_character, controller);
}

void* motor_of(void* controller) {
    void* character = character_of(controller);
    if (!character || !get_motor_on_character) {
        return nullptr;
    }
    return game::invoke(get_motor_on_character, character);
}

void scale_character(void* character, float meters) {
    if (!character || meters <= 0.0f) {
        return;
    }
    game::write_float(character, game::offsets::character::height_field, meters);
    game::write_float(character, game::offsets::character::size_field, meters);
    game::write_float(character, game::offsets::character::rest_height, meters);
    void* args[] = {&meters};
    if (set_size_method) {
        set_size_method->invoke(character, args);
    }
    if (set_rest_height_method) {
        set_rest_height_method->invoke(character, args);
    }
}

void ragdoll_controller(void* controller) {
    void* character = character_of(controller);
    if (!character || !begin_fall_ragdoll) {
        return;
    }
    float fallen = 50.0f;
    void* when = nullptr;
    void* args[] = {&fallen, &when};
    begin_fall_ragdoll->invoke(character, args);
}

void impulse_controller(void* controller) {
    void* motor = motor_of(controller);
    if (!motor || !motor_impulse) {
        return;
    }
    unity::Vector3 force{0.0f, upward_impulse, 0.0f};
    int mode = 0;
    int type = 0;
    bool use_mass = false;
    void* args[] = {&force, &mode, &type, &use_mass};
    motor_impulse->invoke(motor, args);
}

void teleport_to_local(void* controller) {
    void* motor = motor_of(controller);
    if (!motor || !motor_teleport) {
        return;
    }
    unity::Vector3 pos = game::player_position();
    game::Quaternion rot = game::player_rotation();
    unity::Quaternion urot{rot.x, rot.y, rot.z, rot.w};
    void* args[] = {&pos, &urot};
    motor_teleport->invoke(motor, args);
}

void* growth_of(void* controller) {
    if (!controller || !get_own_growth) {
        return nullptr;
    }
    return game::invoke(get_own_growth, controller);
}

void drain_xp(void* controller) {
    void* growth = growth_of(controller);
    void* party = game::party_growth();
    if (!growth || !party || !party_add_xp) {
        return;
    }
    int delta = -std::abs(xp_drain_amount);
    void* args[] = {growth, &delta};
    party_add_xp->invoke(party, args);
}

void jump_level(void* controller, int level) {
    void* growth = growth_of(controller);
    void* party = game::party_growth();
    if (!growth || !party || !party_jump_level) {
        return;
    }
    void* args[] = {growth, &level};
    party_jump_level->invoke(party, args);
}

void lock_abilities(void* controller) {
    if (!set_ability_locked) {
        return;
    }
    bool locked = true;
    for (int ability : {0, 1}) {
        void* args[] = {&ability, &locked};
        set_ability_locked->invoke(controller, args);
    }
}

} // namespace

void install() {
    player_class = game::klass("Assembly-CSharp.dll", "PlayerController", "Kaiju");
    character_class = game::klass("Assembly-CSharp.dll", "CharacterActor", "Kaiju");
    il2cpp::Class* motor_class = game::klass("Gutsy.Core.dll", "CharacterMotor", "Gutsy.Core");
    il2cpp::Class* party = game::klass("Assembly-CSharp.dll", "PartyGrowth", "Kaiju");

    get_is_local = game::method_at(player_class, game::offsets::player::get_is_local, 0);
    get_character = game::method_at(player_class, game::offsets::player::get_character, 0);
    get_own_growth = game::method_at(player_class, game::offsets::player::get_own_growth, 0);
    set_ability_locked = game::method_at(player_class, game::offsets::player::set_ability_locked, 2);

    get_motor_on_character = game::method_at(character_class, game::offsets::character::get_motor, 0);
    set_size_method = game::method_at(character_class, game::offsets::character::set_size, 1);
    set_rest_height_method = game::method_at(character_class, game::offsets::character::set_rest_height, 1);
    begin_fall_ragdoll = game::method_at(character_class, game::offsets::character::begin_fall_ragdoll, 2);
    if (!begin_fall_ragdoll) {
        begin_fall_ragdoll = character_class ? character_class->method("BeginFallRagdoll", 2) : nullptr;
    }

    motor_impulse = game::method_at(motor_class, game::offsets::motor::impulse, 4);
    motor_teleport = game::method_at(motor_class, game::offsets::motor::teleport_to, 2);

    party_add_xp = game::method_at(party, game::offsets::party_growth::add_xp, 2);
    party_jump_level = game::method_at(party, game::offsets::party_growth::jump_to_level_player, 2);

    LOG_INFO("Coop", "remote actions ready party_xp=%s ragdoll=%s", party_add_xp ? "yes" : "no",
             begin_fall_ragdoll ? "yes" : "no");
}

void update() {
    if (silly_names) {
        apply_silly_names();
    }

    if (continuous_tiny) {
        for_each_remote([&](void* controller) {
            if (void* character = character_of(controller)) {
                scale_character(character, prank_scale);
            }
        });
    }

    if (lock_chomp_run) {
        for_each_remote(lock_abilities);
    }
}

void shutdown() {}

int remote_count() {
    int count = 0;
    for_each_remote([&](void*) { ++count; });
    return count;
}

void ragdoll_all_remotes() {
    const int count = remote_count();
    for_each_remote([](void* c) { ragdoll_controller(c); });
    LOG_INFO("Coop", "ragdoll remotes=%d", count);
}

void shrink_all_remotes() {
    for_each_remote([&](void* c) {
        if (void* character = character_of(c)) {
            scale_character(character, prank_scale);
        }
    });
}

void giant_all_remotes() {
    for_each_remote([&](void* c) {
        if (void* character = character_of(c)) {
            scale_character(character, giant_scale);
        }
    });
}

void impulse_all_remotes() {
    for_each_remote([](void* c) { impulse_controller(c); });
}

void teleport_remotes_to_me() {
    for_each_remote([](void* c) { teleport_to_local(c); });
}

void drain_xp_all_remotes() {
    for_each_remote([](void* c) { drain_xp(c); });
}

void reset_level_all_remotes() {
    for_each_remote([](void* c) { jump_level(c, shrink_level); });
}

} // namespace il2cpp_base::features::troll