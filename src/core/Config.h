#ifndef CONFIG_H
#define CONFIG_H

namespace eco {

// Every number we tune. Tests can override individual fields as needed.
struct Config {
    int gridWidth = 40;
    int gridHeight = 30;
    unsigned seed = 42;
    double grassSpreadChance = 0.08;
    double plantSpreadChance = 0.005;
    int grassFood = 5;
    int plantFood = 9;
    int rabbitFood = 14;
    int rabbitMaxAge = 200;
    int foxMaxAge = 300;
    int rabbitBirthEnergy = 25;
    int foxBirthEnergy = 35;
    int rabbitMaxEnergy = 55;
    int foxMaxEnergy = 75;
    int rabbitBreedCooldown = 12;
    int foxBreedCooldown = 15;
    double foxHuntChance = 0.35;
    double deathNutrients = 1.0;
    double settleTolerance = 0.02; // Batch: how close two window means must be to count as settled.
};

} // namespace eco

#endif // CONFIG_H
