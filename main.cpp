// EvolutionLab -- terminal MVP entry point.
// main.cpp only coordinates the menu flow; all simulation logic lives in
// the simulation/, organisms/, evolution/, statistics/ and data/ modules.
#include <iostream>
#include <sstream>
#include <limits>
#include <random>
#include <algorithm>
#include <iomanip>

#include "simulation/Simulation.h"
#include "organisms/Species.h"
#include "organisms/Genome.h"
#include "statistics/Statistics.h"
#include "data/Experiment.h"
#include "data/SaveSystem.h"

using namespace std;

// ---------------------------------------------------------------------
// Small input helpers
// ---------------------------------------------------------------------

static void printBanner(const string& title) {
    cout << "============================================================\n";
    string padded = title;
    size_t totalWidth = 60;
    size_t left = (totalWidth - padded.size()) / 2;
    cout << string(left, ' ') << padded << "\n";
    cout << "============================================================\n";
}

static void printSection(const string& title) {
    cout << "------------------------ " << title << " ---------------------------\n";
}

static int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        cout << prompt;
        string line;
        if (!getline(cin, line)) { return lo; }
        try {
            int v = stoi(line);
            if (v >= lo && v <= hi) return v;
        } catch (...) {}
        cout << "  Please enter a number between " << lo << " and " << hi << ".\n";
    }
}

static double readDouble(const string& prompt, double lo, double hi, double def) {
    cout << prompt;
    string line;
    getline(cin, line);
    if (line.empty()) return def;
    try {
        double v = stod(line);
        if (v < lo) v = lo;
        if (v > hi) v = hi;
        return v;
    } catch (...) { return def; }
}

static string readLine(const string& prompt) {
    cout << prompt;
    string line;
    getline(cin, line);
    return line;
}

static bool readYesNo(const string& prompt, bool def) {
    cout << prompt << (def ? " [Y/n]: " : " [y/N]: ");
    string line;
    getline(cin, line);
    if (line.empty()) return def;
    return (line[0] == 'y' || line[0] == 'Y');
}

static void pause() {
    cout << "\nPress ENTER to continue...";
    string dummy;
    getline(cin, dummy);
}

// ---------------------------------------------------------------------
// Species Laboratory
// ---------------------------------------------------------------------

static Genome configureGenetics(const Genome& startingFrom) {
    printBanner("GENETIC CONFIGURATION");
    cout << "Enter a value 0.00-1.00 for each trait, or press ENTER to keep the default shown.\n\n";
    Genome g = startingFrom;
    for (int i = 0; i < static_cast<int>(Trait::COUNT); ++i) {
        Trait t = static_cast<Trait>(i);
        ostringstream prompt;
        prompt << left << setw(20) << Genome::traitName(t)
               << " [0.00 - 1.00] (" << fixed << setprecision(2) << g.get(t) << "): ";
        double v = readDouble(prompt.str(), 0.0, 1.0, g.get(t));
        g.set(t, v);
    }
    return g;
}

static Species createSpeciesFlow(mt19937& rng, SpeciesType forceType = static_cast<SpeciesType>(-1)) {
    Species sp;
    sp.name = readLine("Species Name:\n> ");
    if (sp.name.empty()) sp.name = "Unnamed Species";

    if (static_cast<int>(forceType) == -1) {
        cout << "\nSpecies Type:\n\n";
        cout << "1. Herbivore\n2. Predator\n3. Omnivore\n4. Scavenger\n\n";
        int choice = readInt("Select:\n> ", 1, 4);
        sp.type = static_cast<SpeciesType>(choice - 1);
    } else {
        sp.type = forceType;
    }

    cout << "\nSymbol (ENTER for default '" << speciesTypeSymbolDefault(sp.type) << "'):\n> ";
    string sym; getline(cin, sym);
    sp.symbol = sym.empty() ? speciesTypeSymbolDefault(sp.type) : sym;

    Genome base = Genome::randomize(rng);
    if (readYesNo("\nConfigure genetics now?", true)) {
        sp.baseGenome = configureGenetics(base);
    } else {
        sp.baseGenome = base;
    }
    return sp;
}

