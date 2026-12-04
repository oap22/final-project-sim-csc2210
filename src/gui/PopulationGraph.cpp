#include "gui/PopulationGraph.h"
#include "gui/Palette.h"
#include <algorithm>

namespace eco {

void PopulationGraph::setArea(Rectangle newArea) {
    area = newArea;
}

void PopulationGraph::draw(const History& history) {
    const auto& records = history.getRecords();
    //graph boundaries
    const float left = area.x + 48;
    const float right = area.x + area.width - 18;
    const float top = area.y + 36;
    const float bottom = area.y + area.height - 26;
    const float width = right - left;
    const float height = bottom - top;
    //style
    const Color grassc = groundColor(TileType::Grass);
    const Color flowerc = groundColor(TileType::Plant);
    const Color rabbitc = DARKGRAY;
    const Color foxc = animalColor(Species::Fox);
    const auto drawLeg = [&](float x, const char* name, Color color) {
        const float y = area.y + 15;
        DrawRectangle(static_cast<int>(x), static_cast<int>(y), 10, 10, color);
        DrawText(name, static_cast<int>(x + 14), static_cast<int>(y), 12, DARKGRAY);
    };
    drawLeg(left, "Grass", grassc);
    drawLeg(left + 100, "Flowers", flowerc);
    drawLeg(left + 200, "Rabbits", rabbitc);
    drawLeg(left + 300, "Foxes", foxc);
    //find max pop for y axis
    int maxPop = 4;
    for (const auto& record : records) {
        maxPop = std::max({
            maxPop,
            record.grass,
            record.plants,
            record.rabbits,
            record.foxes
        });
    }
    maxPop = ((maxPop + 3) / 4) * 4;
    //x axis scale determination
    const int maxStep = records.empty() ? 1 : std::max(1, records.back().step);
    //horizontal grid lines/y axis labels
    for (int i = 0; i <= 4; ++i) {
        const int population = i * (maxPop / 4);
        const float y = bottom - height * i / 4.0f;
        DrawLineV({left, y}, {right, y}, LIGHTGRAY);
        DrawText(TextFormat("%d", population), static_cast<int>(area.x + 6), static_cast<int>(y - 5), 10, DARKGRAY);
    }
    //axes
    DrawLineV({left, top}, {left, bottom}, DARKGRAY);
    DrawLineV({left, bottom}, {right, bottom}, DARKGRAY);
    DrawText("0", static_cast<int>(left), static_cast<int>(bottom + 5), 10, DARKGRAY);
    const char* stepLabel = TextFormat("Step %d", maxStep);
    DrawText(stepLabel,
             static_cast<int>(right)-MeasureText(stepLabel, 10),
             static_cast<int>(bottom + 5),
             10, DARKGRAY);
    //population line
    const auto drawPop = [&](int PopulationCounts::*member,
                                    Color color) {
        const auto getPoint = [&](const PopulationCounts& record) {
            return Vector2{
                left + width * record.step / maxStep,
                bottom - height * (record.*member) / maxPop
            };
        };
        //connecting records
        for (std::size_t i = 1; i < records.size(); ++i) {
            DrawLineEx(
                getPoint(records[i - 1]),
                getPoint(records[i]),
                2.0f,
                color
            );
        }
        //shows most recent population update point
        if (!records.empty()) {
            DrawCircleV(getPoint(records.back()), 2.5f, color);
        }
    };
    drawPop(&PopulationCounts::grass, grassc);
    drawPop(&PopulationCounts::plants, flowerc);
    drawPop(&PopulationCounts::rabbits, rabbitc);
    drawPop(&PopulationCounts::foxes, foxc);
}

} // namespace eco
