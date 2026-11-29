# The Last Train - Programming Fundamentals Project (Procedural / No Structs)

CS-1002: Programming Fundamentals (AI & DS)

## Architecture Overview
This project strictly follows primitive procedural programming concepts:
- **No Structs / No OOP**: All variables, game statuses, inventory, and building rooms are stored in primitive types (`int`, `char`, `bool`) and multi-dimensional parallel arrays.
- `include/`: Modular C++ header definitions (`config.h`, `state.h`, `level.h`, `simulator.h`, `physics.h`, `switches.h`, `logger.h`, `util.h`, `viewer_iface.h`).
- `src/core/`: Modular implementation files (`main_core.cpp`, `level.cpp`, `simulator.cpp`, `physics.cpp`, `switches.cpp`, `logger.cpp`, `util.cpp`, `viewer_iface_core.cpp`).
- `data/`: Static ASCII map (`building.txt`), initial configuration (`initial-state.txt`), and deterministic winning walkthrough (`winning_test.txt`).
- `out/`: Runtime save states (`savegame.txt`) and final session summary reports (`game_summary.txt`).
- `docs/`: System architecture diagram (`Project_Diagram.jpg`), execution flowchart (`Flowchart.png`), and console UI capture (`ConsoleUI.png`).

## Build Instructions (g++ C++17)
Compile cleanly with zero warnings from the project root directory:
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
```

## Step-by-Step Run Instructions

### 1. Interactive Play
Launch the simulation and type commands at the prompt (`start <F> <R>`, `move <F> <R>`, `inspect`, `collect <sym>`, `use <sym>`, `unlock <code>`, `map`, `status`, `save`, `load`, `help`, `quit`):
```bash
./last_train
```

### 2. Automated Deterministic Winning Run (520 / 520)
Feed the included walkthrough script starting from `F1-R1`:
```bash
./last_train < ./data/winning_test.txt
```
This completes all 15 objectives (`520 / 520` score, `31 / 100` Energy, `28 / 100` Time), writes a mid-game save snapshot at `F3-R4` to `./out/savegame.txt`, and writes the final audit log to `./out/game_summary.txt`.

### 3. Verifying Deterministic File Outputs
Run the simulation twice with identical inputs and compare terminal output, `savegame.txt`, and `game_summary.txt` using `diff`:
```bash
./last_train < ./data/winning_test.txt > /tmp/run1.txt
cp ./out/savegame.txt /tmp/save1.txt
cp ./out/game_summary.txt /tmp/summary1.txt

./last_train < ./data/winning_test.txt > /tmp/run2.txt
diff /tmp/run1.txt /tmp/run2.txt
diff /tmp/save1.txt ./out/savegame.txt
diff /tmp/summary1.txt ./out/game_summary.txt
```
All three `diff` commands produce **zero output** (exit code `0`), confirming 100% deterministic execution and reproducible file outputs.