static void speciesLaboratory(Experiment& exp) {
    while (true) {
        printBanner("SPECIES LABORATORY");
        cout << "\n1. Create Species\n2. View Species\n3. Edit Species\n4. Delete Species\n"
             << "5. Clone Species\n6. Back\n\n";
        int choice = readInt("Select option:\n> ", 1, 6);
        if (choice == 6) return;

        if (choice == 1) {
            Species sp = createSpeciesFlow(exp.sim.rng);
            int id = exp.sim.addSpecies(sp);
            int pop = readInt("\nInitial population for this species: ", 0, 2000);
            if (pop > 0) exp.sim.spawnPopulation(id, pop);
            cout << "\nSpecies '" << sp.name << "' created (id " << id << ").\n";
            pause();
        } else if (choice == 2) {
            printBanner("SPECIES LIST");
            for (auto& sp : exp.sim.species) {
                cout << "[" << sp.id << "] " << sp.name << "  Type: " << speciesTypeName(sp.type)
                     << "  Symbol: " << sp.symbol << (sp.extinct ? "  (EXTINCT)" : "") << "\n";
            }
            if (exp.sim.species.empty()) cout << "(no species yet)\n";
            pause();
        } else if (choice == 3) {
            int id = readInt("Species id to edit: ", 0, 999999);
            Species* sp = exp.sim.findSpecies(id);
            if (!sp) { cout << "Not found.\n"; pause(); continue; }
            sp->baseGenome = configureGenetics(sp->baseGenome);
            cout << "Updated.\n";
            pause();
        } else if (choice == 4) {
            int id = readInt("Species id to delete: ", 0, 999999);
            auto it = remove_if(exp.sim.species.begin(), exp.sim.species.end(),
                                 [&](const Species& s) { return s.id == id; });
            if (it != exp.sim.species.end()) {
                exp.sim.species.erase(it, exp.sim.species.end());
                for (auto& o : exp.sim.organisms) if (o.speciesId == id) o.alive = false;
                cout << "Deleted.\n";
            } else cout << "Not found.\n";
            pause();
        } else if (choice == 5) {
            int id = readInt("Species id to clone: ", 0, 999999);
            Species* sp = exp.sim.findSpecies(id);
            if (!sp) { cout << "Not found.\n"; pause(); continue; }
            Species clone = *sp;
            clone.name = sp->name + " Clone";
            int newId = exp.sim.addSpecies(clone);
            cout << "Cloned as id " << newId << ".\n";
            pause();
        }
    }
}

// ---------------------------------------------------------------------
// Environment Setup
// ---------------------------------------------------------------------

