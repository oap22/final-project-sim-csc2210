#include "gui/BatchResultsView.h"

#include "raylib.h"
#include "raygui.h" // Declarations only. The code is built in main.cpp.

namespace eco {

namespace {

constexpr float kRowHeight = 30.0f;
constexpr float kTextRow = 20.0f;
constexpr float kButtonWidth = 90.0f;
constexpr float kRowLabelWidth = 64.0f; // Room for "surv", "died@", "ratio" left of the columns.
constexpr int kMinRuns = 1;
constexpr int kMaxRuns = 20;
constexpr int kMinSteps = 100;
constexpr int kMaxSteps = 10000;

const Color kSettledColor{70, 140, 80, 255};
const Color kAliveColor{80, 130, 200, 255};
const Color kFoxesDiedColor{230, 140, 50, 255};
const Color kRabbitsDiedColor{190, 60, 60, 255};
const Color kSlotColor{235, 235, 235, 255};

// Draws a label with its text centered in the box.
void centeredLabel(Rectangle box, const char* text) {
    const int oldAlignment = GuiGetStyle(LABEL, TEXT_ALIGNMENT);
    GuiSetStyle(LABEL, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
    GuiLabel(box, text);
    GuiSetStyle(LABEL, TEXT_ALIGNMENT, oldAlignment);
}

// The group box and the Back button every state shares.
bool drawFrame(Rectangle area, const char* title) {
    GuiGroupBox(area, title);
    return GuiButton(Rectangle{area.x + area.width - kButtonWidth - 10, area.y + 14, kButtonWidth, 26},
                     "Back");
}

// One block of a stacked column. Returns the y of the block's top.
float drawBlock(float x, float bottom, float width, float unit, int count, Color color) {
    const float height = unit * static_cast<float>(count);
    if (count > 0) {
        DrawRectangleRec(Rectangle{x, bottom - height, width, height}, color);
    }
    return bottom - height;
}

void drawLegendItem(float x, float y, Color color, const char* text) {
    DrawRectangleRec(Rectangle{x, y + 3, 14, 14}, color);
    GuiLabel(Rectangle{x + 18, y, 120, kTextRow}, text);
}

} // namespace

void BatchResultsView::setArea(Rectangle newArea) {
    area = newArea;
}

int BatchResultsView::getRunsPerMix() const {
    return runsPerMix;
}

int BatchResultsView::getSteps() const {
    return steps;
}

BatchViewAction BatchResultsView::drawInput() {
    BatchViewAction action = BatchViewAction::None;
    if (drawFrame(area, "Batch")) {
        action = BatchViewAction::Back;
    }

    const float x = area.x + 20;
    float y = area.y + 50;
    GuiLabel(Rectangle{x, y, area.width - 40, kTextRow},
             "Which starting mix of rabbits and foxes is stable?");
    y += kTextRow + 6;
    GuiLabel(Rectangle{x, y, area.width - 40, kTextRow},
             "Mixes: 10% .. 90% rabbits (uses Fill sliders for the rest)");
    y += kTextRow + 6;
    GuiLabel(Rectangle{x, y, area.width - 40, kTextRow},
             "Each run starts with Normal weather. A run stops when a species dies.");
    y += kTextRow + 24;

    // The spinners return true when clicked, which switches text editing on or off.
    GuiLabel(Rectangle{x, y, 110, kRowHeight}, "Runs per mix");
    if (GuiSpinner(Rectangle{x + 115, y, 120, kRowHeight}, nullptr, &runsPerMix,
                   kMinRuns, kMaxRuns, runsEditing)) {
        runsEditing = !runsEditing;
    }
    GuiLabel(Rectangle{x + 270, y, 50, kRowHeight}, "Steps");
    if (GuiSpinner(Rectangle{x + 325, y, 140, kRowHeight}, nullptr, &steps,
                   kMinSteps, kMaxSteps, stepsEditing)) {
        stepsEditing = !stepsEditing;
    }
    y += kRowHeight + 12;

    const int mixes = static_cast<int>(standardMixes().size());
    GuiLabel(Rectangle{x, y, area.width - 40, kTextRow},
             TextFormat("%d mixes x %d runs = %d runs of up to %d steps", mixes, runsPerMix,
                        mixes * runsPerMix, steps));
    y += kTextRow + 20;

    if (GuiButton(Rectangle{area.x + (area.width - 200) / 2, y, 200, 36}, "Run batch")) {
        runsEditing = false;
        stepsEditing = false;
        action = BatchViewAction::Run;
    }
    return action;
}

BatchViewAction BatchResultsView::drawRunning(double progress, int runsDone, int totalRuns) {
    BatchViewAction action = BatchViewAction::None;

    // Back is greyed out while running; Cancel is the way out.
    GuiDisable();
    drawFrame(area, "Batch");
    GuiEnable();

    const float x = area.x + 40;
    const float width = area.width - 80;
    const float y = area.y + area.height / 2 - 40;
    centeredLabel(Rectangle{x, y, width, kTextRow},
                  TextFormat("Running batch: %d / %d runs", runsDone, totalRuns));

    float value = static_cast<float>(progress);
    GuiProgressBar(Rectangle{x, y + 30, width, 24}, nullptr, nullptr, &value, 0.0f, 1.0f);

    if (GuiButton(Rectangle{area.x + (area.width - 140) / 2, y + 70, 140, kRowHeight}, "Cancel")) {
        action = BatchViewAction::Cancel;
    }
    return action;
}

BatchViewAction BatchResultsView::drawResults(const BatchSettings& settings,
                                              const std::vector<BatchResult>& results,
                                              bool cancelled, int totalRuns) {
    BatchViewAction action = BatchViewAction::None;
    if (drawFrame(area, "Batch")) {
        action = BatchViewAction::Back;
    }
    if (GuiButton(Rectangle{area.x + area.width - 2 * kButtonWidth - 20, area.y + 14, kButtonWidth, 26},
                  "Run again")) {
        action = BatchViewAction::Run;
    }

    const char* header = cancelled
        ? TextFormat("Cancelled: %d/%d runs", static_cast<int>(results.size()), totalRuns)
        : TextFormat("Batch results (%d runs/mix, %d steps)", settings.runsPerMix, settings.steps);
    GuiLabel(Rectangle{area.x + 12, area.y + 16, area.width - 2 * kButtonWidth - 40, kTextRow}, header);

    // Plot box, with four text rows and the legend under it.
    const float plotX = area.x + kRowLabelWidth;
    const float plotY = area.y + 56;
    const float plotW = area.width - kRowLabelWidth - 16;
    const float plotH = area.height - 56 - (5 * kTextRow + 34);
    const float plotBottom = plotY + plotH;

    const std::vector<MixSummary> summaries = summarizeByMix(settings.mixes, results);
    if (summaries.empty() || settings.runsPerMix <= 0 || plotW <= 0 || plotH <= 0) {
        return action;
    }

    // y axis: 0 to runs per mix.
    DrawLine(static_cast<int>(plotX), static_cast<int>(plotY), static_cast<int>(plotX),
             static_cast<int>(plotBottom), DARKGRAY);
    DrawLine(static_cast<int>(plotX), static_cast<int>(plotBottom), static_cast<int>(plotX + plotW),
             static_cast<int>(plotBottom), DARKGRAY);
    GuiLabel(Rectangle{plotX - 30, plotY - 10, 26, kTextRow}, TextFormat("%d", settings.runsPerMix));
    GuiLabel(Rectangle{plotX - 30, plotBottom - 10, 26, kTextRow}, "0");

    const float slot = plotW / static_cast<float>(summaries.size());
    const float barWidth = slot * 0.6f;
    const float unit = plotH / static_cast<float>(settings.runsPerMix);

    // Row labels, left of the columns.
    const float rowsY = plotBottom + 4;
    GuiLabel(Rectangle{area.x + 10, rowsY + kTextRow, kRowLabelWidth, kTextRow}, "surv");
    GuiLabel(Rectangle{area.x + 10, rowsY + 2 * kTextRow, kRowLabelWidth, kTextRow}, "died@");
    GuiLabel(Rectangle{area.x + 10, rowsY + 3 * kTextRow, kRowLabelWidth, kTextRow}, "ratio");

    for (std::size_t i = 0; i < summaries.size(); ++i) {
        const MixSummary& summary = summaries[i];
        const float slotX = plotX + static_cast<float>(i) * slot;
        const float barX = slotX + (slot - barWidth) / 2.0f;

        // The grey slot is the full height; it shows how many runs are missing
        // when the batch was cancelled.
        DrawRectangleRec(Rectangle{barX, plotY, barWidth, plotH - 1}, kSlotColor);

        // Stacked from the bottom: Rabbits died, Foxes died, Alive, Settled on top.
        float top = plotBottom - 1;
        top = drawBlock(barX, top, barWidth, unit, summary.rabbitsDied, kRabbitsDiedColor);
        top = drawBlock(barX, top, barWidth, unit, summary.foxesDied, kFoxesDiedColor);
        top = drawBlock(barX, top, barWidth, unit, summary.alive, kAliveColor);
        drawBlock(barX, top, barWidth, unit, summary.settled, kSettledColor);

        const Rectangle cell{slotX, rowsY, slot, kTextRow};
        centeredLabel(cell, TextFormat("%d%%", static_cast<int>(summary.mix * 100.0 + 0.5)));
        centeredLabel(Rectangle{cell.x, cell.y + kTextRow, cell.width, cell.height},
                      TextFormat("%d/%d", summary.survived(), summary.runs));
        centeredLabel(Rectangle{cell.x, cell.y + 2 * kTextRow, cell.width, cell.height},
                      summary.medianExtinctionStep < 0
                          ? "--"
                          : TextFormat("%c%d", summary.medianExtinctionLetter, summary.medianExtinctionStep));
        centeredLabel(Rectangle{cell.x, cell.y + 3 * kTextRow, cell.width, cell.height},
                      summary.meanFinalRatio < 0.0 ? "--" : TextFormat("%.2f", summary.meanFinalRatio));
    }

    const float legendY = area.y + area.height - kTextRow - 8;
    drawLegendItem(area.x + 16, legendY, kSettledColor, "Settled");
    drawLegendItem(area.x + 136, legendY, kAliveColor, "Alive");
    drawLegendItem(area.x + 236, legendY, kFoxesDiedColor, "Foxes died");
    drawLegendItem(area.x + 376, legendY, kRabbitsDiedColor, "Rabbits died");
    return action;
}

} // namespace eco
