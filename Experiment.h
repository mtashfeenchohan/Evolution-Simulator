#pragma once
#include <string>
#include <vector>
#include "../simulation/Simulation.h"

// An Experiment bundles a name with the live Simulation it drives. This is
// the top-level object main.cpp works with.
struct Experiment {
    std::string name;
    Simulation sim;
};

// Ready-made environment presets so the user is not forced to configure
// every single value by hand. Each preset writes real values into an
// Environment -- nothing here is cosmetic.
namespace Presets {
    std::vector<std::string> names();
    std::string description(int presetIndex);
    void apply(int presetIndex, Environment& env);
}
