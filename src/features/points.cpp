#include "features/points.hpp"

#include <algorithm>
#include <cmath>
#include <mutex>

#include "core/hooks.hpp"
#include "core/logger.hpp"
#include "game/offsets.hpp"
#include "game/runtime.hpp"

namespace il2cpp_base::features::points {
namespace {

using add_coins_fn = void (*)(void* self, int coins, const void* method);
using int_fn = int (*)(void* self, const void* method);
using bool_star_fn = bool (*)(void* self, void* star, const void* method);

add_coins_fn original_earned = nullptr;
add_coins_fn original_banked = nullptr;
int_fn original_spendable_stars = nullptr;
int_fn original_stars_spent = nullptr;
bool_star_fn original_has_star = nullptr;
bool applying = false;

il2cpp::Method* get_banked = nullptr;
il2cpp::Method* get_earned = nullptr;
il2cpp::Method* add_banked_method = nullptr;
il2cpp::Method* add_earned_method = nullptr;
il2cpp::Method* debug_add = nullptr;
il2cpp::Method* get_stars = nullptr;
il2cpp::Method* get_stars_spent = nullptr;
il2cpp::Method* get_run_coins = nullptr;

int held_banked = 0;
int held_stars = 0;
bool hold_armed = false;
bool stars_hold_armed = false;

constexpr int kInfiniteStarsValue = 99999;

int scaled(int value) {
    if (!multiplier_enabled || applying || value <= 0) {
        return value;
    }
    return static_cast<int>(std::llround(static_cast<double>(value) * static_cast<double>(std::max(0.0f, multiplier))));
}

void hk_earned(void* self, int coins, const void* method) {
    if (original_earned) {
        original_earned(self, scaled(coins), method);
    }
}

void hk_banked(void* self, int coins, const void* method) {
    if (original_banked) {
        original_banked(self, scaled(coins), method);
    }
}

int hk_spendable_stars(void* self, const void* method) {
    if (infinite_stars || stars_lock_enabled) {
        return stars_lock_enabled ? stars_lock_amount : kInfiniteStarsValue;
    }
    return original_spendable_stars ? original_spendable_stars(self, method) : 0;
}

int hk_stars_spent(void* self, const void* method) {
    if (infinite_stars) {
        return 0;
    }
    return original_stars_spent ? original_stars_spent(self, method) : 0;
}

bool hk_has_star(void* self, void* star, const void* method) {
    if (infinite_stars) {
        return true;
    }
    return original_has_star ? original_has_star(self, star, method) : false;
}

void set_banked(int target) {
    void* manager = game::progression();
    if (!manager) {
        return;
    }
    const int current = banked();
    int delta = target - current;
    if (delta == 0) {
        return;
    }
    applying = true;
    if (delta > 0 && debug_add) {
        void* args[] = { &delta };
        debug_add->invoke(manager, args);
    } else if (add_banked_method) {
        void* args[] = { &delta };
        add_banked_method->invoke(manager, args);
    }
    applying = false;
}

} // namespace

std::mutex reading_mutex;
Reading shared_reading;

void install() {
    hooks::init();
    il2cpp::Class* klass = game::klass("Assembly-CSharp.dll", "ProgressionManager", "Kaiju");
    get_banked = game::method_at(klass, game::offsets::progression::get_banked_coins, 0);
    get_earned = game::method_at(klass, game::offsets::progression::get_earned_coins, 0);
    add_banked_method = game::method_at(klass, game::offsets::progression::add_banked_coins, 1);
    add_earned_method = game::method_at(klass, game::offsets::progression::add_earned_coins, 1);
    debug_add = game::method_at(klass, game::offsets::progression::debug_add_banked_coins, 1);
    get_stars = game::method_at(klass, game::offsets::progression::get_spendable_stars, 0);
    get_stars_spent = game::method_at(klass, game::offsets::progression::get_stars_spent, 0);

    il2cpp::Class* pickup = game::klass("Assembly-CSharp.dll", "PickupSystem", "Kaiju");
    get_run_coins = game::method_at(pickup, game::offsets::pickup::get_local_coins_collected, 0);

    if (void* earned = game::native(game::offsets::progression::add_earned_coins)) {
        hooks::install("Points.AddEarnedCoins", earned, &hk_earned, &original_earned);
    } else {
        LOG_WARN("Points", "ProgressionManager.AddEarnedCoins RVA not available");
    }
    if (void* banked_addr = game::native(game::offsets::progression::add_banked_coins)) {
        hooks::install("Points.AddBankedCoins", banked_addr, &hk_banked, &original_banked);
    } else {
        LOG_WARN("Points", "ProgressionManager.AddBankedCoins RVA not available");
    }
    if (void* spendable = game::native(game::offsets::progression::get_spendable_stars)) {
        hooks::install("Points.SpendableStars", spendable, &hk_spendable_stars, &original_spendable_stars);
    }
    if (void* spent = game::native(game::offsets::progression::get_stars_spent)) {
        hooks::install("Points.StarsSpent", spent, &hk_stars_spent, &original_stars_spent);
    }
    if (void* has = game::native(game::offsets::progression::has_star)) {
        hooks::install("Points.HasStar", has, &hk_has_star, &original_has_star);
    }
}

void update() {
    if (!game::progression()) {
        hold_armed = false;
        stars_hold_armed = false;
        std::lock_guard lock(reading_mutex);
        shared_reading = {};
        return;
    }

    const int current = banked();
    if (lock_enabled) {
        if (current != lock_amount) {
            set_banked(lock_amount);
        }
        hold_armed = false;
    } else if (infinite) {
        if (!hold_armed) {
            held_banked = current;
            hold_armed = true;
        } else if (current < held_banked) {
            set_banked(held_banked);
        } else {
            held_banked = current;
        }
    } else {
        hold_armed = false;
    }

    const int current_stars = stars();
    if (stars_lock_enabled && !infinite_stars) {
        stars_hold_armed = false;
    } else if (infinite_stars) {
        if (!stars_hold_armed) {
            held_stars = current_stars;
            stars_hold_armed = true;
        } else if (current_stars < held_stars) {
            // Spendable stars are restored through the getter hook.
            held_stars = kInfiniteStarsValue;
        } else {
            held_stars = current_stars;
        }
    } else {
        stars_hold_armed = false;
    }

    Reading next;
    next.ready = true;
    next.banked = current;
    next.earned = earned();
    next.run_coins = run_coins();
    next.stars = stars();
    std::lock_guard lock(reading_mutex);
    shared_reading = next;
}

void shutdown() {
    hooks::remove("Points.AddEarnedCoins");
    hooks::remove("Points.AddBankedCoins");
    hooks::remove("Points.SpendableStars");
    hooks::remove("Points.StarsSpent");
    hooks::remove("Points.HasStar");
}

void add_banked() {
    void* manager = game::progression();
    if (!manager) {
        return;
    }
    int amount = add_amount;
    applying = true;
    if (debug_add) {
        void* args[] = { &amount };
        debug_add->invoke(manager, args);
    } else if (add_banked_method) {
        void* args[] = { &amount };
        add_banked_method->invoke(manager, args);
    }
    applying = false;
}

void add_earned() {
    void* manager = game::progression();
    if (!manager || !add_earned_method) {
        return;
    }
    int amount = add_amount;
    applying = true;
    void* args[] = { &amount };
    add_earned_method->invoke(manager, args);
    applying = false;
}

int banked() {
    void* manager = game::progression();
    return manager ? game::invoke_int(get_banked, manager, 0) : 0;
}

int earned() {
    void* manager = game::progression();
    return manager ? game::invoke_int(get_earned, manager, 0) : 0;
}

int run_coins() {
    void* pickup = game::pickup_system();
    return pickup ? game::invoke_int(get_run_coins, pickup, 0) : 0;
}

int stars() {
    void* manager = game::progression();
    return manager ? game::invoke_int(get_stars, manager, 0) : 0;
}

bool ready() {
    return game::progression() != nullptr;
}

Reading reading() {
    std::lock_guard lock(reading_mutex);
    return shared_reading;
}

} // namespace il2cpp_base::features::points
