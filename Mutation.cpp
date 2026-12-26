#include "Mutation.h"

std::vector<MutationRecord> Mutation::apply(Genome& genome, double mutationRate, std::mt19937& rng) {
    std::vector<MutationRecord> records;
    std::uniform_real_distribution<double> chance(0.0, 1.0);
    std::normal_distribution<double> delta(0.0, 0.06);

    for (size_t i = 0; i < genome.genes.size(); ++i) {
        if (chance(rng) < mutationRate) {
            double before = genome.genes[i];
            double after = before + delta(rng);
            if (after < 0.0) after = 0.0;
            if (after > 1.0) after = 1.0;
            if (after != before) {
                genome.genes[i] = after;
                records.push_back({static_cast<Trait>(i), before, after});
            }
        }
    }
    return records;
}
