#include "game/runtime.hpp"

#include <Windows.h>

#include <mutex>

#include "core/logger.hpp"
#include "game/offsets.hpp"
#include "il2cpp/helpers.hpp"
#include "il2cpp/resolver.hpp"
#include "unity/unity.hpp"

namespace il2cpp_base::game {
namespace {

using il2cpp::Class;
using il2cpp::Field;
using il2cpp::Method;

struct Cache {
    Class* player = nullptr;
    Class* character = nullptr;
    Class* motor = nullptr;
    Class* party_growth = nullptr;
    Class* player_growth = nullptr;
    Class* game_manager = nullptr;
    Class* progression = nullptr;
    Class* pickup = nullptr;
    Class* world_scale = nullptr;
    Class* time_system = nullptr;
    Class* screen_shake = nullptr;
    Class* atmosphere = nullptr;
    Class* player_config = nullptr;
    Class* jump_config = nullptr;
    Class* movement_speeds = nullptr;
    Class* recoil = nullptr;
    Class* ragdoll = nullptr;
    Class* orbit_config = nullptr;
    Class* movement_settings = nullptr;

    Method* get_local_leader = nullptr;
    Method* get_is_local = nullptr;
    Method* get_character = nullptr;
    Method* get_game_camera = nullptr;
    Method* get_growth = nullptr;
    Method* get_own_growth = nullptr;
    Method* get_motor = nullptr;
    Method* get_rigidbody = nullptr;
    Method* get_collider = nullptr;
    Method* teleport_to = nullptr;
    Method* gm_growth = nullptr;

