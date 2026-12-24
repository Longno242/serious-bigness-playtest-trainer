# Leaderboard & display-name abuse — developer notes

This document is for **Serious Bigness Playtest** (`kaiju.exe`, assembly `Assembly-CSharp.dll`, namespace `Kaiju`) maintainers. It describes what the bundled trainer can do against **leaderboards and player labels**, what is **client-only**, and what **patches or server-side checks** reduce abuse.

**Metadata / dump stamp referenced in this tree:** `0x6B280F94` (verify against your build before relying on RVAs).

---

## Executive summary

| Capability | Visible to cheating client | Visible to other players / on Steam servers |
|------------|----------------------------|---------------------------------------------|
| Relabel rows in UI hooks (`BindEntry`, `Sanitize`, etc.) | Yes | **No** |
| Clone own row 10× in `get_Entries` | Yes | **No** |
| Change in-game `PlayerSlot` display / party name push | Sometimes in session | **No** on global Steam boards |
| `ISteamFriends::SetPersonaName` (optional trainer toggle) | Yes | **Yes** — it is a real Steam profile rename |
| Inflated run height / score via growth hooks before submit | If submit uses client value | **Yes** if upload trusts client-reported score |

**You cannot stop “fake names on my screen only” with server code** — that is local rendering. You **can** stop **score fraud**, **duplicate display of trusted data on other clients** (they already see Steam names), and **persona-based confusion** via Steam/platform policy.

---

## What this trainer hooks (leaderboard-related)

Implementation: `src/features/leaderboard_name.cpp`, `src/features/steam_persona.cpp`.

### IL2CPP / game methods (MinHook on native entry points)

| Hook id | Class | Method | Purpose of abuse |
|---------|--------|--------|------------------|
| `Leaderboard.ResolveSeatName` | `Kaiju.PlayerController` | `ResolveSeatName(PlayerSlot)` (RVA `0x721F70`) | Replace party / standings seat labels |
| `Leaderboard.PlayerSlot.get_DisplayName` | `Kaiju.PlayerSlot` | `get_DisplayName()` | Override networked slot display string read by UI |
| `Leaderboard.SanitizeOrUnresolved` | `Kaiju.PlayerNames` | `SanitizeOrUnresolved(string)` | Rewrite names as they are sanitized for UI |
| `Leaderboard.Sanitize` | `Kaiju.PlayerNames` | `Sanitize(string)` | Same, fallback method |
| `Leaderboard.Steam.LocalPersonaName` | `Kaiju.SteamManager` | `get_LocalPersonaName()` | Local Steam name reads (UI + comparisons) |
| `Leaderboard.Row.BindEntry` (3/4 arg) | `Kaiju.UI.LeaderboardRowElement` | `BindEntry(...)` | **Global/Friends** board row name/score binding |
| `Leaderboard.Row.SetLabel` | `Kaiju.UI.LeaderboardRowElement` | `SetLabel(string)` | Secondary label path |
| `Leaderboard.Page.get_Entries` | `Kaiju.LeaderboardPage` | `get_Entries()` | Mutate `List<LeaderboardEntry>` in memory (e.g. 10× clone of own row) |

### Memory writes (no hook)

- `PlayerSlot.set_DisplayName` invoked each frame when “broadcast to party” is enabled (`leaderboard_name::sync_local_display_name`).
- `List<_>` layout assumed: `_items` @ `0x10`, `_size` @ `0x18` (IL2CPP `List<T>` — confirm per Unity/IL2CPP version).

### Steam API (optional, off by default in trainer UI)

- `SteamAPI_SteamFriends_v018` → vtable index **9** → `SetPersonaName`  
- **This is not in-game only.** It changes the account persona Steam returns globally.

### Related score integrity (same DLL, different feature)

Growth / height manipulation (`src/features/growth.cpp`) can inflate values shown on the HUD and fed into run scoring if the game **derives leaderboard score from client-side growth** without server recomputation:

- Hooks: `PartyGrowth.AddXp`, `AddOrbXp`, `get_MaxLevel`, `PlayerGrowth.get_Size`, `CharacterActor.get_Height`
- Memory: `PartyGrowth.maxLevel`, `WorldScaleSystem.maxLevel`, etc.

If `LeaderboardService.SubmitRun` / `SteamLeaderboards.SubmitAsync` trusts client-computed “meters” or score, that is the **real** global cheat surface—not name strings.

---

## Recommended mitigations (priority order)

