#ifndef BATCHRUNNER_H
#define BATCHRUNNER_H

#include <memory>
#include <vector>

#include "core/Config.h"
#include "sim/BatchResult.h"
#include "sim/BatchSettings.h"

namespace eco {

class Simulation;

// Runs every mix with several seeds, with no window.
//
// The work is done in small pieces so the GUI can stay responsive:
//   start(settings)   - set up a new batch
//   advance(maxSteps) - do at most maxSteps simulation steps
//   isDone()          - true when every run finished or the batch was cancelled
// Runs go in round-robin order: seed 0 for every mix, then seed 1, and so on,
// so a cancelled batch has about the same number of runs for every mix.
class BatchRunner {
public:
    explicit BatchRunner(const Config& config);
    ~BatchRunner();
    BatchRunner(BatchRunner&&) noexcept;
    BatchRunner& operator=(BatchRunner&&) noexcept;

    void start(const BatchSettings& settings);
    void advance(int maxSteps);
    void cancel(); // Stops now. The run in progress is thrown away.

    bool isDone() const;
    bool wasCancelled() const;
    int runsDone() const;
    int totalRuns() const;
    double progress() const; // 0.0 to 1.0, counting the run in progress.

    const BatchSettings& getSettings() const;
    const std::vector<BatchResult>& getResults() const;

    // Runs a whole batch in one call (for tests and tools).
    const std::vector<BatchResult>& runAll(const BatchSettings& settings);

private:
    void beginRun();
    bool currentRunHasEnded() const;
    void finishRun();

    Config baseConfig;
    BatchSettings settings;
    std::vector<BatchResult> results;
    std::unique_ptr<Simulation> current; // The run in progress, or null.
    BatchResult currentResult;
    int nextRun = 0;
    bool cancelled = false;
};

} // namespace eco

#endif // BATCHRUNNER_H
