// Unit tests for the core library, using doctest.
// DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN makes doctest write main() for us.
// Put it in exactly one test file. Other test files only include <doctest/doctest.h>.
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <algorithm>
#include <memory>
#include <vector>

#include "core/Config.h"
#include "core/Position.h"
#include "core/Random.h"
#include "core/Vec2.h"
#include "entities/Fox.h"
#include "entities/Rabbit.h"
#include "sim/Simulation.h"
#include "world/FillSettings.h"
#include "world/Grid.h"
#include "world/PopulationCounts.h"
#include "world/Weather.h"
#include "world/World.h"

using eco::Animal;
using eco::Config;
using eco::FillSettings;
using eco::Fox;
using eco::Grid;
using eco::Position;
using eco::Rabbit;
using eco::Random;
using eco::Simulation;
using eco::Species;
using eco::TileType;
using eco::Vec2;
using eco::Weather;
using eco::WeatherType;
using eco::World;

namespace {

Config smallConfig() {
    Config config{};
    config.gridWidth = 10;
    config.gridHeight = 10;
    config.seed = 42;
    config.rabbitBirthEnergy = 20;
    config.foxBirthEnergy = 30;
    return config;
}

int countGround(World& world, TileType type) {
    int count = 0;
    for (int y = 0; y < world.getGrid().getHeight(); ++y) {
        for (int x = 0; x < world.getGrid().getWidth(); ++x) {
            if (world.getGrid().at({x, y}).type == type) {
                ++count;
            }
        }
    }
    return count;
}

int countAnimals(World& world, Species species) {
    int count = 0;
    for (int y = 0; y < world.getGrid().getHeight(); ++y) {
        for (int x = 0; x < world.getGrid().getWidth(); ++x) {
            const Animal* animal = world.animalAt({x, y});
            if (animal != nullptr && animal->species() == species) {
                ++count;
            }
        }
    }
    return count;
}

std::vector<Position> tenPositions() {
    std::vector<Position> list;
    for (int x = 0; x < 10; ++x) {
        list.push_back(Position{x, 0});
    }
    return list;
}

} // namespace

TEST_CASE("default Vec2 is zero") {
    Vec2 v;
    CHECK(v.getX() == 0.0);
    CHECK(v.getY() == 0.0);
}

TEST_CASE("Vec2 addition") {
    Vec2 sum = Vec2(1.0, 2.0) + Vec2(3.0, 4.0);
    CHECK(sum == Vec2(4.0, 6.0));
}

TEST_CASE("Vec2 scale") {
    CHECK(Vec2(1.0, -2.0) * 3.0 == Vec2(3.0, -6.0));
}

TEST_CASE("Vec2 length") {
    // doctest::Approx compares doubles with a small tolerance.
    CHECK(Vec2(3.0, 4.0).length() == doctest::Approx(5.0));
}

TEST_CASE("Position equality") {
    CHECK(Position{1, 2} == Position{1, 2});
    CHECK_FALSE(Position{1, 2} == Position{9, 2});
    CHECK_FALSE(Position{1, 2} == Position{1, 9});
}

TEST_CASE("Grid size") {
    Grid grid(3, 2);
    CHECK(grid.getWidth() == 3);
    CHECK(grid.getHeight() == 2);
}

TEST_CASE("new Grid tiles are dirt") {
    Grid grid(3, 2);
    CHECK(grid.at({0, 0}).type == TileType::Dirt);
    CHECK(grid.at({2, 1}).type == TileType::Dirt);
}

TEST_CASE("Grid changes only the chosen tile") {
    Grid grid(3, 2);
    grid.at({2, 0}).type = TileType::Grass;
    CHECK(grid.at({2, 0}).type == TileType::Grass);
    CHECK(grid.at({0, 1}).type == TileType::Dirt);

    const Grid& readOnly = grid;
    CHECK(readOnly.at({2, 0}).type == TileType::Grass);
}

TEST_CASE("Grid inBounds") {
    Grid grid(3, 2);
    CHECK(grid.inBounds({0, 0}));
    CHECK(grid.inBounds({2, 1}));
    CHECK_FALSE(grid.inBounds({-1, 0}));
    CHECK_FALSE(grid.inBounds({0, -1}));
    CHECK_FALSE(grid.inBounds({3, 0}));
    CHECK_FALSE(grid.inBounds({0, 2}));
}

