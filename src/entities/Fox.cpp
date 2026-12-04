#include "entities/Fox.h"

#include "world/World.h"
using namespace std;
namespace eco {

Fox::Fox(Position pos, int energy) : Animal(pos, energy) {
}

void Fox::act(World& wrld, Random& rand, const Config& config) {
    if (!isAlive()) {return;}
    getOlder(config.foxMaxAge);
    if (!isAlive()) {return;}
    // Lose energy 1 time per step
    --energy;
    if (energy <= 0) {
        die();
        return;
    }
    const bool hungry = energy < config.foxMaxEnergy;
    // Only hunt when hungry; otherwise wander to a free neighbor.
    if (hungry && hunt(wrld, rand, config)) {
        energy += config.rabbitFood;
    } else {
        // No hunt (not hungry, no rabbit nearby, or missed): move to a free tile.
        vector<Position> freeNeighbors;
        for (Position next:wrld.getGrid().neighbors(position)) {
            if (wrld.isFree(next)) {
                freeNeighbors.push_back(next);
            }
        }
        if (!freeNeighbors.empty()) {
            int index = rand.nextInt(0, static_cast<int>(freeNeighbors.size()) - 1);
            moveTo(wrld, freeNeighbors[index]);
        }
    }
    if (breedCooldown > 0) {
        --breedCooldown;
    }
    const int babyEnergy = config.foxBirthEnergy;
    if (breedCooldown == 0 && babyEnergy > 0 && energy >= 2 * babyEnergy) {
        vector<Position> freeNeighbors;
        bool foxNearby = false;
        for (Position next : wrld.getGrid().neighbors(position)) {
            if (const Animal* other = wrld.animalAt(next)) {
                if (other->species() == Species::Fox) {
                    foxNearby = true;
                }
            } else if (wrld.isFree(next)) {
                freeNeighbors.push_back(next);
            }
        }
        // Foxes are territorial ("Foxes live alone") and only breed with space.
        if (!foxNearby && !freeNeighbors.empty()) {
            int index = rand.nextInt(0, static_cast<int>(freeNeighbors.size()) - 1);
            energy -= babyEnergy;
            breedCooldown = config.foxBreedCooldown;
            wrld.addBirth(make_unique<Fox>(
                freeNeighbors[index], babyEnergy));
        }
    }
}

Species Fox::species() const {
    return Species::Fox;
}

bool Fox::hunt(World& wrld, Random& rand, const Config& config) {
    vector<Animal*> rabbits;
    // Find all alive rabbits on tiles next to this tile. Foxes get in each
    // other's way: a fox with another fox next to it does not hunt, so a
    // crowd of foxes starves down instead of eating every rabbit.
    for (Position next :
         wrld.getGrid().neighbors(position)) {
        Animal* animal = wrld.animalAt(next);
        if (animal == nullptr || !animal->isAlive()) {
            continue;
        }
        if (animal->species() == Species::Fox) {
            return false;
        }
        rabbits.push_back(animal);
    }
    // No rabbits are here
    if (rabbits.empty()) {
        return false;
    }
    // Hunt succeeds with configured probability
    if (!rand.chance(config.foxHuntChance)) {
        return false;
    }
    // Choose 1 rabbit, eliminate it, and move onto its tile
    int index = rand.nextInt(0, static_cast<int>(rabbits.size()) - 1);
    const Position targetPos = rabbits[index]->getPosition();
    rabbits[index]->die();
    moveTo(wrld, targetPos);
    return true;
}

} // namespace eco
