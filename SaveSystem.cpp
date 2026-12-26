#include "SaveSystem.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

static std::vector<std::string> splitPipe(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, '|')) parts.push_back(item);
    return parts;
}

bool SaveSystem::save(const Experiment& exp, const std::string& directory) {
    fs::create_directories(directory);
    std::string path = directory + "/" + exp.name + ".evo";
    std::ofstream out(path);
    if (!out.is_open()) return false;

    const Simulation& sim = exp.sim;
    out << "EXPERIMENT_NAME=" << exp.name << "\n";
    out << "SEED=" << sim.seed << "\n";
    out << "TICK=" << sim.tick << "\n";
    out << "GENERATION=" << sim.generation << "\n";
    out << "YEAR=" << sim.year << "\n";
    out << "BIRTHS=" << sim.births << "\n";
    out << "DEATHS=" << sim.deaths << "\n";
    out << "PREDATOR_KILLS=" << sim.predatorKills << "\n";
    out << "MUTATION_EVENTS=" << sim.mutationEvents << "\n";
    out << "NEXT_ORG_ID=" << sim.nextOrganismId << "\n";
    out << "NEXT_SPECIES_ID=" << sim.nextSpeciesId << "\n";

    out << "ENV|" << sim.world.width << "|" << sim.world.height << "|" << sim.env.populationLimit
        << "|" << sim.env.foodQuantity << "|" << sim.env.waterQuantity << "|" << sim.env.temperature
        << "|" << sim.env.humidity << "|" << sim.env.dayLength << "|" << static_cast<int>(sim.env.season)
        << "|" << static_cast<int>(sim.env.terrain) << "|" << sim.env.environmentalStability
        << "|" << (sim.env.diseaseEnabled ? 1 : 0) << "|" << sim.env.infectionRate << "|" << sim.env.severity
        << "|" << sim.env.recoveryRate << "|" << sim.env.mortalityRate << "|" << sim.env.diseasePressure << "\n";

    out << "GRID_COUNT=" << (sim.world.width * sim.world.height) << "\n";
    out << "GRID|";
    for (int y = 0; y < sim.world.height; ++y)
        for (int x = 0; x < sim.world.width; ++x) {
            Cell c = sim.world.cellAt(x, y);
            out << (c == Cell::Water ? 'W' : (c == Cell::Obstacle ? 'O' : 'E'));
        }
    out << "\n";

    out << "FOOD_COUNT=" << sim.world.foodPositions.size() << "\n";
    for (const auto& f : sim.world.foodPositions) out << "FOOD|" << f.x << "|" << f.y << "\n";

    out << "SPECIES_COUNT=" << sim.species.size() << "\n";
    for (const auto& sp : sim.species) {
        out << "SPECIES|" << sp.id << "|" << sp.name << "|" << static_cast<int>(sp.type) << "|"
            << sp.symbol << "|" << sp.generationCreated << "|" << sp.parentSpeciesId << "|"
            << (sp.extinct ? 1 : 0) << "|" << sp.extinctionGeneration;
        for (double g : sp.baseGenome.genes) out << "|" << g;
        out << "\n";
    }

    out << "ORGANISM_COUNT=" << sim.organisms.size() << "\n";
    for (const auto& o : sim.organisms) {
        out << "ORG|" << o.id << "|" << o.speciesId << "|" << o.generation << "|" << o.age << "|"
            << o.energy << "|" << o.health << "|" << o.hydration << "|" << o.x << "|" << o.y << "|"
            << o.fitness << "|" << static_cast<int>(o.state) << "|" << o.parentA << "|" << o.parentB
            << "|" << (o.alive ? 1 : 0) << "|" << (o.infected ? 1 : 0) << "|" << o.diseaseSeverity;
        for (double g : o.genome.genes) out << "|" << g;
        out << "|" << o.children.size();
        for (int c : o.children) out << "|" << c;
        out << "\n";
    }

    out << "EVENT_COUNT=" << sim.eventLog.size() << "\n";
    for (const auto& e : sim.eventLog) out << "EVENT|" << e << "\n";

    out.close();
    return true;
}

static std::string readValue(const std::string& line) {
    auto pos = line.find('=');
    if (pos == std::string::npos) return "";
    return line.substr(pos + 1);
}

