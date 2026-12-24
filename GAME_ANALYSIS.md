# Serious Bigness Playtest — Game Analysis

Dump: `C:\Users\veron\Desktop\GameDump\Serious Bigness Playtest-2026-12-23-0742`  
Installed build: `C:\Program Files (x86)\Steam\steamapps\common\Serious Bigness Playtest`  
Process: `kaiju.exe`  
Company / product: Gutsy Games / Kaiju  
Unity: **6000.3.19f1** (IL2CPP, `GameAssembly.dll`)  
Dump time: 2026-12-23 07:42  
GameAssembly stamp: `0x6B280F94`

This document only records names, fields, methods, and offsets that appear in the dump. Trainer field reads and method binds use those dump offsets and RVAs. Class objects are still resolved by name so `FindObjectsByType` and hooks have a live `Il2CppClass*`. `SingletonMonoBehaviour.get_Instance` stays a runtime lookup because the dump lists that generic method RVA as `0x0`.

## 1. IL2CPP base architecture

The cloned foundation is [Longno242/Il2cpp-Base](https://github.com/Longno242/Il2cpp-Base).

| Layer | Role |
| --- | --- |
| `src/main.cpp` | Waits for `GameAssembly.dll`, calls `il2cpp::init()`, installs the DX11 overlay |
| `src/il2cpp/` | Runtime resolver: exports, signature scan, class/field/method lookup, `runtime_invoke` |
| `src/core/` | Logger, MinHook wrapper, crash handler, main-thread queue |
| `src/unity/` | Thin UnityEngine wrappers (camera, transform, time, physics, fog) |
| `src/features/` | Per-frame work on the Unity main thread |
| `src/ui/` + `src/tabs/` | ImGui overlay, widgets, sidebar tabs |
| `src/menu.cpp` | Tab list |

Main-thread rule: `features::install()` / `features::update()` run from the game window procedure. Menu buttons that touch the game must use `main_thread::post`. The overlay Present path is independent of `Time.timeScale`, so the trainer UI stays alive if gameplay time is frozen.

The stock Player / Movement tabs guess field names such as `health` and `moveSpeed`. Those names are not present on this game's player types. Game-specific modules replace those guesses.

## 2. Assemblies that matter

Game code lives mainly in:

- `Assembly-CSharp.dll` — `Kaiju.*` gameplay, UI, rendering, networking
- `Gutsy.Core.dll` — motor, camera, time, screen shake, singletons
- `Kaiju.Tiles.dll` — tile/path helpers, not needed for the trainer
- Unity modules — `UnityEngine.CoreModule`, `PhysicsModule`, URP, Input System

`Assembly-CSharp` uses the `Kaiju` namespace. Nested types such as `Kaiju.PlayerController.Ability` exist. Singletons inherit `Gutsy.Core.SingletonMonoBehaviour<T>` with `get_Instance()`.

Relevant engine APIs confirmed in the dump:

- `UnityEngine.Time.get_timeScale` / `set_timeScale`
- `UnityEngine.Time.get_deltaTime` / `get_unscaledDeltaTime` / `get_unscaledTime`
- `UnityEngine.Camera.get_main` / `get_fieldOfView` / `set_fieldOfView`
- `UnityEngine.Transform.get_position` / `set_position` / `get_forward` / `get_rotation`
- `UnityEngine.Physics.get_gravity` — `set_gravity` is **not** present in this dump
- `UnityEngine.Rigidbody.get_linearVelocity` / `set_linearVelocity` / `set_isKinematic` / `set_detectCollisions`
- `UnityEngine.Collider.get_enabled` / `set_enabled`
- `UnityEngine.Application.get_productName` / `get_unityVersionMaj` — `get_unityVersion` is **not** present
- `UnityEngine.Object.FindObjectsByType(Type, FindObjectsInactive, FindObjectsSortMode)` — `FindObjectsOfType(Type)` is **not** present
- `UnityEngine.Cursor.set_visible` / `get_lockState` / `set_lockState` — `get_visible` is **not** present

## 3. Player and movement

### `Kaiju.PlayerController` (`Assembly-CSharp`, extends `MonoBehaviour`)

Primary player object. Static accessors:

- `get_Instances()`
- `get_Leader()`
- `get_LocalLeader()`
- `get_IsLocal()`
- `get_IsReplica()`

Useful instance members:

| Member | Kind | Notes |
| --- | --- | --- |
| `thisCharacter` | field `Kaiju.CharacterActor` | Body / locomotion |
| `thisCamera` | field `UnityEngine.Camera` | Player camera |
| `config` | field `Kaiju.PlayerConfig` | Movement, jump-adjacent, recoil, camera configs |
| `cameraController` | field `Gutsy.Core.OrbitCameraController` | Orbit camera |
| `activeOrbitConfig` | field `Gutsy.Core.OrbitCameraConfig` | Includes `fieldOfView` |
| `growth` | field `Kaiju.PartyGrowth` | Party growth |
| `ownGrowth` | field `Kaiju.PlayerGrowth` | This player's XP/level |
| `chompLocked` / `runLocked` | bool fields | Ability locks |
| `levelRespawnTimer` | float | Level leash / respawn timer |
| `GetCharacter()` | method | Character actor |
| `GetGameCamera()` | method | Camera |
| `GetGrowth()` / `GetOwnGrowth()` | methods | Growth objects |
| `SetAbilityLocked(Ability, bool)` | method | `Ability.Chomp = 1`, `Ability.Run = 2` |
| `Update()` | method | Per-frame player tick |

The game already uses a third-person orbit camera (`OrbitCameraController` + `TopDownCameraController`). A separate third-person toggle is unnecessary.

### `Kaiju.CharacterActor`

Locomotion, jump, dash, ragdoll, size.

| Member | Notes |
| --- | --- |
| `motor` | `Gutsy.Core.CharacterMotor` |
| `jumpConfig` | `Gutsy.JumpConfig` (`minJumpHeight`, `maxJumpHeight`) |
| `defaultMovement` | `MovementSpeeds` (`maxWalkSpeed`, `timeToReachMaxWalkSpeed`) |
| `recoilSettings` | Collision recoil, not gun recoil |
| `ragdollSettings` | Includes `fallHeight` |
| `TryStartJump(float)` | Jump entry |
| `CancelRagdoll()` | Public ragdoll cancel |
| `BeginFallRagdoll(float, string)` | Fall knockdown |
| `UpdateFallRagdoll()` | Fall ragdoll tick |
| `get_IsAlive()` | Present; dump does not show a health pool |
| `SetSteering(...)` | Movement input |
| `get_Height()` / `get_Size()` / `set_Size(float)` | Current size |

No `health`, `stamina`, `ammo`, or weapon inventory fields exist on this class.

### `Gutsy.Core.CharacterMotor`

Physics body used by the character.

- `TeleportTo(Vector3, Quaternion)`
- `PausePhysics(bool, Handle&)` / `ResumePhysics(Handle&)`
- `SetGravity(float)`
- `SetSteering(...)`
- `Impulse(...)`
- `get_Rigidbody()` / `get_IsGrounded()` / `get_PivotPosition()`

### `Kaiju.PlayerConfig`

Holds `MovementSettings` with `level` and `overworld` `MovementSpeeds`, plus dash, slide, recoil, crouch, ragdoll, and camera settings. Speed multipliers should scale `maxWalkSpeed` on the live movement objects and restore the originals when disabled.

## 4. Growth system

Growth is XP → level → size. It is not a Unity `health`-style float.

### `Kaiju.PlayerGrowth`

| Field | Type | Offset |
| --- | --- | --- |
| `xp` | int | `0x10` |
| `level` | int | `0x14` |
| `pendingLevel` | int | `0x18` |
| `startXp` | int | `0x1C` |
| `xpRemainder` | float | `0x20` |
| `pendingSinceTime` | float | `0x24` |
| `Owner` | `PlayerController` | `0x28` |

Getters: `get_Xp`, `get_Level`, `get_PendingLevel`, `get_Size`, `get_LevelProgress`, `get_CanonicalSize`, `get_CollectedXp`.

### `Kaiju.PartyGrowth`

Owns the party growth state and world-scale application.

| Field | Type |
| --- | --- |
| `level` | int |
| `maxLevel` | int |
| `pendingLevel` | int |
| `pendingMaxLevel` | int |
| `mode` | `GrowthMode` (`Shared = 0`, `PerPlayer = 1`) |
| `players` | list of `PlayerGrowth` |

Award / apply methods:

- `AddOrbXp(PlayerGrowth, float)`
- `AddXp(PlayerGrowth, int)`
- `EarnXp(ProgressionDatabase, PlayerGrowth, int)` (private)
- `TryApplyPendingLevelUp(PlayerGrowth, bool)`
- `JumpToLevel(PlayerGrowth, int)`
- `JumpToLevel(int)`
- `get_MaxLevel()` / `get_Level()` / `get_Size()`

`Kaiju.GameManager.growth` holds the active `PartyGrowth`. `PlayerController.BindGrowth` attaches it.

### Size / scale

`Kaiju.WorldScaleSystem` stores `Level`, `MaxLevel`, `CanonicalSize`, and applies world scale. `Kaiju.Database.ProgressionDatabase` maps XP and level to size through `PlayerLevelsSheet` / `PlayerLevelsRow` (`startingXP`, `xPThisLevel`, `totalXP`, `canonicalSize`, `minSize`, `maxSize`).

Safe growth operations:

- Multiply awards by hooking `AddXp` and `AddOrbXp`
- Jump with `JumpToLevel`
- Read max from `PartyGrowth.get_MaxLevel()` or `WorldScaleSystem.get_MaxLevel()`
- Lock by re-applying the chosen level if the live level drifts

Writing HUD labels alone would not change size. Size follows growth level through `WorldScaleSystem`.

## 5. Points, coins, and stars

There is no class named Points. The spendable currencies are **coins** and **stars**.

### Coins — `Kaiju.ProgressionManager`

| Method | Role |
| --- | --- |
| `get_EarnedCoins()` | Unbanked run earnings |
| `get_BankedCoins()` | Wallet |
| `AddEarnedCoins(int)` | Award earned coins |
| `AddBankedCoins(int)` | Award banked coins |
| `BankEarnings()` | Move earned into banked |
| `DebugAddBankedCoins(int)` | Debug wallet add |
| `TryBuyCosmetic(string, int, int)` | Spend coins and stars |

Save keys in the dump: `KEY_COINS_EARNED`, `KEY_COINS_BANKED`. Changing these values can persist through the game's own save path.

### Run coins — `Kaiju.PickupSystem`

- `get_LocalCoinsCollected()` / `set_LocalCoinsCollected(int)`
- Pickups are `Kaiju.PickupKind.Coin = 0` or `Star = 1`
- `GameManager.OnPickupCollected` handles collection
- HUD: `HudController.ShowCoins`, `ShowBank`

### Stars — `ProgressionManager`

- `get_SpendableStars()`
- `get_StarsSpent()`
- `CountOwnStars()`
- `MarkStarEarned(StarDefinition)`
- Save keys: `KEY_STARS_FOUND`, `KEY_STARS_SPENT`

Trainer "points" features map onto banked/earned coins, with stars shown as a second verified currency. Multipliers belong on `AddEarnedCoins` / `AddBankedCoins`, not on HUD text.

## 6. Time and timers

Two clocks exist.

### Simulation time

- `UnityEngine.Time.timeScale`
- `Gutsy.Core.TimeSystem` keeps a priority map and writes time scale from `Update()` via `AddTimeScale(float, int, Action)` / `RemoveTimeScale(Handle)`

Setting `Time.timeScale` once is not enough if `TimeSystem` overwrites it. The trainer hooks `Time.set_timeScale` and/or re-applies after `TimeSystem.Update`.

### Run clock — `Kaiju.GameManager`

| Field | Offset | Role |
| --- | --- | --- |
| `sessionTime` | `0x530` | Run clock |
| `sessionElapsed` | `0x534` | Elapsed run time |
| `sessionTimeLimit` | `0x538` | Time limit |
| `fullClearTimer` | `0x564` | Full-clear hold |
| `tutorialPhaseTime` | `0x484` | Tutorial timer |

Methods: `get_RunTimeRemaining()`, `get_SessionTimeRemaining()`, `get_SessionElapsed()`, `get_RunIsTimed()`, `get_IsPaused()`.

`PlayerController.levelRespawnTimer` is a separate gameplay countdown.

Freeze Time / Freeze Timers should hold `sessionTime`, `sessionElapsed`, and related timers. Pause World should set time scale to 0 while the overlay continues to draw. Slow Motion / Fast Forward / Time Speed Multiplier all go through time scale.

There is no day/night clock class in the dump. Time control means simulation speed plus the run timers above.

## 7. Combat applicability

This is a growth / physics kaiju game. The dump has **no** firearm, ammo, magazine, reload, hitscan, or bullet-spread systems.

Present combat-adjacent systems:

- Chomp: `Kaiju.PlayerChomp`
- Stomp / ground pound / dash / super dash
- Collision recoil: `CharacterActor.RecoilSettings.speed`
- Knockback / ragdoll
- `Gutsy.Core.ProjectileSystem` exists in Gutsy.Core, but no player weapon class in `Assembly-CSharp` uses ammo

Do **not** implement Infinite Ammo, No Reload, Rapid Fire, or Spread Adjustment. Recoil Adjustment can scale `RecoilSettings.speed`. Damage Multiplier / One-Hit Elimination have no verified player damage stat.

## 8. Visuals

| Feature | Verified path |
| --- | --- |
| FOV | `Camera.fieldOfView` and `OrbitCameraConfig.fieldOfView` (`0x18`) |
| Camera zoom | Same FOV path; game is already orbit/third-person |
| Camera shake | `Gutsy.Core.ScreenShakeSystem.PlayOneShot` / `StartLooping` / `LateUpdate` |
| Saturation | `Kaiju.Rendering.AtmosphereDriver` has `hasSaturationOverride` and `KaijuSaturationSettings` (`saturationMin`/`Max`/`Start`/`End`) |
| Brightness | No dedicated brightness slider class. `RenderSettings` ambient sky/equator/ground colors exist |
| Fog | `RenderSettings.fog` plus `KaijuFogSettings` |

`PlayerController.ApplyFieldOfViewOffset` and growth-spurt FOV springs can overwrite a one-shot camera FOV write, so FOV must be applied every frame while enabled.

## 9. Interaction and restrictions

- Interact: `PlayerController.interactInput`, `IsInteractHeld`, `interactPreviewCompleted`
- Ability locks: `SetAbilityLocked`, `chompLocked`, `runLocked`
- Level leash / respawn: `levelRespawnTimer`, `levelRespawnOutside`
- Pause: `GameManager.get_IsPaused()`

Instant Interaction can force `interactPreviewCompleted` and treat interact as complete. Unlock Movement can clear chomp/run locks through `SetAbilityLocked`.

## 10. Safest runtime interaction

1. Resolve classes by assembly + namespace + name after `il2cpp::init()`.
2. Bind methods by dump RVA and read or write fields by dump offset. Confirm the live GameAssembly stamp matches `0x6B280F94`.
3. Read live objects through getters / `SingletonMonoBehaviour.get_Instance()` / `PlayerController.get_LocalLeader()`.
4. Prefer public methods (`JumpToLevel`, `AddBankedCoins`, `TeleportTo`, `SetAbilityLocked`, `CancelRagdoll`) over raw writes.
5. Use field writes only when no setter exists (`PlayerGrowth.xp`, `GameManager.sessionTime`).
6. Cache bound `Method*` values after first resolve. Do not scan assemblies every frame.
7. Re-read live Unity objects every tick and drop them when `m_CachedPtr` is null. This Unity 6000 build's `il2cpp_gchandle_free` / `il2cpp_gchandle_get_target` treat the handle as a GC heap pointer, so a truncated `uint32_t` handle will crash.
8. Restore original movement, jump, FOV, gravity, and time-scale values when a feature turns off.
9. Keep hooks optional and independently toggleable.

Dump RVAs match this playtest build. A later GameAssembly stamp needs a fresh dump before those RVAs are reused.

## 11. Feature support matrix

### Supported by verified game systems

**Growth:** multiplier, instant apply, freeze/lock, max level, custom level.

**Points:** coin multiplier, instant/custom add, infinite/lock on banked coins, stars as a secondary currency.

**Time:** time scale, slow motion, fast forward, freeze simulation, freeze run timers, pause world.

**Player:** ragdoll/fall protection in place of health, speed multiplier, jump height, super jump impulse, noclip, fly, freeze player.

**Gameplay:** gravity through `CharacterMotor.SetGravity` / `gravityMagnitude`, physics pause, ability unlock, instant interaction, leash timer freeze.

**Visual:** FOV, zoom via FOV, shake removal, saturation override, fog, FPS/VSync.

**QoL:** teleport, save/load/reset position, hotkeys, presets, config file.

### Not supported — do not add fake toggles

- God Mode / Infinite Health as a health pool
- Infinite Stamina
- Infinite Ammo, No Reload, Rapid Fire, Spread
- Damage Multiplier / One-Hit Elimination
- Traditional inventory
- A separate third-person camera mode
- A day/night clock

God Mode in this game is implemented as ragdoll/knockdown immunity, labelled that way in the UI.

## 12. Intended trainer architecture

Keep the base. Add game modules beside it:

```
src/game/                 runtime resolve, local player, singletons
src/features/growth.*     XP / level / size
src/features/points.*     coins / stars
src/features/time_ctrl.*  time scale and run timers
src/features/player_ctrl.* movement, ragdoll, noclip, fly
src/features/visual_ctrl.* FOV, shake, saturation
src/features/teleport.*   position save/load
src/features/config_store.* save/load/presets/hotkeys
src/tabs/                 Growth, Points, Time, Teleport, plus retargeted Player/Movement/Visuals
```

Existing Explorer, Log, Settings, overlay, resolver, and hooks stay in place.

## 13. Runtime notes from this Unity 6000 build

These points come from the dump plus a trainer log from `kaiju.exe`. They are not a substitute for feature verification.

- Cursor unlock must not require `Cursor.get_visible`. This build only exposes `set_visible`, `get_lockState`, and `set_lockState`.
- Object enumeration must use the 3-argument `FindObjectsByType`. The older `FindObjectsOfType(Type)` overload is stripped.
- Home can show a Unity major version from `Application.get_unityVersionMaj` when `get_unityVersion` is stripped.
- Custom gravity must go through `CharacterMotor.SetGravity(float gravityMagnitude)`. `Physics.set_gravity` is stripped.
- A trainer inject on 2026-12-22 reached IL2CPP ready, resolved game classes, and installed the intended hooks. The process then hit an access violation in `GameAssembly.dll` while the trainer was attached. Features remain unverified.
- The 2026-12-23 02:59 crash was `GameAssembly.dll+0x4D23E0`, which is `il2cpp_gchandle_free`. The player list stored GC handles as `uint32_t` and freed them 500 ms later on the WndProc tick after the overworld load. This build's free path GC-validates that argument as a heap pointer.

## 14. Testing note

Dump analysis can confirm that a class and method exist. It cannot confirm in-game behaviour. Features stay marked unverified until they are exercised in `kaiju.exe`.
