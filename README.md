# The Last Train

**CS-1002 Programming Fundamentals (AI & DS) — Semester Project**

| Member | Roll No. |
|---|---|
| Muhammad Mahad Ul Hasnain | 26i-2623 |
| Maaz Abid | 26i-2597 |

**Release tag:** `v1.0.26i-2623-26i-2597`

A deterministic, text-based rescue game written in procedural C++17. The player moves through a 5-floor, 20-room building, rescues an injured passenger and a stranded cat, finds the three clue digits that open the security cabinet holding the Train Key, repairs Lift 2, and boards the last train before running out of Energy or Time.

The program uses no classes and no structs: all game state is kept in primitive variables and multi-dimensional parallel arrays (`char`, `int`, `bool`).

---

## Folder structure

```
include/     config.h, state.h, level.h, simulator.h, physics.h,
             switches.h, logger.h, util.h, viewer_iface.h
src/core/    main_core.cpp, level.cpp, simulator.cpp, physics.cpp,
             switches.cpp, logger.cpp, util.cpp, viewer_iface_core.cpp
data/        building.txt, initial-state.txt, test input files (test_*.txt)
out/         savegame.txt and game_summary.txt (a completed sample run is included)
docs/        Project_Diagram.jpg, Flowchart.png, ConsoleUI.png
```

| Module | Responsibility |
|---|---|
| `level.cpp` | Parses `building.txt` (room links and items) and `initial-state.txt`; validates the starting room; item names |
| `simulator.cpp` | Game loop and command handlers (move, inspect, collect, use, unlock, board) |
| `physics.cpp` | Room connections, Energy/Time/score changes, inventory add/remove/check |
| `switches.cpp` | Lift 1 and Lift 2 rules, locked door, fuse installation, cabinet code |
| `logger.cpp` | Save and load the game, write the game summary report |
| `viewer_iface_core.cpp` | Status dashboard, room details, ASCII map, objectives checklist |
| `util.cpp` | `clampInt`, `trimWhitespace`, `stringEquals`, `printHeader`, `clearScreen` |

## Build

Requires g++ with C++17. Open Command Prompt in the project's main folder (the folder that contains `README.md`, `include`, `src` and `data`):

```
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
```

The project compiles with no warnings. The source files include the headers by relative path (`../../include/...`), so the build also works without `-Iinclude` and in IDEs that compile all files in `src/core`.

## Run

Always run from the project's main folder so the relative paths `./data/...` and `./out/...` are found:

```
.\last_train.exe        (Windows)
./last_train            (Linux / macOS)
```

1. Enter the starting room as two numbers, floor then room — e.g. `4 2` for F4-R2.
2. Type commands. They are not case-sensitive.

## Commands

| Command | Example | What it does |
|---|---|---|
| `MOVE <floor> <room>` | `MOVE 3 2` | Move to a connected room (door, window, staircase or lift) |
| `INSPECT` | `INSPECT` | Search the room; reveals clue digits |
| `COLLECT <symbol>` | `COLLECT <` | Pick up an item lying in the room |
| `USE <symbol>` | `USE %` | Use an inventory item (Medical Kit, Cat Carrier, Fuse) |
| `UNLOCK <code>` | `UNLOCK 427` | Open the security cabinet in F5-R1 |
| `BOARD` | `BOARD` | Prepare and board the train in F5-R2 |
| `MAP` | `MAP` | Show the building map with your position |
| `STATUS` | `STATUS` | Show the objectives checklist |
| `SAVE` / `LOAD` | `SAVE` | Save to / load from `out/savegame.txt` |
| `HELP` | `HELP` | Show the command list |
| `QUIT` | `QUIT` | Leave the game (offers to save first) |

