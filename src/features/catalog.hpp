#pragma once

#include <string>

namespace il2cpp_base::features::catalog {

inline bool unlock_all = false;
inline bool unlock_dress_up = false;
inline bool free_purchases = false;

void install();
void update();
void shutdown();

void request_grant_all();
bool ready();

struct Status {
    bool progression_ready = false;
    bool last_grant_ok = false;
    int last_props_marked = 0;
    int last_cosmetics_bought = 0;
    std::string last_detail;
};

Status status();

} // namespace il2cpp_base::features::catalog