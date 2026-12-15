![AI Snake: human play, the AI power-up, and the cheapest route around a hotzone](Render/ai-snake-demo.gif)

# AI Snake: Dijkstra on a Weighted Grid

VGP230 final project. This is the grid-based Snake game from class, extended with an AI power-up. Eating the purple diamond hands control to an AI for **10 seconds of gameplay time**. The AI keeps collecting fruit by following the **lowest-cost route** across a grid with weighted hotzones. It replans before every single move, then gives control back to the player without resetting anything.

## Features

- **Classic Snake, still fully playable.** Keyboard steering, fruit, growth, score, collisions with the walls, barriers and body, game over and restart.
- **Four grid sizes.** 16 × 16, 24 × 24, 32 × 30 and 40 × 40, switched live with `[` and `]`. Barriers, hotzones and the start position scale with the grid, and the cost data and colors stay consistent at every size.
- **Weighted cells and hotzones.** Every cell stores an integer traversal cost from 1 to 5. Four diamond-shaped hotzones have a cost-5 center that drops by one per orthogonal step down to 1. Cells are colored by cost, and cost numbers are printed in the cells and explained in the legend. Hotzones never block movement.
- **AI power-up.** A purple diamond appears after every third regular fruit, or on demand with `3`. Eating it starts AI mode with a visible 10-second countdown. Eating another one during AI mode resets the countdown to 10 seconds. Keyboard steering is ignored while the AI drives.
- **Minimum-cost pathfinding.** Dijkstra's algorithm on the weighted grid. The snake's body, including the tail, counts as an obstacle. The first move can never be a reversal. If no route exists, the AI makes a collision-free fallback move and replans on the next step.
- **Route visualization.** Cyan dots show the cheapest route. A yellow outline shows the fewest-moves route to the same target. The side panel shows both routes' moves and total costs, and how much cost going around saves.
- **Demo keys.** Prepared scenarios for the cheapest-vs-shortest case and the unreachable-fruit case, so the presentation does not depend on random fruit.

## Controls

| Input | Action |
| --- | --- |
| W / ↑, A / ←, S / ↓, D / → | Steer (Human mode only; ignored while the AI drives) |
| Space | Pause or resume (the power-up countdown pauses too) |
| P | Show or hide the route overlay |
| R | Restart on the current grid size |
| `[` / `]` | Previous / next grid size (restarts the game) |
| 1 | Demo 1: cheapest route vs fewest moves through a hotzone (starts paused) |
| 2 | Demo 2: fruit enclosed by the snake's body, so no route exists (starts paused) |
| 3 | Spawn an AI power-up now |
| Ctrl + F12 | Start or stop recording a GIF (built into Raylib; saved next to the executable) |
| Escape | Quit |

### The AI power-up

1. The game starts in **Human** mode. The side panel shows `MODE: HUMAN`.
2. Regular fruit is a red circle. The power-up is a pulsing purple diamond marked **AI**. Neither ever spawns on the snake, a barrier or the other fruit.
3. Eating the power-up switches to **AI** mode at once: `MODE: AI`, a `Time left` countdown and a shrinking bar. The snake turns purple.
4. The countdown uses the frame time (`GetFrameTime()`), so it measures elapsed gameplay seconds, not frames. It stops while the game is paused or over.
5. The AI targets whichever fruit (regular or power-up) is cheapest to reach. It keeps eating and retargets after every fruit.
6. At 0 seconds control returns to the player. Score, length, position and heading are all kept.

## Build and run

