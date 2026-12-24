#pragma once

namespace il2cpp_base::features::config_store {

void install();
void save();
void load();
void apply_preset(int preset);
const char* path();

} // namespace il2cpp_base::features::config_store