static void environmentSetup(Environment& env) {
    while (true) {
        printBanner("ENVIRONMENT SETUP");
        cout << "\n 1. World Width          : " << env.worldWidth
             << "\n 2. World Height         : " << env.worldHeight
             << "\n 3. Population Limit     : " << env.populationLimit
             << "\n 4. Food Quantity        : " << env.foodQuantity
             << "\n 5. Water Quantity       : " << env.waterQuantity
             << "\n 6. Temperature (C)      : " << env.temperature
             << "\n 7. Humidity (%)         : " << env.humidity
             << "\n 8. Day Length (ticks)   : " << env.dayLength
             << "\n 9. Season               : " << seasonName(env.season)
             << "\n10. Terrain Type         : " << terrainTypeName(env.terrain)
             << "\n11. Environmental Stability: " << env.environmentalStability
             << "\n12. Disease Enabled      : " << (env.diseaseEnabled ? "ON" : "OFF")
             << "\n13. Infection Rate       : " << env.infectionRate
             << "\n14. Severity             : " << env.severity
             << "\n15. Recovery Rate        : " << env.recoveryRate
             << "\n16. Mortality Rate       : " << env.mortalityRate
             << "\n17. Apply a Preset\n18. Done\n\n";
        int choice = readInt("Select option to edit:\n> ", 1, 18);
        switch (choice) {
            case 1: env.worldWidth = readInt("New width (10-80): ", 10, 80); break;
            case 2: env.worldHeight = readInt("New height (6-30): ", 6, 30); break;
            case 3: env.populationLimit = readInt("New population limit: ", 10, 5000); break;
            case 4: env.foodQuantity = readInt("New food quantity: ", 0, 5000); break;
            case 5: env.waterQuantity = readInt("New water quantity: ", 0, 5000); break;
            case 6: env.temperature = readDouble("New temperature (C): ", -40, 60, env.temperature); break;
            case 7: env.humidity = readDouble("New humidity (%): ", 0, 100, env.humidity); break;
            case 8: env.dayLength = readInt("New day length (ticks): ", 4, 200); break;
            case 9: env.season = static_cast<Season>(readInt("Season (0 Spring,1 Summer,2 Autumn,3 Winter): ", 0, 3)); break;
            case 10: env.terrain = static_cast<TerrainType>(readInt("Terrain (0 Plains,1 Forest,2 Desert,3 Wetland,4 Tundra): ", 0, 4)); break;
            case 11: env.environmentalStability = readDouble("Stability (0-1): ", 0, 1, env.environmentalStability); break;
            case 12: env.diseaseEnabled = readYesNo("Enable disease system?", env.diseaseEnabled); break;
            case 13: env.infectionRate = readDouble("Infection rate (0-1): ", 0, 1, env.infectionRate); break;
            case 14: env.severity = readDouble("Severity (0-1): ", 0, 1, env.severity); break;
            case 15: env.recoveryRate = readDouble("Recovery rate (0-1): ", 0, 1, env.recoveryRate); break;
            case 16: env.mortalityRate = readDouble("Mortality rate (0-1): ", 0, 1, env.mortalityRate); break;
            case 17: {
                auto names = Presets::names();
                printBanner("EXPERIMENT PRESETS");
                for (size_t i = 0; i < names.size(); ++i)
                    cout << (i + 1) << ". " << names[i] << " - " << Presets::description(static_cast<int>(i)) << "\n";
                int p = readInt("\nSelect preset: ", 1, static_cast<int>(names.size()));
                Presets::apply(p - 1, env);
                cout << "Preset applied.\n";
                pause();
                break;
            }
            case 18: return;
        }
    }
}

// ---------------------------------------------------------------------
// Simulation display / run
// ---------------------------------------------------------------------

static void printLiveScreen(Simulation& sim) {
    printBanner("EVOLUTION LAB");
    cout << "\nGeneration: " << sim.generation << "   Year: " << sim.year
         << "   Season: " << seasonName(sim.env.season) << "\n";
    cout << "Population: " << sim.livingPopulation() << "   Species: ";
    int liveSpecies = 0;
    for (auto& s : sim.species) if (!s.extinct) liveSpecies++;
    cout << liveSpecies << "\n";
    cout << "Births: " << sim.births << "   Deaths: " << sim.deaths << "\n";
    cout << "Food: " << sim.world.foodCount() << "   Water(tiles): ";
    int waterTiles = 0;
    for (int y = 0; y < sim.world.height; ++y)
        for (int x = 0; x < sim.world.width; ++x)
            if (sim.world.cellAt(x, y) == Cell::Water) waterTiles++;
    cout << waterTiles << "\n\n";
    cout << "============================================================\n";
    cout << "WORLD\n\n";
    cout << sim.world.render(sim.organisms, sim.species);
    cout << "============================================================\n";
}

