// Tests for batch mode: History's settle rule, BatchRunner, and the per-mix summary.
#include <doctest/doctest.h>

#include <vector>

#include "core/Config.h"
#include "sim/BatchResult.h"
#include "sim/BatchRunner.h"
#include "sim/BatchSettings.h"
#include "sim/History.h"
#include "world/FillSettings.h"
#include "world/PopulationCounts.h"

using eco::BatchOutcome;
using eco::BatchResult;
using eco::BatchRunner;
using eco::BatchSettings;
using eco::Config;
using eco::FillSettings;
using eco::History;
using eco::MixSummary;
using eco::PopulationCounts;

namespace {

Config batchConfig() {
    Config config{};
    config.gridWidth = 10;
    config.gridHeight = 10;
    config.seed = 42;
    config.grassSpreadChance = 0.05;
    config.plantSpreadChance = 0.02;
    config.grassFood = 5;
    config.plantFood = 10;
    config.rabbitFood = 8;
    config.rabbitMaxAge = 200;
    config.foxMaxAge = 300;
    config.rabbitBirthEnergy = 20;
    config.foxBirthEnergy = 30;
    config.deathNutrients = 1.0;
    config.settleTolerance = 0.02;
    return config;
}

BatchSettings settingsFor(std::vector<double> mixes, int runsPerMix, int steps,
                          FillSettings fill = FillSettings{0.5, 0.5, 0.5, 0.5}) {
    BatchSettings settings;
    settings.mixes = mixes;
    settings.runsPerMix = runsPerMix;
    settings.steps = steps;
    settings.fill = fill;
    return settings;
}

// Records one step with the given rabbit and fox counts.
void recordStep(History& history, int step, int rabbits, int foxes) {
    PopulationCounts counts;
    counts.step = step;
    counts.rabbits = rabbits;
    counts.foxes = foxes;
    history.record(counts);
}

BatchResult resultFor(double mix, BatchOutcome outcome, int extinctionStep, double finalRatio,
                      bool bothDied = false) {
    BatchResult result;
    result.startRatio = mix;
    result.outcome = outcome;
    result.extinctionStep = extinctionStep;
    result.bothDied = bothDied;
    result.finalRatio = finalRatio;
    return result;
}

bool sameResults(const std::vector<BatchResult>& a, const std::vector<BatchResult>& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].startRatio != b[i].startRatio || a[i].seed != b[i].seed
            || a[i].outcome != b[i].outcome || a[i].extinctionStep != b[i].extinctionStep
            || a[i].finalRatio != b[i].finalRatio
            || a[i].history.getRecords().size() != b[i].history.getRecords().size()) {
            return false;
        }
    }
    return true;
}

} // namespace

// ---------- History ----------

TEST_CASE("History averageRatio uses only the chosen steps") {
    History history;
    recordStep(history, 1, 3, 1); // 0.75
    recordStep(history, 2, 1, 1); // 0.5
    recordStep(history, 3, 0, 0); // no animals counts as 0
    CHECK(history.averageRatio(1, 2) == doctest::Approx(0.625));
    CHECK(history.averageRatio(1, 3) == doctest::Approx(1.25 / 3.0));
    CHECK(history.averageRatio(9, 10) == doctest::Approx(0.0));
}

TEST_CASE("History anyExtinct sees a species at zero") {
    History history;
    recordStep(history, 1, 5, 5);
    CHECK_FALSE(history.anyExtinct());
    recordStep(history, 2, 5, 0);
    CHECK(history.anyExtinct());
}

TEST_CASE("hasSettled is false without two full windows") {
    History history;
    for (int step = 1; step <= 7; ++step) {
        recordStep(history, step, 1, 1);
    }
    CHECK_FALSE(history.hasSettled(4, 1.0));
    CHECK_FALSE(history.hasSettled(0, 1.0));
    CHECK(history.hasSettled(3, 0.0));
}

TEST_CASE("hasSettled accepts a steady cycle") {
    // The ratio swings 0.25 <-> 0.75 every step, but both window means are 0.5.
    History history;
    for (int step = 1; step <= 40; ++step) {
        if (step % 2 == 0) {
            recordStep(history, step, 3, 1);
        } else {
            recordStep(history, step, 1, 3);
        }
    }
    CHECK(history.hasSettled(10, 0.02));
}

