#include "gui/PopulationGraph.h"
#include "gui/Palette.h"
#include <algorithm>

namespace eco {

void PopulationGraph::setArea(Rectangle newArea) {
    area = newArea;
}

void PopulationGraph::draw(const History& history) {
    //handling all of the magic numbers i was told to fix in class
    constexpr float LEFT_MARGIN = 48.0f;
    constexpr float RIGHT_MARGIN = 18.0f;
    constexpr float TOP_MARGIN = 36.0f;
    constexpr float BOTTOM_MARGIN = 26.0f;
    constexpr float LEGEND_Y_OFFSET = 15.0f;
    constexpr int LEGEND_BOX_SIZE = 10;
    constexpr float LEGEND_TEXT_OFFSET = 14.0f;
    constexpr int LEGEND_FONT_SIZE = 12;
    constexpr float FLOWER_LEGEND_OFFSET = 100.0f;
    constexpr float RABBIT_LEGEND_OFFSET = 200.0f;
    constexpr float FOX_LEGEND_OFFSET = 300.0f;
    constexpr int Y_AXIS_DIVISIONS = 4;
    constexpr int MIN_STEP = 1;
    constexpr float Y_LABEL_X_OFFSET = 6.0f;
    constexpr float Y_LABEL_Y_OFFSET = 5.0f;
    constexpr float X_LABEL_Y_OFFSET = 5.0f;
    constexpr int AXIS_FONT_SIZE = 10;
    constexpr float LINE_THICKNESS = 2.0f;
    constexpr float POINT_RADIUS = 2.5f;
    const auto& records = history.getRecords();
    //graph boundaries
    const float left = area.x + LEFT_MARGIN;
    const float right = area.x + area.width - RIGHT_MARGIN;
    const float top = area.y + TOP_MARGIN;
    const float bottom = area.y + area.height - BOTTOM_MARGIN;
    const float width = right - left;
    const float height = bottom - top;
    //style
    const Color grassc = groundColor(TileType::Grass);
    const Color flowerc = groundColor(TileType::Plant);
    const Color rabbitc = DARKGRAY;
    const Color foxc = animalColor(Species::Fox);
    const auto drawLeg = [&](float x, const char* name, Color color) {
        const float y = area.y + LEGEND_Y_OFFSET;
        DrawRectangle(static_cast<int>(x), static_cast<int>(y), LEGEND_BOX_SIZE, LEGEND_BOX_SIZE, color);
        DrawText(name, static_cast<int>(x + LEGEND_TEXT_OFFSET), static_cast<int>(y), LEGEND_FONT_SIZE, DARKGRAY);
    };
    drawLeg(left, "Grass", grassc);
    drawLeg(left + FLOWER_LEGEND_OFFSET, "Flowers", flowerc);
    drawLeg(left + RABBIT_LEGEND_OFFSET, "Rabbits", rabbitc);
    drawLeg(left + FOX_LEGEND_OFFSET, "Foxes", foxc);
    //find max pop for y axis
    int maxPop = Y_AXIS_DIVISIONS;
    for (const auto& record : records) {
        maxPop = std::max({
            maxPop,
            record.grass,
            record.plants,
            record.rabbits,
            record.foxes
        });
    }
    maxPop = ((maxPop + Y_AXIS_DIVISIONS - 1) / Y_AXIS_DIVISIONS) * Y_AXIS_DIVISIONS;
    //x axis scale determination
    const int maxStep = records.empty() ? MIN_STEP : std::max(MIN_STEP, records.back().step);
    //horizontal grid lines/y axis labels
    for (int i = 0; i <= Y_AXIS_DIVISIONS; ++i) {
        const int population = i * (maxPop / Y_AXIS_DIVISIONS);
        const float y = bottom - height * i / Y_AXIS_DIVISIONS;
        DrawLineV({left, y}, {right, y}, LIGHTGRAY);
        DrawText(TextFormat("%d", population), static_cast<int>(area.x + Y_LABEL_X_OFFSET), static_cast<int>(y - Y_LABEL_Y_OFFSET), AXIS_FONT_SIZE, DARKGRAY);
    }
    //axes
    DrawLineV({left, top}, {left, bottom}, DARKGRAY);
    DrawLineV({left, bottom}, {right, bottom}, DARKGRAY);
    DrawText("0", static_cast<int>(left), static_cast<int>(bottom + X_LABEL_Y_OFFSET), AXIS_FONT_SIZE, DARKGRAY);
    const char* stepLabel = TextFormat("Step %d", maxStep);
    DrawText(stepLabel,
             static_cast<int>(right)-MeasureText(stepLabel, AXIS_FONT_SIZE),
             static_cast<int>(bottom + X_LABEL_Y_OFFSET),
             AXIS_FONT_SIZE, DARKGRAY);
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
                LINE_THICKNESS,
                color
            );
        }
        //shows most recent population update point
        if (!records.empty()) {
            DrawCircleV(getPoint(records.back()), POINT_RADIUS, color);
        }
    };
    drawPop(&PopulationCounts::grass, grassc);
    drawPop(&PopulationCounts::plants, flowerc);
    drawPop(&PopulationCounts::rabbits, rabbitc);
    drawPop(&PopulationCounts::foxes, foxc);
}

} // namespace eco
