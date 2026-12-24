#pragma once

#include "game/runtime.hpp"
#include "unity/unity.hpp"

namespace il2cpp_base::features::teleport {

inline float step = 5.0f;

void update();
void save();
void load();
void reset();
void nudge(float x, float y, float z);
bool has_saved();
unity::Vector3 saved();
unity::Vector3 current();

} // namespace il2cpp_base::features::teleport
