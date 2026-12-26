#include "Selection.h"
#include <cmath>
#include <limits>

double Selection::calculateFitness(const Organism& o, const Environment& env) {
    if (!o.alive) return 0.0;

    double healthTerm = o.health / 100.0;
    double energyTerm = o.energy / 100.0;
    double hydrationTerm = o.hydration / 100.0;

    // Temperature tolerance gene reduces the penalty for being far from a
    // comfortable 22C baseline.
    double tempDelta = std::fabs(env.temperature - 22.0);
    double tolerance = o.genome.get(Trait::TemperatureTolerance);
    double tempPenalty = std::max(0.0, (tempDelta / 30.0) * (1.0 - tolerance));

    // Longevity relative to max age rewards organisms that have survived
    // a good fraction of their potential lifespan without dying.
    double ageFactor = 1.0 - std::min(1.0, static_cast<double>(o.age) / std::max(1, o.maxAge()));

    double fitness = (healthTerm * 0.35 + energyTerm * 0.25 + hydrationTerm * 0.2 + ageFactor * 0.2)
                      - tempPenalty;
    if (fitness < 0.0) fitness = 0.0;
    if (fitness > 1.0) fitness = 1.0;
    return fitness;
}

int Selection::selectFittest(const std::vector<Organism>& pool, const std::vector<int>& candidateIndices) {
    int best = -1;
    double bestFit = -1.0;
    for (int idx : candidateIndices) {
        if (idx < 0 || idx >= static_cast<int>(pool.size())) continue;
        if (pool[idx].fitness > bestFit) { bestFit = pool[idx].fitness; best = idx; }
    }
    return best;
}