static void behaviorMonitor(Simulation& sim) {
    printBanner("BEHAVIOR MONITOR");
    cout << "\nGeneration: " << sim.generation << "\n\n";
    int shown = 0;
    for (int id : sim.lastActiveIds) {
        Organism* o = sim.findOrganism(id);
        if (!o || !o->alive) continue;
        Species* sp = sim.findSpecies(o->speciesId);
        cout << "#" << setfill('0') << setw(6) << o->id << " [" << (sp ? sp->symbol : "?") << "]\n";
        cout << "State: " << behaviorStateName(o->state) << "\n";
        cout << "Energy: " << static_cast<int>(o->energy) << "  Health: " << static_cast<int>(o->health)
             << "  Hydration: " << static_cast<int>(o->hydration) << "\n";
        cout << "Action: " << (o->lastAction.empty() ? "(none)" : o->lastAction) << "\n\n";
        setfill(' ');
        ++shown;
        if (shown >= 8) break;
    }
    if (shown == 0) cout << "(no active organisms)\n";
}

static void runSimulationMenu(Experiment& exp) {
    Simulation& sim = exp.sim;
    if (sim.organisms.empty()) {
        cout << "\nNo organisms in this experiment yet. Add species/population first.\n";
        pause();
        return;
    }
    printBanner("SIMULATION MODES");
    cout << "\n1. Live Simulation (auto-runs many ticks)\n2. Step Mode (one tick per ENTER)\n"
         << "3. Generation Mode (advance until generation increases)\n4. Behavior Mode (verbose)\n"
         << "5. Back\n\n";
    int mode = readInt("Select mode:\n> ", 1, 5);
    if (mode == 5) return;

    bool running = true;
    while (running) {
        sim.step();
        printLiveScreen(sim);

        if (mode == 4) behaviorMonitor(sim);

        if (mode == 1) {
            cout << "\n[P] Pause/menu  [ENTER] keep running\n> ";
            string line; getline(cin, line);
            if (!line.empty() && (line[0] == 'p' || line[0] == 'P')) running = false;
        } else if (mode == 2 || mode == 4) {
            cout << "\n[ENTER] next step   [Q] back to menu\n> ";
            string line; getline(cin, line);
            if (!line.empty() && (line[0] == 'q' || line[0] == 'Q')) running = false;
        } else if (mode == 3) {
            int genBefore = sim.generation;
            while (sim.generation == genBefore && sim.livingPopulation() > 0) sim.step();
            printLiveScreen(sim);
            cout << "\n[ENTER] next generation   [Q] back to menu\n> ";
            string line; getline(cin, line);
            if (!line.empty() && (line[0] == 'q' || line[0] == 'Q')) running = false;
        }

        if (sim.livingPopulation() == 0) {
            cout << "\nAll organisms have died. Returning to menu.\n";
            pause();
            running = false;
        }
    }
}

// ---------------------------------------------------------------------
// Inspection screens
// ---------------------------------------------------------------------

static void observeOrganism(Simulation& sim) {
    int id = readInt("\nOrganism id to observe: ", 0, 9999999);
    Organism* o = sim.findOrganism(id);
    if (!o) { cout << "Not found.\n"; pause(); return; }
    Species* sp = sim.findSpecies(o->speciesId);

    printBanner("ORGANISM INSPECTOR");
    cout << "\nID: #" << setfill('0') << setw(6) << o->id << setfill(' ') << "\n\n";
    cout << "Species: " << (sp ? sp->name : "?") << "\n";
    cout << "Generation: " << o->generation << "\n";
    cout << "Age: " << o->age << " / " << o->maxAge() << "\n";
    cout << "Health: " << static_cast<int>(o->health) << "\n";
    cout << "Energy: " << static_cast<int>(o->energy) << "\n";
    cout << "Hydration: " << static_cast<int>(o->hydration) << "\n";
    cout << fixed << setprecision(2) << "Fitness: " << o->fitness << "\n";
    cout << "Current State: " << behaviorStateName(o->state) << "\n";
    cout << "Alive: " << (o->alive ? "YES" : "NO") << "\n";
    cout << "Infected: " << (o->infected ? "YES" : "NO") << "\n\n";
    cout << "Parents: #" << o->parentA << "  #" << o->parentB << "\n";
    cout << "Children: ";
    if (o->children.empty()) cout << "(none)";
    for (int c : o->children) cout << "#" << c << " ";
    cout << "\n\n";
    printSection("GENOME");
    for (int i = 0; i < static_cast<int>(Trait::COUNT); ++i) {
        Trait t = static_cast<Trait>(i);
        cout << left << setw(20) << Genome::traitName(t) << ": " << o->genome.get(t) << "\n";
    }
    pause();
}

