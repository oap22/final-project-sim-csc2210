---
status: implemented
date: 2026-12-04
repo: final-project-sim-csc2210
---

# Batch runner rework

## Problem

"Run batch" is hard to read and use. As of 2026-12-04 it:

1. Runs 9 fixed rabbit shares (0.1 to 0.9). The user cannot change them.
2. Uses seed 42 for every run, so each mix gets one sample.
3. Fills the world with a hard-coded 50/50 mix and ignores the Fill sliders, weather, and painted grid.
4. Runs on the UI thread. The window freezes with no progress and no cancel.
5. Takes its length from the Step limit spinner. A limit below `settleWindow` (500) can never show "Settled".
6. Shows one bar chart of the final rabbit ratio. With the current balance every bar is an empty red "Extinct" bar, which tells the user nothing.

## Solution

The batch answers one question: which starting rabbit/fox mix gives a stable ecosystem? A "Batch..." button opens a batch screen in the grid area. The user sets runs per mix and batch steps, then runs 9 mixes (10% to 90% rabbits) with several seeds each, using the Fill sliders for the rest of the world. The batch runs in slices per frame, so the window stays live with progress and Cancel. Results show, per mix, how many runs settled, stayed alive, or lost each species first, and when.

## Behavior

### Opening and leaving the batch screen

1. When the user presses "Batch..." in the Controls box, the live sim pauses and the grid area shows the batch screen in its input state. (Q9, Q10)
2. While the batch screen is open, Start, Step, Reset, Fill grid, Set weather, the place tool, and painting on the grid are greyed out and do nothing. The four Fill sliders stay active. (Q10)
3. When the user presses Back, the batch screen closes, its results are discarded, and the live grid shows again in the same paused state as before. (Q9, call C4)
4. The live simulation's world, history, step count, and weather are the same after a batch as before it. (Q10)

### Input state

5. The input state shows the note "Mixes: 10% .. 90% rabbits (uses Fill sliders for the rest)", a "Runs per mix" spinner (default 5, range 1 to 20), a "Steps" spinner (default 1000, range 100 to 10000), and a "Run batch" button. (Q4, call C3)
6. The Steps spinner is separate from the live Step limit spinner. Changing one does not change the other. (Q4)

### Running state

7. When the user presses "Run batch", the batch reads the Ground, Grass/Flowers, and Animals sliders once, and every run uses those values. The rabbit share comes from the run's mix. (Q2)
8. Every run starts with Normal weather. Weather can then change on its own as in a live run. (Q2)
9. Run k of every mix uses seed `config.seed + k`. (call C1)
10. Runs go in round-robin order: seed 0 for mixes 10% to 90%, then seed 1, and so on. (Q11)
11. Each frame advances the batch by about 10 ms of simulation work, then draws. The window stays responsive. (Q5)
12. The running state shows a progress bar, "x / N runs", and a Cancel button. The Fill sliders are locked while a batch runs. (Q5, Q10)
13. A run ends at the first step where rabbits or foxes reach 0, or at the batch step count. (Q6)
14. A run records: its mix, its seed, its outcome, the first extinction step and species (if any), its final rabbit ratio, and its full History. (Q6, Q12)

### Outcomes

15. A run's outcome is exactly one of: Settled, Alive, Foxes died, Rabbits died. (Q7)
16. Foxes died or Rabbits died: that species reached 0 first. When both reach 0 on the same step, the outcome is Rabbits died and the extinction label uses `b`. (call C5)
17. Settled: both species are alive at the end, and the mean rabbit ratio over the last quarter of the run is within `settleTolerance` of the mean over the quarter before. (Q8)
18. Alive: both species are alive at the end, but the run did not settle. (Q7)
19. A run's final rabbit ratio is the mean rabbit ratio over the last quarter of the run. (call C2)

### Results state

20. When every run finishes, the results state shows the header "Batch results (R runs/mix, S steps)", with "Run again" and "Back" buttons. (Q7, call C4)
21. When the user presses Cancel, the batch stops after the current slice and the results state shows the finished runs, with the header "Cancelled: x/N runs". Each column counts out of the runs that finished for that mix. (Q11)
22. The chart has one stacked column per mix, with segments for Settled, Alive, Foxes died, and Rabbits died, in that order from the top, and a legend. (Q7)
23. Under each column: `surv x/n`, the median extinction step with its species letter (for example `r18`, `f310`, or `--` when no run died), and `ratio` with the mean final rabbit ratio of surviving runs (`--` when none survived). (Q7, call C2)
24. "Run again" runs a new batch with the same spinner values and the current Fill sliders, replacing the shown results. (call C4)
25. Given the same Config, Fill sliders, runs per mix, and steps, a batch gives the same results every time. (Q5, call C1)

