#include "tabs/tabs.hpp"

#include "core/main_thread.hpp"
#include "features/online_join.hpp"
#include "ui/widgets.hpp"

namespace il2cpp_base::tabs {

void online() {
    namespace o = features::online_join;
    const o::Status st = o::status();

    ui::section("Join multiplayer", [&] {
        ui::value("Party", "%s", st.party_ready ? "ready" : "waiting (main menu)");
        ui::value("Join API", "%s", st.lobby_api_ready ? "ready" : "waiting");
        ui::hint("Serious Bigness uses Epic Online Services (EOS) for sessions. Steam opens the invite overlay; "
                 "joining still needs the host lobby id or online id.");
        if (!st.last_detail.empty()) {
            ui::value("Last action", "%s", st.last_detail.c_str());
        }
    });

    ui::section("Direct join", [] {
        namespace o = features::online_join;
        ui::toggle("Skip friend-list checks", &o::bypass_friend_checks);
        ui::hint("Hooks friend gates so JoinFriend can target ids that are not on your Steam friends list.");

        ui::input("EOS lobby id", o::lobby_id, sizeof(o::lobby_id));
        if (ui::button("Join by lobby id")) {
            main_thread::post([] { o::join_by_lobby_id(); });
        }
        ui::hint("Host shares this from their session (EOS lobby id).");

        ui::input("Host product user id", o::product_user_id, sizeof(o::product_user_id));
        if (ui::button("Join by user id")) {
            main_thread::post([] { o::join_by_user_id(); });
        }

        ui::input("Connect / invite token", o::connect_token, sizeof(o::connect_token));
        if (ui::button("Join by connect string")) {
            main_thread::post([] { o::join_by_connect(); });
        }
    });

    ui::section("Steam", [] {
        namespace o = features::online_join;
        if (ui::button("Open Steam invite dialog")) {
            main_thread::post([] { o::open_steam_invite_dialog(); });
        }
        ui::hint("Same overlay as in-game invite. You still need permission to join the host EOS lobby.");
    });
}

} // namespace il2cpp_base::tabs