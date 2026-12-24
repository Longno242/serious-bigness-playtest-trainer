# Serious Bigness Playtest — IL2CPP trainer

Fork of [Il2cpp-Base](https://github.com/Longno242/Il2cpp-Base) configured for **Serious Bigness Playtest** (`kaiju.exe`): dump-backed growth, coins/stars, catalog and dress-up unlocks, EOS/online join helpers, player control, and leaderboard display overrides.

**Repo:** [Longno242/serious-bigness-playtest-trainer](https://github.com/Longno242/serious-bigness-playtest-trainer)

**Game developers:** see **[DEVELOPER.md](DEVELOPER.md)** for how leaderboard/name/score abuse works in this trainer and what to patch server-side or in Kaiju to reduce abuse.

C++ IL2CPP mod base. Intended for **offline / private playtest** use.

You get a runtime IL2CPP resolver (no dumper needed), MinHook, a DX11 ImGui menu, a class explorer, a crash handler and logging.

Mono games won't work. If the game has no `GameAssembly.dll`, use [Mono-Base](https://github.com/Longno242/Mono-Base).

## Build

Needs Windows x64, Visual Studio 2022 or 2026 with the C++ workload, CMake 3.21+ and Git.

```powershell
git clone https://github.com/Longno242/serious-bigness-playtest-trainer.git
cd serious-bigness-playtest-trainer
.\build.ps1
```

The first run downloads Dear ImGui v1.92.9b and MinHook v1.3.4 into `vendor/`. After that it just builds.

- `.\build.ps1 -Debug` for a debug build
- `.\build.ps1 -Clean` to wipe `build/` first

Output: `build/bin/Release/Il2cppBase.dll` and `build/bin/Release/SeriousBignessInject.exe`

## Use

Start Serious Bigness Playtest, then run `inject.bat` or:

```powershell
.\build\bin\Release\SeriousBignessInject.exe --wait
```

The injector looks for `kaiju.exe` and loads `Il2cppBase.dll`. The trainer waits for `GameAssembly.dll` on its own.

- **Delete** opens the menu (`kMenuKey` in `src/config.hpp`)
- The log goes to `SeriousBignessTrainer.log` next to the game exe, and to a console if `kShowConsole` is on
- While the menu is open the game's cursor is unlocked and clicks over the menu don't reach the game. Both can be turned off in Settings.

## What's in the menu

| Tab | |
| --- | --- |
| Home | game info, quick toggles, getting started |
| Player | god mode, fly/noclip, abilities, **in-game leaderboard name** overrides |
| Movement | speed, jump, gravity, movement unlocks |
| Growth | XP multiplier, level lock/cap, height past progression cap |
| Points | **coins** (multiplier, infinite, lock), **stars** (infinite, lock), **catalog** unlock |
| Online | join by **EOS lobby id**, user id, or connect token; Steam invite overlay; friend-gate bypass |
| Time | session timers, slow/fast, freeze |
| Teleport | saved positions, teleport to cursor |
| Visuals | FOV, saturation, no screen shake |
| World | fog, atmosphere tweaks |
| Player List | other `PlayerController` instances, distance, teleport |
| Explorer | browse assemblies, classes, fields and methods |
| Log | live log |
| Settings | UI scale, cursor and input options |

This build is wired to Kaiju types (`ProgressionManager`, `PartyGrowth`, `Party`, EOS lobby APIs). It does not use generic Il2cpp-Base health/ammo field guesses on the Player tab.

### Points and catalog

- **Infinite coins** — restores banked balance when it drops.
- **Infinite stars** — hooks spendable stars, stars spent, and `HasStar`.
- **Unlock all catalog items** — props and cosmetics show as owned/collected.
- **Unlock all dress-up items** — hideout wardrobe / customize checks.
- **Free cosmetic purchases** — shop buys at 0 coins / 0 stars.
- **Grant all to save file** — writes catalog topples and cosmetic ownership, then saves (use from hideout after load).

### Online

Multiplayer sessions use **Epic Online Services (EOS)**. The **Online** tab calls the same join paths as the game (`JoinLobbyById`, `Party.JoinFriend`, `FindFriendByConnect`). You still need a lobby id or host online id from the host; closed doors or host reject can block joins.

## Adding to the menu

Each tab is its own file in `src/tabs/`, and `src/menu.cpp` lists them in sidebar order. A tab is a function, a section is a card:

```cpp
// src/tabs/combat.cpp
void tabs::combat() {
    ui::section("Aimbot", [] {
        ui::toggle("Enabled", &aim::enabled);
        ui::slider("FOV", &aim::fov, 1.0f, 180.0f, "%.0f");
        ui::combo("Bone", &aim::bone, { "Head", "Neck", "Chest" });
        if (ui::button("Reset")) {
            aim::fov = 90.0f;
            ui::notify("FOV reset");
        }
    });
}

// src/menu.cpp (also declare combat() in src/tabs/tabs.hpp)
constexpr ui::Tab kTabs[] = {
    { "Home", tabs::home },
    { "Combat", tabs::combat },
    // ...
};
```

Sections fill two columns automatically. Pass `1` as the third `Tab` field for a single full-width column.

Widgets (`src/ui/widgets.hpp`):

| Widget | |
| --- | --- |
| `toggle(label, &bool)` | on/off switch |
| `slider(label, &float/&int, min, max, fmt)` | slider |
| `button(label, width)` | full width unless you give one |
| `combo(label, &int, { ... })` | dropdown |
| `segmented(id, &int, { ... })` | inline tab picker |
| `color(label, float[4])` | color picker |
| `input(hint, &std::string)` | text box |
| `text(fmt, ...)` / `value(label, fmt, ...)` | dim text / label + value row |
| `notify(fmt, ...)` | toast in the corner, safe from any thread |

Plain ImGui calls work anywhere inside a section too. Colors live in `src/ui/style.hpp`.

## Adding a feature

1. Make `src/features/my_feature.hpp/.cpp` (any `.cpp` under `src/` is picked up by CMake)
2. Call its `install()` and `update()` from `src/features/features.cpp`
3. Draw its settings from a tab in `src/tabs/`

`src/features/world.cpp` is a short complete example. `src/unity/unity.hpp` wraps the common UnityEngine calls (camera, transforms, `FindObjectsOfType`, screen, time, physics).

### Threads

The menu draws on the render thread. Calling into the game from there will crash sooner or later. `install()` and `update()` already run on Unity's main thread. From a button, queue the work:

```cpp
if (ui::button("Give money")) {
    main_thread::post([] {
        money_field->set_static<int>(999999);
    });
}
```

### Resolver

```cpp
il2cpp::Image* game = il2cpp::image("Assembly-CSharp.dll");
il2cpp::Class* player = game->klass("PlayerController", "Game");

float hp = player->field("health")->instance_value<float>(player_obj);
player->method("TakeDamage", 1)->invoke(player_obj, args);
```

Handy helpers in `src/il2cpp/helpers.hpp`: `search_class` (every assembly), `method_with_params` (pick an overload), `get_property` / `set_property`, `type_object`, `array_to_vector`, `gc_hold` / `gc_release`, `resolve_icall`, `object_to_string`.

Use the Explorer tab in the menu to browse assemblies, classes, fields (with offsets) and methods (with RVAs). Click a row to copy the name.

### Hooks

```cpp
using update_fn = void (*)(void* self, const void* method);
update_fn original = nullptr;

void hk_update(void* self, const void* method) {
    original(self, method);
}

hooks::install("Player.Update", player->method("Update", 0)->address(), &hk_update, &original);
hooks::set_enabled("Player.Update", false);
```

IL2CPP methods take `this` first (instance methods only) and a `MethodInfo*` last. `src/features/example_hook.cpp` has a full one with an on/off toggle in the menu.

## Layout

```
src/
  main.cpp        startup and shutdown
  config.hpp      name, menu key, log file, player class
  menu.cpp        sidebar tab list
  tabs/           one file per tab
  features/       the actual cheats, run on the main thread
  unity/          UnityEngine wrappers
  core/           logger, hooks, main thread queue, crash handler
  il2cpp/         resolver
  ui/             overlay, widgets, style, explorer and log pages
```

## How the resolver finds IL2CPP

Tried in order until it has everything:

1. `GetProcAddress` on `GameAssembly.dll`, `UnityPlayer.dll`, `UserAssembly.dll`
2. Walking their export tables
3. Scanning for `il2cpp_*` name strings and the `{name, function}` tables next to them
4. LEA/MOV slots in UnityPlayer
5. Byte patterns for `domain_get` / `thread_attach`

If init fails the log names every export it couldn't find.

## Disclaimer

For offline and single-player games you own. Don't use it on live services.
