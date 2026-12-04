#include "sim/History.h"

namespace eco {

namespace {

// Rabbits divided by every animal. A step with no animals has ratio 0.
double ratioOf(const PopulationCounts& counts) {
    const int animals = counts.rabbits + counts.foxes;
    if (animals == 0) {
        return 0.0;
    }
    return static_cast<double>(counts.rabbits) / static_cast<double>(animals);
}

// Mean ratio of records [first, first + count).
double meanRatio(const std::vector<PopulationCounts>& records, std::size_t first, std::size_t count) {
    double sum = 0.0;
    for (std::size_t i = first; i < first + count; ++i) {
        sum += ratioOf(records[i]);
    }
    return sum / static_cast<double>(count);
}

} // namespace

void History::record(const PopulationCounts& counts) {
    records.push_back(counts);
}

const std::vector<PopulationCounts>& History::getRecords() const {
    return records;
}

bool History::anyExtinct() const {
    for (const PopulationCounts& counts : records) {
        if (counts.rabbits == 0 || counts.foxes == 0) {
            return true;
        }
    }
    return false;
}

double History::averageRatio(int firstStep, int lastStep) const {
    double sum = 0.0;
    int count = 0;
    for (const PopulationCounts& counts : records) {
        if (counts.step < firstStep || counts.step > lastStep) {
            continue;
        }
        sum += ratioOf(counts);
        ++count;
    }
    if (count == 0) {
        return 0.0;
    }
    return sum / static_cast<double>(count);
}

// Settled when the mean ratio of the last "window" records is within
// "tolerance" of the mean of the "window" records before them. A steady
// cycle has the same mean in both windows, so it counts as settled.
bool History::hasSettled(int window, double tolerance) const {
    if (window <= 0) {
        return false;
    }
    const std::size_t size = static_cast<std::size_t>(window);
    if (records.size() < 2 * size) {
        return false;
    }

    const std::size_t lastStart = records.size() - size;
    const double last = meanRatio(records, lastStart, size);
    const double before = meanRatio(records, lastStart - size, size);
    const double difference = last > before ? last - before : before - last;
    return difference <= tolerance;
}

} // namespace eco
