#include "features/growth.hpp"

#include <algorithm>
#include <cmath>
#include <climits>
#include <mutex>
#include <string>

#include "core/hooks.hpp"
#include "core/logger.hpp"
#include "game/offsets.hpp"
#include "game/runtime.hpp"
#include "il2cpp/helpers.hpp"
#include "unity/unity.hpp"

namespace il2cpp_base::features::growth {
namespace {

using add_xp_fn = void (*)(void* self, void* player, int delta, const void* method);
using add_orb_fn = void (*)(void* self, void* player, float orb, const void* method);
using get_max_level_fn = int (*)(void* self, const void* method);
using get_float_fn = float (*)(void* self, const void* method);

add_xp_fn original_add_xp = nullptr;
add_orb_fn original_add_orb = nullptr;
get_max_level_fn original_get_max_level = nullptr;
get_max_level_fn original_get_pending_max_level = nullptr;
get_float_fn original_get_player_size = nullptr;
get_float_fn original_get_character_height = nullptr;
bool applying = false;

il2cpp::Method* jump_player = nullptr;
il2cpp::Method* jump_party = nullptr;
il2cpp::Method* apply_pending_level = nullptr;
il2cpp::Method* get_level = nullptr;
il2cpp::Method* get_xp = nullptr;
il2cpp::Method* get_size = nullptr;
il2cpp::Method* get_max_level = nullptr;
il2cpp::Method* get_pending_max_level = nullptr;
il2cpp::Method* get_party_level = nullptr;
il2cpp::Method* get_height_method = nullptr;
il2cpp::Method* set_size_method = nullptr;
il2cpp::Method* set_rest_height_method = nullptr;
il2cpp::Method* get_hud_method = nullptr;
il2cpp::Method* invoke_level_applied = nullptr;
il2cpp::Method* hud_show_region = nullptr;
il2cpp::Method* size_update_level_up = nullptr;
il2cpp::Method* level_region_name = nullptr;

std::size_t hud_size_element_off = 0;
std::size_t size_shown_millimeters_off = 0;
std::size_t size_shown_size_off = 0;
std::size_t level_region_label_off = 0;
il2cpp::Class* level_region_class = nullptr;
bool hud_bindings_ready = false;
bool hud_bindings_warned = false;

int frozen_xp = 0;
int frozen_level = 0;
bool freeze_armed = false;

int scaled_int(int value) {
    if (!multiplier_enabled || applying || value <= 0) {
        return value;
    }
    const double scaled = static_cast<double>(value) * static_cast<double>(std::max(0.0f, multiplier));
    if (scaled >= static_cast<double>(INT_MAX)) {
        return INT_MAX;
    }
    return static_cast<int>(std::llround(scaled));
}

bool progression_unlock_active() {
    return extend_past_progression_cap && multiplier_enabled;
}

int clamp_level_cap(int value) {
    return std::clamp(value, 1, unlocked_level_cap);
}

int effective_level_cap() {
    if (!progression_unlock_active()) {
        return 0;
    }
    const int floor = std::max(10'000, unlocked_level_cap / 2);
    const int dynamic = level() + 100'000;
    return clamp_level_cap(std::max(floor, dynamic));
}

int lifted_max_level(int reported) {
    if (!progression_unlock_active()) {
        return reported;
    }
    const int floor = effective_level_cap();
    return std::max(reported, floor);
}

float scaled_float(float value) {
    if (!multiplier_enabled || applying || value <= 0.0f) {
        return value;
    }
    return value * std::max(0.0f, multiplier);
}

float boost_past_progression_cap(float meters) {
    if (!progression_unlock_active() || applying || meters <= 0.0f) {
        return meters;
    }
    // Sheet progression tops out around ~100m; boost display above that using the multiplier.
    const float sheet_cap = std::min(120.0f, std::max(50.0f, progression_cap_meters));
    const float threshold = sheet_cap * 0.85f;
    if (meters < threshold) {
        return meters;
    }
    return meters * std::max(1.0f, multiplier);
}

void maintain_progression_caps();

int hk_get_max_level(void* self, const void* method) {
    const int value = original_get_max_level ? original_get_max_level(self, method) : 0;
    return lifted_max_level(value);
}

int hk_get_pending_max_level(void* self, const void* method) {
    const int value =
        original_get_pending_max_level ? original_get_pending_max_level(self, method) : 0;
    return lifted_max_level(value);
}

float hk_get_player_size(void* self, const void* method) {
    const float value = original_get_player_size ? original_get_player_size(self, method) : 0.0f;
    return boost_past_progression_cap(value);
}

float hk_get_character_height(void* self, const void* method) {
    const float value = original_get_character_height ? original_get_character_height(self, method) : 0.0f;
    return boost_past_progression_cap(value);
}

void hk_add_xp(void* self, void* player, int delta, const void* method) {
    if (original_add_xp) {
        original_add_xp(self, player, scaled_int(delta), method);
    }
}

void hk_add_orb(void* self, void* player, float orb, const void* method) {
    if (original_add_orb) {
        original_add_orb(self, player, scaled_float(orb), method);
    }
}

void jump_to(int desired) {
    void* party = game::party_growth();
    void* own = game::own_growth();
    if (!party) {
        return;
    }
    applying = true;
    if (own && jump_player) {
        void* args[] = { own, &desired };
        jump_player->invoke(party, args);
    } else if (jump_party) {
        void* args[] = { &desired };
        jump_party->invoke(party, args);
    }
    applying = false;
}

void raise_level_caps(int desired) {
    desired = clamp_level_cap(desired);
    void* party = game::party_growth();
    if (party) {
        if (const int party_max = game::read_int(party, game::offsets::party_growth::max_level);
            desired > party_max) {
            game::write_int(party, game::offsets::party_growth::max_level, desired);
        }
        if (const int pending_max =
                game::read_int(party, game::offsets::party_growth::pending_max_level);
            desired > pending_max) {
            game::write_int(party, game::offsets::party_growth::pending_max_level, desired);
        }
    }
    void* world = game::world_scale();
    if (world) {
        if (const int world_max = game::read_int(world, game::offsets::world_scale::max_level_field);
            desired > world_max) {
            game::write_int(world, game::offsets::world_scale::max_level_field, desired);
        }
    }
}

void jump_with_caps(int desired) {
    if (unlimited_levels || progression_unlock_active()) {
        raise_level_caps(std::max(desired, effective_level_cap()));
    }
    jump_to(desired);
}

void maintain_progression_caps() {
    if (!progression_unlock_active()) {
        return;
    }
    raise_level_caps(effective_level_cap());
}

void ensure_growth_headroom() {
    if (!progression_unlock_active()) {
        return;
    }
    raise_level_caps(effective_level_cap());
}

void apply_character_scale(void* character, float meters) {
    if (!character || meters <= 0.0f) {
        return;
    }
    game::write_float(character, game::offsets::character::height_field, meters);
    game::write_float(character, game::offsets::character::size_field, meters);
    game::write_float(character, game::offsets::character::rest_height, meters);
    void* scale_args[] = {&meters};
    if (set_size_method) {
        set_size_method->invoke(character, scale_args);
    }
    if (set_rest_height_method) {
        set_rest_height_method->invoke(character, scale_args);
    }
}

void bind_hud_sync() {
    if (hud_bindings_ready) {
        return;
    }
    hud_bindings_ready = true;

    if (il2cpp::Class* controller = game::klass("Assembly-CSharp.dll", "PlayerController", "Kaiju")) {
        get_hud_method = game::method_at(controller, game::offsets::player::get_hud, 0);
    }
    if (il2cpp::Class* party = game::klass("Assembly-CSharp.dll", "PartyGrowth", "Kaiju")) {
        invoke_level_applied = game::method_at(party, game::offsets::party_growth::invoke_level_applied, 1);
    }
    if (il2cpp::Class* character = game::klass("Assembly-CSharp.dll", "CharacterActor", "Kaiju")) {
        set_rest_height_method = game::method_at(character, game::offsets::character::set_rest_height, 1);
    }
    if (il2cpp::Class* hud = game::klass("Assembly-CSharp.dll", "HudController", "Kaiju")) {
        hud_show_region = game::method(hud, "ShowRegion", 2);
        if (il2cpp::Field* size_element = game::field(hud, "sizeElement")) {
            hud_size_element_off = size_element->offset();
        }
    }
    if (il2cpp::Class* size_ui = game::klass("Assembly-CSharp.dll", "SizeUIElement", "Kaiju.UI")) {
        size_update_level_up = game::method(size_ui, "UpdateLevelUpSize", 0);
        if (il2cpp::Field* millimeters = game::field(size_ui, "shownMillimeters")) {
            size_shown_millimeters_off = millimeters->offset();
        }
        if (il2cpp::Field* shown_size = game::field(size_ui, "shownSize")) {
            size_shown_size_off = shown_size->offset();
        }
    }
    level_region_class = game::klass("Assembly-CSharp.dll", "LevelRegion", "Kaiju");
    if (level_region_class) {
        level_region_name = game::method(level_region_class, "get_RegionName", 0);
        if (!level_region_name) {
            level_region_name = game::method(level_region_class, "get_Name", 0);
        }
        if (il2cpp::Field* label = game::field(level_region_class, "regionName")) {
            level_region_label_off = label->offset();
        }
    }

    if (!get_hud_method || !hud_size_element_off) {
        if (!hud_bindings_warned) {
            hud_bindings_warned = true;
            LOG_WARN("Growth", "HUD height sync bindings incomplete (get_Hud or sizeElement)");
        }
    }
}

std::string region_label(void* region) {
    if (!region) {
        return {};
    }
    if (level_region_name) {
        if (void* name_obj = level_region_name->invoke(region)) {
            return il2cpp::string_from_il2cpp(name_obj);
        }
    }
    if (level_region_label_off) {
        return il2cpp::string_from_il2cpp(game::read_ref(region, level_region_label_off));
    }
    return {};
}

void refresh_region_hud(void* hud, float meters) {
    if (!hud || !hud_show_region || !level_region_class) {
        return;
    }
    float percent = std::clamp(meters * 100.0f, 0.0f, 1'000'000.0f);
    for (void* region : unity::find_objects(level_region_class)) {
        if (!game::alive(region)) {
            continue;
        }
        const std::string label = region_label(region);
        if (label.empty()) {
            continue;
        }
        void* name = il2cpp::string_to_il2cpp(label.c_str());
        if (!name) {
            continue;
        }
        void* args[] = {name, &percent};
        hud_show_region->invoke(hud, args);
    }
}

void notify_growth_applied() {
    bind_hud_sync();
    void* own = game::own_growth();
    void* party = game::party_growth();
    if (!party || !own || !invoke_level_applied) {
        return;
    }
    applying = true;
    void* level_args[] = {own};
    invoke_level_applied->invoke(party, level_args);
    applying = false;
}

void sync_growth_hud_display(float meters) {
    if (!sync_hud_all_regions || meters <= 0.0f) {
        return;
    }
    bind_hud_sync();
    notify_growth_applied();

    void* controller = game::local_controller();
    if (!controller || !get_hud_method) {
        return;
    }
    void* hud = game::invoke(get_hud_method, controller);
    if (!game::alive(hud)) {
        return;
    }

    if (hud_size_element_off) {
        if (void* size_element = game::read_ref(hud, hud_size_element_off)) {
            const float millimeters = meters * 1000.0f;
            if (size_shown_millimeters_off) {
                game::write_float(size_element, size_shown_millimeters_off, millimeters);
            }
            if (size_shown_size_off) {
                game::write_float(size_element, size_shown_size_off, meters);
            }
            if (size_update_level_up) {
                size_update_level_up->invoke(size_element);
            }
        }
    }
    refresh_region_hud(hud, meters);
}

void apply_forced_height() {
    if (!force_height_enabled || forced_size <= 0.0f) {
        return;
    }
    const float size_value = forced_size;
    if (void* character = game::local_character()) {
        apply_character_scale(character, size_value);
    }
    if (void* world = game::world_scale()) {
        game::write_float(world, game::offsets::world_scale::canonical_size, size_value);
        game::write_float(world, game::offsets::world_scale::max_dynamic_size, size_value * 4.0f);
        game::write_float(world, game::offsets::world_scale::large_dynamic_size, size_value * 2.0f);
        game::write_float(world, game::offsets::world_scale::min_dynamic_size, 0.01f);
        game::write_float(world, game::offsets::world_scale::vanish_size, size_value * 8.0f);
    }
    sync_growth_hud_display(size_value);
}

} // namespace

std::mutex reading_mutex;
Reading shared_reading;

void publish_reading();

void install() {
    hooks::init();
    il2cpp::Class* party = game::klass("Assembly-CSharp.dll", "PartyGrowth", "Kaiju");
    il2cpp::Class* player = game::klass("Assembly-CSharp.dll", "PlayerGrowth", "Kaiju");
    jump_player = game::method_at(party, game::offsets::party_growth::jump_to_level_player, 2);
    jump_party = game::method_at(party, game::offsets::party_growth::jump_to_level, 1);
    apply_pending_level = game::method_at(party, game::offsets::party_growth::try_apply_pending_level_up, 2);
    get_level = game::method_at(player, game::offsets::player_growth::get_level, 0);
    get_xp = game::method_at(player, game::offsets::player_growth::get_xp, 0);
    get_size = game::method_at(player, game::offsets::player_growth::get_size, 0);
    get_max_level = game::method_at(party, game::offsets::party_growth::get_max_level, 0);
    get_party_level = game::method_at(party, game::offsets::party_growth::get_level, 0);
    if (il2cpp::Class* character = game::klass("Assembly-CSharp.dll", "CharacterActor", "Kaiju")) {
        get_height_method = game::method_at(character, game::offsets::character::get_height, 0);
        set_size_method = game::method_at(character, game::offsets::character::set_size, 1);
        set_rest_height_method = game::method_at(character, game::offsets::character::set_rest_height, 1);
    }

    if (void* add_xp = game::native(game::offsets::party_growth::add_xp)) {
        hooks::install("Growth.AddXp", add_xp, &hk_add_xp, &original_add_xp);
    } else {
        LOG_WARN("Growth", "PartyGrowth.AddXp RVA not available");
    }
    if (void* add_orb = game::native(game::offsets::party_growth::add_orb_xp)) {
        hooks::install("Growth.AddOrbXp", add_orb, &hk_add_orb, &original_add_orb);
    } else {
        LOG_WARN("Growth", "PartyGrowth.AddOrbXp RVA not available");
    }
    get_pending_max_level =
        game::method_at(party, game::offsets::party_growth::get_pending_max_level, 0);
    if (void* max_level = game::native(game::offsets::party_growth::get_max_level)) {
        hooks::install("Growth.GetMaxLevel", max_level, &hk_get_max_level, &original_get_max_level);
    }
    if (void* pending_max = game::native(game::offsets::party_growth::get_pending_max_level)) {
        hooks::install("Growth.GetPendingMaxLevel", pending_max, &hk_get_pending_max_level,
                       &original_get_pending_max_level);
    }
    if (void* player_size = game::native(game::offsets::player_growth::get_size)) {
        hooks::install("Growth.GetPlayerSize", player_size, &hk_get_player_size, &original_get_player_size);
    }
    if (void* character_height = game::native(game::offsets::character::get_height)) {
        hooks::install("Growth.GetCharacterHeight", character_height, &hk_get_character_height,
                         &original_get_character_height);
    }
}

void update() {
    void* own = game::own_growth();
    void* party = game::party_growth();
    if (!own && !party) {
        freeze_armed = false;
        publish_reading();
        return;
    }

    const int current_level = level();
    const int current_xp = xp();

    if (freeze) {
        if (!freeze_armed) {
            frozen_xp = current_xp;
            frozen_level = current_level;
            freeze_armed = true;
        } else if (current_xp < frozen_xp || current_level < frozen_level) {
            if (own) {
                game::write_int(own, game::offsets::player_growth::xp, frozen_xp);
                game::write_int(own, game::offsets::player_growth::level, frozen_level);
            }
            jump_to(frozen_level);
        } else {
            frozen_xp = current_xp;
            frozen_level = current_level;
        }
    } else {
        freeze_armed = false;
    }

    if (lock_enabled && !force_height_enabled) {
        if (!unlimited_levels) {
            const int max = std::max(1, max_level());
            lock_level = std::clamp(lock_level, 0, max);
        } else if (lock_level < 0) {
            lock_level = 0;
        }
        if (current_level != lock_level) {
            jump_with_caps(lock_level);
        }
    }
    maintain_progression_caps();
    if (force_height_enabled) {
        apply_forced_height();
    }
    publish_reading();
}

void shutdown() {
    hooks::remove("Growth.AddXp");
    hooks::remove("Growth.AddOrbXp");
    hooks::remove("Growth.GetMaxLevel");
    hooks::remove("Growth.GetPendingMaxLevel");
    hooks::remove("Growth.GetPlayerSize");
    hooks::remove("Growth.GetCharacterHeight");
}

void apply_pending() {
    void* party = game::party_growth();
    void* own = game::own_growth();
    if (!party || !own || !apply_pending_level) {
        return;
    }
    ensure_growth_headroom();
    bool beat_done = true;
    void* args[] = { own, &beat_done };
    applying = true;
    apply_pending_level->invoke(party, args);
    applying = false;
    notify_growth_applied();
    if (sync_hud_all_regions) {
        sync_growth_hud_display(height());
    }
}

void jump_to_max() {
    const int target = unlimited_levels ? std::max(1, max_level()) * 10 : std::max(0, max_level());
    jump_with_caps(target);
}

void jump_to_custom() {
    int target = custom_level;
    if (!unlimited_levels) {
        const int max = std::max(0, max_level());
        target = std::clamp(custom_level, 0, max > 0 ? max : custom_level);
    } else if (target < 0) {
        target = 0;
    }
    jump_with_caps(target);
}

void add_xp() {
    void* party = game::party_growth();
    void* own = game::own_growth();
    if (!party || !own) {
        return;
    }
    ensure_growth_headroom();
    int delta = scaled_int(add_xp_amount);
    if (original_add_xp) {
        original_add_xp(party, own, delta, nullptr);
        return;
    }
    il2cpp::Class* klass = game::klass("Assembly-CSharp.dll", "PartyGrowth", "Kaiju");
    il2cpp::Method* add = game::method_at(klass, game::offsets::party_growth::add_xp, 2);
    if (!add) {
        return;
    }
    void* args[] = {own, &delta};
    add->invoke(party, args);
}

void add_xp_and_apply() {
    add_xp();
    apply_pending();
}

int level() {
    if (void* own = game::own_growth()) {
        if (get_level) {
            return game::invoke_int(get_level, own, game::read_int(own, game::offsets::player_growth::level));
        }
        return game::read_int(own, game::offsets::player_growth::level);
    }
    void* party = game::party_growth();
    return party ? game::invoke_int(get_party_level, party, 0) : 0;
}

int xp() {
    void* own = game::own_growth();
    if (!own) {
        return 0;
    }
    return get_xp ? game::invoke_int(get_xp, own, game::read_int(own, game::offsets::player_growth::xp))
                  : game::read_int(own, game::offsets::player_growth::xp);
}

int max_level() {
    void* party = game::party_growth();
    if (party) {
        if (int value = game::invoke_int(get_max_level, party, 0); value > 0) {
            return value;
        }
    }
    if (!game::alive(game::world_scale())) {
        return 0;
    }
    il2cpp::Class* world = game::klass("Assembly-CSharp.dll", "WorldScaleSystem", "Kaiju");
    return game::invoke_int(game::method_at(world, game::offsets::world_scale::get_max_level, 0), game::world_scale(), 0);
}

float size() {
    void* own = game::own_growth();
    if (!own || !game::alive(game::world_scale())) {
        return 0.0f;
    }
    return game::invoke_float(get_size, own, 0.0f);
}

float height() {
    void* character = game::local_character();
    if (!character) {
        return 0.0f;
    }
    return game::invoke_float(get_height_method, character, 0.0f);
}

bool ready() {
    return game::party_growth() != nullptr || game::own_growth() != nullptr;
}

void publish_reading() {
    Reading next;
    next.ready = ready();
    if (next.ready) {
        next.level = level();
        next.xp = xp();
        next.max_level = max_level();
        next.size = size();
        next.height = height();
    }
    std::lock_guard lock(reading_mutex);
    shared_reading = next;
}

Reading reading() {
    std::lock_guard lock(reading_mutex);
    return shared_reading;
}

} // namespace il2cpp_base::features::growth
