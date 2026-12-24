#pragma once

namespace il2cpp_base::features::points {

inline bool multiplier_enabled = false;
inline float multiplier = 2.0f;
inline bool infinite = false;
inline bool infinite_stars = false;
inline bool lock_enabled = false;
inline bool stars_lock_enabled = false;
inline int stars_lock_amount = 99;
inline int lock_amount = 0;
inline int add_amount = 100;

void install();
void update();
void shutdown();

void add_banked();
void add_earned();

struct Reading {
    bool ready = false;
    int banked = 0;
    int earned = 0;
    int run_coins = 0;
    int stars = 0;
};

Reading reading();

int banked();
int earned();
int run_coins();
int stars();
bool ready();

} // namespace il2cpp_base::features::points