bool SaveSystem::load(Experiment& exp, const std::string& name, const std::string& directory) {
    std::string path = directory + "/" + name + ".evo";
    std::ifstream in(path);
    if (!in.is_open()) return false;

    Simulation& sim = exp.sim;
    sim = Simulation();
    exp.name = name;

    std::string line;
    long gridCount = 0, foodCount = 0, speciesCount = 0, organismCount = 0, eventCount = 0;

    while (std::getline(in, line)) {
        if (line.rfind("EXPERIMENT_NAME=", 0) == 0) exp.name = readValue(line);
        else if (line.rfind("SEED=", 0) == 0) sim.seed = static_cast<unsigned>(std::stoul(readValue(line)));
        else if (line.rfind("TICK=", 0) == 0) sim.tick = std::stol(readValue(line));
        else if (line.rfind("GENERATION=", 0) == 0) sim.generation = std::stoi(readValue(line));
        else if (line.rfind("YEAR=", 0) == 0) sim.year = std::stoi(readValue(line));
        else if (line.rfind("BIRTHS=", 0) == 0) sim.births = std::stol(readValue(line));
        else if (line.rfind("DEATHS=", 0) == 0) sim.deaths = std::stol(readValue(line));
        else if (line.rfind("PREDATOR_KILLS=", 0) == 0) sim.predatorKills = std::stol(readValue(line));
        else if (line.rfind("MUTATION_EVENTS=", 0) == 0) sim.mutationEvents = std::stol(readValue(line));
        else if (line.rfind("NEXT_ORG_ID=", 0) == 0) sim.nextOrganismId = std::stoi(readValue(line));
        else if (line.rfind("NEXT_SPECIES_ID=", 0) == 0) sim.nextSpeciesId = std::stoi(readValue(line));
        else if (line.rfind("ENV|", 0) == 0) {
            auto p = splitPipe(line);
            sim.world.width = std::stoi(p[1]); sim.world.height = std::stoi(p[2]);
            sim.env.populationLimit = std::stoi(p[3]);
            sim.env.foodQuantity = std::stoi(p[4]); sim.env.waterQuantity = std::stoi(p[5]);
            sim.env.temperature = std::stod(p[6]); sim.env.humidity = std::stod(p[7]);
            sim.env.dayLength = std::stoi(p[8]); sim.env.season = static_cast<Season>(std::stoi(p[9]));
            sim.env.terrain = static_cast<TerrainType>(std::stoi(p[10]));
            sim.env.environmentalStability = std::stod(p[11]);
            sim.env.diseaseEnabled = std::stoi(p[12]) != 0;
            sim.env.infectionRate = std::stod(p[13]); sim.env.severity = std::stod(p[14]);
            sim.env.recoveryRate = std::stod(p[15]); sim.env.mortalityRate = std::stod(p[16]);
            sim.env.diseasePressure = std::stod(p[17]);
        }
        else if (line.rfind("GRID_COUNT=", 0) == 0) gridCount = std::stol(readValue(line));
        else if (line.rfind("GRID|", 0) == 0) {
            std::string data = line.substr(5);
            sim.world.loadGrid(sim.world.width, sim.world.height, data);
            sim.world.foodPositions.clear();
            (void)gridCount;
        }
        else if (line.rfind("FOOD_COUNT=", 0) == 0) foodCount = std::stol(readValue(line));
        else if (line.rfind("FOOD|", 0) == 0) {
            auto p = splitPipe(line);
            sim.world.foodPositions.push_back({std::stoi(p[1]), std::stoi(p[2])});
        }
        else if (line.rfind("SPECIES_COUNT=", 0) == 0) speciesCount = std::stol(readValue(line));
        else if (line.rfind("SPECIES|", 0) == 0) {
            auto p = splitPipe(line);
            Species sp;
            sp.id = std::stoi(p[1]); sp.name = p[2]; sp.type = static_cast<SpeciesType>(std::stoi(p[3]));
            sp.symbol = p[4]; sp.generationCreated = std::stoi(p[5]); sp.parentSpeciesId = std::stoi(p[6]);
            sp.extinct = std::stoi(p[7]) != 0; sp.extinctionGeneration = std::stoi(p[8]);
            for (size_t g = 0; g < sp.baseGenome.genes.size(); ++g) sp.baseGenome.genes[g] = std::stod(p[9 + g]);
            sim.species.push_back(sp);
        }
        else if (line.rfind("ORGANISM_COUNT=", 0) == 0) organismCount = std::stol(readValue(line));
        else if (line.rfind("ORG|", 0) == 0) {
            auto p = splitPipe(line);
            Organism o;
            size_t i = 1;
            o.id = std::stoi(p[i++]); o.speciesId = std::stoi(p[i++]); o.generation = std::stoi(p[i++]);
            o.age = std::stoi(p[i++]); o.energy = std::stod(p[i++]); o.health = std::stod(p[i++]);
            o.hydration = std::stod(p[i++]); o.x = std::stoi(p[i++]); o.y = std::stoi(p[i++]);
            o.fitness = std::stod(p[i++]); o.state = static_cast<BehaviorState>(std::stoi(p[i++]));
            o.parentA = std::stoi(p[i++]); o.parentB = std::stoi(p[i++]);
            o.alive = std::stoi(p[i++]) != 0; o.infected = std::stoi(p[i++]) != 0;
            o.diseaseSeverity = std::stod(p[i++]);
            for (size_t g = 0; g < o.genome.genes.size(); ++g) o.genome.genes[g] = std::stod(p[i++]);
            int childCount = std::stoi(p[i++]);
            for (int c = 0; c < childCount; ++c) o.children.push_back(std::stoi(p[i++]));
            sim.organisms.push_back(o);
        }
        else if (line.rfind("EVENT_COUNT=", 0) == 0) eventCount = std::stol(readValue(line));
        else if (line.rfind("EVENT|", 0) == 0) {
            sim.eventLog.push_back(line.substr(6));
        }
    }
    (void)foodCount; (void)speciesCount; (void)organismCount; (void)eventCount;

    sim.rng.seed(sim.seed);

    in.close();
    return true;
}

std::vector<std::string> SaveSystem::listSaved(const std::string& directory) {
    std::vector<std::string> names;
    if (!fs::exists(directory)) return names;
    for (const auto& entry : fs::directory_iterator(directory)) {
        if (entry.is_regular_file() && entry.path().extension() == ".evo") {
            names.push_back(entry.path().stem().string());
        }
    }
    return names;
}