### Population graph

26. In batch mode, the population graph area shows the live history as it does now. Clicking a column does nothing in this spec. (Q12)

## User stories

1. As a student tuning the balance, I want to see when and which species dies in each mix, so that I know which Config value to change even when every run dies.
2. As a user, I want the window to stay live with progress during a batch, so that I do not think the app has crashed.
3. As a user, I want to cancel a long batch and still see what finished, so that a quick look costs nothing.
4. As a user, I want the batch to use my Fill sliders, so that I can test the world I set up.
5. As a user, I want several seeds per mix, so that one lucky or unlucky run does not decide the answer.
6. As a user, I want the batch to leave my live simulation as it was, so that I can go back to it.

## Decisions log

- Q1: The batch answers "which starting rabbit/fox mix gives a stable ecosystem?" It sweeps the starting mix and repeats each mix with several seeds, then shows survival rate and final ratio per mix.
- Q2: Each batch run uses the Ground, Grass/Flowers, and Animals sliders. The batch overrides only the rabbit share. Weather starts at Normal in every run.
- Q3: Balance tuning (Config values, animal behavior) is out of scope. The batch is the tool used to tune balance later on this branch. The batch must give useful detail even when every run dies out.
- Q4: The user sets two batch inputs in the window: runs per mix (default 5) and batch steps (default 1000, separate from the live Step limit). Mixes stay fixed at 10% to 90% rabbits in 10% steps.
- Q5: The batch runs in slices on the UI thread: about 10 ms of steps per frame, then the frame draws progress and a Cancel button. No threads. BatchRunner gets a start / advance / isDone style interface.
- Q6: A batch run stops at the first step where rabbits or foxes reach 0. It records which species died first and at which step.
- Q7: The results screen shows one stacked column per mix with outcome counts out of N runs: Settled, Alive (not settled), Foxes died first, Rabbits died first. Under each column: survived x/N and the median extinction step with the species letter.

```
Batch results  (5 runs/mix, 1000 steps)   [Run again] [Back]
 5|            ▓▓   ▓▓
  |       ▒▒   ▓▓   ▓▓   ▒▒
  |  ░░   ▒▒   ██   ▓▓   ▒▒   ░░
  |  ░░   ░░   ██   ██   ░░   ░░
 0+--------------------------------
   10%  ...  50%  60%  70%  ...  90%
 surv  0/5  1/5  3/5  4/5  1/5  0/5
 died@ r18  r24  f310 --   f95  f60
 ratio --   0.71 0.64 0.66 0.80 --
 ▓ Settled  █ Alive  ▒ Foxes died  ░ Rabbits died
```

- Q8: "Settled" means the mean rabbit ratio over the last quarter of the run is within `settleTolerance` of the mean over the quarter before. Steady cycles count as settled; slow drift does not. The window scales with batch steps.
- Q9: "Run batch" becomes "Batch...". It opens a batch screen in the grid area: the mix note, the two spinners, a Run button, then progress with Cancel, then results. Back returns to the live grid. The sidebar does not change.

```
+-- Batch ------------------------- [Back] --+
| Mixes: 10% .. 90% rabbits (uses Fill     |
|        sliders for the rest)             |
| Runs per mix  [ 5 ]   Steps  [ 1000 ]    |
|                [ Run batch ]             |
|  running:  [######......]  23/45  Cancel |
+------------------------------------------+
```

- Q10: While the batch screen is open, the live sim pauses. Start, Step, Reset, Fill grid, Set weather, the place tool, and painting are greyed out. The four Fill sliders stay active. During a run, the Fill sliders are locked too.
- Q11: Runs go in round-robin order: seed 0 across all mixes, then seed 1, and so on. Cancel stops after the current slice and shows partial results with the header "Cancelled: x/N runs"; each column counts out of the runs it finished.
- Q12: Click-a-column drill-down into run curves is out of scope, because `PopulationGraph::draw` is still a stub. Each run keeps its full History so the feature can be added later.

## Decisions

