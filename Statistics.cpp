#include "Statistics.h"
#include <iostream>
#include <iomanip>

StatSnapshot Statistics::compute(const std::vector<Organism>& organisms,
                                  const std::vector<Species>& species,
                                  const World& world,
                                  long births, long deaths,
                                  long predatorKills, long mutationEvents) {
    StatSnapshot s;
    s.births = births;
    s.deaths = deaths;
    s.predatorKills = predatorKills;
    s.mutationEvents = mutationEvents;
    s.food = world.foodCount();

    double fitnessSum = 0.0, energySum = 0.0;
    int alive = 0;

    for (const auto& o : organisms) {
        if (!o.alive) continue;
        ++alive;
        fitnessSum += o.fitness;
        energySum += o.energy;

        const Species* sp = nullptr;
        for (const auto& candidate : species) if (candidate.id == o.speciesId) { sp = &candidate; break; }
        if (sp) {
            switch (sp->type) {
                case SpeciesType::Predator: s.predators++; break;
                case SpeciesType::Herbivore: s.herbivores++; break;
                case SpeciesType::Omnivore: s.omnivores++; break;
                case SpeciesType::Scavenger: s.scavengers++; break;
            }
        }
    }
    s.population = alive;
    s.avgFitness = alive ? fitnessSum / alive : 0.0;
    s.avgEnergy = alive ? energySum / alive : 0.0;

    int liveSpecies = 0;
    for (const auto& sp : species) if (!sp.extinct) liveSpecies++;
    s.speciesCount = liveSpecies;

    // Genetic diversity: average pairwise genome distance, sampled (capped)
    // to keep this cheap on large populations.
    std::vector<const Organism*> sample;
    for (const auto& o : organisms) if (o.alive) sample.push_back(&o);
    if (sample.size() > 60) sample.resize(60);
    double distSum = 0.0;
    long pairs = 0;
    for (size_t i = 0; i < sample.size(); ++i) {
        for (size_t j = i + 1; j < sample.size(); ++j) {
            distSum += sample[i]->genome.distance(sample[j]->genome);
            ++pairs;
        }
    }
    s.geneticDiversity = pairs ? (distSum / pairs) / 4.24 : 0.0; // normalize by max possible distance (~sqrt(18))

    int waterTiles = 0;
    for (int y = 0; y < world.height; ++y)
        for (int x = 0; x < world.width; ++x)
            if (world.cellAt(x, y) == Cell::Water) waterTiles++;
    s.water = waterTiles;

    return s;
}

void Statistics::print(const StatSnapshot& s) {
    std::cout << "============================================================\n";
    std::cout << "                     STATISTICS\n";
    std::cout << "============================================================\n\n";
    std::cout << "Population        " << s.population << "\n";
    std::cout << "Births            " << s.births << "\n";
    std::cout << "Deaths            " << s.deaths << "\n";
    std::cout << "Species           " << s.speciesCount << "\n";
    std::cout << "Predators         " << s.predators << "\n";
    std::cout << "Herbivores        " << s.herbivores << "\n";
    std::cout << "Omnivores         " << s.omnivores << "\n";
    std::cout << "Scavengers        " << s.scavengers << "\n";
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Average Fitness   " << s.avgFitness << "\n";
    std::cout << "Average Energy    " << s.avgEnergy << "\n";
    std::cout << "Genetic Diversity " << s.geneticDiversity << "\n";
    std::cout << "Food              " << s.food << "\n";
    std::cout << "Water Tiles       " << s.water << "\n";
    std::cout << "Predator Kills    " << s.predatorKills << "\n";
    std::cout << "Mutation Events   " << s.mutationEvents << "\n";
}
