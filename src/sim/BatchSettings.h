#ifndef BATCHSETTINGS_H
#define BATCHSETTINGS_H

#include <vector>

#include "world/FillSettings.h"

namespace eco {

// What one batch runs. The GUI builds this when the user presses "Run batch",
// so the runner never reads GUI state.
struct BatchSettings {
    std::vector<double> mixes; // Rabbit shares to try, from 0.0 to 1.0.
    int runsPerMix = 5;        // Seeds per mix. Run k uses seed config.seed + k.
    int steps = 1000;          // Most steps per run. A run stops early when a species dies.
    FillSettings fill{0.5, 0.5, 0.5, 0.5}; // rabbitShare is ignored; each mix sets it.
};

// The mixes the batch screen uses: 10% to 90% rabbits in steps of 10%.
inline std::vector<double> standardMixes() {
    std::vector<double> mixes;
    for (int percent = 10; percent <= 90; percent += 10) {
        mixes.push_back(static_cast<double>(percent) / 100.0);
    }
    return mixes;
}

} // namespace eco

#endif // BATCHSETTINGS_H
