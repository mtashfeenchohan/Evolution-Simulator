#pragma once
#include <random>
#include "../organisms/Organism.h"
#include "Mutation.h"

struct ReproductionResult {
    Organism child;
    std::vector<MutationRecord> mutations;
};

class Reproduction {
public:
    // Combines two parents' genomes (crossover), applies mutation using the
    // average of the parents' MutationRate genes, and returns a fully-formed
    // child organism (without an ID -- the caller/Simulation assigns that).
    static ReproductionResult reproduce(const Organism& parentA, const Organism& parentB,
                                         std::mt19937& rng);

    // Whether two organisms currently qualify to attempt reproduction.
    static bool canReproduce(const Organism& o);
};
