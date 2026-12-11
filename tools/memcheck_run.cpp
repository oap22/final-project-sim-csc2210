// Headless driver for the memory check. It runs the same logic the GUI runs
// (live simulation, weather, batch mode, cancel), with no window.
// Usage: memcheck_run [liveSteps] [runsPerMix] [batchSteps]
#include <cstdlib>
#include <iostream>

#include "core/Config.h"
#include "sim/BatchRunner.h"
#include "sim/BatchSettings.h"
#include "sim/Simulation.h"
#include "world/FillSettings.h"
#include "world/WeatherType.h"

int main(int argc, char** argv) {
    const int liveSteps = argc > 1 ? std::atoi(argv[1]) : 500;
    const int runsPerMix = argc > 2 ? std::atoi(argv[2]) : 2;
    const int batchSteps = argc > 3 ? std::atoi(argv[3]) : 300;

    const eco::Config config{};
    const eco::FillSettings fill{0.5, 0.5, 0.5, 0.5};

    // 1. Live run, like pressing Start in the GUI.
    eco::Simulation sim(config);
    sim.fillWorld(fill);
    sim.setWeather(eco::WeatherType::Drought, 50);
    for (int i = 0; i < liveSteps; ++i) {
        sim.step();
        if ((i + 1) % 100 == 0) {
            const eco::PopulationCounts c = sim.getWorld().count();
            std::cout << "live step " << sim.getStepCount() << ": rabbits " << c.rabbits
                      << ", foxes " << c.foxes << ", grass " << c.grass
                      << ", flowers " << c.plants << "\n";
        }
    }

    // 2. Reset, like the Reset button: a new Simulation replaces the old one.
    sim = eco::Simulation(config);
    sim.fillWorld(fill);
    sim.run(50);

    // 3. Full batch (9 mixes).
    eco::BatchRunner runner(config);
    eco::BatchSettings settings;
    settings.mixes = eco::standardMixes();
    settings.runsPerMix = runsPerMix;
    settings.steps = batchSteps;
    const auto& results = runner.runAll(settings);
    std::cout << "batch runs finished: " << results.size() << "\n";

    // 4. Batch cancelled in the middle of a run.
    runner.start(settings);
    runner.advance(batchSteps / 2);
    runner.cancel();
    std::cout << "cancelled batch, runs kept: " << runner.runsDone() << "\n";
    return 0;
}
