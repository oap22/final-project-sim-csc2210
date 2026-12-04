// Entry point for the GUI program.
// Keep this file small: create the main objects and run the loop.
// All simulation logic belongs in the logic libraries (src/core, world,
// entities, sim), so it can be tested without a window.
#include "raylib.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#include "core/Config.h"
#include "gui/App.h"

// Starting numbers for the simulation come from Config defaults in Config.h.
static eco::Config makeDefaultConfig() {
    return eco::Config{};
}

int main() {
    eco::App app(makeDefaultConfig());
    app.run();
    return 0;
}