TEST_CASE("empty World tile is free") {
    World world(3, 2);
    CHECK(world.animalAt({1, 1}) == nullptr);
    CHECK(world.isFree({1, 1}));
}

TEST_CASE("added animals are found on their tile") {
    World world(3, 2);
    CHECK(world.addAnimal(std::make_unique<Rabbit>(Position{1, 1}, 20)));
    CHECK(world.addAnimal(std::make_unique<Fox>(Position{2, 1}, 30)));

    REQUIRE(world.animalAt({1, 1}) != nullptr);
    REQUIRE(world.animalAt({2, 1}) != nullptr);
    CHECK(world.animalAt({1, 1})->species() == Species::Rabbit);
    CHECK(world.animalAt({2, 1})->species() == Species::Fox);
    CHECK_FALSE(world.isFree({1, 1}));
}

TEST_CASE("addAnimal refuses a full tile") {
    World world(3, 2);
    CHECK(world.addAnimal(std::make_unique<Rabbit>(Position{1, 1}, 20)));
    CHECK_FALSE(world.addAnimal(std::make_unique<Fox>(Position{1, 1}, 30)));

    REQUIRE(world.animalAt({1, 1}) != nullptr);
    CHECK(world.animalAt({1, 1})->species() == Species::Rabbit);
}

TEST_CASE("addAnimal refuses an out-of-bounds tile") {
    World world(3, 2);
    CHECK_FALSE(world.addAnimal(std::make_unique<Rabbit>(Position{3, 0}, 20)));
    CHECK_FALSE(world.isFree({3, 0}));
}

TEST_CASE("removeAnimalAt removes only that animal") {
    World world(3, 2);
    world.addAnimal(std::make_unique<Rabbit>(Position{0, 0}, 20));
    world.addAnimal(std::make_unique<Fox>(Position{1, 0}, 30));

    world.removeAnimalAt({0, 0});

    CHECK(world.animalAt({0, 0}) == nullptr);
    CHECK(world.isFree({0, 0}));
    CHECK(world.animalAt({1, 0}) != nullptr);
}

TEST_CASE("removeAnimalAt on an empty tile changes nothing") {
    World world(3, 2);
    world.addAnimal(std::make_unique<Rabbit>(Position{0, 0}, 20));

    world.removeAnimalAt({2, 1});

    CHECK(world.animalAt({0, 0}) != nullptr);
}

TEST_CASE("shuffle keeps every position exactly once") {
    Random random(42);
    std::vector<Position> list = tenPositions();
    random.shuffle(list);

    REQUIRE(list.size() == 10);
    for (const Position& pos : tenPositions()) {
        CHECK(std::count(list.begin(), list.end(), pos) == 1);
    }
}

TEST_CASE("shuffle with the same seed gives the same order") {
    Random first(42);
    Random second(42);
    std::vector<Position> a = tenPositions();
    std::vector<Position> b = tenPositions();
    first.shuffle(a);
    second.shuffle(b);
    CHECK(a == b);
}

TEST_CASE("weather starts Normal") {
    Weather weather;
    CHECK(weather.getType() == WeatherType::Normal);
}

TEST_CASE("weather scales plant growth") {
    Weather weather;
    CHECK(weather.growthMultiplier() == doctest::Approx(1.0));

    weather.setWeather(WeatherType::Rain, 1);
    CHECK(weather.growthMultiplier() == doctest::Approx(2.0));

    weather.setWeather(WeatherType::Drought, 1);
    CHECK(weather.growthMultiplier() == doctest::Approx(0.5));
}

TEST_CASE("weather lasts the chosen steps, then goes back to Normal") {
    Weather weather;
    Random random(42);
    weather.setWeather(WeatherType::Drought, 2);

    CHECK(weather.getType() == WeatherType::Drought);
    weather.update(random);
    CHECK(weather.getType() == WeatherType::Drought);
    weather.update(random);
    CHECK(weather.getType() == WeatherType::Normal);
}

TEST_CASE("setting new weather replaces the old countdown") {
    Weather weather;
    Random random(42);
    weather.setWeather(WeatherType::Rain, 1);
    weather.setWeather(WeatherType::Drought, 2);

    weather.update(random);
    CHECK(weather.getType() == WeatherType::Drought);
}

