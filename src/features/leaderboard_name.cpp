#include "features/leaderboard_name.hpp"

#include "features/steam_persona.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>

#include "core/hooks.hpp"
#include "core/logger.hpp"
#include "game/offsets.hpp"
#include "game/runtime.hpp"
#include "il2cpp/helpers.hpp"
#include "unity/unity.hpp"

namespace il2cpp_base::features::leaderboard_name {
namespace {

using string_method_fn = void* (*)(void* instance, const void* method);
using resolve_seat_fn = void* (*)(void* slot, const void* method);
using sanitize_name_fn = void* (*)(void* raw, const void* method);
using bind_entry4_fn = void (*)(void* row, int rank, void* player_name, void* score_text, bool is_local,
                                const void* method);
using bind_entry3_fn = void (*)(void* row, int rank, void* player_name, void* score_text, const void* method);
using set_label_fn = void (*)(void* row, void* text, const void* method);
using get_entries_fn = void* (*)(void* page, const void* method);

resolve_seat_fn original_resolve_seat = nullptr;
sanitize_name_fn original_sanitize_or = nullptr;
sanitize_name_fn original_sanitize_plain = nullptr;
string_method_fn original_get_display_name = nullptr;
string_method_fn original_local_persona = nullptr;
bind_entry4_fn original_bind_entry4 = nullptr;
bind_entry3_fn original_bind_entry3 = nullptr;
set_label_fn original_set_label = nullptr;
get_entries_fn original_get_entries = nullptr;

il2cpp::Method* get_slot_method = nullptr;
il2cpp::Method* get_highlight_index_method = nullptr;
il2cpp::Method* entry_is_local_method = nullptr;
il2cpp::Method* entry_name_method = nullptr;
il2cpp::Method* get_session_index_method = nullptr;
il2cpp::Method* set_display_name_method = nullptr;
il2cpp::Class* slot_class = nullptr;
std::size_t slot_session_index_off = 0;
il2cpp::Class* controller_class = nullptr;

std::string baseline_name;
bool baseline_dirty = true;
const char* sanitize_or_hook_name = nullptr;
const char* sanitize_plain_hook_name = nullptr;
const char* display_name_hook_name = nullptr;
const char* local_persona_hook_name = nullptr;
const char* bind_entry4_hook_name = nullptr;
const char* bind_entry3_hook_name = nullptr;
const char* set_label_hook_name = nullptr;
const char* get_entries_hook_name = nullptr;
void* last_controller = nullptr;

constexpr std::size_t kListItemsOffset = 0x10;
constexpr std::size_t kListSizeOffset = 0x18;
std::string steam_persona;
std::unordered_map<std::string, std::string> replace_by_original;
char scratch_name[64]{};

bool active() {
    return enabled;
}

bool overrides_other_names() {
    return active() && (rename_everyone || rename_other_players);
}

void* to_il2cpp(const char* text) {
    return text && text[0] ? il2cpp::string_to_il2cpp(text) : nullptr;
}

std::size_t stable_hash(const std::string& text) {
    std::size_t hash = 5381;
    for (unsigned char c : text) {
        hash = ((hash << 5) + hash) + c;
    }
    return hash;
}

const char* global_everyone_label() {
    if (everyone_name[0] != '\0') {
        return everyone_name;
    }
    if (custom_name[0] != '\0') {
        return custom_name;
    }
    return "Player";
}

bool looks_like_height_label(const std::string& text) {
    return text.find('m') != std::string::npos || text.find("cm") != std::string::npos;
}

bool looks_like_player_display_name(const std::string& text) {
    if (text.empty() || looks_like_height_label(text)) {
        return false;
    }
    for (char c : text) {
        if (std::isalpha(static_cast<unsigned char>(c))) {
            return true;
        }
    }
    return false;
}

const char* name_for_session_index(int session_index) {
    if (session_index >= 0 && session_index < 4 && use_per_slot_names && slot_names[session_index][0] != '\0') {
        return slot_names[session_index];
    }
    if ((rename_everyone || rename_other_players) && !use_per_slot_names) {
        return global_everyone_label();
    }
    if (session_index >= 0 && use_per_slot_names) {
        std::snprintf(scratch_name, sizeof(scratch_name), "Player %d", session_index + 1);
        return scratch_name;
    }
    if (custom_name[0] != '\0') {
        return custom_name;
    }
    return nullptr;
}

int session_index_for_slot(void* slot) {
    if (!slot) {
        return -1;
    }
    if (get_session_index_method) {
        return game::invoke_int(get_session_index_method, slot, -1);
    }
    if (slot_session_index_off) {
        return game::read_int(slot, slot_session_index_off, -1);
    }
    return -1;
}

bool is_local_slot(void* slot) {
    if (!slot) {
        return false;
    }
    void* controller = game::local_controller();
    if (!controller || !get_slot_method) {
        return false;
    }
    void* local_slot = game::invoke(get_slot_method, controller);
    return local_slot == slot;
}

bool should_override_slot(void* slot) {
    if (!overrides_other_names() || !slot) {
        return false;
    }
    if (rename_everyone) {
        return true;
    }
    return rename_other_players && !is_local_slot(slot);
}

void refresh_baseline_name() {
    if (!baseline_dirty || !original_resolve_seat) {
        return;
    }
    baseline_dirty = false;
    baseline_name.clear();
    void* controller = game::local_controller();
    if (!controller || !get_slot_method) {
        return;
    }
    void* slot = game::invoke(get_slot_method, controller);
    if (!slot) {
        return;
    }
    if (void* resolved = original_resolve_seat(slot, nullptr)) {
        baseline_name = il2cpp::string_from_il2cpp(resolved);
    }
}

void refresh_steam_persona() {
    if (!original_local_persona) {
        return;
    }
    void* manager = game::singleton(game::klass("Assembly-CSharp.dll", "SteamManager", "Kaiju"));
    if (!manager) {
        manager = nullptr;
    }
    if (void* persona = original_local_persona(manager, nullptr)) {
        const std::string next = il2cpp::string_from_il2cpp(persona);
        if (next != steam_persona) {
            steam_persona = next;
            baseline_dirty = true;
        }
    }
}

bool matches_local_name(const std::string& candidate) {
    if (candidate.empty()) {
        return false;
    }
    refresh_baseline_name();
    refresh_steam_persona();
    if (!baseline_name.empty() && candidate == baseline_name) {
        return true;
    }
    if (!steam_persona.empty() && candidate == steam_persona) {
        return true;
    }
    if (custom_name[0] != '\0' && candidate == custom_name) {
        return true;
    }
    void* controller = game::local_controller();
    if (!controller) {
        return false;
    }
    const std::string unity_name = unity::name(controller);
    return !unity_name.empty() && candidate == unity_name;
}

bool should_override_text(const std::string& candidate) {
    if (!overrides_other_names() || candidate.empty()) {
        return false;
    }
    if (rename_everyone) {
        return true;
    }
    return rename_other_players && !matches_local_name(candidate);
}

void map_slot(void* slot, int fallback_index) {
    if (!slot || !original_resolve_seat) {
        return;
    }
    void* resolved = original_resolve_seat(slot, nullptr);
    if (!resolved) {
        return;
    }
    const std::string original = il2cpp::string_from_il2cpp(resolved);
    if (original.empty()) {
        return;
    }
    const int session_index = session_index_for_slot(slot);
    const int map_index = session_index >= 0 ? session_index : fallback_index;
    if (const char* replacement = name_for_session_index(map_index)) {
        replace_by_original[original] = replacement;
    }
}

void refresh_replace_map() {
    replace_by_original.clear();
    if (!overrides_other_names() || !use_per_slot_names || !original_resolve_seat || !get_slot_method || !controller_class) {
        return;
    }
    int index = 0;
    for (void* controller : unity::find_objects(controller_class)) {
        if (!game::alive(controller)) {
            continue;
        }
        map_slot(game::invoke(get_slot_method, controller), index);
        ++index;
        if (index >= 16) {
            break;
        }
    }
}

const char* replacement_for_foreign(const std::string& original) {
    if (original.empty()) {
        return nullptr;
    }
    if (use_per_slot_names) {
        const auto it = replace_by_original.find(original);
        if (it != replace_by_original.end()) {
            return it->second.c_str();
        }
        const int bucket = static_cast<int>(stable_hash(original) % 4);
        return name_for_session_index(bucket);
    }
    return global_everyone_label();
}

const char* label_for_slot(void* slot) {
    const int session_index = session_index_for_slot(slot);
    return name_for_session_index(session_index >= 0 ? session_index : 0);
}

const char* label_for_any_row(const std::string& candidate, int rank_one_based, bool is_local_row) {
    if (!active()) {
        return nullptr;
    }
    if (rename_everyone) {
        if (use_per_slot_names && rank_one_based > 0) {
            return name_for_session_index((rank_one_based - 1) % 4);
        }
        return global_everyone_label();
    }
    if (rename_other_players) {
        if (is_local_row || matches_local_name(candidate)) {
            return custom_name[0] != '\0' ? custom_name : nullptr;
        }
        if (use_per_slot_names && rank_one_based > 0) {
            return name_for_session_index((rank_one_based - 1) % 4);
        }
        return global_everyone_label();
    }
    if (matches_local_name(candidate) && custom_name[0] != '\0') {
        return custom_name;
    }
    return nullptr;
}

void* rewrite_leaderboard_string(void* raw, int rank_one_based, bool is_local_row) {
    if (!active() || !raw) {
        return raw;
    }
    const std::string candidate = il2cpp::string_from_il2cpp(raw);
    if (!looks_like_player_display_name(candidate)) {
        return raw;
    }
    if (const char* label = label_for_any_row(candidate, rank_one_based, is_local_row)) {
        return to_il2cpp(label);
    }
    return raw;
}

void* overlay_sanitized(void* raw, void* sanitized) {
    if (!active()) {
        return sanitized;
    }
    const std::string source = il2cpp::string_from_il2cpp(raw);
    const std::string cleaned = sanitized ? il2cpp::string_from_il2cpp(sanitized) : source;
    const std::string candidate = source.empty() ? cleaned : source;
    if (!looks_like_player_display_name(candidate)) {
        return sanitized;
    }
    const bool is_local = matches_local_name(candidate);
    if (const char* label = label_for_any_row(candidate, 0, is_local)) {
        return to_il2cpp(label);
    }
    return sanitized;
}

void* hk_resolve_seat(void* slot, const void* method) {
    if (!active() || !slot) {
        return original_resolve_seat ? original_resolve_seat(slot, method) : nullptr;
    }
    if (should_override_slot(slot)) {
        if (const char* label = label_for_slot(slot)) {
            return to_il2cpp(label);
        }
    } else if (custom_name[0] != '\0' && is_local_slot(slot)) {
        return to_il2cpp(custom_name);
    }
    return original_resolve_seat ? original_resolve_seat(slot, method) : nullptr;
}

void* hk_get_display_name(void* slot, const void* method) {
    if (!active() || !slot) {
        return original_get_display_name ? original_get_display_name(slot, method) : nullptr;
    }
    if (should_override_slot(slot)) {
        if (const char* label = label_for_slot(slot)) {
            return to_il2cpp(label);
        }
    } else if (custom_name[0] != '\0' && is_local_slot(slot)) {
        return to_il2cpp(custom_name);
    }
    return original_get_display_name ? original_get_display_name(slot, method) : nullptr;
}

void* hk_sanitize_or(void* raw, const void* method) {
    void* sanitized = original_sanitize_or ? original_sanitize_or(raw, method) : raw;
    return overlay_sanitized(raw, sanitized);
}

void* hk_sanitize_plain(void* raw, const void* method) {
    void* sanitized = original_sanitize_plain ? original_sanitize_plain(raw, method) : raw;
    return overlay_sanitized(raw, sanitized);
}

void* hk_local_persona(void* self, const void* method) {
    if (push_steam_display_name) {
        return original_local_persona ? original_local_persona(self, method) : nullptr;
    }
    if (active() && rename_everyone) {
        return to_il2cpp(global_everyone_label());
    }
    if (active() && custom_name[0] != '\0') {
        return to_il2cpp(custom_name);
    }
    return original_local_persona ? original_local_persona(self, method) : nullptr;
}

void hk_bind_entry4(void* row, int rank, void* player_name, void* score_text, bool is_local, const void* method) {
    void* name = rewrite_leaderboard_string(player_name, rank, is_local);
    if (original_bind_entry4) {
        original_bind_entry4(row, rank, name, score_text, is_local, method);
    }
}

void hk_bind_entry3(void* row, int rank, void* player_name, void* score_text, const void* method) {
    const bool is_local = matches_local_name(il2cpp::string_from_il2cpp(player_name));
    void* name = rewrite_leaderboard_string(player_name, rank, is_local);
    if (original_bind_entry3) {
        original_bind_entry3(row, rank, name, score_text, method);
    }
}

void hk_set_label(void* row, void* text, const void* method) {
    const std::string candidate = il2cpp::string_from_il2cpp(text);
    void* label =
        rewrite_leaderboard_string(text, 0, matches_local_name(candidate));
    if (original_set_label) {
        original_set_label(row, label, method);
    }
}

bool read_managed_list(void* list, void** items_array, int* count) {
    if (!list || !items_array || !count) {
        return false;
    }
    void* items = game::read_ref(list, kListItemsOffset);
    const int size = game::read_int(list, kListSizeOffset, 0);
    if (!items || size <= 0 || size > 128) {
        return false;
    }
    *items_array = items;
    *count = size;
    return true;
}

void* list_item_at(void* items_array, int index) {
    if (!items_array || index < 0) {
        return nullptr;
    }
    void** data = il2cpp::array_data<void*>(items_array);
    if (!data) {
        return nullptr;
    }
    void* value = nullptr;
    if (!il2cpp::mem_read(data + index, value)) {
        return nullptr;
    }
    return value;
}

bool set_list_item_at(void* items_array, int index, void* value) {
    if (!items_array || index < 0 || !value) {
        return false;
    }
    void** data = il2cpp::array_data<void*>(items_array);
    return data && il2cpp::mem_write(data + index, value);
}

void set_list_count(void* list, int count) {
    game::write_int(list, kListSizeOffset, count);
}

std::string entry_display_name(void* entry) {
    if (!entry || !entry_name_method) {
        return {};
    }
    if (void* name_obj = entry_name_method->invoke(entry)) {
        return il2cpp::string_from_il2cpp(name_obj);
    }
    return {};
}

bool entry_is_you(void* entry) {
    if (!entry) {
        return false;
    }
    if (entry_is_local_method) {
        return game::invoke_bool(entry_is_local_method, entry, false);
    }
    return matches_local_name(entry_display_name(entry));
}

void* pick_self_entry(void* page, void* items, int count) {
    if (get_highlight_index_method) {
        const int highlight = game::invoke_int(get_highlight_index_method, page, -1);
        if (highlight >= 0 && highlight < count) {
            if (void* entry = list_item_at(items, highlight)) {
                return entry;
            }
        }
    }
    for (int i = 0; i < count; ++i) {
        if (void* entry = list_item_at(items, i)) {
            if (entry_is_you(entry)) {
                return entry;
            }
        }
    }
    return list_item_at(items, 0);
}

void duplicate_self_rows(void* page, void* list) {
    void* items = nullptr;
    int count = 0;
    if (!read_managed_list(list, &items, &count)) {
        return;
    }
    void* self_entry = pick_self_entry(page, items, count);
    if (!self_entry) {
        return;
    }
    const int rows = std::clamp(fill_top_ten_rows, 1, std::min(count, 10));
    for (int i = 0; i < rows; ++i) {
        set_list_item_at(items, i, self_entry);
    }
    set_list_count(list, rows);
}

void* hk_get_entries(void* page, const void* method) {
    void* list = original_get_entries ? original_get_entries(page, method) : nullptr;
    if (!active() || !fill_top_ten_with_self || !list) {
        return list;
    }
    duplicate_self_rows(page, list);
    return list;
}

void install_leaderboard_page_hooks() {
    il2cpp::Class* page_class = game::klass("Assembly-CSharp.dll", "LeaderboardPage", "Kaiju");
    if (page_class) {
        get_highlight_index_method = game::method(page_class, "get_HighlightIndex", 0);
        if (il2cpp::Method* entries = game::method(page_class, "get_Entries", 0)) {
            if (void* native = entries->address()) {
                get_entries_hook_name = "Leaderboard.Page.get_Entries";
                hooks::install(get_entries_hook_name, native, &hk_get_entries, &original_get_entries);
            }
        }
    }
    if (il2cpp::Class* entry_class = game::klass("Assembly-CSharp.dll", "LeaderboardEntry", "Kaiju")) {
        const char* local_methods[] = {"get_IsLocal", "get_IsLocalPlayer", "get_IsYou", "get_IsSelf"};
        for (const char* name : local_methods) {
            if (il2cpp::Method* method = game::method(entry_class, name, 0)) {
                entry_is_local_method = method;
                break;
            }
        }
        const char* name_methods[] = {"get_PlayerName", "get_Name", "get_PersonaName", "get_DisplayName"};
        for (const char* name : name_methods) {
            if (il2cpp::Method* method = game::method(entry_class, name, 0)) {
                entry_name_method = method;
                break;
            }
        }
    }
}

void install_steam_leaderboard_row_hooks() {
    if (il2cpp::Class* row = game::klass("Assembly-CSharp.dll", "LeaderboardRowElement", "Kaiju")) {
        for (il2cpp::Method* method : row->methods()) {
            if (method->name() != "BindEntry" || method->is_static() || !method->address()) {
                continue;
            }
            const std::size_t count = method->param_count();
            if (count == 4 && !original_bind_entry4) {
                bind_entry4_hook_name = "Leaderboard.Row.BindEntry4";
                hooks::install(bind_entry4_hook_name, method->address(), &hk_bind_entry4, &original_bind_entry4);
                LOG_INFO("Leaderboard", "hooked LeaderboardRowElement.BindEntry (4 args)");
            } else if (count == 3 && !original_bind_entry3) {
                bind_entry3_hook_name = "Leaderboard.Row.BindEntry3";
                hooks::install(bind_entry3_hook_name, method->address(), &hk_bind_entry3, &original_bind_entry3);
                LOG_INFO("Leaderboard", "hooked LeaderboardRowElement.BindEntry (3 args)");
            }
        }
        if (il2cpp::Method* set_label = game::method(row, "SetLabel", 1)) {
            if (void* native = set_label->address()) {
                set_label_hook_name = "Leaderboard.Row.SetLabel";
                hooks::install(set_label_hook_name, native, &hk_set_label, &original_set_label);
            }
        }
    }
    if (il2cpp::Class* steam = game::klass("Assembly-CSharp.dll", "SteamManager", "Kaiju")) {
        if (il2cpp::Method* persona = game::method(steam, "get_LocalPersonaName", 0)) {
            if (void* native = persona->address()) {
                local_persona_hook_name = "Leaderboard.Steam.LocalPersonaName";
                hooks::install(local_persona_hook_name, native, &hk_local_persona, &original_local_persona);
            }
        }
    }
}

void sync_local_display_name() {
    if (!active() || !broadcast_to_others || custom_name[0] == '\0' || !set_display_name_method || !get_slot_method) {
        return;
    }
    void* controller = game::local_controller();
    if (!controller) {
        return;
    }
    void* slot = game::invoke(get_slot_method, controller);
    if (!slot) {
        return;
    }
    void* args[] = {to_il2cpp(custom_name)};
    game::invoke(set_display_name_method, slot, args);
}

} // namespace

void install() {
    hooks::init();
    slot_class = game::klass("Assembly-CSharp.dll", "PlayerSlot", "Kaiju");
    if (slot_class) {
        get_session_index_method = game::method(slot_class, "get_SessionIndex", 0);
        if (il2cpp::Method* display = game::method(slot_class, "get_DisplayName", 0)) {
            if (void* native = display->address()) {
                display_name_hook_name = "Leaderboard.PlayerSlot.get_DisplayName";
                hooks::install(display_name_hook_name, native, &hk_get_display_name, &original_get_display_name);
            }
        }
        set_display_name_method = game::method(slot_class, "set_DisplayName", 1);
        if (il2cpp::Field* session = game::field(slot_class, "sessionIndex")) {
            slot_session_index_off = session->offset();
        }
    }
    if (il2cpp::Class* controller = game::klass("Assembly-CSharp.dll", "PlayerController", "Kaiju")) {
        controller_class = controller;
        get_slot_method = game::method_at(controller, game::offsets::player::get_slot, 0);
        if (il2cpp::Method* resolve = game::method_at(controller, game::offsets::player::resolve_seat_name, 1)) {
            if (void* native = resolve->address()) {
                hooks::install("Leaderboard.ResolveSeatName", native, &hk_resolve_seat, &original_resolve_seat);
            }
        }
    }
    if (il2cpp::Class* names = game::klass("Assembly-CSharp.dll", "PlayerNames", "Kaiju")) {
        if (il2cpp::Method* sanitize = game::method(names, "SanitizeOrUnresolved", 1)) {
            if (void* native = sanitize->address()) {
                sanitize_or_hook_name = "Leaderboard.SanitizeOrUnresolved";
                hooks::install(sanitize_or_hook_name, native, &hk_sanitize_or, &original_sanitize_or);
            }
        }
        if (il2cpp::Method* fallback = game::method(names, "Sanitize", 1)) {
            if (void* native = fallback->address()) {
                sanitize_plain_hook_name = "Leaderboard.Sanitize";
                hooks::install(sanitize_plain_hook_name, native, &hk_sanitize_plain, &original_sanitize_plain);
            }
        }
        if (!sanitize_or_hook_name && !sanitize_plain_hook_name) {
            LOG_WARN("Leaderboard", "PlayerNames sanitize methods not found");
        }
    }
    install_steam_leaderboard_row_hooks();
    install_leaderboard_page_hooks();
}

void update() {
    void* controller = game::local_controller();
    if (controller != last_controller) {
        last_controller = controller;
        baseline_dirty = true;
    }
    refresh_replace_map();
    refresh_steam_persona();
    sync_local_display_name();
    if (active() && push_steam_display_name) {
        const char* global_name =
            steam_global_name[0] != '\0' ? steam_global_name : (custom_name[0] != '\0' ? custom_name : nullptr);
        steam_persona::sync_persona_name(global_name, true);
    }
}

void shutdown() {
    hooks::remove("Leaderboard.ResolveSeatName");
    if (display_name_hook_name) {
        hooks::remove(display_name_hook_name);
    }
    if (sanitize_or_hook_name) {
        hooks::remove(sanitize_or_hook_name);
    }
    if (sanitize_plain_hook_name) {
        hooks::remove(sanitize_plain_hook_name);
    }
    if (local_persona_hook_name) {
        hooks::remove(local_persona_hook_name);
    }
    if (bind_entry4_hook_name) {
        hooks::remove(bind_entry4_hook_name);
    }
    if (bind_entry3_hook_name) {
        hooks::remove(bind_entry3_hook_name);
    }
    if (set_label_hook_name) {
        hooks::remove(set_label_hook_name);
    }
    if (get_entries_hook_name) {
        hooks::remove(get_entries_hook_name);
    }
}

} // namespace il2cpp_base::features::leaderboard_name