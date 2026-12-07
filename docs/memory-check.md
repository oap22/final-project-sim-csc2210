# Memory check, memory diagram and execution observation

All runs used the code on `main` at c591eec, built headless (`-DBUILD_GUI=OFF`)
with GCC 13.3 on Ubuntu 24.04. The GUI needs a window, so the checks use
`tools/memcheck_run.cpp`. It runs the same logic the GUI runs: a live run with
weather, a Reset, a full batch, and a batch cancelled in the middle of a run.

For the results below, the driver was compiled by hand with g++ against the
same libraries (exact commands are in each output file). The `memcheck_run`
CMake target builds the same file the same way.

A clean result only covers the code that ran. The raylib drawing code in
`src/gui/` did not run in these checks.

## 1. Memory diagnostic

### AddressSanitizer (+ UndefinedBehaviorSanitizer, LeakSanitizer)

```
cmake -S . -B build-asan -DBUILD_GUI=OFF -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g"
cmake --build build-asan
ASAN_OPTIONS=detect_leaks=1 ./build-asan/unit_tests
ASAN_OPTIONS=detect_leaks=1 ./build-asan/memcheck_run 500 2 300
```

| What ran | Result |
| --- | --- |
| All 70 unit tests (2090 assertions) | Pass. No sanitizer errors, no leaks. |
| 500-step live run, Reset, 9 mixes x 2 seeds x 300 steps, cancelled batch | No sanitizer errors, no leaks. |

Full output: [memory/asan-output.txt](memory/asan-output.txt)

### Valgrind (Memcheck)

```
valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./memcheck_dbg 20 1 4
```

Shorter run (20 live steps, Reset + 50 steps, 9 mixes x 1 seed x 4 steps,
cancelled batch), because Valgrind is much slower.

```
in use at exit: 0 bytes in 0 blocks
total heap usage: 961,299 allocs, 961,299 frees, 28,960,960 bytes allocated
All heap blocks were freed -- no leaks are possible
ERROR SUMMARY: 0 errors from 0 contexts (suppressed: 0 from 0)
```

Full output: [memory/valgrind-output.txt](memory/valgrind-output.txt)

## 2. Memory diagram

![Who owns the animals](memory/memory-diagram.png)

- `App` is a local variable in `main()`, so it is on the stack. `Simulation`,
  `World` and `Grid` are members stored by value inside it.
- The tiles and every `Rabbit` and `Fox` are on the heap.
- `World::animals` (a vector of `unique_ptr<Animal>`) is the only owner of each
  animal. `animalAt()` and `Fox::hunt()` only borrow raw pointers.
- A dead animal is freed in `World::removeDead()` at the end of the step.
  Everything else is freed when `main()` returns. There is no `delete` in our code.

## 3. Execution observation (debugger)

We put a breakpoint on `Animal::~Animal` in gdb and ran the Debug build.

```
gdb -q -batch -x docs/memory/gdb-dtor.gdb ./memcheck_dbg
```

The first stop was a `Rabbit` with `alive = false`, `age = 1`, `energy = 24`.
The call stack shows who destroyed it:

```
eco::Animal::~Animal          Animal.h:18
eco::Rabbit::~Rabbit          Rabbit.h:10
std::default_delete<eco::Animal>::operator()
std::unique_ptr<eco::Animal>::operator=   (inside std::remove_if)
eco::World::removeDead        World.cpp:210
eco::World::step              World.cpp:102
eco::Simulation::step         Simulation.cpp:19
```

The virtual destructor matters here: `unique_ptr<Animal>` deletes through an
`Animal*`, and `~Rabbit` still runs first. The delete happens inside
`std::remove_if`, when a live animal's pointer is moved over the dead one.

Full output: [memory/gdb-destructor.txt](memory/gdb-destructor.txt)

## 4. Debug vs Release

One 500-step live run: Debug (-O0) 28.2 s, Release (-O3) 3.1 s, about 9x.
Build the demo in Release. See [memory/timing.txt](memory/timing.txt).
