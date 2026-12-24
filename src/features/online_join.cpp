#include "features/online_join.hpp"

#include <cstring>
#include <string>
#include "core/hooks.hpp"
#include "core/logger.hpp"
#include "game/offsets.hpp"
#include "game/runtime.hpp"
#include "il2cpp/helpers.hpp"

namespace il2cpp_base::features::online_join {
namespace {

using bool_fn = bool (*)(void* self, const void* method);
using bool_1_fn = bool (*)(void* self, void* arg0, const void* method);

bool_fn original_can_accept_join = nullptr;
bool_1_fn original_is_recognized_friend = nullptr;

il2cpp::Class* party_class = nullptr;
il2cpp::Method* join_lobby_by_id = nullptr;
il2cpp::Method* join_friend = nullptr;
il2cpp::Method* find_friend_by_connect = nullptr;
il2cpp::Method* open_steam_invite = nullptr;
il2cpp::Field* party_social_field = nullptr;
il2cpp::Field* social_lobby_field = nullptr;

Status shared_status;

bool hk_can_accept_join(void* self, const void* method) {
    if (bypass_friend_checks) {
        return true;
    }
    return original_can_accept_join ? original_can_accept_join(self, method) : true;
}

bool hk_is_recognized_friend(void* self, void* user_id, const void* method) {
    if (bypass_friend_checks) {
        return true;
    }
    return original_is_recognized_friend ? original_is_recognized_friend(self, user_id, method) : false;
}

void* game_party() {
    void* manager = game::game_manager();
    return manager ? game::read_ref(manager, game::offsets::game_manager::party) : nullptr;
}

void* eos_lobby_from_party(void* party) {
    if (!party) {
        return nullptr;
    }
    if (party_class) {
        for (il2cpp::Field* field : party_class->fields()) {
            if (field->type().find("EosLobby") != std::string::npos) {
                if (void* lobby = game::read_ref(party, field)) {
                    return lobby;
                }
            }
        }
    }
    if (party_social_field) {
        void* social = game::read_ref(party, party_social_field);
        if (social && social_lobby_field) {
            return game::read_ref(social, social_lobby_field);
        }
        if (social) {
            void* social_class = il2cpp::class_of(social);
            if (!social_class) {
                return nullptr;
            }
            const char* name = nullptr;
            auto& c = il2cpp::detail::ctx();
            if (c.api.get_class_name) {
                name = il2cpp::detail::spoofer::call(c.jmp_rdx, c.api.get_class_name, social_class);
            }
            const char* ns = c.api.get_class_namespace
                                 ? il2cpp::detail::spoofer::call(c.jmp_rdx, c.api.get_class_namespace, social_class)
                                 : "";
            if (il2cpp::Class* social_klass = name ? il2cpp::search_class(name, ns ? ns : "") : nullptr) {
                for (il2cpp::Field* field : social_klass->fields()) {
                    if (field->type().find("EosLobby") != std::string::npos) {
                        return game::read_ref(social, field);
                    }
                }
            }
        }
    }
    return nullptr;
}

void set_detail(std::string detail) {
    shared_status.last_detail = std::move(detail);
}

bool invoke_with_string(il2cpp::Method* method, void* instance, const char* text) {
    if (!method || !text || text[0] == '\0') {
        return false;
    }
    void* str = il2cpp::string_to_il2cpp(text);
    if (!str) {
        return false;
    }
    void* args[] = {str};
    method->invoke(instance, args);
    return true;
}

void try_install_friend_bypass_hooks() {
    if (party_class) {
        if (il2cpp::Method* can_accept = party_class->method("CanAcceptJoin", 0)) {
            if (can_accept->address()) {
                hooks::install("Online.CanAcceptJoin", can_accept->address(),
                               reinterpret_cast<void*>(hk_can_accept_join),
                               reinterpret_cast<void**>(&original_can_accept_join));
            }
        }
        for (const char* name :
             {"IsRecognizedFriend", "IsFriend", "IsOnFriendsList", "IsInFriendsList"}) {
            if (il2cpp::Method* method = party_class->method(name, 1)) {
                if (!method->address()) {
                    continue;
                }
                hooks::install("Online.PartyFriendGate", method->address(),
                               reinterpret_cast<void*>(hk_is_recognized_friend),
                               reinterpret_cast<void**>(&original_is_recognized_friend));
                break;
            }
        }
    }
}

} // namespace

void install() {
    hooks::init();
    party_class = game::klass("Assembly-CSharp.dll", "Party", "Kaiju");
    il2cpp::Class* eos_lobby_class = game::klass("Assembly-CSharp.dll", "EosLobby", "Kaiju.Network");

    if (party_class) {
        for (const char* name : {"social", "online", "network"}) {
            if (il2cpp::Field* field = party_class->field(name)) {
                party_social_field = field;
                break;
            }
        }
        join_friend = party_class->method("JoinFriend", 1);
        if (!join_friend) {
            join_friend = party_class->method("JoinFriend", -1);
        }
        find_friend_by_connect = party_class->method("FindFriendByConnect", 1);
        if (!find_friend_by_connect) {
            find_friend_by_connect = party_class->method("FindFriendByConnect", -1);
        }
        open_steam_invite = party_class->method("OpenSteamInviteDialog", 0);
    }

    if (eos_lobby_class) {
        join_lobby_by_id = eos_lobby_class->method("JoinLobbyById", 1);
        if (!join_lobby_by_id) {
            join_lobby_by_id = eos_lobby_class->method("JoinLobbyById", -1);
        }
    }

    if (party_social_field) {
        const std::string& social_type = party_social_field->type();
        if (il2cpp::Class* social_klass = il2cpp::search_class(social_type, "Kaiju.Network")) {
            for (il2cpp::Field* field : social_klass->fields()) {
                if (field->type().find("EosLobby") != std::string::npos) {
                    social_lobby_field = field;
                    break;
                }
            }
        }
    }

    try_install_friend_bypass_hooks();

    LOG_INFO("Online", "party=%s joinLobbyById=%s joinFriend=%s",
             party_class ? "yes" : "no",
             join_lobby_by_id ? "yes" : "no",
             join_friend ? "yes" : "no");
}

void update() {
    Status next;
    void* party = game_party();
    next.party_ready = party != nullptr;
    next.lobby_api_ready = join_lobby_by_id != nullptr || join_friend != nullptr;
    next.last_detail = shared_status.last_detail;
    shared_status = next;
}

void shutdown() {
    hooks::remove("Online.CanAcceptJoin");
    hooks::remove("Online.PartyFriendGate");
}

void join_by_lobby_id() {
    void* party = game_party();
    if (!party) {
        set_detail("GameManager / Party not ready (reach main menu)");
        return;
    }
    if (lobby_id[0] == '\0') {
        set_detail("Enter an EOS lobby id first");
        return;
    }
    void* lobby = eos_lobby_from_party(party);
    if (!lobby) {
        set_detail("EosLobby not found on Party (online login may be required)");
        return;
    }
    if (!join_lobby_by_id) {
        set_detail("JoinLobbyById method not resolved");
        return;
    }
    if (invoke_with_string(join_lobby_by_id, lobby, lobby_id)) {
        set_detail(std::string("JoinLobbyById requested: ") + lobby_id);
        LOG_INFO("Online", "JoinLobbyById %s", lobby_id);
    } else {
        set_detail("JoinLobbyById call failed");
    }
}

void join_by_user_id() {
    void* party = game_party();
    if (!party) {
        set_detail("Party not ready");
        return;
    }
    if (product_user_id[0] == '\0') {
        set_detail("Enter a host product user id (EOS/online id)");
        return;
    }
    if (!join_friend) {
        set_detail("Party.JoinFriend not resolved");
        return;
    }
    if (invoke_with_string(join_friend, party, product_user_id)) {
        set_detail(std::string("JoinFriend requested: ") + product_user_id);
    } else {
        set_detail("JoinFriend call failed");
    }
}

void join_by_connect() {
    void* party = game_party();
    if (!party) {
        set_detail("Party not ready");
        return;
    }
    if (connect_token[0] == '\0') {
        set_detail("Enter a connect string / invite token");
        return;
    }
    if (!find_friend_by_connect) {
        set_detail("FindFriendByConnect not resolved");
        return;
    }
    if (invoke_with_string(find_friend_by_connect, party, connect_token)) {
        set_detail("FindFriendByConnect sent");
    } else {
        set_detail("FindFriendByConnect call failed");
    }
}

void open_steam_invite_dialog() {
    void* party = game_party();
    if (!party || !open_steam_invite) {
        set_detail("Steam invite dialog not available");
        return;
    }
    open_steam_invite->invoke(party);
    set_detail("Opened Steam invite dialog");
}

Status status() {
    return shared_status;
}

} // namespace il2cpp_base::features::online_join