TEST_CASE("fill at 50/50 gives exact counts") {
    World world(10, 10);
    Random random(42);
    world.fill(FillSettings{0.5, 0.5, 0.5, 0.5}, random, smallConfig());

    CHECK(countGround(world, TileType::Grass) == 25);
    CHECK(countGround(world, TileType::Plant) == 25);
    CHECK(countGround(world, TileType::Dirt) == 50);
    CHECK(countAnimals(world, Species::Rabbit) == 25);
    CHECK(countAnimals(world, Species::Fox) == 25);
}

TEST_CASE("fill follows each slider") {
    World world(10, 10);
    Random random(42);
    world.fill(FillSettings{1.0, 0.2, 0.1, 1.0}, random, smallConfig());

    CHECK(countGround(world, TileType::Grass) == 20);
    CHECK(countGround(world, TileType::Plant) == 80);
    CHECK(countGround(world, TileType::Dirt) == 0);
    CHECK(countAnimals(world, Species::Rabbit) == 10);
    CHECK(countAnimals(world, Species::Fox) == 0);
}

TEST_CASE("fill at 0% leaves dirt and no animals") {
    World world(10, 10);
    Random random(42);
    world.fill(FillSettings{0.0, 0.5, 0.0, 0.5}, random, smallConfig());

    CHECK(countGround(world, TileType::Dirt) == 100);
    CHECK(countAnimals(world, Species::Rabbit) == 0);
    CHECK(countAnimals(world, Species::Fox) == 0);
}

TEST_CASE("fill at 100% animals puts one on every tile") {
    World world(10, 10);
    Random random(42);
    world.fill(FillSettings{0.0, 0.5, 1.0, 0.0}, random, smallConfig());

    CHECK(countAnimals(world, Species::Fox) == 100);
}

TEST_CASE("fill replaces what was on the grid") {
    World world(10, 10);
    Random random(42);
    for (int x = 0; x < 10; ++x) {
        world.getGrid().at({x, 0}).type = TileType::Grass;
        world.addAnimal(std::make_unique<Fox>(Position{x, 0}, 30));
    }

    world.fill(FillSettings{0.0, 0.5, 0.0, 0.5}, random, smallConfig());

    CHECK(countGround(world, TileType::Grass) == 0);
    CHECK(countAnimals(world, Species::Fox) == 0);
}

TEST_CASE("a new Simulation is not filled") {
    Simulation simulation(smallConfig());
    CHECK(countGround(simulation.getWorld(), TileType::Dirt) == 100);
    CHECK(countAnimals(simulation.getWorld(), Species::Rabbit) == 0);
    CHECK(countAnimals(simulation.getWorld(), Species::Fox) == 0);
}

TEST_CASE("Simulation fillWorld fills its world") {
    Simulation simulation(smallConfig());
    simulation.fillWorld(FillSettings{0.5, 0.5, 0.5, 0.5});

    CHECK(countGround(simulation.getWorld(), TileType::Dirt) == 50);
    CHECK(countAnimals(simulation.getWorld(), Species::Rabbit) == 25);
}

TEST_CASE("Simulation steps count down the weather") {
    Simulation simulation(smallConfig());
    simulation.setWeather(WeatherType::Rain, 2);

    simulation.step();
    CHECK(simulation.getWeather().getType() == WeatherType::Rain);
    simulation.step();
    CHECK(simulation.getWeather().getType() == WeatherType::Normal);
}

TEST_CASE("flowers never appear on dirt without grass") {
    World world(5, 5);
    Random random(1);
    Config config = smallConfig();
    config.grassSpreadChance = 0.0;
    config.plantSpreadChance = 1.0;

    world.step(random, config, 1.0);

    CHECK(countGround(world, TileType::Plant) == 0);
    CHECK(countGround(world, TileType::Grass) == 0);
}

TEST_CASE("grass spreads to neighboring dirt without same-step cascading") {
    World world(3, 1);
    world.getGrid().at({0, 0}).type = TileType::Grass;
    Random random(7);
    Config config = smallConfig();
    config.grassSpreadChance = 1.0;
    config.plantSpreadChance = 0.0;

    world.step(random, config, 1.0);

    CHECK(world.getGrid().at({1, 0}).type == TileType::Grass);
    CHECK(world.getGrid().at({2, 0}).type == TileType::Dirt);

    world.step(random, config, 1.0);

    CHECK(world.getGrid().at({2, 0}).type == TileType::Grass);
}

