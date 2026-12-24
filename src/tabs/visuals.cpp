#include "tabs/tabs.hpp"

#include "features/visual_ctrl.hpp"
#include "features/visuals.hpp"
#include "ui/widgets.hpp"

namespace il2cpp_base::tabs {

void visuals() {
    namespace vis = features::visuals;
    namespace game_vis = features::visual_ctrl;

    ui::section("Camera", [] {
        if (ui::matches("Custom FOV")) {
            ui::toggle("Custom FOV", &game_vis::fov_enabled);
            ui::slider("Field of view", &game_vis::fov, 30.0f, 120.0f, "%.0f");
            ui::hint("Reapplied every frame because the orbit camera rewrites FOV.");
        }
        if (ui::matches("Camera zoom")) {
            ui::toggle("Camera zoom", &game_vis::zoom_enabled);
            ui::slider("Zoom", &game_vis::zoom, 0.5f, 3.0f, "%.2fx");
        }
        if (ui::matches("Remove camera shake")) {
            ui::toggle("Remove camera shake", &game_vis::no_shake);
        }
        ui::hint("The game already uses a third-person orbit camera.");
    });

    ui::section("Atmosphere", [] {
        if (ui::matches("Saturation")) {
            ui::toggle("Saturation override", &game_vis::saturation_enabled);
            ui::slider("Saturation", &game_vis::saturation, 0.0f, 2.0f, "%.2f");
        }
        if (ui::matches("Brightness")) {
            ui::toggle("Brightness", &game_vis::brightness_enabled);
            ui::slider("Brightness", &game_vis::brightness, 0.2f, 3.0f, "%.2fx");
            ui::hint("Scales RenderSettings ambient sky, equator and ground colors.");
        }
    });

    ui::section("ESP", [] {
        ui::toggle("Enabled", &vis::esp);
        ui::toggle("Names", &vis::esp_names);
        ui::toggle("Distance", &vis::esp_distance);
        ui::toggle("Snaplines", &vis::esp_lines);
        ui::toggle("Show yourself", &vis::esp_show_local);
        ui::slider("Max distance", &vis::esp_max_distance, 10.0f, 1000.0f, "%.0fm");
        ui::color("Color", vis::esp_color);
    });

    ui::section("Crosshair", [] {
        ui::toggle("Enabled", &vis::crosshair);
        ui::slider("Size", &vis::crosshair_size, 2.0f, 20.0f, "%.0f");
        ui::color("Color", vis::crosshair_color);
    });
}

} // namespace il2cpp_base::tabs
