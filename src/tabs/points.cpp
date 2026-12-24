#include "tabs/tabs.hpp"

#include "core/main_thread.hpp"
#include "features/catalog.hpp"
#include "features/points.hpp"
#include "ui/widgets.hpp"

namespace il2cpp_base::tabs {

void points() {
    namespace p = features::points;

    ui::section("Currency", [] {
        const p::Reading now = p::reading();
        ui::value("Ready", "%s", now.ready ? "yes" : "waiting");
        ui::value("Banked coins", "%d", now.banked);
        ui::value("Earned coins", "%d", now.earned);
        ui::value("Run coins", "%d", now.run_coins);
        ui::value("Spendable stars", "%d", now.stars);
        ui::hint("This game has no Points class. Trainer points map to coins, with stars shown separately.");
        ui::hint("Coin changes can persist through KEY_COINS_BANKED / KEY_COINS_EARNED.");
    });

    ui::section("Awards", [] {
        if (ui::matches("Points multiplier")) {
            ui::toggle("Points multiplier", &p::multiplier_enabled);
            ui::slider("Multiplier", &p::multiplier, 1.0f, 100.0f, "%.1fx");
            ui::hint("Hooks AddEarnedCoins and AddBankedCoins.");
        }
        ui::input_int("Amount", &p::add_amount);
        if (ui::button("Add banked coins")) {
            main_thread::post([] { p::add_banked(); });
        }
        if (ui::button("Add earned coins")) {
            main_thread::post([] { p::add_earned(); });
        }
    });

    ui::section("Catalog", [] {
        namespace c = features::catalog;
        const c::Status st = c::status();
        ui::value("Progression", "%s", st.progression_ready ? "ready" : "waiting");
        ui::toggle("Unlock all catalog items", &c::unlock_all);
        ui::toggle("Unlock all dress-up items", &c::unlock_dress_up);
        ui::hint("Catalog props + customize / dress-up cosmetics (hideout wardrobe).");
        ui::toggle("Free cosmetic purchases", &c::free_purchases);
        ui::hint("Hooks shop buys to cost 0 coins and 0 stars.");
        if (ui::button("Grant all to save file")) {
            main_thread::post([] { c::request_grant_all(); });
        }
        ui::hint("Writes catalog topples and cosmetic ownership, then saves. Open hideout first.");
        if (!st.last_detail.empty()) {
            ui::value("Last grant", "%s", st.last_detail.c_str());
            ui::value("Props marked", "%d", st.last_props_marked);
            ui::value("Cosmetics bought", "%d", st.last_cosmetics_bought);
        }
    });

    ui::section("Balance", [] {
        if (ui::matches("Infinite points")) {
            ui::toggle("Infinite coins", &p::infinite);
            ui::hint("Restores banked coins if the balance drops.");
        }
        if (ui::matches("Points lock")) {
            ui::toggle("Coin lock", &p::lock_enabled);
            ui::input_int("Locked amount", &p::lock_amount);
        }
        if (ui::matches("Infinite stars")) {
            ui::toggle("Infinite stars", &p::infinite_stars);
            ui::hint("Hooks spendable stars, stars spent, and HasStar.");
        }
        ui::toggle("Star lock", &p::stars_lock_enabled);
        if (p::stars_lock_enabled) {
            ui::input_int("Locked stars", &p::stars_lock_amount);
        }
    });
}

} // namespace il2cpp_base::tabs