    std::size_t cached_ptr_offset = offsets::object::cached_ptr;
    bool resolved = false;
};

Cache g;
std::mutex g_status_mutex;
Status g_status;

void* g_controller = nullptr;
void* g_character = nullptr;
void* g_motor = nullptr;
void* g_camera = nullptr;
void* g_transform = nullptr;
void* g_party = nullptr;
void* g_own = nullptr;
void* g_manager = nullptr;
void* g_progression = nullptr;
void* g_pickup = nullptr;
void* g_world = nullptr;
void* g_time = nullptr;
void* g_shake = nullptr;
void* g_atmosphere = nullptr;

Class* find_image_class(const char* image, const char* name, const char* namespaze) {
    if (Class* type = il2cpp::find_class(image, name, namespaze)) {
        return type;
    }
    return il2cpp::search_class(name, namespaze);
}

Method* find_method(Class* type, const char* name, int args) {
    if (!type) {
        return nullptr;
    }
    if (Method* found = type->method(name, args)) {
        return found;
    }
    auto& c = il2cpp::detail::ctx();
    if (!c.api.class_get_parent) {
        return nullptr;
    }
    void* parent = il2cpp::detail::spoofer::call(c.jmp_rdx, c.api.class_get_parent, const_cast<void*>(type->raw()));
    int depth = 0;
    while (parent && depth++ < 8) {
        const char* pname = c.api.get_class_name ? il2cpp::detail::spoofer::call(c.jmp_rdx, c.api.get_class_name, parent) : nullptr;
        const char* pns = c.api.get_class_namespace ? il2cpp::detail::spoofer::call(c.jmp_rdx, c.api.get_class_namespace, parent) : "";
        Class* parent_class = pname ? il2cpp::search_class(pname, pns ? pns : "") : nullptr;
        if (parent_class) {
            if (Method* found = parent_class->method(name, args)) {
                return found;
            }
        }
        parent = il2cpp::detail::spoofer::call(c.jmp_rdx, c.api.class_get_parent, parent);
    }
    return nullptr;
}

Field* find_field(Class* type, const char* name) {
    if (!type) {
        return nullptr;
    }
    if (Field* found = type->field(name)) {
        return found;
    }
    auto& c = il2cpp::detail::ctx();
    if (!c.api.class_get_parent) {
        return nullptr;
    }
    void* parent = il2cpp::detail::spoofer::call(c.jmp_rdx, c.api.class_get_parent, const_cast<void*>(type->raw()));
    int depth = 0;
    while (parent && depth++ < 8) {
        const char* pname = c.api.get_class_name ? il2cpp::detail::spoofer::call(c.jmp_rdx, c.api.get_class_name, parent) : nullptr;
        const char* pns = c.api.get_class_namespace ? il2cpp::detail::spoofer::call(c.jmp_rdx, c.api.get_class_namespace, parent) : "";
        Class* parent_class = pname ? il2cpp::search_class(pname, pns ? pns : "") : nullptr;
        if (parent_class) {
            if (Field* found = parent_class->field(name)) {
                return found;
            }
        }
        parent = il2cpp::detail::spoofer::call(c.jmp_rdx, c.api.class_get_parent, parent);
    }
    return nullptr;
}

Method* bind_rva(Class* type, std::uint64_t rva, int args, const char* label) {
    if (Method* found = il2cpp::method_by_rva(type, rva, args)) {
        return found;
    }
    LOG_WARN("Game", "RVA 0x%llX not bound for %s", static_cast<unsigned long long>(rva), label);
    return nullptr;
}

std::uint32_t game_assembly_stamp() {
    const auto base = il2cpp::detail::module_base(config::kGameAssemblyModule);
    if (!base) {
        return 0;
    }
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    return nt->FileHeader.TimeDateStamp;
}

void resolve() {
    if (g.resolved || !il2cpp::ready()) {
        return;
    }

    const std::uint32_t stamp = game_assembly_stamp();
    if (stamp && stamp != offsets::kGameAssemblyStamp) {
        LOG_WARN("Game", "GameAssembly stamp 0x%X does not match dump stamp 0x%X",
            stamp, offsets::kGameAssemblyStamp);
    } else if (stamp) {
        LOG_INFO("Game", "using dump offsets for GameAssembly stamp 0x%X", stamp);
    }

    g.player = find_image_class("Assembly-CSharp.dll", "PlayerController", "Kaiju");
    g.character = find_image_class("Assembly-CSharp.dll", "CharacterActor", "Kaiju");
    g.motor = find_image_class("Gutsy.Core.dll", "CharacterMotor", "Gutsy.Core");
    g.party_growth = find_image_class("Assembly-CSharp.dll", "PartyGrowth", "Kaiju");
    g.player_growth = find_image_class("Assembly-CSharp.dll", "PlayerGrowth", "Kaiju");
    g.game_manager = find_image_class("Assembly-CSharp.dll", "GameManager", "Kaiju");
    g.progression = find_image_class("Assembly-CSharp.dll", "ProgressionManager", "Kaiju");
    g.pickup = find_image_class("Assembly-CSharp.dll", "PickupSystem", "Kaiju");
    g.world_scale = find_image_class("Assembly-CSharp.dll", "WorldScaleSystem", "Kaiju");
    g.time_system = find_image_class("Gutsy.Core.dll", "TimeSystem", "Gutsy.Core");
    g.screen_shake = find_image_class("Gutsy.Core.dll", "ScreenShakeSystem", "Gutsy.Core");
    g.atmosphere = find_image_class("Assembly-CSharp.dll", "AtmosphereDriver", "Kaiju.Rendering");
    g.player_config = find_image_class("Assembly-CSharp.dll", "PlayerConfig", "Kaiju");
    g.jump_config = find_image_class("Gutsy.Core.dll", "JumpConfig", "Gutsy");
    g.orbit_config = find_image_class("Gutsy.Core.dll", "OrbitCameraConfig", "Gutsy.Core");
    g.movement_speeds = g.character ? g.character->nested("MovementSpeeds") : nullptr;
    g.recoil = g.character ? g.character->nested("RecoilSettings") : nullptr;
    g.ragdoll = g.character ? g.character->nested("RagdollSettings") : nullptr;
    g.movement_settings = g.player_config ? g.player_config->nested("MovementSettings") : nullptr;

    g.get_local_leader = bind_rva(g.player, offsets::player::get_local_leader, 0, "PlayerController.get_LocalLeader");
    g.get_is_local = bind_rva(g.player, offsets::player::get_is_local, 0, "PlayerController.get_IsLocal");
    g.get_character = bind_rva(g.player, offsets::player::get_character, 0, "PlayerController.get_Character");
    g.get_game_camera = bind_rva(g.player, offsets::player::get_game_camera, 0, "PlayerController.get_GameCamera");
    g.get_growth = bind_rva(g.player, offsets::player::get_growth, 0, "PlayerController.get_Growth");
    g.get_own_growth = bind_rva(g.player, offsets::player::get_own_growth, 0, "PlayerController.get_OwnGrowth");
    g.get_motor = bind_rva(g.character, offsets::character::get_motor, 0, "CharacterActor.get_Motor");
    g.get_rigidbody = bind_rva(g.motor, offsets::motor::get_rigidbody, 0, "CharacterMotor.get_Rigidbody");
    g.get_collider = bind_rva(g.motor, offsets::motor::get_collider, 0, "CharacterMotor.get_Collider");
    g.teleport_to = bind_rva(g.motor, offsets::motor::teleport_to, 2, "CharacterMotor.TeleportTo");
    g.gm_growth = bind_rva(g.game_manager, offsets::game_manager::get_growth, 0, "GameManager.get_Growth");

    g.resolved = g.player != nullptr;
    LOG_INFO("Game", "resolved player=%s character=%s growth=%s manager=%s coins=%s",
        g.player ? "yes" : "no",
        g.character ? "yes" : "no",
        g.party_growth ? "yes" : "no",
        g.game_manager ? "yes" : "no",
        g.progression ? "yes" : "no");
}

void* first_alive(Class* type) {
    if (!type) {
        return nullptr;
    }
    for (void* object : unity::find_objects(type)) {
        if (alive(object)) {
            return object;
        }
    }
    return nullptr;
}

void* live_singleton(Class* type) {
    if (void* instance = singleton(type); alive(instance) || managed(instance)) {
        if (!instance) {
            return nullptr;
        }
        // Unity singletons must still be alive; plain managed objects only need a pointer.
        if (g.cached_ptr_offset) {
            void* native = nullptr;
            if (il2cpp::mem_read(static_cast<std::uint8_t*>(instance) + g.cached_ptr_offset, native)) {
                return native ? instance : first_alive(type);
            }
        }
        return instance;
    }
    return first_alive(type);
}

void refresh_live() {
    g_controller = nullptr;
    g_character = nullptr;
    g_motor = nullptr;
    g_camera = nullptr;
    g_transform = nullptr;
    g_party = nullptr;
    g_own = nullptr;

    if (g.get_local_leader) {
        g_controller = invoke(g.get_local_leader, nullptr);
    }
    if (!alive(g_controller) && g.player) {
        for (void* object : unity::find_objects(g.player)) {
            if (alive(object) && invoke_bool(g.get_is_local, object, false)) {
                g_controller = object;
                break;
            }
        }
    }
    if (!alive(g_controller)) {
        g_controller = nullptr;
        return;
    }

    g_character = invoke(g.get_character, g_controller);
    if (!alive(g_character)) {
        g_character = read_ref(g_controller, offsets::player::this_character);
    }
    if (!alive(g_character)) {
        g_character = nullptr;
    }

    if (g_character) {
        g_motor = invoke(g.get_motor, g_character);
        if (!alive(g_motor)) {
            g_motor = read_ref(g_character, offsets::character::motor);
        }
        if (!alive(g_motor)) {
            g_motor = nullptr;
        }
        g_transform = unity::transform(g_character);
        if (!alive(g_transform)) {
            g_transform = unity::transform(g_controller);
        }
    } else {
        g_transform = unity::transform(g_controller);
    }
    if (!alive(g_transform)) {
        g_transform = nullptr;
    }

    g_camera = invoke(g.get_game_camera, g_controller);
    if (!alive(g_camera)) {
        g_camera = read_ref(g_controller, offsets::player::this_camera);
    }
    if (!alive(g_camera)) {
        g_camera = unity::main_camera();
    }
    if (!alive(g_camera)) {
        g_camera = nullptr;
    }

    g_party = invoke(g.get_growth, g_controller);
    if (!managed(g_party)) {
        g_party = read_ref(g_controller, offsets::player::growth);
    }
    g_own = invoke(g.get_own_growth, g_controller);
    if (!managed(g_own)) {
        g_own = read_ref(g_controller, offsets::player::own_growth);
    }

    g_manager = live_singleton(g.game_manager);
    if (!managed(g_party) && g_manager) {
        g_party = invoke(g.gm_growth, g_manager);
        if (!managed(g_party)) {
            g_party = read_ref(g_manager, offsets::game_manager::growth);
        }
    }

    g_progression = live_singleton(g.progression);
    g_pickup = live_singleton(g.pickup);
    g_world = live_singleton(g.world_scale);
    g_time = live_singleton(g.time_system);
    g_shake = live_singleton(g.screen_shake);
    g_atmosphere = first_alive(g.atmosphere);
}

void publish_status() {
    Status next;
    next.il2cpp_ready = il2cpp::ready();
    next.classes_ready = g.resolved;
    next.player_found = g_controller != nullptr;
    next.game_manager_found = g_manager != nullptr;
    next.product = unity::product_name();
    next.unity_version = unity::unity_version();
    if (!next.il2cpp_ready) {
        next.detail = "Waiting for IL2CPP";
    } else if (!next.classes_ready) {
        next.detail = "Game classes not found";
    } else if (!next.player_found) {
        next.detail = "Attached, waiting for local player";
    } else {
        next.detail = "Attached";
    }
    std::lock_guard lock(g_status_mutex);
    g_status = std::move(next);
}

} // namespace

void install() {
    resolve();
    publish_status();
}

void update() {
    resolve();
    refresh_live();
    publish_status();
}

void shutdown() {
    g_controller = nullptr;
    g_character = nullptr;
    g_motor = nullptr;
    g_camera = nullptr;
    g_transform = nullptr;
}

Status status() {
    std::lock_guard lock(g_status_mutex);
    return g_status;
}

bool managed(void* object) {
    return il2cpp::readable_object(object);
}

bool alive(void* object) {
    if (!object) {
        return false;
    }
    if (!g.cached_ptr_offset) {
        return true;
    }
    void* native = nullptr;
    if (!il2cpp::mem_read(static_cast<std::uint8_t*>(object) + g.cached_ptr_offset, native)) {
        return false;
    }
    return native != nullptr;
}

Class* klass(const char* image, const char* name, const char* namespaze) {
    resolve();
    return find_image_class(image, name, namespaze);
}

Method* method(Class* type, const char* name, int args) {
    return find_method(type, name, args);
}

Method* method_at(Class* type, std::uint64_t rva, int args) {
    return il2cpp::method_by_rva(type, rva, args);
}

Field* field(Class* type, const char* name) {
    return find_field(type, name);
}

void* native(std::uint64_t rva) {
    return il2cpp::native_rva(rva);
}

void* local_controller() { return g_controller; }
void* local_character() { return g_character; }
void* local_motor() { return g_motor; }
void* local_camera() { return g_camera; }
void* local_transform() { return g_transform; }
void* party_growth() { return g_party; }
void* own_growth() { return g_own; }
void* game_manager() { return g_manager; }
void* progression() { return g_progression; }
void* pickup_system() { return g_pickup; }
void* world_scale() { return g_world; }
void* time_system() { return g_time; }
void* screen_shake() { return g_shake; }
void* atmosphere() { return g_atmosphere; }

void* player_config() {
    return read_ref(g_controller, offsets::player::config);
}

void* jump_config() {
    return read_ref(g_character, offsets::character::jump_config);
}

void* default_movement() {
    return read_ref(g_character, offsets::character::default_movement);
}

void* recoil_settings() {
    return read_ref(g_character, offsets::character::recoil_settings);
}

void* ragdoll_settings() {
    return read_ref(g_character, offsets::character::ragdoll_settings);
}

void* orbit_config() {
    return read_ref(g_controller, offsets::player::active_orbit);
}

void* read_ref(void* object, std::size_t offset) {
    if (!object) {
        return nullptr;
    }
    void* value = nullptr;
    return il2cpp::mem_read(static_cast<std::uint8_t*>(object) + offset, value) ? value : nullptr;
}

bool read_bool(void* object, std::size_t offset, bool fallback) {
    bool value = fallback;
    if (!object || !il2cpp::mem_read(static_cast<std::uint8_t*>(object) + offset, value)) {
        return fallback;
    }
    return value;
}

int read_int(void* object, std::size_t offset, int fallback) {
    int value = fallback;
    if (!object || !il2cpp::mem_read(static_cast<std::uint8_t*>(object) + offset, value)) {
        return fallback;
    }
    return value;
}

float read_float(void* object, std::size_t offset, float fallback) {
    float value = fallback;
    if (!object || !il2cpp::mem_read(static_cast<std::uint8_t*>(object) + offset, value)) {
        return fallback;
    }
    return value;
}

bool write_bool(void* object, std::size_t offset, bool value) {
    return object && il2cpp::mem_write(static_cast<std::uint8_t*>(object) + offset, value);
}

bool write_int(void* object, std::size_t offset, int value) {
    return object && il2cpp::mem_write(static_cast<std::uint8_t*>(object) + offset, value);
}

bool write_float(void* object, std::size_t offset, float value) {
    return object && il2cpp::mem_write(static_cast<std::uint8_t*>(object) + offset, value);
}

void* read_ref(void* object, Field* member) {
    return member ? read_ref(object, member->offset()) : nullptr;
}

bool read_bool(void* object, Field* member, bool fallback) {
    return member ? read_bool(object, member->offset(), fallback) : fallback;
}

int read_int(void* object, Field* member, int fallback) {
    return member ? read_int(object, member->offset(), fallback) : fallback;
}

float read_float(void* object, Field* member, float fallback) {
    return member ? read_float(object, member->offset(), fallback) : fallback;
}

bool write_bool(void* object, Field* member, bool value) {
    return member && write_bool(object, member->offset(), value);
}

bool write_int(void* object, Field* member, int value) {
    return member && write_int(object, member->offset(), value);
}

bool write_float(void* object, Field* member, float value) {
    return member && write_float(object, member->offset(), value);
}

void* invoke(Method* method, void* instance, void** args) {
    return method ? method->invoke(instance, args) : nullptr;
}

bool invoke_bool(Method* method, void* instance, bool fallback) {
    void* boxed = invoke(method, instance);
    return boxed ? il2cpp::unbox<bool>(boxed) : fallback;
}

int invoke_int(Method* method, void* instance, int fallback) {
    void* boxed = invoke(method, instance);
    return boxed ? il2cpp::unbox<int>(boxed) : fallback;
}

float invoke_float(Method* method, void* instance, float fallback) {
    void* boxed = invoke(method, instance);
    return boxed ? il2cpp::unbox<float>(boxed) : fallback;
}

void* singleton(Class* type) {
    Method* getter = find_method(type, "get_Instance", 0);
    return getter ? getter->invoke(nullptr) : nullptr;
}

void* new_object(Class* type) {
    auto& c = il2cpp::detail::ctx();
    if (!type || !c.api.object_new) {
        return nullptr;
    }
    return il2cpp::detail::spoofer::call(c.jmp_rdx, c.api.object_new, const_cast<void*>(type->raw()));
}

unity::Vector3 player_position() {
    if (g_motor) {
        if (Method* pivot = method_at(g.motor, offsets::motor::get_pivot_position, 0)) {
            void* boxed = pivot->invoke(g_motor);
            if (boxed) {
                return il2cpp::unbox<unity::Vector3>(boxed);
            }
        }
    }
    return g_transform ? unity::position(g_transform) : unity::Vector3{};
}

Quaternion player_rotation() {
    const unity::Quaternion rot = g_transform ? unity::rotation(g_transform) : unity::Quaternion{};
    return { rot.x, rot.y, rot.z, rot.w };
}

bool teleport_player(unity::Vector3 position, Quaternion rotation) {
    if (!g_motor || !g.teleport_to) {
        if (g_transform) {
            unity::set_position(g_transform, position);
            unity::set_rotation(g_transform, { rotation.x, rotation.y, rotation.z, rotation.w });
            return true;
        }
        return false;
    }
    unity::Quaternion rot{ rotation.x, rotation.y, rotation.z, rotation.w };
    void* args[] = { &position, &rot };
    g.teleport_to->invoke(g_motor, args);
    return true;
}

} // namespace il2cpp_base::game
