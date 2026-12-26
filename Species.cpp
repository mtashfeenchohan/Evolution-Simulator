#include "Species.h"

std::string speciesTypeName(SpeciesType t) {
    switch (t) {
        case SpeciesType::Herbivore: return "Herbivore";
        case SpeciesType::Predator: return "Predator";
        case SpeciesType::Omnivore: return "Omnivore";
        case SpeciesType::Scavenger: return "Scavenger";
    }
    return "Unknown";
}

std::string speciesTypeSymbolDefault(SpeciesType t) {
    switch (t) {
        case SpeciesType::Herbivore: return "(o)";
        case SpeciesType::Predator: return "<X>";
        case SpeciesType::Omnivore: return "<O>";
        case SpeciesType::Scavenger: return "{S}";
    }
    return "?";
}