TEST_CASE("flowers grow from grass tiles") {
    World world(1, 1);
    world.getGrid().at({0, 0}).type = TileType::Grass;
    Random random(3);
    Config config = smallConfig();
    config.grassSpreadChance = 0.0;
    config.plantSpreadChance = 1.0;

    world.step(random, config, 1.0);

    CHECK(world.getGrid().at({0, 0}).type == TileType::Plant);
}

TEST_CASE("zero growth multiplier stops plant spread") {
    World world(1, 1);
    world.getGrid().at({0, 0}).type = TileType::Grass;
    Random random(3);
    Config config = smallConfig();
    config.plantSpreadChance = 1.0;

    world.step(random, config, 0.0);

    CHECK(world.getGrid().at({0, 0}).type == TileType::Grass);
}

TEST_CASE("rabbit only eats when hungry") {
    World world(1, 1);
    world.getGrid().at({0, 0}).type = TileType::Grass;
    Config config = smallConfig();
    config.grassSpreadChance = 0.0;
    config.plantSpreadChance = 0.0;
    config.rabbitMaxEnergy = 30;
    config.rabbitBirthEnergy = 50; // Prevent breeding during this check.
    Random random(1);

    // Starts at 35 -> loses 1 energy (34 >= 30), so still full and leaves grass untouched.
    world.addAnimal(std::make_unique<Rabbit>(Position{0, 0}, 35));
    world.step(random, config, 1.0);
    CHECK(world.getGrid().at({0, 0}).type == TileType::Grass);

    // Replace with a hungry rabbit (energy 10 -> 9 < 30), which eats the grass.
    world.removeAnimalAt({0, 0});
    world.addAnimal(std::make_unique<Rabbit>(Position{0, 0}, 10));
    world.step(random, config, 1.0);
    CHECK(world.getGrid().at({0, 0}).type == TileType::Dirt);
}

TEST_CASE("fox only hunts when hungry and respects hunt chance") {
    Config config = smallConfig();
    config.grassSpreadChance = 0.0;
    config.plantSpreadChance = 0.0;
    config.foxMaxEnergy = 40;
    config.foxBirthEnergy = 60;
    config.rabbitBirthEnergy = 60;

    SUBCASE("full fox does not hunt adjacent rabbit") {
        World world(2, 1);
        config.foxHuntChance = 1.0;
        Random random(1);
        world.addAnimal(std::make_unique<Fox>(Position{0, 0}, 50));
        world.addAnimal(std::make_unique<Rabbit>(Position{1, 0}, 20));

        world.step(random, config, 1.0);

        CHECK(countAnimals(world, Species::Rabbit) == 1);
    }

    SUBCASE("hungry fox misses when hunt chance is 0") {
        World world(2, 1);
        config.foxHuntChance = 0.0;
        Random random(1);
        world.addAnimal(std::make_unique<Fox>(Position{0, 0}, 20));
        world.addAnimal(std::make_unique<Rabbit>(Position{1, 0}, 20));

        world.step(random, config, 1.0);

        CHECK(countAnimals(world, Species::Rabbit) == 1);
    }

    SUBCASE("hungry fox kills adjacent rabbit and moves onto its tile at hunt chance 1") {
        World world(2, 1);
        config.foxHuntChance = 1.0;
        Random random(1);
        world.addAnimal(std::make_unique<Fox>(Position{0, 0}, 20));
        world.addAnimal(std::make_unique<Rabbit>(Position{1, 0}, 20));

        world.step(random, config, 1.0);

        CHECK(countAnimals(world, Species::Rabbit) == 0);
        const Animal* fox = world.animalAt({1, 0});
        REQUIRE(fox != nullptr);
        CHECK(fox->species() == Species::Fox);
    }
}

TEST_CASE("fertilized dirt can sprout grass") {
    World world(1, 1);
    world.getGrid().at({0, 0}).nutrients = 1.0;
    Config config = smallConfig();
    config.grassSpreadChance = 1.0;
    config.plantSpreadChance = 0.0;
    Random random(1);

    world.step(random, config, 1.0);

    CHECK(world.getGrid().at({0, 0}).type == TileType::Grass);
    CHECK(world.getGrid().at({0, 0}).nutrients == doctest::Approx(0.0));
}