TEST_CASE("hasSettled rejects a steady drift") {
    // Rabbits grow by one each step while foxes stay at 50.
    History history;
    for (int step = 1; step <= 40; ++step) {
        recordStep(history, step, 10 + step, 50);
    }
    CHECK_FALSE(history.hasSettled(10, 0.02));
    CHECK(history.hasSettled(10, 0.5));
}

// ---------- BatchRunner ----------

TEST_CASE("standard mixes are 10% to 90% in steps of 10%") {
    const std::vector<double> mixes = eco::standardMixes();
    REQUIRE(mixes.size() == 9);
    CHECK(mixes.front() == doctest::Approx(0.1));
    CHECK(mixes.back() == doctest::Approx(0.9));
}

TEST_CASE("BatchRunner runs every mix with every seed in round-robin order") {
    BatchRunner runner(batchConfig());
    const std::vector<BatchResult> results = runner.runAll(settingsFor({0.2, 0.5, 0.8}, 3, 20));

    REQUIRE(results.size() == 9);
    for (std::size_t i = 0; i < results.size(); ++i) {
        const double expectedMix = std::vector<double>{0.2, 0.5, 0.8}[i % 3];
        CHECK(results[i].startRatio == doctest::Approx(expectedMix));
        CHECK(results[i].seed == 42u + static_cast<unsigned>(i / 3));
    }
}

TEST_CASE("BatchRunner gives the same results for the same settings") {
    const BatchSettings settings = settingsFor({0.3, 0.7}, 2, 60);
    BatchRunner first(batchConfig());
    BatchRunner second(batchConfig());
    CHECK(sameResults(first.runAll(settings), second.runAll(settings)));
}

TEST_CASE("BatchRunner does not depend on how the work is sliced") {
    const BatchSettings settings = settingsFor({0.3, 0.7}, 2, 60);
    BatchRunner whole(batchConfig());
    const std::vector<BatchResult> expected = whole.runAll(settings);

    BatchRunner sliced(batchConfig());
    sliced.start(settings);
    int guard = 0;
    while (!sliced.isDone() && guard < 10000) {
        sliced.advance(7);
        ++guard;
    }
    CHECK(sliced.isDone());
    CHECK(sameResults(sliced.getResults(), expected));
}

TEST_CASE("a run with no foxes ends at once as Foxes died") {
    BatchRunner runner(batchConfig());
    const std::vector<BatchResult> results = runner.runAll(settingsFor({1.0}, 1, 100));

    REQUIRE(results.size() == 1);
    CHECK(results[0].outcome == BatchOutcome::FoxesDied);
    CHECK(results[0].extinctionStep == 0);
    CHECK_FALSE(results[0].bothDied);
    CHECK(results[0].history.getRecords().empty());
}

TEST_CASE("a run with no animals counts as Rabbits died, both at once") {
    BatchRunner runner(batchConfig());
    const std::vector<BatchResult> results =
        runner.runAll(settingsFor({0.5}, 1, 100, FillSettings{0.5, 0.5, 0.0, 0.5}));

    REQUIRE(results.size() == 1);
    CHECK(results[0].outcome == BatchOutcome::RabbitsDied);
    CHECK(results[0].bothDied);
    CHECK(results[0].extinctionStep == 0);
}

TEST_CASE("a run that reaches the last step with both species is Alive or Settled") {
    BatchRunner runner(batchConfig());
    const std::vector<BatchResult> results = runner.runAll(settingsFor({0.5}, 1, 1));

    REQUIRE(results.size() == 1);
    CHECK(results[0].extinctionStep == -1);
    CHECK(results[0].history.getRecords().size() == 1);
    // One step is too short for two settle windows, so it cannot be Settled.
    CHECK(results[0].outcome == BatchOutcome::Alive);
    CHECK(results[0].survived());
    CHECK(results[0].finalRatio > 0.0);
}

