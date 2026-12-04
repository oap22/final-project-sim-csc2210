#ifndef BATCHRESULT_H
#define BATCHRESULT_H

#include <vector>

#include "sim/History.h"

namespace eco {

// How one batch run ended. Exactly one applies.
enum class BatchOutcome {
    Settled,     // Both species alive at the end, and the ratio settled.
    Alive,       // Both species alive at the end, but the ratio did not settle.
    FoxesDied,   // Foxes reached 0 first.
    RabbitsDied  // Rabbits reached 0 first, or both on the same step.
};

// The result of one run (one mix with one seed) in batch mode.
struct BatchResult {
    double startRatio = 0.0;  // The mix: rabbit share at the start.
    unsigned seed = 0;
    BatchOutcome outcome = BatchOutcome::Alive;
    int extinctionStep = -1;  // Step where the first species reached 0, or -1.
    bool bothDied = false;    // Both species reached 0 on the same step.
    double finalRatio = 0.0;  // Mean rabbit ratio over the last quarter of the run.
    History history;          // Every step, kept for a later drill-down view.

    bool survived() const {
        return outcome == BatchOutcome::Settled || outcome == BatchOutcome::Alive;
    }
};

// The runs of one mix, counted for the results chart.
struct MixSummary {
    double mix = 0.0;
    int runs = 0;
    int settled = 0;
    int alive = 0;
    int foxesDied = 0;
    int rabbitsDied = 0;
    int medianExtinctionStep = -1;    // -1 when no run in this mix died.
    char medianExtinctionLetter = ' '; // 'r', 'f', or 'b' (both) for that run.
    double meanFinalRatio = -1.0;     // Over surviving runs. -1 when none survived.

    int survived() const {
        return settled + alive;
    }
};

// One summary per mix, in the order of mixes. Runs whose mix is not in the
// list are ignored.
std::vector<MixSummary> summarizeByMix(const std::vector<double>& mixes,
                                       const std::vector<BatchResult>& results);

} // namespace eco

#endif // BATCHRESULT_H
