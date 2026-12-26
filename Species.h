#pragma once
#include <string>
#include <vector>
#include "Genome.h"

enum class SpeciesType { Herbivore, Predator, Omnivore, Scavenger };

std::string speciesTypeName(SpeciesType t);
std::string speciesTypeSymbolDefault(SpeciesType t);

struct Species {
    int id = -1;
    std::string name;
    SpeciesType type = SpeciesType::Herbivore;
    std::string symbol;          // ASCII symbol, e.g. "(o)" or a single letter
    Genome baseGenome;           // default genetics new members are seeded from
    int generationCreated = 1;
    int parentSpeciesId = -1;    // -1 if original / not derived
    bool extinct = false;
    int extinctionGeneration = -1;
};
