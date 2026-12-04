#ifndef BATCHRESULTSVIEW_H
#define BATCHRESULTSVIEW_H

#include <vector>

#include "raylib.h"

#include "sim/BatchResult.h"
#include "sim/BatchSettings.h"

namespace eco {

// The button pressed on the batch screen this frame.
enum class BatchViewAction {
    None,
    Back,   // Close the batch screen.
    Run,    // "Run batch" or "Run again".
    Cancel  // Stop the running batch and show what finished.
};

// The batch screen, drawn over the grid area. It has three states:
//   input   - the two spinners and "Run batch"
//   running - a progress bar and Cancel
//   results - one stacked column per mix with outcome counts
class BatchResultsView {
public:
    void setArea(Rectangle newArea);

    BatchViewAction drawInput();
    BatchViewAction drawRunning(double progress, int runsDone, int totalRuns);
    BatchViewAction drawResults(const BatchSettings& settings, const std::vector<BatchResult>& results,
                                bool cancelled, int totalRuns);

    int getRunsPerMix() const;
    int getSteps() const;

private:
    Rectangle area{};
    int runsPerMix = 5;
    int steps = 1000;
    bool runsEditing = false;
    bool stepsEditing = false;
};

} // namespace eco

#endif // BATCHRESULTSVIEW_H
