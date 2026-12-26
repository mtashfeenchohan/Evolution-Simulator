#include "Reproduction.h"

bool Reproduction::canReproduce(const Organism& o) {
    if (!o.alive) return false;
    if (o.infected && o.diseaseSeverity > 0.7) return false;
    // Reproduction gene gates willingness; energy/health gate ability.
    return o.energy > 55.0 && o.health > 50.0 && o.age > 5;
}

ReproductionResult Reproduction::reproduce(const Organism& parentA, const Organism& parentB,
                                            std::mt19937& rng) {
    ReproductionResult result;
    Organism child;
    child.genome = Genome::crossover(parentA.genome, parentB.genome, rng);

    double avgMutationRate = (parentA.genome.get(Trait::MutationRate) +
                               parentB.genome.get(Trait::MutationRate)) / 2.0;
    result.mutations = Mutation::apply(child.genome, avgMutationRate, rng);

    child.speciesId = parentA.speciesId;
    child.generation = std::max(parentA.generation, parentB.generation) + 1;
    child.age = 0;
    child.energy = 50.0;
    child.health = 100.0;
    child.hydration = 80.0;
    child.x = parentA.x;
    child.y = parentA.y;
    child.parentA = parentA.id;
    child.parentB = parentB.id;
    child.state = BehaviorState::SEARCHING;

    result.child = child;
    return result;
}
