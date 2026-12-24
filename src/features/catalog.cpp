#include "features/catalog.hpp"

#include <atomic>
#include <cstring>
#include <string>

#include "core/hooks.hpp"
#include "core/logger.hpp"
#include "game/offsets.hpp"
#include "game/runtime.hpp"
#include "il2cpp/helpers.hpp"

namespace il2cpp_base::features::catalog {
namespace {

using owns_cosmetic_fn = bool (*)(void* self, void* guid, const void* method);
using has_toppled_fn = bool (*)(void* self, void* guid, const void* method);
using try_buy_fn = bool (*)(void* self, void* guid, int coins, int stars, const void* method);

owns_cosmetic_fn original_owns_cosmetic = nullptr;
has_toppled_fn original_has_toppled = nullptr;
try_buy_fn original_try_buy = nullptr;
using bool_inst_fn = bool (*)(void* self, const void* method);
using bool_1_inst_fn = bool (*)(void* self, void* arg0, const void* method);

bool_inst_fn original_available_by_default = nullptr;
bool_1_inst_fn original_is_owned_1 = nullptr;

bool dress_up_active() {
    return unlock_all || unlock_dress_up;
}

bool hk_available_by_default(void* self, const void* method) {
    if (dress_up_active()) {
        return true;
    }
    return original_available_by_default ? original_available_by_default(self, method) : false;
}

bool hk_is_owned(void* self, void* arg0, const void* method) {
    if (dress_up_active()) {
        return true;
    }
    if (original_is_owned_1) {
        return original_is_owned_1(self, arg0, method);
    }
    return original_available_by_default ? original_available_by_default(self, method) : false;
}

il2cpp::Method* try_buy_method = nullptr;
il2cpp::Method* store_toppled_props = nullptr;
il2cpp::Method* save_now = nullptr;
il2cpp::Method* get_map_entries = nullptr;
il2cpp::Class* prop_catalog_class = nullptr;
il2cpp::Class* apparel_database_class = nullptr;

il2cpp::Field* entries_by_guid_field = nullptr;
il2cpp::Field* apparel_guid_cache_field = nullptr;
il2cpp::Field* entry_definition_guid_field = nullptr;

void install_dress_up_hooks() {
    il2cpp::Class* apparel =
        game::klass("Assembly-CSharp.dll", "ApparelDefinition", "Kaiju.Database");
    if (apparel) {
        if (il2cpp::Method* getter = apparel->method("get_AvailableByDefault", 0)) {
            if (getter->address()) {
                hooks::install("Catalog.Apparel.AvailableByDefault", getter->address(),
                               reinterpret_cast<void*>(hk_available_by_default),
                               reinterpret_cast<void**>(&original_available_by_default));
            }
        }
    }

    il2cpp::Class* cosmetic = game::klass("Assembly-CSharp.dll", "Cosmetic", "Kaiju");
    if (cosmetic) {
        for (il2cpp::Method* method : cosmetic->methods()) {
            if (method->return_type() != "System.Boolean" || !method->address()) {
                continue;
            }
            const std::string& name = method->name();
            if (name != "IsOwned" && name != "IsUnlocked" && name != "IsWearable") {
                continue;
            }
            const std::string hook_name = std::string("Catalog.Cosmetic.") + name;
            if (method->param_count() == 0) {
                hooks::install(hook_name.c_str(), method->address(),
                                 reinterpret_cast<void*>(hk_available_by_default),
                                 reinterpret_cast<void**>(&original_available_by_default));
            } else {
                hooks::install(hook_name.c_str(), method->address(), reinterpret_cast<void*>(hk_is_owned),
                                 reinterpret_cast<void**>(&original_is_owned_1));
            }
        }
    }
}

std::atomic_bool grant_requested{false};
Status shared_status;

bool pretend_unlocked() {
    return unlock_all || unlock_dress_up || free_purchases;
}

bool hk_owns_cosmetic(void* self, void* guid, const void* method) {
    if (pretend_unlocked()) {
        return true;
    }
    return original_owns_cosmetic ? original_owns_cosmetic(self, guid, method) : false;
}

bool hk_has_toppled(void* self, void* guid, const void* method) {
    if (unlock_all) {
        return true;
    }
    return original_has_toppled ? original_has_toppled(self, guid, method) : false;
}

bool hk_try_buy(void* self, void* guid, int coins, int stars, const void* method) {
    if (free_purchases) {
        if (original_try_buy && original_try_buy(self, guid, 0, 0, method)) {
            return true;
        }
        if (unlock_all || (original_owns_cosmetic && original_owns_cosmetic(self, guid, method))) {
            return true;
        }
        return original_try_buy ? original_try_buy(self, guid, 0, 0, method) : true;
    }
    return original_try_buy ? original_try_buy(self, guid, coins, stars, method) : false;
}

void* prop_catalog_instance(void* progression) {
    void* catalog = game::read_ref(progression, game::offsets::progression::catalog_field);
    if (catalog) {
        return catalog;
    }
    if (prop_catalog_class) {
        return game::singleton(prop_catalog_class);
    }
    return nullptr;
}

il2cpp::Method* find_instance_method(il2cpp::Class* type, const char* name, int args = -1) {
    return type ? game::method(type, name, args) : nullptr;
}

il2cpp::Method* hashset_add_method(void* hash_set) {
    if (!hash_set) {
        return nullptr;
    }
    void* set_class = il2cpp::class_of(hash_set);
    if (!set_class) {
        return nullptr;
    }
    il2cpp::Class* klass = il2cpp::search_class(il2cpp::object_class_name(hash_set).c_str());
    if (!klass) {
        const char* name = nullptr;
        auto& c = il2cpp::detail::ctx();
        if (c.api.get_class_name) {
            name = il2cpp::detail::spoofer::call(c.jmp_rdx, c.api.get_class_name, set_class);
        }
        const char* ns = c.api.get_class_namespace
                             ? il2cpp::detail::spoofer::call(c.jmp_rdx, c.api.get_class_namespace, set_class)
                             : "";
        if (name) {
            klass = il2cpp::search_class(name, ns ? ns : "");
        }
    }
    return klass ? klass->method("Add", 1) : nullptr;
}

bool hashset_add(void* hash_set, void* il2cpp_string) {
    il2cpp::Method* add = hashset_add_method(hash_set);
    if (!add || !il2cpp_string) {
        return false;
    }
    void* args[] = {il2cpp_string};
    void* boxed = add->invoke(hash_set, args);
    if (!boxed) {
        return true;
    }
    return il2cpp::unbox<bool>(boxed);
}

void for_each_dictionary_key(void* dict, void (*visit)(void* key, void* ctx), void* ctx) {
    if (!dict || !visit) {
        return;
    }
    il2cpp::Class* dict_class = il2cpp::search_class(il2cpp::object_class_name(dict).c_str());
    if (!dict_class) {
        void* k = il2cpp::class_of(dict);
        const char* name = nullptr;
        auto& c = il2cpp::detail::ctx();
        if (k && c.api.get_class_name) {
            name = il2cpp::detail::spoofer::call(c.jmp_rdx, c.api.get_class_name, k);
        }
        const char* ns = k && c.api.get_class_namespace
                             ? il2cpp::detail::spoofer::call(c.jmp_rdx, c.api.get_class_namespace, k)
                             : "";
        dict_class = name ? il2cpp::search_class(name, ns ? ns : "") : nullptr;
    }
    if (!dict_class) {
        return;
    }
    il2cpp::Method* get_enumerator = dict_class->method("GetEnumerator", 0);
    if (!get_enumerator) {
        return;
    }
    void* enumerator = get_enumerator->invoke(dict);
    if (!enumerator) {
        return;
    }
    il2cpp::Class* enum_class = il2cpp::search_class(il2cpp::object_class_name(enumerator).c_str());
    if (!enum_class) {
        return;
    }
    il2cpp::Method* move_next = enum_class->method("MoveNext", 0);
    il2cpp::Method* get_current = enum_class->method("get_Current", 0);
    if (!move_next || !get_current) {
        return;
    }
    while (game::invoke_bool(move_next, enumerator, false)) {
        void* current = get_current->invoke(enumerator);
        if (!current) {
            continue;
        }
        void* key = nullptr;
        if (il2cpp::Class* pair_class = il2cpp::search_class(il2cpp::object_class_name(current).c_str())) {
            if (il2cpp::Method* get_key = pair_class->method("get_Key", 0)) {
                key = get_key->invoke(current);
            }
        }
        if (!key) {
            key = current;
        }
        visit(key, ctx);
    }
}

struct GrantCtx {
    void* progression = nullptr;
    void* toppled_set = nullptr;
    int props = 0;
    int cosmetics = 0;
    bool ok = true;
};

void visit_prop_key(void* key, void* raw) {
    auto* ctx = static_cast<GrantCtx*>(raw);
    if (!ctx || !ctx->toppled_set || !key) {
        return;
    }
    if (hashset_add(ctx->toppled_set, key)) {
        ++ctx->props;
    }
}

void visit_cosmetic_key(void* key, void* raw) {
    auto* ctx = static_cast<GrantCtx*>(raw);
    if (!ctx || !ctx->progression || !key || !try_buy_method) {
        return;
    }
    int zero = 0;
    void* args[] = {key, &zero, &zero};
    void* boxed = try_buy_method->invoke(ctx->progression, args);
    if (boxed && il2cpp::unbox<bool>(boxed)) {
        ++ctx->cosmetics;
    }
}

int grant_from_entries_list(void* list, void* toppled_set) {
    if (!list) {
        return 0;
    }
    void* items = game::read_ref(list, 0x10);
    const int size = game::read_int(list, 0x18, 0);
    if (!items || size <= 0) {
        return 0;
    }
    int added = 0;
    for (int i = 0; i < size; ++i) {
        void** data = il2cpp::array_data<void*>(items);
        if (!data) {
            break;
        }
        void* entry = data[i];
        if (!entry) {
            continue;
        }
        void* guid = nullptr;
        if (entry_definition_guid_field) {
            guid = game::read_ref(entry, entry_definition_guid_field);
        }
        if (!guid) {
            for (const char* name : {"definitionGuid", "propDefinitionGuid", "guid"}) {
                if (il2cpp::Field* field = prop_catalog_class ? prop_catalog_class->field(name) : nullptr) {
                    guid = game::read_ref(entry, field);
                    if (guid) {
                        break;
                    }
                }
            }
        }
        if (guid && hashset_add(toppled_set, guid)) {
            ++added;
        }
    }
    return added;
}

void run_grant_all() {
    Status next;
    next.progression_ready = game::progression() != nullptr;
    if (!next.progression_ready) {
        next.last_detail = "ProgressionManager not ready";
        shared_status = next;
        return;
    }

    void* progression = game::progression();
    GrantCtx ctx{.progression = progression};

    void* toppled_set = game::read_ref(progression, game::offsets::progression::toppled_props_field);
    ctx.toppled_set = toppled_set;

    void* catalog = prop_catalog_instance(progression);
    if (catalog && get_map_entries) {
        void* entries = nullptr;
        if (get_map_entries->param_count() == 0) {
            entries = get_map_entries->invoke(catalog);
        }
        if (entries) {
            next.last_props_marked += grant_from_entries_list(entries, toppled_set);
        }
    }

    if (catalog && entries_by_guid_field && toppled_set) {
        void* dict = game::read_ref(catalog, entries_by_guid_field);
        ctx.props = next.last_props_marked;
        for_each_dictionary_key(dict, visit_prop_key, &ctx);
        next.last_props_marked = ctx.props;
    }

    if (store_toppled_props) {
        store_toppled_props->invoke(progression);
    }

    void* apparel_db = apparel_database_class ? game::singleton(apparel_database_class) : nullptr;
    if (!apparel_db && progression) {
        apparel_db = game::read_ref(progression, game::offsets::progression::catalog_field);
    }
    if (apparel_db && apparel_guid_cache_field) {
        void* dict = game::read_ref(apparel_db, apparel_guid_cache_field);
        ctx.cosmetics = 0;
        for_each_dictionary_key(dict, visit_cosmetic_key, &ctx);
        next.last_cosmetics_bought = ctx.cosmetics;
    } else if (apparel_db) {
        for (const char* field_name : {"entriesByGuid", "_guidCache", "guidCache"}) {
            if (il2cpp::Field* field = apparel_database_class->field(field_name)) {
                void* dict = game::read_ref(apparel_db, field);
                ctx.cosmetics = 0;
                for_each_dictionary_key(dict, visit_cosmetic_key, &ctx);
                next.last_cosmetics_bought = ctx.cosmetics;
                if (ctx.cosmetics > 0) {
                    break;
                }
            }
        }
    }

    if (save_now) {
        save_now->invoke(progression);
    }

    next.last_grant_ok = next.last_props_marked > 0 || next.last_cosmetics_bought > 0;
    next.last_detail = next.last_grant_ok ? "Applied catalog unlocks and saved"
                                          : "No entries found (try from hideout after load)";
    shared_status = next;
    LOG_INFO("Catalog", "grant props=%d cosmetics=%d", next.last_props_marked, next.last_cosmetics_bought);
}

} // namespace

void install() {
    hooks::init();
    il2cpp::Class* progression = game::klass("Assembly-CSharp.dll", "ProgressionManager", "Kaiju");
    prop_catalog_class = game::klass("Assembly-CSharp.dll", "PropCatalog", "Kaiju.Database");
    apparel_database_class = game::klass("Assembly-CSharp.dll", "ApparelDatabase", "Kaiju.Database");

    try_buy_method = game::method_at(progression, game::offsets::progression::try_buy_cosmetic, 3);
    store_toppled_props = game::method_at(progression, game::offsets::progression::store_toppled_props, 0);
    save_now = game::method_at(progression, game::offsets::progression::save_now, 0);

    if (prop_catalog_class) {
        get_map_entries = find_instance_method(prop_catalog_class, "GetMapEntries", -1);
        entries_by_guid_field = prop_catalog_class->field("entriesByGuid");
        if (il2cpp::Class* entry = prop_catalog_class->nested("Entry")) {
            entry_definition_guid_field = entry->field("definitionGuid");
            if (!entry_definition_guid_field) {
                entry_definition_guid_field = entry->field("propDefinitionGuid");
            }
        }
    }

    if (apparel_database_class) {
        apparel_guid_cache_field = apparel_database_class->field("_guidCache");
        if (!apparel_guid_cache_field) {
            apparel_guid_cache_field = apparel_database_class->field("entriesByGuid");
        }
    }

    if (void* owns = game::native(game::offsets::progression::owns_cosmetic)) {
        hooks::install("Catalog.OwnsCosmetic", owns, &hk_owns_cosmetic, &original_owns_cosmetic);
    }
    if (void* toppled = game::native(game::offsets::progression::has_toppled_prop)) {
        hooks::install("Catalog.HasToppledProp", toppled, &hk_has_toppled, &original_has_toppled);
    }
    if (void* buy = game::native(game::offsets::progression::try_buy_cosmetic)) {
        hooks::install("Catalog.TryBuyCosmetic", buy, &hk_try_buy, &original_try_buy);
    }

    install_dress_up_hooks();
}

void update() {
    Status next = shared_status;
    next.progression_ready = game::progression() != nullptr;
    shared_status = next;

    if (grant_requested.exchange(false)) {
        run_grant_all();
    }
}

void shutdown() {
    hooks::remove("Catalog.OwnsCosmetic");
    hooks::remove("Catalog.HasToppledProp");
    hooks::remove("Catalog.TryBuyCosmetic");
}

void request_grant_all() {
    grant_requested = true;
}

bool ready() {
    return game::progression() != nullptr;
}

Status status() {
    return shared_status;
}

} // namespace il2cpp_base::features::catalog