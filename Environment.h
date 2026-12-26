#pragma once
#include <string>

enum class Season { Spring, Summer, Autumn, Winter };
enum class TerrainType { Plains, Forest, Desert, Wetland, Tundra };

std::string seasonName(Season s);
std::string terrainTypeName(TerrainType t);

// Holds every configurable environment/world parameter. These values are
// consumed directly by the simulation (see Simulation::step) -- nothing
// here is purely cosmetic.
struct Environment {
    int worldWidth = 40;
    int worldHeight = 12;

    int populationLimit = 500;

    int foodQuantity = 500;     // total food units available to regenerate toward
    int waterQuantity = 300;    // total water units

    double temperature = 24.0;  // Celsius
    double humidity = 50.0;     // percent
    int dayLength = 24;         // ticks per "day", used for season progression
    Season season = Season::Spring;
    TerrainType terrain = TerrainType::Plains;

    double environmentalStability = 0.8; // 0..1, lower = harsher random events

    // Disease system
    bool diseaseEnabled = false;
    double infectionRate = 0.05;     // probability of transmission on contact
    double severity = 0.3;           // health damage multiplier
    double recoveryRate = 0.02;      // probability of recovery per tick
    double mortalityRate = 0.01;     // probability of death per tick while infected
    double diseasePressure = 0.1;    // baseline chance of spontaneous infection

    void applySeasonalEffects(); // adjusts temperature/humidity by season
};
