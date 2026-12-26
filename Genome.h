#pragma once
#include <array>
#include <string>
#include <random>

// The 18 genetic traits every organism carries. Order matters: it is the
// index into Genome::genes.
enum class Trait {
    Speed = 0,
    Size,
    Strength,
    Vision,
    Lifespan,
    EnergyCapacity,
    Metabolism,
    FoodEfficiency,
    WaterRequirement,
    TemperatureTolerance,
    Aggression,
    Curiosity,
    RiskTolerance,
    ReproductionRate,
    MutationRate,
    DiseaseResistance,
    Camouflage,
    SocialBehavior,
    COUNT
};

// A genome is simply a vector of 18 genes, each clamped to [0.0, 1.0].
// Every gene has a real, scripted effect on simulation behavior -- see
// EvolutionManager / Simulation for where each trait is consumed.
struct Genome {
    std::array<double, static_cast<size_t>(Trait::COUNT)> genes{};

    Genome();

    double get(Trait t) const;
    void set(Trait t, double v);

    // Creates a genome with every gene randomized within a plausible range.
    static Genome randomize(std::mt19937& rng);

    // Creates a genome with every gene randomized around a base genome
    // (used when a species spawns its first generation of organisms).
    static Genome fromBase(const Genome& base, std::mt19937& rng, double spread = 0.08);

    // Combines two parent genomes gene-by-gene (each gene independently
    // drawn from parent A or parent B, or averaged) to build a child genome.
    static Genome crossover(const Genome& a, const Genome& b, std::mt19937& rng);

    // Euclidean distance between two genomes; used for genetic diversity
    // and species-divergence checks.
    double distance(const Genome& other) const;

    static std::string traitName(Trait t);
    static void clamp(Genome& g);
};