- `BatchRunner` changes from one blocking `run(ratios, steps)` call to an incremental interface, for example `start(BatchSettings)`, `advance(budget)`, `cancel()`, `isDone()`, `progress()`, `results()`. The exact names are left to the implementer; the statements above are the contract.
- A new `BatchSettings` value (runs per mix, steps, fill values without the rabbit share) is passed at start, so the runner never reads GUI state.
- `BatchResult` changes from "one result per mix" to "one result per run": mix, seed, outcome enum, extinction step, extinction species, final ratio, History. The view groups runs by mix.
- `History::hasSettled` changes to the two-window comparison (Q8). Its existing tests in `tests/test_main.cpp` change with it.
- `Config::settleWindow` is removed (call C6). `Config::settleTolerance` stays.
- `App` gets a batch screen state: input, running, results. `BatchResultsView` (or a renamed `BatchView`) draws all three states and reports the button pressed.
- The time budget in `advance` is a wall-clock budget in the GUI and a step or run budget in tests, so tests stay deterministic. (call C7)

## Touch points (as of 2026-12-04)

- `src/sim/BatchRunner.h/.cpp`: incremental interface, round-robin order, seeds, early stop.
- `src/sim/BatchResult.h`: per-run result, outcome enum.
- `src/sim/History.h/.cpp`: `hasSettled` rule.
- `src/sim/Simulation.h/.cpp`: possibly a way to set the seed per run and a "species extinct" check.
- `src/core/Config.h`: remove `settleWindow`.
- `src/gui/BatchResultsView.h/.cpp`: input, running, and results states.
- `src/gui/App.h/.cpp`: batch screen state, slice-per-frame loop, disable live controls.
- `src/gui/ControlPanel.h/.cpp`, `src/gui/SetupPanel.h/.cpp`: greyed-out state; "Batch..." label.
- `src/gui/ControlAction.h`: `RunBatch` becomes `OpenBatch` (or similar).
- `tests/test_main.cpp`: BatchRunner and History tests.

## Testing

- Test external behavior of `BatchRunner` and `History` with doctest, with no window. Copy the style of the existing `BatchRunner returns one result per starting ratio` test.
- Seams: `BatchRunner` (start, advance with a step budget, cancel, results) and `History::hasSettled`.
- Cases:
  - Runs per mix 3 gives 27 results, in round-robin order, with seeds `seed+0..seed+2`.
  - The same settings twice give identical results (statement 25).
  - A run with 0 foxes at start ends at once with outcome Foxes died; a tie gives Rabbits died with `b`.
  - A run where nobody dies within the steps is Settled or Alive, by the Q8 rule.
  - `hasSettled`: a steady oscillation settles; a steady drift does not; too few records does not.
  - Cancel after k runs gives exactly k results.
  - The live `Simulation` is untouched by a batch (statement 4), checked in `App`-free code by comparing counts before and after, if a seam allows it; otherwise in the end-to-end check.
- **End-to-end check:** build and run `./build/app`. Press "Batch...", keep 5 runs and 1000 steps, press "Run batch". The progress bar moves and the window responds to the mouse. Cancel partway shows "Cancelled: x/45 runs". "Run again" to the end shows 9 columns with extinction labels (with today's balance, expect mostly `r` labels at low steps). Back returns to the unchanged live grid.

## Out of scope

- Balance tuning of Config defaults and animal behavior (Q3). Separate work; the batch is the tool for it.
- Changing the mix range or step size from the UI (Q4).
- Threads or multi-core runs (Q5).
- Click-a-column drill-down and `PopulationGraph::draw` (Q12).
- Running a batch from the painted grid (Q2).

## Calls made without asking

- C1. Seeds: run k of every mix uses seed `config.seed + k`, so every mix sees the same seeds and mixes compare fairly.
- C2. The final rabbit ratio is the mean over the last quarter of the run (matches Q8). The results show its mean over surviving runs, because Q1 asked for the final ratio and the Q7 mockup had no row for it.
- C3. Spinner ranges: runs per mix 1 to 20, steps 100 to 10000. Worst case is about 180 runs × 2.3 s, about 7 minutes (estimate from the 225 ms per 1000 steps measurement, if no run dies early).
- C4. The results state has "Run again" so the user can move a Fill slider and rerun without leaving. Back discards the results.
- C5. When both species reach 0 on the same step, the outcome is Rabbits died, labeled `b`.
- C6. `Config::settleWindow` is removed, since the window is now a quarter of the batch steps (Q8). Only the batch used it.
- C7. `advance` takes a budget that the GUI sets from wall-clock time and tests set as a step count, so tests are deterministic.

## Further notes

- Measured 2026-12-04 (scratch timing program, default Config, 50/50 fill, seeds 42/7/1234): one 1000-step run takes about 225 ms; 9 runs freeze the window about 2 s. Every run went extinct: rabbits by step 6-50, foxes by step 77-110. At a 0.3 mix the fill gave 89 rabbits and 420 foxes.
- This is a term project with an AI-use log (`docs/ai-use-log.md`). Log the implementation there.
