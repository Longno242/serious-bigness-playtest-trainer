#pragma once

namespace il2cpp_base::features::steam_persona {

// Push a display name through Steam's persona API so Global leaderboard rows use it for your Steam ID.
bool set_local_persona_name(const char* name);
void sync_persona_name(const char* name, bool enabled);

} // namespace il2cpp_base::features::steam_persona