#include "world/World.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "entities/Fox.h"
#include "entities/Rabbit.h"

namespace eco {

World::World(int width, int height) : grid(width, height) {
    // TODO
}

Grid& World::getGrid() {
    // TODO
    return grid;
}

const Grid& World::getGrid() const {
    return grid;
}

bool World::addAnimal(std::unique_ptr<Animal> animal) {
    if (!isFree(animal->getPosition())) {
        return false;
    }
    animals.push_back(std::move(animal));
    return true;
}

void World::removeAnimalAt(Position pos) {
    animals.erase(std::remove_if(animals.begin(), animals.end(),
                                 [pos](const std::unique_ptr<Animal>& animal) {
                                     return animal->getPosition() == pos;
                                 }),
                  animals.end());
}

void World::addBirth(std::unique_ptr<Animal> baby) {
    births.push_back(std::move(baby));
}

// Replaces everything on the grid. Exact counts are placed on shuffled tiles,
// so the percentages hold every time. Ground and animals are shuffled apart.
void World::fill(const FillSettings& settings, Random& random, const Config& config) {
    animals.clear();

    std::vector<Position> positions;
    for (int y = 0; y < grid.getHeight(); ++y) {
        for (int x = 0; x < grid.getWidth(); ++x) {
            positions.push_back(Position{x, y});
        }
    }
    const int total = static_cast<int>(positions.size());

    random.shuffle(positions);
    const int covered = static_cast<int>(std::lround(total * settings.groundCoverage));
    const int grass = static_cast<int>(std::lround(covered * settings.grassShare));
    for (int i = 0; i < total; ++i) {
        TileType type = TileType::Dirt;
        if (i < grass) {
            type = TileType::Grass;
        } else if (i < covered) {
            type = TileType::Plant;
        }
        grid.at(positions[i]).type = type;
    }

    random.shuffle(positions);
    const int animalCount = static_cast<int>(std::lround(total * settings.animalCoverage));
    const int rabbits = static_cast<int>(std::lround(animalCount * settings.rabbitShare));
    for (int i = 0; i < animalCount; ++i) {
        if (i < rabbits) {
            addAnimal(std::make_unique<Rabbit>(positions[i], config.rabbitBirthEnergy));
        } else {
            addAnimal(std::make_unique<Fox>(positions[i], config.foxBirthEnergy));
        }
    }
}

Animal* World::animalAt(Position pos) const {
    for (const auto& animal : animals) {
        if (animal->isAlive()&&animal->getPosition() == pos) {
            return animal.get();
        }
    }
    return nullptr;
}

bool World::isFree(Position pos) const {
    return grid.inBounds(pos) && animalAt(pos) == nullptr;
}

void World::step(Random& random, const Config& config, double growth) {
    for (auto& animal : animals) {
        if (animal->isAlive()) {
            animal->act(*this, random, config);
        }
    }
    removeDead(config);
    addBirthsToWorld();
    growPlants(random, config, growth);
}

// World does not know the step number, so counts.step stays 0 here.
PopulationCounts World::count() const {
    PopulationCounts counts;
    for (int y = 0; y < grid.getHeight(); ++y) {
        for (int x = 0; x < grid.getWidth(); ++x) {
            const TileType type = grid.at(Position{x, y}).type;
            if (type == TileType::Grass) {
                ++counts.grass;
            } else if (type == TileType::Plant) {
                ++counts.plants;
            }
        }
    }
    for (const auto& animal : animals) {
        if (animal->species() == Species::Rabbit) {
            ++counts.rabbits;
        } else {
            ++counts.foxes;
        }
    }
    return counts;
}

void World::growPlants(Random& random, const Config& config, double growth) {
  // Growth rate and weather come from `growth` (Simulation passes weather multiplier).
  // Flower density uses plant count at the start of this step.
  const PopulationCounts counts = count();
  spreadGrass(random, config, growth);
  growFlowers(random, config, growth, counts.plants);
}

void World::spreadGrass(Random& random, const Config& config, double growth) {
  const double rate = std::min(1.0, config.grassSpreadChance * growth);
  if (rate <= 0.0) {
    return;
  }

  // Collect new grass tiles first so grass grown this step cannot cascade
  // further on the same step.
  std::vector<Position> toGrow;
  for (int y = 0; y < grid.getHeight(); ++y) {
    for (int x = 0; x < grid.getWidth(); ++x) {
      const Position pos{x, y};
      Tile& current = grid.at(pos);
      if (current.type == TileType::Grass) {
        for (const Position neighbor : grid.neighbors(pos)) {
          const Tile& tile = grid.at(neighbor);
          if (tile.type == TileType::Dirt && animalAt(neighbor) == nullptr &&
              random.chance(rate)) {
            toGrow.push_back(neighbor);
          }
        }
      } else if (current.type == TileType::Dirt && current.nutrients > 0.0 &&
                 animalAt(pos) == nullptr && random.chance(rate)) {
        // Fertilized dirt from dead animals can sprout new grass.
        toGrow.push_back(pos);
        current.nutrients = std::max(0.0, current.nutrients - 1.0);
      }
    }
  }

  for (const Position pos : toGrow) {
    grid.at(pos).type = TileType::Grass;
  }
}

void World::growFlowers(Random& random, const Config& config, double growth,
                        int plantCount) {
  const int totalTiles = grid.getWidth() * grid.getHeight();
  if (totalTiles <= 0) {
    return;
  }
  // Fewer blooms when the map already has many flowers.
  const double density =
      std::max(0.0, 1.0 - static_cast<double>(plantCount) / totalTiles);
  const double rate =
      std::min(1.0, config.plantSpreadChance * growth * density);
  if (rate <= 0.0) {
    return;
  }

  for (int y = 0; y < grid.getHeight(); ++y) {
    for (int x = 0; x < grid.getWidth(); ++x) {
      const Position pos{x, y};
      if (grid.at(pos).type != TileType::Grass || animalAt(pos) != nullptr) {
        continue;
      }
      if (random.chance(rate)) {
        grid.at(pos).type = TileType::Plant;
      }
    }
  }
}

void World::removeDead(const Config& config) {
    for (const auto& animal : animals) {
        if (!animal->isAlive()) {
            grid.at(animal->getPosition()).nutrients +=
                config.deathNutrients;
        }
    }

    animals.erase(
        std::remove_if(animals.begin(), animals.end(),
            [](const std::unique_ptr<Animal>& animal) {
                return !animal->isAlive();
            }),
        animals.end()
    );
}

void World::addBirthsToWorld() {
    for (auto& baby : births) {
        addAnimal(std::move(baby));
    }
    births.clear();
}

} // namespace eco
