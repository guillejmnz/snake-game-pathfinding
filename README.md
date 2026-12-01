![Snake gameplay with BFS pathfinding visualization](Render/render.gif)

# Snake with BFS Pathfinding

Play grid-based Snake and toggle a visualization of the shortest route to the current fruit. Steer around four static barriers, collect fruit to grow and score, and restart after a collision or a full board. The snake moves one cell every 160 ms. Rendering targets 60 FPS independently of movement.

## Controls

| Input | Action |
| --- | --- |
| W / ↑, S / ↓, A / ←, D / → | Steer |
| P | Toggle the BFS route |
| R | Restart and keep the current BFS display setting |
| Escape | Exit |

## Build and run

The project uses C++20, Premake5, and Raylib 5.5. Install Git and Premake **5.0.0-beta8 or newer** and put both on your `PATH`. Run the commands from the project root. Each setup script fetches the pinned Raylib source into `vendor/raylib` on its first successful run and reuses it on later runs. The generated build compiles Raylib as a static library. [Raylib 5.5 release](https://github.com/raysan5/raylib/releases/tag/5.5)

### Windows

Install Visual Studio 2022 or its Build Tools with **Desktop development with C++** and a Windows SDK. In a Developer PowerShell for VS 2022, run:

```powershell
.\scripts\Setup-Windows.bat
msbuild .\build\windows\Snake-BFS.sln /p:Configuration=Debug
.\bin\windows\Debug\LogicTests.exe
.\bin\windows\Debug\Snake-BFS.exe
```

You can also open the generated solution, select `Snake-BFS` as the startup project, and build and run in Visual Studio. Use `Release` in the build command and binary paths for an optimized build.

### macOS

Install the Apple Command Line Tools with `xcode-select --install` if needed. Run the setup and build in a native Terminal session. Apple Clang defaults to the host architecture on Intel and Apple Silicon.

```sh
sh scripts/Setup-macOS.sh
make -C build/macosx config=debug
./bin/macosx/Debug/LogicTests
./bin/macosx/Debug/Snake-BFS
```

Use `config=release` and the `bin/macosx/Release` directory for an optimized build.

### C++17 compatibility

After setup, regenerate with `premake5 --cpp17 vs2022` on Windows or `premake5 --cpp17 --os=macosx gmake` on macOS. Clean the selected configuration before rebuilding after a dialect change. Rerun the platform setup script to restore C++20.

## Architecture

| Component | Responsibility |
| --- | --- |
| `Application` | Owns the Raylib window and runs the update and draw loop. |
| `Game` | Processes input, advances fixed movement steps, updates score and game state, and draws the board and HUD. |
| `Grid` | Maps cell coordinates to indices and stores the four static barriers. |
| `Snake` | Owns the ordered segments and accepts one turn per movement step. It allows entry into a tail cell that vacates on that step. |
| `Fruit` | Chooses uniformly among free cells and reports a full board. |
| `Pathfinder` | Computes the route using the standard library. Its inputs are independent of Raylib. |
| `LogicTests` | Checks routes and edge cases for the snake and fruit in a console executable. |

The 800 × 800 window uses 25-pixel cells. The HUD occupies the top 50 pixels, leaving a 32 × 30 playable grid with the score and controls outside the board.

## Breadth-first search

BFS enqueues the head and explores the grid in layers of increasing distance using `std::queue`. Each move crosses one edge to a cardinal neighbor. It skips out-of-bounds cells, obstacles, and the current body, and rejects reversing on the first move. Each discovered cell stores its parent. When BFS reaches the fruit, it follows the parents back to the head and reverses the resulting `std::vector`.

For a grid of width **W** and height **H**, BFS takes **O(W × H)** time and **O(W × H)** space. Each cell enters the queue at most once and has at most four neighbors. The game refreshes the route after each movement step or fruit replacement while BFS is enabled. An exhausted search clears the route and displays **no path found**.

## Known limitations

BFS uses a snapshot of the board and treats the current tail as occupied. A future movement step can open a route, and a currently visible shortest route can lead into a later trap. The player controls every turn.

Windows builds and gameplay were exercised with MSVC. The macOS setup script and generated Makefiles were checked on Windows. Native compilation and gameplay on macOS remain unverified.
