# Serious Bigness Playtest — client trust PoC

Proof of concept for **Serious Bigness Playtest** (`kaiju.exe`). It shows what a local IL2CPP client can change when the game trusts client-side state: growth, coins, stars, catalog ownership, leaderboard labels, EOS join paths, and other `PlayerController` instances in a session.

Read **[DEVELOPER.md](DEVELOPER.md)** first if you are patching the game. That file lists each surface, whether it is local-only or can affect a session, and what to enforce on the host or backend.

This package does not include game files, dumps, or credentials.

## Build

Windows x64, Visual Studio 2022 or newer with the C++ workload, CMake 3.21+, Git.

```powershell
.\build.ps1
```

The first run clones Dear ImGui v1.92.9b and MinHook v1.3.4 into `vendor/`. After that it only builds.

- `.\build.ps1 -Debug` — debug build
- `.\build.ps1 -Clean` — delete `build/` first
- `.\build.ps1 -NoFetch` — fail if `vendor/` is missing (offline)

Output:

- `build/bin/Release/Il2cppBase.dll`
- `build/bin/Release/SeriousBignessInject.exe`

## Run

Start the game, then:

```powershell
.\build\bin\Release\SeriousBignessInject.exe --wait
```

Or `inject.bat` after a local build.

- **Delete** opens the menu (`kMenuKey` in `src/config.hpp`)
- Log: `SeriousBignessTrainer.log` next to `kaiju.exe`
- Config: `SeriousBignessTrainer.cfg` next to `kaiju.exe`

## Menu

| Tab | What it demonstrates |
| --- | --- |
| Home | Attach status and a few toggles |
| Player | Ragdoll/ability locks, local leaderboard name overrides |
| Movement | Speed, jump, gravity, noclip |
| Growth | XP, level cap, height past the progression sheet |
| Points | Coins, stars, catalog and dress-up ownership |
| Online | EOS lobby / user / connect join, friend-gate bypass |
| Co-op | Actions on other `PlayerController` instances in the scene |
| Time | `timeScale` and session timers |
| Teleport | Saved positions |
| Visuals | FOV, saturation, ESP overlay |
| World | Fog, FPS, VSync |
| Player List | Other players in the scene |
| Explorer | Assemblies, classes, fields, methods |
| Log | Live log |
| Settings | Scale, cursor, hotkeys, config |

Offsets live in `src/game/offsets.hpp`. After a game update they need to be checked against the new `GameAssembly.dll`.

## Layout

```
src/
  main.cpp        startup
  config.hpp      name, menu key, log file
  menu.cpp        tab list
  tabs/           menu pages
  features/       game hooks and writes
  game/           Kaiju offsets and runtime lookup
  unity/          UnityEngine wrappers
  core/           logger, hooks, main thread, crash handler
  il2cpp/         runtime resolver
  ui/             overlay and widgets
```

Game calls from the menu must go through `main_thread::post`. `features::install()` and `features::update()` already run on Unity's main thread.

## Disclaimer

For private playtest research on a copy of the game you own. Do not use it on live services.
