#pragma once
#include <vector>
#include <random>
#include "../organisms/Genome.h"

struct MutationRecord {
    Trait trait;
    double before;
    double after;
};

class Mutation {
public:
    // For each gene, with probability `mutationRate`, nudge it by a small
    // random amount (clamped to [0,1]). Returns a record of every gene that
    // actually changed, so the caller can log/print it.
    static std::vector<MutationRecord> apply(Genome& genome, double mutationRate, std::mt19937& rng);
};
