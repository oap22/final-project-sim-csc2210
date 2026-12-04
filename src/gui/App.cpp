#include "gui/App.h"

#include <string>

#include "raylib.h"
#include "raygui.h" // Declarations only. The code is built in main.cpp.

namespace eco {

namespace {

// Window and layout, in pixels. Grid with the graph under it on the left,
// one sidebar on the right.
constexpr int kWindowWidth = 1000;
constexpr int kWindowHeight = 640;
constexpr Rectangle kGridArea{10, 10, 640, 480};
constexpr Rectangle kGraphArea{10, 500, 640, 130};
constexpr Rectangle kPanelArea{660, 10, 330, 204};
constexpr Rectangle kSetupArea{660, 224, 330, 330};
constexpr Rectangle kKeyArea{660, 564, 330, 66};
constexpr const char* kFontFile = "assets/fonts/Lato-Regular.ttf";

// A running batch gets this much of each frame (seconds). The clock is
// checked after every step, because one step with many animals can take
// a few milliseconds. At 60 frames per second the rest is left for drawing.
constexpr double kBatchTimePerFrame = 0.010;
constexpr int kBatchChunkSteps = 1;

} // namespace

App::App(const Config& config)
    : config(config), simulation(config), batchRunner(config), running(false), stepTimer(0.0f) {
    gridView.setArea(kGridArea);
    batchView.setArea(kGridArea);
    controls.setArea(kPanelArea);
    setup.setArea(kSetupArea);
    key.setArea(kKeyArea);
    graph.setArea(kGraphArea);
}

void App::run() {
    InitWindow(kWindowWidth, kWindowHeight, "Predator-Prey Simulation");
    SetTargetFPS(60);
    loadFont();

    while (!WindowShouldClose()) {
        handleInput();
        update();
        draw();
    }

    if (fontLoaded) {
        UnloadFont(font);
    }
    CloseWindow();
}

// Loads a TrueType font and gives it to both our text and raygui.
// The font file is copied next to the program by CMake. If it is missing,
// raylib's small default font is used instead.
void App::loadFont() {
    const std::string path = std::string(GetApplicationDirectory()) + kFontFile;
    if (FileExists(path.c_str())) {
        font = LoadFontEx(path.c_str(), 40, nullptr, 0); // 40 px glyphs, scaled down when drawn.
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
        GuiSetFont(font);
        GuiSetStyle(DEFAULT, TEXT_SIZE, 16);
        fontLoaded = true;
    } else {
        font = GetFontDefault();
    }
}

// Holding the left mouse button paints the selected tool onto the grid.
void App::handleInput() {
    if (batchScreen != BatchScreen::Closed) {
        return; // No painting under the batch screen.
    }
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        return;
    }
    auto tile = gridView.tileUnderMouse();
    if (tile) {
        gridView.place(simulation.getWorld(), controls.getSelectedTool(), *tile, config);
    }
}

// The screen draws 60 times a second. The simulation steps "speed" times a
// second. stepTimer collects the time between frames and pays out whole steps.
void App::update() {
    if (batchScreen == BatchScreen::Running) {
        const double end = GetTime() + kBatchTimePerFrame;
        while (!batchRunner.isDone() && GetTime() < end) {
            batchRunner.advance(kBatchChunkSteps);
        }
        if (batchRunner.isDone()) {
            batchScreen = BatchScreen::Results;
        }
    }
    if (batchScreen != BatchScreen::Closed) {
        return; // The live simulation is paused while the batch screen is open.
    }

    simulation.setStepLimit(controls.getStepLimit());

    if (!running) {
        return;
    }
    if (simulation.isFinished()) {
        running = false;
        return;
    }

    stepTimer += GetFrameTime() * controls.getSpeed();
    while (stepTimer >= 1.0f && !simulation.isFinished()) {
        simulation.step();
        stepTimer -= 1.0f;
    }
}

void App::draw() {
    BeginDrawing();
    ClearBackground(RAYWHITE);

    const bool batchOpen = batchScreen != BatchScreen::Closed;
    BatchViewAction batchAction = BatchViewAction::None;
    if (batchOpen) {
        batchAction = drawBatchScreenAndGetAction();
    } else {
        gridView.draw(simulation.getWorld());
    }
    GuiGroupBox(kGraphArea, "Population");
    graph.draw(simulation.getHistory());
    ControlAction action = controls.draw(running, batchOpen);
    ControlAction setupAction = setup.draw(simulation.getWeather().getType(), batchOpen,
                                           batchScreen == BatchScreen::Running);

    key.draw(simulation.getWorld().count(), simulation.getStepCount(),
             config.gridWidth * config.gridHeight);

    EndDrawing();

    // Act on the button after the frame is drawn, so the state changes
    // do not happen in the middle of drawing.
    applyAction(action);
    applyAction(setupAction);
    applyBatchAction(batchAction);
}

BatchViewAction App::drawBatchScreenAndGetAction() {
    switch (batchScreen) {
        case BatchScreen::Input:
            return batchView.drawInput();
        case BatchScreen::Running:
            return batchView.drawRunning(batchRunner.progress(), batchRunner.runsDone(),
                                         batchRunner.totalRuns());
        case BatchScreen::Results:
            return batchView.drawResults(batchRunner.getSettings(), batchRunner.getResults(),
                                         batchRunner.wasCancelled(), batchRunner.totalRuns());
        case BatchScreen::Closed:
            break;
    }
    return BatchViewAction::None;
}

void App::applyBatchAction(BatchViewAction action) {
    switch (action) {
        case BatchViewAction::Run:
            startBatch();
            break;
        case BatchViewAction::Cancel:
            batchRunner.cancel();
            batchScreen = BatchScreen::Results;
            break;
        case BatchViewAction::Back:
            batchRunner = BatchRunner(config); // Back discards the results.
            batchScreen = BatchScreen::Closed;
            break;
        case BatchViewAction::None:
            break;
    }
}

// Reads the Fill sliders once. Every run in the batch uses these values.
void App::startBatch() {
    BatchSettings settings;
    settings.mixes = standardMixes();
    settings.runsPerMix = batchView.getRunsPerMix();
    settings.steps = batchView.getSteps();
    settings.fill = setup.getFillSettings();
    batchRunner.start(settings);
    batchScreen = BatchScreen::Running;
}

void App::applyAction(ControlAction action) {
    switch (action) {
        case ControlAction::Start:
            running = true;
            break;
        case ControlAction::Stop:
            running = false;
            break;
        case ControlAction::StepOnce:
            running = false;
            if (!simulation.isFinished()) {
                simulation.step();
            }
            break;
        case ControlAction::Reset:
            resetSimulation();
            break;
        case ControlAction::FillGrid:
            simulation.fillWorld(setup.getFillSettings());
            break;
        case ControlAction::SetWeather:
            simulation.setWeather(setup.getWeatherType(), setup.getWeatherSteps());
            break;
        case ControlAction::OpenBatch:
            running = false;
            batchScreen = BatchScreen::Input;
            break;
        case ControlAction::None:
            break;
    }
}

void App::resetSimulation() {
    simulation = Simulation(config);
    running = false;
    stepTimer = 0.0f;
}

} // namespace eco