static void speciesDatabase(Simulation& sim) {
    printBanner("SPECIES DATABASE");
    cout << "\n";
    for (auto& sp : sim.species) {
        int pop = 0; double fitSum = 0.0;
        for (auto& o : sim.organisms) {
            if (o.alive && o.speciesId == sp.id) { ++pop; fitSum += o.fitness; }
        }
        cout << "[" << setfill('0') << setw(2) << sp.id << setfill(' ') << "] " << sp.name << "\n";
        cout << "Type: " << speciesTypeName(sp.type) << "\n";
        cout << "Symbol: " << sp.symbol << "\n";
        cout << "Population: " << pop << "\n";
        cout << "Avg Fitness: " << fixed << setprecision(2) << (pop ? fitSum / pop : 0.0) << "\n";
        cout << "Generation Created: " << sp.generationCreated << "\n";
        if (sp.extinct) cout << "Status: EXTINCT (gen " << sp.extinctionGeneration << ")\n";
        cout << "\n";
    }
    if (sim.species.empty()) cout << "(no species)\n";
    pause();
}

static void eventLogScreen(Simulation& sim) {
    printBanner("EVENT LOG");
    cout << "\n1. Recent events (last 20)\n2. Full log\n\n";
    int choice = readInt("Select:\n> ", 1, 2);
    size_t start = (choice == 1 && sim.eventLog.size() > 20) ? sim.eventLog.size() - 20 : 0;
    for (size_t i = start; i < sim.eventLog.size(); ++i) cout << sim.eventLog[i] << "\n";
    if (sim.eventLog.empty()) cout << "(no events yet)\n";
    pause();
}

// ---------------------------------------------------------------------
// Experiment creation / save / load
// ---------------------------------------------------------------------

static void createNewExperiment(Experiment& exp, bool& hasExperiment) {
    printBanner("CREATE NEW EXPERIMENT");
    string name = readLine("\nExperiment Name:\n> ");
    if (name.empty()) name = "Experiment";

    unsigned seed;
    cout << "\n1. Generate Random Seed\n2. Enter Custom Seed\n\n";
    int schoice = readInt("Select:\n> ", 1, 2);
    if (schoice == 1) {
        random_device rd;
        seed = rd();
    } else {
        seed = static_cast<unsigned>(readInt("Enter seed: ", 0, 2000000000));
    }
    cout << "\nRandom Seed: " << seed << "\n";

    exp = Experiment();
    exp.name = name;
    exp.sim.init(seed);

    cout << "\n--- Configure Environment ---\n";
    environmentSetup(exp.sim.env);
    exp.sim.world.generate(exp.sim.env.worldWidth, exp.sim.env.worldHeight, exp.sim.rng);
    exp.sim.world.seedFood(exp.sim.env.foodQuantity / 3, exp.sim.rng);

    cout << "\n--- Create Species ---\n";
    int speciesCount = readInt("How many species to create now? ", 1, 10);
    for (int i = 0; i < speciesCount; ++i) {
        cout << "\nSpecies " << (i + 1) << " of " << speciesCount << "\n";
        Species sp = createSpeciesFlow(exp.sim.rng);
        int id = exp.sim.addSpecies(sp);
        int pop = readInt("Initial population: ", 0, 2000);
        exp.sim.spawnPopulation(id, pop);
    }

    cout << "\n--- Configure Predators ---\n";
    if (readYesNo("Add a dedicated predator species now?", false)) {
        Species sp = createSpeciesFlow(exp.sim.rng, SpeciesType::Predator);
        int id = exp.sim.addSpecies(sp);
        int pop = readInt("Initial predator population: ", 0, 500);
        exp.sim.spawnPopulation(id, pop);
    }

    hasExperiment = true;
    exp.sim.logEvent("Experiment '" + exp.name + "' created (seed " + to_string(seed) + ")");
    cout << "\nExperiment created. You can now Run Simulation from the main menu.\n";
    pause();
}

