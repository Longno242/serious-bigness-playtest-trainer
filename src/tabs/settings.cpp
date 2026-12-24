#include "tabs/tabs.hpp"

#include "config.hpp"
#include "core/main_thread.hpp"
#include "features/config_store.hpp"
#include "features/hotkeys.hpp"
#include "il2cpp/resolver.hpp"
#include "ui/overlay.hpp"
#include "ui/style.hpp"
#include "ui/widgets.hpp"

namespace il2cpp_base::tabs {

void settings() {
    ui::Options& options = ui::options();

    ui::section("Interface", [&] {
        float scale = ui::style::scale();
        if (ui::slider("UI scale", &scale, 0.75f, 2.0f, "%.2f")) {
            ui::style::set_scale(scale);
        }
        ui::toggle("Watermark", &options.watermark);
        ui::toggle("Software cursor", &options.software_cursor);
    });

    ui::section("Input", [&] {
        ui::toggle("Block game input over menu", &options.block_input);
        ui::toggle("Unlock cursor while open", &options.unlock_cursor);
    });

    ui::section("Hotkeys", [] {
        ui::hint("Click a bind, then press a key. Escape clears it. Delete stays reserved for the menu.");
        for (int i = 0; i < static_cast<int>(features::hotkeys::Action::Count); ++i) {
            const auto action = static_cast<features::hotkeys::Action>(i);
            int vk = features::hotkeys::bind(action);
            if (ui::keybind(features::hotkeys::name(action), &vk)) {
                features::hotkeys::set_bind(action, vk);
            }
        }
    });

    ui::section("Configuration", [] {
        ui::value("File", "%s", features::config_store::path());
        if (ui::button("Save")) {
            features::config_store::save();
            ui::notify("Config saved");
        }
        if (ui::button("Load")) {
            features::config_store::load();
            ui::notify("Config loaded");
        }
        ui::value("Version", "%s", IL2CPP_BASE_VERSION);
        ui::value("Menu key", "%s", ui::overlay::menu_key_name());
        ui::value("IL2CPP", "%s", il2cpp::ready() ? "ready" : "waiting");
        ui::value("Log file", "%s", config::kLogFileName);
    });
}

} // namespace il2cpp_base::tabs
