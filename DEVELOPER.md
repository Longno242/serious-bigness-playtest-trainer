# Serious Bigness Playtest — patch notes for this PoC

Target: `kaiju.exe`, `Assembly-CSharp.dll`, namespace `Kaiju`.  
Dump stamp used by this tree: `0x6B280F94`. Recheck RVAs after any update.

This document is for the game team. It describes what the PoC changes on a client, what stays on that machine, and what to enforce if a value can reach other players, saves, or leaderboards.

## Trust model

Anything this DLL can read or write in the local process is untrusted:

- IL2CPP method results after a MinHook detour
- Fields on `PlayerController`, `CharacterActor`, `PartyGrowth`, `ProgressionManager`
- UI strings after `PlayerNames.Sanitize` or `LeaderboardRowElement.BindEntry`
- Score or height the client reports at submit time

Treat the client as hostile for competitive boards, economy, unlocks, and session authority.

## Surfaces

| Area | Code | Local only | Can leave the machine |
| --- | --- | --- | --- |
| Leaderboard row labels | `src/features/leaderboard_name.cpp` | Yes, UI hooks | No, unless Steam persona is changed |
| Fill top 10 with own row | `get_Entries` mutation | Yes | No |
| Steam display name | `src/features/steam_persona.cpp` | No | Yes — real Steam persona |
| Growth / height | `src/features/growth.cpp` | HUD | Yes if submit uses client height/score |
| Coins | `src/features/points.cpp` | Balance | Yes if save/upload trusts the client |
| Stars | `src/features/points.cpp` | Spend checks | Yes if ownership is client-side |
| Catalog / dress-up | `src/features/catalog.cpp` | Ownership checks | Yes if save writes are accepted |
| EOS join helpers | `src/features/online_join.cpp` | Join UI | Session join still needs host/EOS accept |
| Friend-gate bypass | same | Client check | Join still needs a valid lobby |
| Other players in scene | `src/features/troll.cpp` | Often local | Yes if host or motor state is trusted from a client |

## Leaderboards and names

Hooks:

| Id | Type | Method |
| --- | --- | --- |
| `Leaderboard.ResolveSeatName` | `Kaiju.PlayerController` | `ResolveSeatName(PlayerSlot)` |
| `Leaderboard.PlayerSlot.get_DisplayName` | `Kaiju.PlayerSlot` | `get_DisplayName()` |
| `Leaderboard.SanitizeOrUnresolved` | `Kaiju.PlayerNames` | `SanitizeOrUnresolved(string)` |
| `Leaderboard.Sanitize` | `Kaiju.PlayerNames` | `Sanitize(string)` |
| `Leaderboard.Steam.LocalPersonaName` | `Kaiju.SteamManager` | `get_LocalPersonaName()` |
| `Leaderboard.Row.BindEntry` | `Kaiju.UI.LeaderboardRowElement` | `BindEntry(...)` |
| `Leaderboard.Row.SetLabel` | `Kaiju.UI.LeaderboardRowElement` | `SetLabel(string)` |
| `Leaderboard.Page.get_Entries` | `Kaiju.LeaderboardPage` | `get_Entries()` |

`PlayerSlot.set_DisplayName` is also called when the PoC pushes a local party name.

Patch:

- Global boards: resolve the name from Steam ID / EOS id. Do not render a client-supplied display string.
- In-session standings: host overwrites `DisplayName` with the verified persona on join.
- UI: bind rows from a copy of the entry list, not a live mutable `List<T>`.
- Split chat sanitize from leaderboard name paths.

Local fake names on one PC cannot be stopped with a server. Score fraud can.

## Scores, growth, economy, unlocks

Growth hooks and writes: `PartyGrowth.AddXp`, `AddOrbXp`, `get_MaxLevel`, `PlayerGrowth.get_Size`, `CharacterActor.get_Height`, plus max-level fields on `PartyGrowth` / `WorldScaleSystem`.

Coins: banked/earned add paths and restore-on-drop. Stars: spendable stars, stars spent, `HasStar`. Catalog: `OwnsCosmetic`, `HasToppledProp`, `TryBuyCosmetic`, dress-up availability, then optional save writes.

Patch:

- Recompute run score on a trusted service from inputs or a signed summary. Do not upload a raw client float.
- Enforce the progression cap at submit, not only in HUD getters.
- Persist coins, stars, and catalog ownership on a trusted save or backend. Client `TryBuy` / `Owns` results are hints.
- Rate-limit and reject impossible deltas (height, coins, unlocks in one session).

## Online join

The Online tab calls the same IL2CPP methods the game uses: `JoinLobbyById`, `JoinFriend`, `FindFriendByConnect`. Friend-list checks are hooked on the client.

Patch:

- Host / EOS: reject joins that fail lobby membership, invite, or friend policy. Do not rely on a client-side friend check.
- Closed doors and host reject already block some joins; keep that authority on the host.

## Other players in a session

The Co-op tab walks non-local `PlayerController` objects and calls ragdoll, size, motor impulse, teleport, `PartyGrowth` XP, and `SetAbilityLocked`.

Patch:

- Host owns remote character scale, ragdoll, teleport, and ability locks.
- Clients should not apply `PartyGrowth` XP or level jumps for other players.
- If motor state is replicated from a non-host client, validate it.

## Playtest leftovers

- Disable or strip `Kaiju.FakeLeaderboards` and debug coin/height commands in builds other people can run.
- Confirm online sessions do not accept unbounded `PartyGrowth` caps from a client.

## Patch checklist

- [ ] `SubmitRun` / `SubmitAsync` does not trust a client score or height
- [ ] Progression cap enforced at submit
- [ ] Coins, stars, catalog, dress-up persisted from trusted state
- [ ] Global leaderboard names come from Steam/EOS id
- [ ] `get_Entries` consumers use a copy
- [ ] Host validates remote size, teleport, ragdoll, XP, ability locks
- [ ] EOS join policy enforced on host/EOS, not only in client friend checks
- [ ] Playtest debug boards and grant commands off in public builds

## Files

| Path | Role |
| --- | --- |
| `src/game/offsets.hpp` | RVAs and field offsets |
| `src/features/leaderboard_name.cpp` | Name and board UI hooks |
| `src/features/steam_persona.cpp` | Optional Steam `SetPersonaName` |
| `src/features/growth.cpp` | XP, cap, height |
| `src/features/points.cpp` | Coins and stars |
| `src/features/catalog.cpp` | Catalog and dress-up |
| `src/features/online_join.cpp` | EOS join helpers |
| `src/features/troll.cpp` | Other-player actions |
| `GAME_ANALYSIS.md` | Dump notes (may lag the code) |