static void loadExperimentFlow(Experiment& exp, bool& hasExperiment) {
    auto names = SaveSystem::listSaved();
    printBanner("LOAD EXPERIMENT");
    if (names.empty()) { cout << "\n(no saved experiments found in experiments/)\n"; pause(); return; }
    cout << "\n";
    for (size_t i = 0; i < names.size(); ++i) cout << (i + 1) << ". " << names[i] << "\n";
    int choice = readInt("\nSelect experiment:\n> ", 1, static_cast<int>(names.size()));
    if (SaveSystem::load(exp, names[choice - 1])) {
        hasExperiment = true;
        cout << "\nLoaded '" << exp.name << "'.\n";
    } else {
        cout << "\nFailed to load.\n";
    }
    pause();
}

static void saveExperimentFlow(Experiment& exp, bool hasExperiment) {
    if (!hasExperiment) { cout << "\nNo experiment to save.\n"; pause(); return; }
    if (SaveSystem::save(exp)) {
        cout << "\nSaved to experiments/" << exp.name << ".evo\n";
    } else {
        cout << "\nFailed to save.\n";
    }
    pause();
}

// ---------------------------------------------------------------------
// Main menu
// ---------------------------------------------------------------------

int main() {
    Experiment exp;
    bool hasExperiment = false;

    while (true) {
        printBanner("EVOLUTION LAB");
        cout << "              Artificial Life Simulator\n";
        cout << "============================================================\n\n";
        if (hasExperiment) {
            cout << "Current experiment: " << exp.name
                 << "  |  Population: " << exp.sim.livingPopulation()
                 << "  |  Generation: " << exp.sim.generation << "\n\n";
        }
        cout << "1. Create New Experiment\n";
        cout << "2. Load Experiment\n";
        cout << "3. Species Laboratory\n";
        cout << "4. Environment Setup\n";
        cout << "5. Run Simulation\n";
        cout << "6. Watch Behavior\n";
        cout << "7. Observe Organism\n";
        cout << "8. Species Database\n";
        cout << "9. Statistics\n";
        cout << "10. Event Log\n";
        cout << "11. Save Experiment\n";
        cout << "12. Exit\n\n";
        int choice = readInt("Select option:\n> ", 1, 12);

        if (choice != 1 && choice != 2 && choice != 12 && !hasExperiment) {
            cout << "\nCreate or load an experiment first.\n";
            pause();
            continue;
        }

        switch (choice) {
            case 1: createNewExperiment(exp, hasExperiment); break;
            case 2: loadExperimentFlow(exp, hasExperiment); break;
            case 3: speciesLaboratory(exp); break;
            case 4: environmentSetup(exp.sim.env); break;
            case 5: runSimulationMenu(exp); break;
            case 6:
                exp.sim.step();
                printLiveScreen(exp.sim);
                behaviorMonitor(exp.sim);
                pause();
                break;
            case 7: observeOrganism(exp.sim); break;
            case 8: speciesDatabase(exp.sim); break;
            case 9: {
                auto snap = Statistics::compute(exp.sim.organisms, exp.sim.species, exp.sim.world,
                                                 exp.sim.births, exp.sim.deaths,
                                                 exp.sim.predatorKills, exp.sim.mutationEvents);
                Statistics::print(snap);
                pause();
                break;
            }
            case 10: eventLogScreen(exp.sim); break;
            case 11: saveExperimentFlow(exp, hasExperiment); break;
            case 12:
                cout << "\nGoodbye.\n";
                return 0;
        }
    }
}
