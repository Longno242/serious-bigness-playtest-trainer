#include "features/features.hpp"

#include "core/hooks.hpp"
#include "features/config_store.hpp"
#include "features/example_hook.hpp"
#include "features/growth.hpp"
#include "features/hotkeys.hpp"
#include "features/leaderboard_name.hpp"
#include "features/online_join.hpp"
#include "features/movement.hpp"
#include "features/player.hpp"
#include "features/player_ctrl.hpp"
#include "features/players.hpp"
#include "features/catalog.hpp"
#include "features/points.hpp"
#include "features/teleport.hpp"
#include "features/time_ctrl.hpp"
#include "features/visual_ctrl.hpp"
#include "features/visuals.hpp"
#include "features/world.hpp"
#include "game/runtime.hpp"
#include "unity/unity.hpp"

namespace il2cpp_base::features {

void install() {
    hooks::init();
    unity::init();
    game::install();
    players::install();
    world::install();
    example_hook::install();
    growth::install();
    leaderboard_name::install();
    online_join::install();
    catalog::install();
    points::install();
    time_ctrl::install();
    player_ctrl::install();
    visual_ctrl::install();
    hotkeys::install();
    config_store::install();
}

void update() {
    game::update();
    players::update();
    player::update();
    movement::update();
    time_ctrl::update();
    growth::update();
    leaderboard_name::update();
    online_join::update();
    catalog::update();
    points::update();
    player_ctrl::update();
    visual_ctrl::update();
    teleport::update();
    visuals::update();
    world::update();
    hotkeys::update();
}

void draw() {
    visuals::draw();
}

void shutdown() {
    config_store::save();
    visual_ctrl::shutdown();
    player_ctrl::shutdown();
    time_ctrl::shutdown();
    online_join::shutdown();
    catalog::shutdown();
    points::shutdown();
    growth::shutdown();
    leaderboard_name::shutdown();
    example_hook::shutdown();
    game::shutdown();
}

} // namespace il2cpp_base::features