TEST_CASE("a run stops at the first extinction step") {
    BatchRunner runner(batchConfig());
    const std::vector<BatchResult> results = runner.runAll(settingsFor({0.1, 0.5, 0.9}, 2, 400));

    for (const BatchResult& result : results) {
        const std::vector<PopulationCounts>& records = result.history.getRecords();
        if (result.extinctionStep > 0) {
            REQUIRE_FALSE(records.empty());
            CHECK(records.back().step == result.extinctionStep);
            CHECK((records.back().rabbits == 0 || records.back().foxes == 0));
            for (std::size_t i = 0; i + 1 < records.size(); ++i) {
                CHECK(records[i].rabbits > 0);
                CHECK(records[i].foxes > 0);
            }
        } else {
            CHECK(static_cast<int>(records.size()) == 400);
            CHECK((result.outcome == BatchOutcome::Settled || result.outcome == BatchOutcome::Alive));
        }
    }
}

TEST_CASE("cancel keeps only the finished runs") {
    BatchRunner runner(batchConfig());
    runner.start(settingsFor({0.2, 0.5, 0.8}, 3, 50));

    int guard = 0;
    while (runner.runsDone() < 2 && guard < 10000) {
        runner.advance(5);
        ++guard;
    }
    const int done = runner.runsDone();
    runner.advance(3); // A part of the next run, which cancel must throw away.
    const int doneAfter = runner.runsDone();
    runner.cancel();

    CHECK(runner.isDone());
    CHECK(runner.wasCancelled());
    CHECK(done >= 2);
    CHECK(static_cast<int>(runner.getResults().size()) == doneAfter);
    CHECK(runner.totalRuns() == 9);
}

TEST_CASE("progress goes from 0 to 1") {
    BatchRunner runner(batchConfig());
    runner.start(settingsFor({0.5}, 2, 30));
    CHECK(runner.progress() == doctest::Approx(0.0));
    while (!runner.isDone()) {
        runner.advance(10);
    }
    CHECK(runner.progress() == doctest::Approx(1.0));
}

// ---------- Per-mix summary ----------

TEST_CASE("summarizeByMix counts each outcome per mix") {
    const std::vector<BatchResult> results = {
        resultFor(0.1, BatchOutcome::RabbitsDied, 20, 0.0),
        resultFor(0.5, BatchOutcome::Settled, -1, 0.6),
        resultFor(0.1, BatchOutcome::RabbitsDied, 10, 0.0),
        resultFor(0.5, BatchOutcome::Alive, -1, 0.8),
        resultFor(0.1, BatchOutcome::FoxesDied, 30, 1.0),
        resultFor(0.5, BatchOutcome::FoxesDied, 300, 1.0),
    };
    const std::vector<MixSummary> summary = eco::summarizeByMix({0.1, 0.5, 0.9}, results);

    REQUIRE(summary.size() == 3);

    CHECK(summary[0].runs == 3);
    CHECK(summary[0].rabbitsDied == 2);
    CHECK(summary[0].foxesDied == 1);
    CHECK(summary[0].survived() == 0);
    CHECK(summary[0].medianExtinctionStep == 20);
    CHECK(summary[0].medianExtinctionLetter == 'r');
    CHECK(summary[0].meanFinalRatio < 0.0);

    CHECK(summary[1].runs == 3);
    CHECK(summary[1].settled == 1);
    CHECK(summary[1].alive == 1);
    CHECK(summary[1].survived() == 2);
    CHECK(summary[1].medianExtinctionStep == 300);
    CHECK(summary[1].medianExtinctionLetter == 'f');
    CHECK(summary[1].meanFinalRatio == doctest::Approx(0.7));

    CHECK(summary[2].runs == 0);
    CHECK(summary[2].medianExtinctionStep == -1);
}

TEST_CASE("summarizeByMix labels a tie with b and uses the lower median") {
    const std::vector<BatchResult> results = {
        resultFor(0.5, BatchOutcome::RabbitsDied, 40, 0.0, true),
        resultFor(0.5, BatchOutcome::FoxesDied, 90, 1.0),
    };
    const std::vector<MixSummary> summary = eco::summarizeByMix({0.5}, results);

    REQUIRE(summary.size() == 1);
    CHECK(summary[0].medianExtinctionStep == 40);
    CHECK(summary[0].medianExtinctionLetter == 'b');
}
