# THE LAST TRAIN — CS-1002 Semester Project

A deterministic 2D grid/text-based rescue and building-exploration simulation written in pure procedural C++ using only `<iostream>` and `<fstream>` (`using namespace std;`), global primitive state variables (`g_floor`, `g_room`, `g_energy`, `g_time`, `g_score`, boolean objective flags), parallel 1D/2D/3D arrays (`g_roomNames`, `g_roomEntities`, `g_roomExists`, `g_connections`, `g_inventory`, `g_inspected`, `g_auditSteps`, `g_auditCommands`, `g_auditResults`), manual `'\0'` `char` loops, `if-else`/`switch` branching, `for`/`while` loops, `int*` output pointers, and `new[]`/`delete[]` dynamic allocation for `char** g_asciiGrid`, modeling a 5-floor, 20-room facility (`F1-R1` through `F5-R4`).

> **Group Submission:** Muhammad Umar Imran (`26I-2596`) & Hamza Abbasi (`26I-2621`) | Repository: `PF-Project-TheLastTrain-26I-2596-26I-2621` | Deliverable Archive: `TheLastTrain-26I-2596-26I-2621.zip`

---

## Project Layout

```text
.
├── include/                    # Modular C++ header files (9 files)
│   ├── config.h                # Dimensions, costs, restorations, scoring, paths
│   ├── state.h                 # Global primitive state, flags & parallel topology/audit arrays
│   ├── level.h                 # ASCII map loader, starting room & BFS validation
│   ├── simulator.h             # Command loop and command handlers
│   ├── physics.h               # Movement validation and resource economics
│   ├── switches.h              # Inspection, item pickup, puzzle & rescue handlers
│   ├── logger.h                # State serialization, reload, and summary reporting
│   ├── util.h                  # Manual '\0' string helpers, parsing, and audit logger
│   └── viewer_iface.h          # Console display interface declarations
├── src/core/                   # Procedural C++ implementations (8 files)
│   ├── main_core.cpp           # Plain int main() entry point, startup validation & cleanup
│   ├── level.cpp               # loadBuildingMap(), validateStartingRoom(), BFS
│   ├── simulator.cpp           # handleMove/Inspect/Collect/UseCommand()
│   ├── physics.cpp             # canTraverseConnection(), executeMoveTransition()
│   ├── switches.cpp            # Clues 4/2/7, Cabinet 427, Fuse, Passenger, Cat, Train
│   ├── logger.cpp              # saveGameStateToFile(), loadGameStateFromFile(), writeGameSummaryReport()
│   ├── util.cpp                # Manual '\0' string/index helpers, pointer args & audit log
│   └── viewer_iface_core.cpp   # ASCII blueprint rendering, HUD, exits, feedback
├── data/                       # Static map, initial state, and deterministic test scripts
│   ├── building.txt            # 2D ASCII architectural blueprint & room names
│   ├── initial-state.txt       # Default start config (Energy=100, Time=50, Score=0)
│   ├── initial-state-full.txt  # Extended Time=95 config for 520/520 full tour
│   ├── test_win_extraction.txt # Sample winning run from default initial-state.txt (320/520)
│   ├── test_full_520_victory.txt # Full 520/520 rescue & bonus run
│   ├── test_invalid_actions.txt# Verifies 0 Energy/Time loss on rejected actions
│   ├── test_energy_fail.txt    # Verifies immediate Defeat when Energy reaches 0
│   ├── test_time_fail.txt      # Verifies immediate Defeat when Time reaches 0
│   └── test_save_resume.txt    # Verifies SAVE/LOAD round-trip persistence
├── out/                        # Persistent outputs from completed sample run
│   ├── savegame.txt            # Mid-mission resumable snapshot
│   └── game_summary.txt        # Final deterministic session report & audit log
├── docs/                       # Architecture diagrams and UI capture
│   ├── Project_Diagram.jpg
│   ├── Flowchart.png
│   └── ConsoleUI.png
├── README.md                   # Project overview, build/run guide & group details
└── TheLastTrain-26I-2596-26I-2621.pptx  # Final team presentation deck
```

---

## How to Build

Compile cleanly with zero warnings under C++17:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
```

---

## Running & Reproducing Outputs

### 1. Interactive Mode
```bash
./last_train
```
Commands inside the simulation:
- `MOVE <F#-R#>` (e.g. `MOVE F1-R2`, or `LEFT`/`RIGHT`/`UP`/`DOWN`)
- `INSPECT` (discovers Clue Digits `4`, `2`, `7` and reveals room entities)
- `COLLECT [ITEM]` (`MASTER_KEY`, `ENERGY_PACK`, `TOOLKIT`, `FUSE`, `LIFT_PASS`, `MEDKIT`, `EMERGENCY_CARD`, `CAT_CARRIER`, `OBS_TOKEN`)
- `USE <TARGET> [ARG]` (`MASTER_KEY`, `FUSE`, `CABINET 427`, `MEDKIT`, `CAT_CARRIER`, `TRAIN_KEY`)
- `SAVE [path]` / `LOAD [path]` (defaults to `./out/savegame.txt`)
- `MAP`, `STATUS`, `INV`, `HELP`, `QUIT`

### 2. Reproducing `./out/savegame.txt` and `./out/game_summary.txt`

Generate a resumable snapshot at `./out/savegame.txt`:

```bash
./last_train < ./data/test_save_resume.txt
```

Generate the full `520 / 520` victory report at `./out/game_summary.txt` (`FULL MISSION VICTORY`, `Energy: 7`, `Time: 18`, `Steps: 66`; loads `Time=95` via `./data/initial-state-full.txt`):

```bash
./last_train < ./data/test_full_520_victory.txt
```

On Windows PowerShell:

```powershell
Get-Content data/test_save_resume.txt | ./last_train.exe
Get-Content data/test_full_520_victory.txt | ./last_train.exe
```

### 3. Verifying Determinism

Run any test script twice and compare logs or `./out/game_summary.txt`:

```bash
./last_train < ./data/test_win_extraction.txt > run1.log
./last_train < ./data/test_win_extraction.txt > run2.log
diff run1.log run2.log
```

Expected outputs:
- `data/test_win_extraction.txt` (default `Time=50`): **320 / 520**, `Energy: 34`, `Time: 11`, `Steps: 42`.
- `data/test_full_520_victory.txt`: **520 / 520 (FULL MISSION VICTORY)**, `Energy: 7`, `Time: 18`, `Steps: 66`.

---

## GitHub Release Tag

After committing the final verified state in `PF-Project-TheLastTrain-26I-2596-26I-2621`:

```bash
git tag -a v1.0.26I-2596 -m "Final submission release"
git push origin v1.0.26I-2596
```
