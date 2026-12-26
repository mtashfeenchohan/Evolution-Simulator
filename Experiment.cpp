#include "Experiment.h"

std::vector<std::string> Presets::names() {
    return {
        "Balanced Ecosystem",
        "Food Scarcity",
        "Predator Pressure",
        "Predator-Free World",
        "High Mutation",
        "Disease Outbreak",
        "Cold Environment",
        "Hot Environment",
        "Fast Reproduction",
        "Survival Challenge"
    };
}

std::string Presets::description(int i) {
    static const std::vector<std::string> d = {
        "Moderate food/water, mild climate, a few predators.",
        "Low food regeneration -- tests competition for resources.",
        "High predator population and hunting pressure.",
        "No predators at all -- pure herbivore/environment evolution.",
        "Elevated baseline mutation rate for rapid genetic drift.",
        "Disease system enabled with a moderately aggressive virus.",
        "Low temperature, tests cold tolerance genes.",
        "High temperature, tests heat tolerance genes.",
        "High reproduction rate and low reproduction energy cost.",
        "Scarce food and water plus harsh temperature -- survival of the fittest."
    };
    if (i < 0 || i >= static_cast<int>(d.size())) return "";
    return d[i];
}

void Presets::apply(int i, Environment& env) {
    switch (i) {
        case 0: // Balanced Ecosystem
            env.foodQuantity = 400; env.waterQuantity = 300; env.temperature = 22;
            env.populationLimit = 400; env.diseaseEnabled = false;
            break;
        case 1: // Food Scarcity
            env.foodQuantity = 120; env.waterQuantity = 250; env.temperature = 22;
            env.populationLimit = 300; env.diseaseEnabled = false;
            break;
        case 2: // Predator Pressure
            env.foodQuantity = 400; env.waterQuantity = 300; env.temperature = 22;
            env.populationLimit = 400; env.diseaseEnabled = false;
            break;
        case 3: // Predator-Free World
            env.foodQuantity = 450; env.waterQuantity = 320; env.temperature = 22;
            env.populationLimit = 400; env.diseaseEnabled = false;
            break;
        case 4: // High Mutation
            env.foodQuantity = 400; env.waterQuantity = 300; env.temperature = 22;
            env.populationLimit = 400; env.diseaseEnabled = false;
            break;
        case 5: // Disease Outbreak
            env.foodQuantity = 380; env.waterQuantity = 300; env.temperature = 22;
            env.populationLimit = 400;
            env.diseaseEnabled = true; env.infectionRate = 0.25; env.severity = 0.5;
            env.recoveryRate = 0.015; env.mortalityRate = 0.02; env.diseasePressure = 0.3;
            break;
        case 6: // Cold Environment
            env.foodQuantity = 300; env.waterQuantity = 250; env.temperature = -5;
            env.populationLimit = 350; env.diseaseEnabled = false;
            break;
        case 7: // Hot Environment
            env.foodQuantity = 300; env.waterQuantity = 200; env.temperature = 42;
            env.populationLimit = 350; env.diseaseEnabled = false;
            break;
        case 8: // Fast Reproduction
            env.foodQuantity = 450; env.waterQuantity = 320; env.temperature = 22;
            env.populationLimit = 500; env.diseaseEnabled = false;
            break;
        case 9: // Survival Challenge
            env.foodQuantity = 100; env.waterQuantity = 100; env.temperature = 38;
            env.populationLimit = 250; env.diseaseEnabled = true;
            env.infectionRate = 0.15; env.severity = 0.4; env.diseasePressure = 0.2;
            break;
        default:
            break;
    }
}
