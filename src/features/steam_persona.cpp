#include "features/steam_persona.hpp"

#include <Windows.h>

#include <cstring>
#include <string>

#include "core/logger.hpp"

namespace il2cpp_base::features::steam_persona {
namespace {

using steam_friends_iface_fn = void* (*)();
using set_persona_name_fn = bool (*)(void* self, const char* name);

// ISteamFriends::SetPersonaName slot for Steamworks SDK 1.5x (steam_api64 v018 redist).
constexpr std::size_t kSetPersonaNameVtableIndex = 9;

std::string last_pushed;
ULONGLONG last_attempt_tick = 0;

HMODULE steam_api_module() {
    if (HMODULE loaded = GetModuleHandleW(L"steam_api64.dll")) {
        return loaded;
    }
    return GetModuleHandleW(nullptr);
}

void* steam_friends_iface() {
    static steam_friends_iface_fn getter = [] {
        HMODULE mod = steam_api_module();
        return mod ? reinterpret_cast<steam_friends_iface_fn>(GetProcAddress(mod, "SteamAPI_SteamFriends_v018"))
                   : nullptr;
    }();
    return getter ? getter() : nullptr;
}

set_persona_name_fn resolve_set_persona() {
    void* friends = steam_friends_iface();
    if (!friends) {
        return nullptr;
    }
    void** vtable = *reinterpret_cast<void***>(friends);
    if (!vtable || !vtable[kSetPersonaNameVtableIndex]) {
        return nullptr;
    }
    return reinterpret_cast<set_persona_name_fn>(vtable[kSetPersonaNameVtableIndex]);
}

const char* persona_name_for_push(const char* requested) {
    if (requested && requested[0] != '\0') {
        return requested;
    }
    return nullptr;
}

} // namespace

bool set_local_persona_name(const char* name) {
    const char* text = persona_name_for_push(name);
    if (!text) {
        return false;
    }
    set_persona_name_fn set_persona = resolve_set_persona();
    if (!set_persona) {
        LOG_WARN("SteamPersona", "Steam Friends interface not available");
        return false;
    }
    void* friends = steam_friends_iface();
    if (!friends) {
        return false;
    }
    const bool ok = set_persona(friends, text);
    if (ok) {
        last_pushed = text;
        LOG_INFO("SteamPersona", "SetPersonaName -> %s", text);
    } else {
        LOG_WARN("SteamPersona", "SetPersonaName failed for %s", text);
    }
    return ok;
}

void sync_persona_name(const char* name, bool enabled) {
    if (!enabled) {
        return;
    }
    const char* text = persona_name_for_push(name);
    if (!text) {
        return;
    }
    if (last_pushed == text) {
        return;
    }
    const ULONGLONG now = GetTickCount64();
    if (now - last_attempt_tick < 5000) {
        return;
    }
    last_attempt_tick = now;
    set_local_persona_name(text);
}

} // namespace il2cpp_base::features::steam_persona