#pragma once
#include <string>
#include <vector>
#include "Experiment.h"

// Saves/loads an Experiment to a simple, human-readable plain text format
// under experiments/<name>.evo. No external serialization library is used,
// per the "standard library only" requirement.
class SaveSystem {
public:
    static bool save(const Experiment& exp, const std::string& directory = "experiments");
    static bool load(Experiment& exp, const std::string& name, const std::string& directory = "experiments");
    static std::vector<std::string> listSaved(const std::string& directory = "experiments");
};
