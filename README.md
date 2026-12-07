# Predator-Prey Simulation

A grid world where rabbits eat grass and flowers, foxes eat rabbits, and you watch the two populations rise and fall. You can set up the world, change the weather, and run many worlds at once to see which starting mix of rabbits and foxes stays alive.

**Team:** Owen, Max
**Course:** MSOE CSC 2210, term project

## What it does

- Grass spreads over dirt, and flowers grow on grass.
- Rabbits move, eat, breed, and starve. They step away from foxes that are next to them.
- Foxes hunt rabbits, breed, and starve. A fox with another fox next to it does not hunt that step.
- Rain makes plants grow faster and drought makes them grow slower.
- A graph shows how the populations change over time.
- The batch screen runs 9 starting mixes (10% to 90% rabbits) with several seeds each, and shows how many runs kept both species alive.

## Build and run

You need a C++17 compiler, CMake 3.16 or newer, and Git. CMake downloads raylib, raygui, and doctest the first time, so there is nothing else to install. On macOS, run `xcode-select --install` once for the compiler.

```sh
cmake -S . -B build
cmake --build build
./build/app
```

On Windows with MinGW g++, add `-G "MinGW Makefiles"` to the first command and run `build\app.exe`.

To run the tests:

```sh
ctest --test-dir build --output-on-failure
```

## How to use it

1. Set the **Fill grid** sliders (ground, grass vs. flowers, animals, rabbits vs. foxes) and press **Fill grid**.
2. Press **Start** to run, or **Step** to go one step at a time. **Reset** starts over.
3. Pick a **Place tool** (Grass, Plant, Rabbit, Fox, Erase) and click the grid to change it by hand.
4. Pick **Rain** or **Drought**, set how many steps it lasts, and press **Set weather**.
5. Press **Batch...** to open the batch screen, set runs per mix and steps, and press **Run batch**. Press **Back** to return to the live world.

## Project layout

| Folder          | What is in it                              |
|-----------------|--------------------------------------------|
| `src/core/`     | Small shared types: position, random, config |
| `src/world/`    | The grid, tiles, and weather               |
| `src/entities/` | `Animal`, `Rabbit`, and `Fox`              |
| `src/sim/`      | The step loop, history, and batch runs     |
| `src/gui/`      | The raylib window and controls             |
| `tests/`        | Unit tests                                 |
| `docs/`         | Specs, check-ins, and our AI use log       |

## Team workflow

We work on a branch per task, open a pull request, and the other person reviews it before it merges into `main`.
