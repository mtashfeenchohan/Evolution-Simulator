#include "EvolutionManager.h"
#include <unordered_map>
#include <sstream>
#include <algorithm>

std::vector<std::string> EvolutionManager::checkSpeciesDivergence(
    std::vector<Organism>& organisms,
    std::vector<Species>& species,
    int currentGeneration,
    std::mt19937& rng) {

    std::vector<std::string> logs;

    // Snapshot the current species list since we may append to it below.
    size_t speciesCountBefore = species.size();

    for (size_t si = 0; si < speciesCountBefore; ++si) {
        Species& parentSpecies = species[si];
        if (parentSpecies.extinct) continue;
        if (currentGeneration - parentSpecies.generationCreated < MIN_GENERATIONS_BETWEEN_CHECKS) continue;

        std::vector<int> memberIdx;
        for (size_t oi = 0; oi < organisms.size(); ++oi) {
            if (organisms[oi].alive && organisms[oi].speciesId == parentSpecies.id) {
                memberIdx.push_back(static_cast<int>(oi));
            }
        }
        if (static_cast<int>(memberIdx.size()) < MIN_POP_FOR_SPECIATION) continue;

        // Find members whose genome has drifted far from the species'
        // base genome.
        std::vector<int> diverged;
        for (int idx : memberIdx) {
            if (organisms[idx].genome.distance(parentSpecies.baseGenome) >= DIVERGENCE_THRESHOLD) {
                diverged.push_back(idx);
            }
        }
        if (static_cast<int>(diverged.size()) < MIN_POP_FOR_SPECIATION / 2) continue;

        // Build the average genome of the diverged cluster to seed the new
        // species' base genome.
        Genome avg;
        for (auto& g : avg.genes) g = 0.0;
        for (int idx : diverged) {
            for (size_t g = 0; g < avg.genes.size(); ++g) avg.genes[g] += organisms[idx].genome.genes[g];
        }
        for (auto& g : avg.genes) g /= static_cast<double>(diverged.size());

        Species newSpecies;
        newSpecies.id = static_cast<int>(species.size()) + 1000; // offset avoids collision during this loop
        newSpecies.name = parentSpecies.name + " Variant";
        newSpecies.type = parentSpecies.type;
        newSpecies.symbol = parentSpecies.symbol;
        newSpecies.baseGenome = avg;
        newSpecies.generationCreated = currentGeneration;
        newSpecies.parentSpeciesId = parentSpecies.id;
        species.push_back(newSpecies);

        for (int idx : diverged) organisms[idx].speciesId = newSpecies.id;

        std::ostringstream oss;
        oss << "Species " << newSpecies.name << " emerged from " << parentSpecies.name
            << " (" << diverged.size() << " diverged members)";
        logs.push_back(oss.str());
    }

    return logs;
}

std::vector<std::string> EvolutionManager::checkExtinctions(
    std::vector<Organism>& organisms,
    std::vector<Species>& species,
    int currentGeneration) {

    std::vector<std::string> logs;
    std::unordered_map<int, int> populationBySpecies;
    for (const auto& o : organisms) {
        if (o.alive) populationBySpecies[o.speciesId]++;
    }

    for (auto& sp : species) {
        if (sp.extinct) continue;
        int pop = populationBySpecies.count(sp.id) ? populationBySpecies[sp.id] : 0;
        if (pop == 0) {
            sp.extinct = true;
            sp.extinctionGeneration = currentGeneration;
            std::ostringstream oss;
            oss << "Species " << sp.name << " went EXTINCT (last generation " << currentGeneration << ")";
            logs.push_back(oss.str());
        }
    }
    return logs;
}
