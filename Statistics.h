#pragma once
#include <vector>
#include <string>
#include "../organisms/Organism.h"
#include "../organisms/Species.h"
#include "../simulation/World.h"

struct StatSnapshot {
    int population = 0;
    long births = 0;
    long deaths = 0;
    int speciesCount = 0;
    int predators = 0;
    int herbivores = 0;
    int omnivores = 0;
    int scavengers = 0;
    double avgFitness = 0.0;
    double avgEnergy = 0.0;
    double geneticDiversity = 0.0; // average pairwise genome distance (sampled)
    int food = 0;
    int water = 0; // approximate water tiles
    long predatorKills = 0;
    long mutationEvents = 0;
};

// Statistics is a pure, read-only view over the current simulation state --
// every number it reports is computed directly from live data, never
// invented.
class Statistics {
public:
    static StatSnapshot compute(const std::vector<Organism>& organisms,
                                 const std::vector<Species>& species,
                                 const World& world,
                                 long births, long deaths,
                                 long predatorKills, long mutationEvents);

    static void print(const StatSnapshot& s);
};
