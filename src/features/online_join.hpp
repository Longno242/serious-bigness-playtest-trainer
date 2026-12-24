#pragma once

#include <string>

namespace il2cpp_base::features::online_join {

inline bool bypass_friend_checks = true;
inline char lobby_id[96]{};
inline char product_user_id[96]{};
inline char connect_token[128]{};

void install();
void update();
void shutdown();

void join_by_lobby_id();
void join_by_user_id();
void join_by_connect();
void open_steam_invite_dialog();

struct Status {
    bool party_ready = false;
    bool lobby_api_ready = false;
    std::string last_detail;
};

Status status();

} // namespace il2cpp_base::features::online_join