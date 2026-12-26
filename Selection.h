#pragma once
#include <vector>
#include "../organisms/Organism.h"
#include "../simulation/Environment.h"

class Selection {
public:
    // Fitness is derived entirely from the organism's genes and current
    // state, weighted by how well those genes fit the environment. It is
    // used to rank organisms in the Species Database / Statistics screens
    // and to bias which organisms are chosen to reproduce.
    static double calculateFitness(const Organism& o, const Environment& env);

    // Picks the fittest candidate index from a pool (simple tournament of
    // the whole pool by fitness); returns -1 if pool is empty.
    static int selectFittest(const std::vector<Organism>& pool, const std::vector<int>& candidateIndices);
};