**Item symbols:** `<` Master Key · `)` Energy Pack · `\` Emergency Toolkit · `*` Fuse · `(` Lift Pass · `%` Medical Kit · `$` Emergency Access Card · `@` Cat Carrier · `&` Observation Token

## Rules

- Energy starts at 100 (maximum 100); Time starts at 50 (maximum 50).
- The mission fails as soon as Energy or Time reaches 0.
- Invalid or rejected actions cost nothing.
- Boarding the train requires every objective to be complete.

| Action | Energy | Time |
|---|---|---|
| Door or staircase (and the R2↔R3 crossing on floors 1–2) | −2 | −1 |
| Window | −3 | −2 |
| Lift 1 or Lift 2 | −4 | −3 |
| Locked door with the Master Key (door + key use) | −3 | −2 |
| Inspect a room | −1 | −1 |
| Pick up an item | −1 | −1 |
| Use an item, unlock the cabinet, board the train | −1 | −1 |
| Energy Pack / Emergency Toolkit | +25 / +15 | 0 |
| Observation Token | 0 | +15 |

**Scoring (520 maximum):** Master Key 10 · clue digits 3 × 10 · cabinet 30 · Train Key 10 · Passenger 100 · Cat 100 · Fuse installed 20 · Lift Pass 20 · train boarded 100 · full victory bonus 100.

## Output files

- **`out/savegame.txt`** — written by `SAVE`: player room, Energy, Time, score, emergency trips, inventory, the 16 objective flags, and the items left in every room. `LOAD` restores all of it.
- **`out/game_summary.txt`** — written whenever the game ends (victory, defeat, quit or end of input): result, final score, remaining Energy and Time, and the 11-objective checklist (session audit). The same summary is printed on screen.

## Verifying determinism

The game has no randomness and writes no dates or times, so the same input always produces the same output.

Run a test file twice and compare the two outputs (Windows **Command Prompt** — in PowerShell type `cmd` first):

```
last_train.exe < data\test_win.txt > out\run1.txt
last_train.exe < data\test_win.txt > out\run2.txt
fc out\run1.txt out\run2.txt
```

Expected: `FC: no differences encountered`. `out\game_summary.txt` is also identical after each run. On Linux/macOS use `./last_train < data/test_win.txt > out/run1.txt` and `diff out/run1.txt out/run2.txt` (no output = identical).

| Test file | Result |
|---|---|
| `test_win.txt` | Victory — 520 / 520, 11 / 11 objectives, 11 Energy and 3 Time left |
| `test_lose.txt` | Defeat — runs out of Time on the last floor, 280 / 520 |
| `test_time.txt` | Defeat — runs out of Time |
| `test_energy.txt` | Defeat — runs out of Energy |
| `test_invalid.txt` | Invalid commands cost nothing; quit |
| `test_save.txt` | Saves the game to `out/savegame.txt` |

Every test file gives identical output when run twice.

## Assumptions

Points the brief leaves open, and how this program handles them:

1. **No structs** — primitive variables and parallel arrays only, as required by the instructor.
2. **Time cap is 50** (as in `config.h` and `initial-state.txt`); the Energy cap is 100.
3. **Two Energy Packs in F1-R4** — the map shows the symbol once, so the loader adds the second pack.
4. **Lift 1 gap** — the `L1` mark between R2 and R3 on floors 1–2 is stored as "no direct link" in the map arrays. Lift 1 travel and the R2↔R3 crossing on those floors are handled by fixed rules in `physics.cpp`; the crossing costs an ordinary move.
5. **Stairs and lifts** are fixed rules in code, because the map arrays only store same-floor links.
6. **Starting room** is chosen by the player (`START_ROOM: PLAYER_SELECTS`) and must be F1-R1 to F5-R4.
7. **Using the Master Key** at the locked door costs −1/−1 on every crossing, on top of the door move.
8. **Pick-up cost** (−1/−1) also applies to the Energy Packs, Toolkit and Token, before their bonus.
9. **Clue digits** are found with `INSPECT`; they cannot be collected.
10. **Winning** — `BOARD` in F5-R2 succeeds only when every objective is complete; it gives +100 for boarding and the +100 full victory bonus.
