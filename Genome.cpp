#include "Genome.h"
#include <cmath>

Genome::Genome() {
    genes.fill(0.5);
}

double Genome::get(Trait t) const {
    return genes[static_cast<size_t>(t)];
}

void Genome::set(Trait t, double v) {
    if (v < 0.0) v = 0.0;
    if (v > 1.0) v = 1.0;
    genes[static_cast<size_t>(t)] = v;
}

Genome Genome::randomize(std::mt19937& rng) {
    Genome g;
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    for (auto& val : g.genes) val = dist(rng);
    // Mutation rate defaults to a sane low range so simulations do not
    // instantly explode into noise.
    std::uniform_real_distribution<double> mutDist(0.01, 0.15);
    g.set(Trait::MutationRate, mutDist(rng));
    return g;
}

Genome Genome::fromBase(const Genome& base, std::mt19937& rng, double spread) {
    Genome g = base;
    std::normal_distribution<double> noise(0.0, spread);
    for (auto& val : g.genes) val += noise(rng);
    clamp(g);
    return g;
}

Genome Genome::crossover(const Genome& a, const Genome& b, std::mt19937& rng) {
    Genome child;
    std::uniform_int_distribution<int> pick(0, 2); // 0 = A, 1 = B, 2 = average
    for (size_t i = 0; i < child.genes.size(); ++i) {
        int choice = pick(rng);
        if (choice == 0) child.genes[i] = a.genes[i];
        else if (choice == 1) child.genes[i] = b.genes[i];
        else child.genes[i] = (a.genes[i] + b.genes[i]) / 2.0;
    }
    clamp(child);
    return child;
}

double Genome::distance(const Genome& other) const {
    double sum = 0.0;
    for (size_t i = 0; i < genes.size(); ++i) {
        double d = genes[i] - other.genes[i];
        sum += d * d;
    }
    return std::sqrt(sum);
}

void Genome::clamp(Genome& g) {
    for (auto& v : g.genes) {
        if (v < 0.0) v = 0.0;
        if (v > 1.0) v = 1.0;
    }
}

std::string Genome::traitName(Trait t) {
    switch (t) {
        case Trait::Speed: return "Speed";
        case Trait::Size: return "Size";
        case Trait::Strength: return "Strength";
        case Trait::Vision: return "Vision";
        case Trait::Lifespan: return "Lifespan";
        case Trait::EnergyCapacity: return "Energy Capacity";
        case Trait::Metabolism: return "Metabolism";
        case Trait::FoodEfficiency: return "Food Efficiency";
        case Trait::WaterRequirement: return "Water Requirement";
        case Trait::TemperatureTolerance: return "Temperature Tol.";
        case Trait::Aggression: return "Aggression";
        case Trait::Curiosity: return "Curiosity";
        case Trait::RiskTolerance: return "Risk Tolerance";
        case Trait::ReproductionRate: return "Reproduction";
        case Trait::MutationRate: return "Mutation Rate";
        case Trait::DiseaseResistance: return "Disease Resistance";
        case Trait::Camouflage: return "Camouflage";
        case Trait::SocialBehavior: return "Social Behavior";
        default: return "Unknown";
    }
}
