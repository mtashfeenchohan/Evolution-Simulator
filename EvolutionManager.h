#pragma once
#include <vector>
#include <string>
#include <random>
#include "../organisms/Organism.h"
#include "../organisms/Species.h"

// EvolutionManager operates on the population + species list directly
// (rather than owning a Simulation) so it stays decoupled from the rest of
// the engine. It is responsible for the two "macro" evolutionary events
// that are not tied to a single reproduction: species divergence
// (speciation) and extinction detection.
class EvolutionManager {
public:
    static constexpr double DIVERGENCE_THRESHOLD = 0.85; // genome distance
    static constexpr int MIN_POP_FOR_SPECIATION = 12;
    static constexpr int MIN_GENERATIONS_BETWEEN_CHECKS = 15;

    // Compares each species' living members against its base genome. If a
    // large enough, sufficiently-diverged cluster exists, a new species is
    // created and those organisms are reassigned to it. Returns log lines
    // describing what happened (empty if nothing happened).
    static std::vector<std::string> checkSpeciesDivergence(
        std::vector<Organism>& organisms,
        std::vector<Species>& species,
        int currentGeneration,
        std::mt19937& rng);

    // Marks any species with zero living members (that wasn't already
    // marked) as extinct. Returns log lines.
    static std::vector<std::string> checkExtinctions(
        std::vector<Organism>& organisms,
        std::vector<Species>& species,
        int currentGeneration);
};
