#pragma once
#include <string>
#include <vector>
#include "Genome.h"

enum class BehaviorState {
    SEARCHING, MOVING, EATING, DRINKING, RESTING, FLEEING,
    HUNTING, ATTACKING, REPRODUCING, SOCIALIZING, SICK, DYING, DEAD
};

std::string behaviorStateName(BehaviorState s);

struct Organism {
    int id = -1;
    int speciesId = -1;
    int generation = 1;

    int age = 0;              // ticks lived
    double energy = 50.0;      // 0-100
    double health = 100.0;     // 0-100
    double hydration = 100.0;  // 0-100

    int x = 0;
    int y = 0;

    Genome genome;
    double fitness = 0.0;

    BehaviorState state = BehaviorState::SEARCHING;

    int parentA = -1;
    int parentB = -1;
    std::vector<int> children;

    bool alive = true;
    bool infected = false;
    double diseaseSeverity = 0.0;

    // last decision context, kept for the Behavior Monitor / inspector
    std::string lastAction;

    // derived helper: max lifespan in ticks, from the Lifespan gene
    int maxAge() const;
    bool isPredatorType() const; // convenience, set by Simulation from species
};