The project uses C++20, Premake5 and Raylib 5.5. Install Git and Premake **5.0.0-beta8 or newer** and put both on your `PATH`. Run the commands from the project root. Each setup script fetches the pinned Raylib source into `vendor/raylib` on its first run and reuses it after that. The generated build compiles Raylib as a static library. [Raylib 5.5 release](https://github.com/raysan5/raylib/releases/tag/5.5)

### Windows

Install Visual Studio 2022 or its Build Tools with **Desktop development with C++** and a Windows SDK. In a Developer PowerShell for VS 2022, run:

```powershell
.\scripts\Setup-Windows.bat
msbuild .\build\windows\AI-Snake.sln /p:Configuration=Release
.\bin\windows\Release\LogicTests.exe
.\bin\windows\Release\AI-Snake.exe
```

You can also open `build\windows\AI-Snake.sln` in Visual Studio, set `AI-Snake` as the startup project, and build and run. Use `Debug` in the build command and binary paths for a debug build. The logic tests take noticeably longer in Debug because they simulate thousands of AI moves.

### macOS

Install the Apple Command Line Tools with `xcode-select --install` if needed. Run the setup and build in a native Terminal session.

```sh
sh scripts/Setup-macOS.sh
make -C build/macosx config=release
./bin/macosx/Release/LogicTests
./bin/macosx/Release/AI-Snake
```

### C++17 compatibility

After setup, regenerate with `premake5 --cpp17 vs2022` on Windows or `premake5 --cpp17 --os=macosx gmake` on macOS. Clean the selected configuration before rebuilding after a dialect change. Rerun the platform setup script to restore C++20.

## Pathfinding: Dijkstra's algorithm

### Why Dijkstra

Plain BFS finds the route with the **fewest moves**. On a weighted grid that is not the **cheapest** route. Dijkstra's algorithm finds the minimum-cost route whenever every step cost is non-negative, and here every cost is between 1 and 5. A* would return the same cost with a Manhattan heuristic, but this board has at most 1,600 cells, so the gain is negligible. Dijkstra also has no heuristic whose admissibility I would need to justify.

### How it works (`src/Pathfinder.cpp`, `Pathfinder::FindCheapestRoute`)

1. **Start.** The head cell gets total cost 0 and goes into a `std::priority_queue` ordered by lowest total cost (a min-heap of `(cost, cellIndex)` pairs).
2. **Pop the cheapest cell.** If its entry is out of date (a cheaper one was already processed), skip it.
3. **Stop at the first target popped.** Costs are positive, so the first fruit taken from the queue is the cheapest one to reach and its cost is final. Passing both fruits as targets makes the AI pick whichever is cheaper.
4. **Relax the four cardinal neighbors.** New cost = current cost + **the cost of the entered cell**. If that beats the neighbor's best known cost, store it with a parent link and push it.
5. **Rebuild the route** by following parent links from the target back to the head, then reversing.

Route cost follows the assignment's rule: the cost of a step is the cost of the cell entered, and the starting cell is not counted. Moves are cardinal only, with no wrapping.

**Complexity.** For **V = W × H** cells, each cell has at most 4 neighbors, so the search takes **O(V log V)** time and **O(V)** memory. Even the largest board has only 1,600 cells, so running it twice per 160 ms step (once to move, once to draw the updated route) costs nothing noticeable.

### Weighted cells (`src/Grid.cpp`)

`Grid` stores a `std::vector<int>` of costs next to the barrier flags. `AddHotzone(center, 5)` sets every cell to `max(existing, 5 − Manhattan distance)`, clamped to 1. That reproduces the assignment's example diamond exactly, and the tests check it cell by cell. Overlapping hotzones keep the higher cost. Costs are only read by pathfinding. In Human mode they do not change speed, score or anything else.

### Body collisions and legal moves

- Every body segment except the head is blocked, **including the tail**. This is conservative but matches the assignment. The tail would move away on a non-growing step, but the planner does not assume it.
- The first move may not reverse the current heading, exactly like player input. The AI steers with `Snake::Steer`, which also refuses reversals.
- The grid has hard walls (no wrapping), and barriers block movement.

### Replanning and unreachable fruit (`src/AutoPilot.cpp`, `src/Game.cpp`)

In AI mode, `Game::Step()` calls `AutoPilot::Decide()` **immediately before every movement step**, using the current grid, body and fruit. Only the first move of the new route is executed. After eating, the next step simply plans toward the new targets.

If no route exists (for example, the body encloses the fruit), `Decide` picks a **fallback** move that is legal and collision-free on this step. It prefers the move with the most reachable free space (a flood fill), then the cheaper cell, and replans on the next step. If every move collides, it returns no direction and the normal game-over check ends the game. The game never freezes and never follows an invalid route.

## Demonstration guide

| Scenario | How to show it |
| --- | --- |
| Human gameplay | Start the game and steer with WASD. |
| Power-up, countdown, return to human | Press `3` (or eat 3 fruit), then eat the purple diamond. Watch `Time left` count down to 0 and `MODE: HUMAN` return with the same score and length. |
| Countdown reset | Press `3` during AI mode. When the AI eats the new diamond, the timer jumps back to 10.0 s. |
| Repeated fruit collection | During AI mode, watch the cyan route retarget after every fruit. |
| Cheapest ≠ shortest | Press `1`. The panel shows, on 32 × 30, **Cheapest 16 moves, cost 17** against **Fewest 10 moves, cost 26**. Press Space and the AI goes around the hotzone. |
| Body avoidance, no route | Press `2`. The panel shows **No route to any fruit** and **Fallback: safe move**. After two moves the tail opens a gap and the AI replans in to eat the fruit. |
| Different grid sizes | Press `[` / `]`. Hotzones, legend and costs stay consistent. Demos 1 and 2 work at every size. |

![Demo 1: the cheapest route goes around the hotzone](Render/demo1-cheapest-vs-fewest.png)

| Demo 2: fruit enclosed by the body | 16 × 16 grid |
| --- | --- |
| ![Demo 2](Render/demo2-enclosed-fruit.png) | ![16 by 16 grid](Render/grid-16x16.png) |

## Architecture

| Component | Responsibility |
| --- | --- |
| `Application` | Owns the Raylib window and runs the update and draw loop. |
| `Game` | Game state and rules: input, fixed 160 ms movement steps, fruit, score, AI mode, grid size and demo scenarios. No drawing. |
| `GameView` | All Raylib drawing: weighted board, routes, snake, fruit, banner and side panel with legend. |
| `Grid` | Size, barriers and per-cell traversal costs; builds the scaled layout and hotzones. |
| `Snake` | Ordered segments. Player turns are buffered one per step; AI steering refuses reversals. |
| `Fruit` | One collectible (used for both the regular fruit and the power-up). Spawns uniformly on free cells. |
| `Pathfinder` | Dijkstra (`FindCheapestRoute`) and BFS (`FindFewestMovesRoute`, for comparison only). Plain data, no Raylib. |
| `AutoPilot` | One AI decision per step: the first move of the cheapest route, or a safe fallback move. |
| `AiTimer` | The 10-second power-up countdown in gameplay seconds. |
| `DemoScenarios` | The prepared board states for demos 1 and 2, valid at every grid size. |
| `LogicTests` | Console tests for everything above that does not need a window. |

The window is 1160 × 840: a 40-pixel message strip, an 800 × 800 board area where the cell size is chosen to fit the grid, and a 360-pixel side panel.

## Tests

`LogicTests` runs without a window and checks:

- The assignment's own examples: the 9 × 9 hotzone gradient, and Route A (4 moves, cost 12) vs Route B (6 moves, cost 6).
- **Dijkstra against a brute-force reference (Bellman-Ford) on 2,000 random weighted boards** with random barriers and snake bodies. Costs must match, and every route must be legal.
- The tail and body are obstacles; the AI picks the cheaper of two targets; no direction is returned when every move collides.
- Demo 1 at every grid size: the cheapest route costs less but takes more moves than the fewest-moves route.
- Demo 2 at every grid size: fallback moves keep the snake alive until it eats the enclosed fruit.
- 5,000 AI steps on each grid size: every move the AI returns is legal and collision-free.
- The 10-second timer, its reset on a second power-up, and fruit/power-up spawning at every size.

## Known limitations

- The AI finds the optimal route for the **current** state only, as the assignment allows. It does not predict future body positions, so a cheap route can still lead into a later trap. The flood-fill fallback lowers the chance of trapping itself but does not guarantee survival.
- Treating the tail as an obstacle is conservative: sometimes a route that would open on the next step is reported as missing for one step.
- Windows builds and gameplay were tested with MSVC. Native compilation and gameplay on macOS are unverified.

## Credits

- [Raylib 5.5](https://github.com/raysan5/raylib) by Ramon Santamaria and contributors (zlib/libpng license): windowing, input and drawing. Its bundled [msf_gif](https://github.com/notnullnotvoid/msf_gif) (public domain / MIT) provides the Ctrl + F12 GIF recording.
- [Premake](https://premake.github.io/) (BSD license) generates the project files.
- All game code, including the pathfinding, is written for this project. No external pathfinding library is used. There are no third-party art or audio assets; everything is drawn with Raylib shapes and its default font.