### 1. Server-authoritative scores (Steam / backend)

- **Never upload** a raw float “meters” or final score from the client without recomputing on a trusted service from **inputs** (seed, time, pickups, XP events) or from a **signed** summary.
- On Steam: treat `UploadLeaderboardScore` as **client intent**; validate banding, rate limits, and impossible deltas (e.g. >100m in one run if design cap is 100m unless verified progression path).
- Reject or clamp scores above progression tables from `ProgressionDatabase` / `PlayerLevelsSheet` unless anti-cheat attestation passes.

### 2. Names: trust Steam ID → persona, not client strings

- On **download**, global rows already resolve via Steam persona (`ResolvePersonaNamesAsync`, `GetFriendPersonaName`, etc.). **Do not** add a parallel “displayName” string from the uploader unless it is **server-signed**.
- For **in-game** standings (`ResolveSeatName`, `PlayerSlot.DisplayName`):
  - Treat `DisplayName` as **client hint** only; remote UI should show **Steam persona** (or EOS display name) keyed by platform user id, not slot string.
  - Server / host should **overwrite** slot display with verified persona on join.

### 3. Harden UI data paths (raises bar for casual trainers)

These do **not** stop a determined reverse engineer, but remove naive hooks:

- Stop exposing raw `get_Entries()` mutable lists to UI: pass **immutable snapshots** or `ReadOnlySpan`/copied DTOs built on a trusted thread.
- Bind leaderboard rows from **structs** filled server-side or from Steam callback results, not live mutable `LeaderboardEntry` references shared with hooks.
- Avoid routing Steam names through a single static `PlayerNames.Sanitize` used for both chat and leaderboards—split code paths so hooking one does not affect boards (or validate output format).

### 4. Detect impossible leaderboard presentation (client-side anti-tamper)

- Optional: integrity check on `GameAssembly.dll` / module list, IL2CPP method prologues for detours (MinHook), or periodic CRC of critical methods (`BindEntry`, `get_Entries`). This is **arms race**; use as deterrent only.

### 5. Playtest / debug surfaces

- `Kaiju.FakeLeaderboards` exists in metadata—ensure it is **stripped or disabled** in shipping/playtest builds accessible to public.

### 6. Policy / platform

- Impossible scores: use Steam **VAC** / developer ban list / leaderboard entry removal APIs.
- Persona abuse: reportable via Steam; not fixable in game code beyond not trusting client names.

---

## Patch checklist (engineering)

Use this as a PR checklist for Kaiju leaderboard work:

- [ ] **SubmitRun** / **SubmitAsync** path audited: score computed server-side or from signed run summary.
- [ ] Run summary signed or generated on host in multiplayer; clients cannot raise `PartyGrowth` caps unbounded without host validation.
- [ ] Global leaderboard UI uses **Steam persona** after download; no extra client-supplied name field rendered.
- [ ] `LeaderboardPage.get_Entries` consumers receive a **copy**, not live mutable list.
- [ ] `LeaderboardRowElement.BindEntry` receives validated DTO (`steamId`, `score`, `rank`) and resolves name inside game from Steam, not from raw string parameter alone.
- [ ] `PlayerSlot.DisplayName` not shown on global boards; only for local couch labels with clear “local only” semantics.
- [ ] Progression cap (~100m sheet) enforced at **submit** time, not only in HUD getters.
- [ ] Playtest build: confirm `FakeLeaderboards` and debug coin/height commands disabled online.

---

## Files in this repository (trainer)

| Path | Relevance |
|------|-----------|
| `src/features/leaderboard_name.cpp` | All UI/name hooks + `get_Entries` mutation |
| `src/features/steam_persona.cpp` | Optional Steam `SetPersonaName` |
| `src/features/growth.cpp` | Score/height inflation hooks |
| `src/game/offsets.hpp` | RVAs for `PlayerController`, `PartyGrowth`, etc. |
| `GAME_ANALYSIS.md` | Broader game API notes (may lag code) |

---

## Legal / ethics

This trainer is for **single-player / private research** on a playtest build. Publishing scores obtained via memory hooks or misrepresenting identity on Steam leaderboards may violate **Steam Subscriber Agreement** and game terms. Game developers should assume **any client is hostile** for competitive boards and design accordingly.

---

## Contact

Security issues for the **game** should go to the Serious Bigness / publisher channel, not this repo’s Issues (this repo documents client-side research on an IL2CPP base).