TEST_CASE("territorial fox does not breed when another fox is adjacent") {
    Config config = smallConfig();
    config.grassSpreadChance = 0.0;
    config.plantSpreadChance = 0.0;
    config.foxBirthEnergy = 10;
    config.foxMaxEnergy = 10; // Full, so foxes will not hunt.
    config.foxBreedCooldown = 0;
    Random random(1);

    // On a 2x1 grid neither fox can move away from the other, so neither should breed.
    World tightWorld(2, 1);
    tightWorld.addAnimal(std::make_unique<Fox>(Position{0, 0}, 30));
    tightWorld.addAnimal(std::make_unique<Fox>(Position{1, 0}, 30));
    tightWorld.step(random, config, 1.0);
    CHECK(countAnimals(tightWorld, Species::Fox) == 2);
}

TEST_CASE("fox with another fox next to it does not hunt") {
    Config config = smallConfig();
    config.grassSpreadChance = 0.0;
    config.plantSpreadChance = 0.0;
    config.foxHuntChance = 1.0; // A lone hungry fox would always kill.
    Random random(1);

    // Both foxes touch each other and the rabbit. The free tile (1,1) also
    // touches both foxes, so the rabbit cannot flee to a safer tile.
    World world(2, 2);
    world.addAnimal(std::make_unique<Fox>(Position{0, 0}, 20));
    world.addAnimal(std::make_unique<Fox>(Position{1, 0}, 20));
    world.addAnimal(std::make_unique<Rabbit>(Position{0, 1}, 20));

    world.step(random, config, 1.0);

    CHECK(countAnimals(world, Species::Rabbit) == 1);
}

TEST_CASE("rabbit next to a fox flees to the safest tile") {
    Config config = smallConfig();
    config.grassSpreadChance = 0.0;
    config.plantSpreadChance = 0.0;
    config.foxHuntChance = 0.0;
    Random random(1);

    // 3x3 grid, fox in a corner, hungry rabbit in the center. (2,0) is the
    // first neighbor with no fox next to it.
    World world(3, 3);

    SUBCASE("fleeing is the only move, even with food nearby") {
        // Grass tempts a hungry rabbit toward the fox and next to (2,0).
        world.getGrid().at({1, 0}).type = TileType::Grass;
        world.getGrid().at({0, 1}).type = TileType::Grass;
        world.getGrid().at({2, 1}).type = TileType::Grass;
        world.addAnimal(std::make_unique<Rabbit>(Position{1, 1}, 20)); // Acts first.
        world.addAnimal(std::make_unique<Fox>(Position{0, 0}, 20));

        world.step(random, config, 1.0);

        const Animal* rabbit = world.animalAt({2, 0});
        REQUIRE(rabbit != nullptr);
        CHECK(rabbit->species() == Species::Rabbit);
        CHECK(countGround(world, TileType::Grass) == 3);
    }

    SUBCASE("a rabbit eats where it lands") {
        world.getGrid().at({2, 0}).type = TileType::Grass;
        world.addAnimal(std::make_unique<Rabbit>(Position{1, 1}, 20));
        world.addAnimal(std::make_unique<Fox>(Position{0, 0}, 20));

        world.step(random, config, 1.0);

        REQUIRE(world.animalAt({2, 0}) != nullptr);
        CHECK(world.getGrid().at({2, 0}).type == TileType::Dirt);
    }
}

TEST_CASE("default config sustains grass, rabbits, and foxes over 500 steps") {
    Config config{};
    Simulation simulation(config);
    simulation.fillWorld(FillSettings{0.6, 0.7, 0.10, 0.85});

    for (int step = 0; step < 500; ++step) {
        simulation.step();
    }

    const eco::PopulationCounts counts = simulation.getWorld().count();
    CHECK(counts.grass + counts.plants > 0);
    CHECK(counts.rabbits > 0);
    CHECK(counts.foxes > 0);
}

TEST_CASE("Simulation run records each step and stops at the limit") {
    Simulation simulation(smallConfig());
    simulation.fillWorld(FillSettings{0.5, 0.5, 0.5, 0.5});
    simulation.run(3);
    CHECK(simulation.getStepCount() == 3);
    CHECK(simulation.getHistory().getRecords().size() == 3);

    simulation.setStepLimit(4);
    simulation.run(10);
    CHECK(simulation.getStepCount() == 4);
}
