#include "sim/BatchRunner.h"

#include <algorithm>

#include "sim/Simulation.h"
#include "world/PopulationCounts.h"

namespace eco {

namespace {

double clampShare(double share) {
    if (share < 0.0) {
        return 0.0;
    }
    if (share > 1.0) {
        return 1.0;
    }
    return share;
}

// Mean rabbit ratio over the last quarter of the run (at least one step).
double finalRatioOf(const History& history) {
    const std::vector<PopulationCounts>& records = history.getRecords();
    if (records.empty()) {
        return 0.0;
    }
    const std::size_t quarter = std::max<std::size_t>(1, records.size() / 4);
    const int firstStep = records[records.size() - quarter].step;
    return history.averageRatio(firstStep, records.back().step);
}

// Sets the outcome when a species is at 0. Returns true if one is.
bool markExtinction(BatchResult& result, const PopulationCounts& counts, int step) {
    const bool noRabbits = counts.rabbits == 0;
    const bool noFoxes = counts.foxes == 0;
    if (!noRabbits && !noFoxes) {
        return false;
    }
    result.extinctionStep = step;
    result.bothDied = noRabbits && noFoxes;
    result.outcome = noRabbits ? BatchOutcome::RabbitsDied : BatchOutcome::FoxesDied;
    return true;
}

} // namespace

BatchRunner::BatchRunner(const Config& config) : baseConfig(config) {
}

BatchRunner::~BatchRunner() = default;
BatchRunner::BatchRunner(BatchRunner&&) noexcept = default;
BatchRunner& BatchRunner::operator=(BatchRunner&&) noexcept = default;

void BatchRunner::start(const BatchSettings& newSettings) {
    settings = newSettings;
    if (settings.runsPerMix < 0) {
        settings.runsPerMix = 0;
    }
    if (settings.steps < 0) {
        settings.steps = 0;
    }
    results.clear();
    results.reserve(static_cast<std::size_t>(totalRuns()));
    current.reset();
    nextRun = 0;
    cancelled = false;
}

void BatchRunner::advance(int maxSteps) {
    int stepsLeft = maxSteps;
    while (!isDone()) {
        if (!current) {
            beginRun(); // A run can end at once when a species starts at 0.
        } else if (stepsLeft <= 0) {
            return;
        } else {
            current->step();
            --stepsLeft;
            const std::vector<PopulationCounts>& records = current->getHistory().getRecords();
            markExtinction(currentResult, records.back(), records.back().step);
        }
        if (currentRunHasEnded()) {
            finishRun();
        }
    }
}

void BatchRunner::cancel() {
    if (isDone()) {
        return;
    }
    current.reset();
    cancelled = true;
}

bool BatchRunner::isDone() const {
    return cancelled || (current == nullptr && nextRun >= totalRuns());
}

bool BatchRunner::wasCancelled() const {
    return cancelled;
}

int BatchRunner::runsDone() const {
    return static_cast<int>(results.size());
}

int BatchRunner::totalRuns() const {
    return static_cast<int>(settings.mixes.size()) * settings.runsPerMix;
}

double BatchRunner::progress() const {
    const int total = totalRuns();
    if (total == 0) {
        return 1.0;
    }
    double done = static_cast<double>(runsDone());
    if (current && settings.steps > 0) {
        done += static_cast<double>(current->getStepCount()) / static_cast<double>(settings.steps);
    }
    return std::min(1.0, done / static_cast<double>(total));
}

const BatchSettings& BatchRunner::getSettings() const {
    return settings;
}

const std::vector<BatchResult>& BatchRunner::getResults() const {
    return results;
}

const std::vector<BatchResult>& BatchRunner::runAll(const BatchSettings& newSettings) {
    start(newSettings);
    while (!isDone()) {
        advance(1000);
    }
    return results;
}

// Run i uses mix (i % mixes) and seed (i / mixes): round-robin order.
void BatchRunner::beginRun() {
    const std::size_t mixCount = settings.mixes.size();
    const std::size_t index = static_cast<std::size_t>(nextRun);
    ++nextRun;

    Config runConfig = baseConfig;
    runConfig.seed = baseConfig.seed + static_cast<unsigned>(index / mixCount);

    FillSettings fill = settings.fill;
    fill.rabbitShare = clampShare(settings.mixes[index % mixCount]);

    current = std::make_unique<Simulation>(runConfig);
    current->setStepLimit(settings.steps);
    current->fillWorld(fill);

    currentResult = BatchResult{};
    currentResult.startRatio = settings.mixes[index % mixCount];
    currentResult.seed = runConfig.seed;
    markExtinction(currentResult, current->getWorld().count(), 0);
}

bool BatchRunner::currentRunHasEnded() const {
    return currentResult.extinctionStep >= 0 || current->getStepCount() >= settings.steps;
}

void BatchRunner::finishRun() {
    currentResult.history = current->getHistory();
    currentResult.finalRatio = finalRatioOf(currentResult.history);
    if (currentResult.extinctionStep < 0) {
        const int window = static_cast<int>(currentResult.history.getRecords().size()) / 4;
        currentResult.outcome = currentResult.history.hasSettled(window, baseConfig.settleTolerance)
            ? BatchOutcome::Settled
            : BatchOutcome::Alive;
    }
    results.push_back(std::move(currentResult));
    current.reset();
}

std::vector<MixSummary> summarizeByMix(const std::vector<double>& mixes,
                                       const std::vector<BatchResult>& results) {
    std::vector<MixSummary> summaries;
    summaries.reserve(mixes.size());

    for (double mix : mixes) {
        MixSummary summary;
        summary.mix = mix;
        std::vector<const BatchResult*> died;
        double ratioSum = 0.0;

        for (const BatchResult& result : results) {
            if (result.startRatio != mix) {
                continue;
            }
            ++summary.runs;
            switch (result.outcome) {
                case BatchOutcome::Settled:     ++summary.settled; break;
                case BatchOutcome::Alive:       ++summary.alive; break;
                case BatchOutcome::FoxesDied:   ++summary.foxesDied; break;
                case BatchOutcome::RabbitsDied: ++summary.rabbitsDied; break;
            }
            if (result.survived()) {
                ratioSum += result.finalRatio;
            } else {
                died.push_back(&result);
            }
        }

        if (summary.survived() > 0) {
            summary.meanFinalRatio = ratioSum / static_cast<double>(summary.survived());
        }
        if (!died.empty()) {
            // The lower median is a real run, so its species letter is defined.
            std::sort(died.begin(), died.end(), [](const BatchResult* a, const BatchResult* b) {
                return a->extinctionStep < b->extinctionStep;
            });
            const BatchResult* median = died[(died.size() - 1) / 2];
            summary.medianExtinctionStep = median->extinctionStep;
            if (median->bothDied) {
                summary.medianExtinctionLetter = 'b';
            } else {
                summary.medianExtinctionLetter =
                    median->outcome == BatchOutcome::RabbitsDied ? 'r' : 'f';
            }
        }
        summaries.push_back(summary);
    }
    return summaries;
}

} // namespace eco
