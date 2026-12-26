#pragma once
#include <vector>
#include <string>
#include <random>
#include "World.h"
#include "Environment.h"
#include "../organisms/Organism.h"
#include "../organisms/Species.h"

// Simulation is the engine's central class: it owns the world, the
// environment, every species and every organism, and knows how to advance
// itself one tick at a time. It has no knowledge of the terminal UI --
// main.cpp / the menu code only calls into this class and reads its public
// state to render screens.
class Simulation {
public:
    World world;
    Environment env;
    std::vector<Species> species;
    std::vector<Organism> organisms;
    std::vector<std::string> eventLog;

    std::mt19937 rng;
    unsigned seed = 0;

    long tick = 0;
    int generation = 1;
    int year = 0;

    long births = 0;
    long deaths = 0;
    long predatorKills = 0;
    long mutationEvents = 0;

    int nextOrganismId = 1;
    int nextSpeciesId = 1;

    // Behavior monitor: most recent per-tick decision snapshots, kept for
    // the Behavior Monitor screen (a handful of organisms, refreshed
    // every step()).
    std::vector<int> lastActiveIds;

    void init(unsigned seedValue);

    int addSpecies(Species sp);               // assigns an id, returns it
    void spawnPopulation(int speciesId, int count);

    void step();                                // advance the simulation by one tick
    void logEvent(const std::string& text);

    Organism* findOrganism(int id);
    Species* findSpecies(int id);
    const Species* findSpecies(int id) const;

    int livingPopulation() const;

private:
    void updateNeedsAndAging(Organism& o);
    void decideAndAct(Organism& o);
    void resolvePredation();
    void resolveDisease();
    void resolveReproduction();
    void resolveDeaths();
    void enforcePopulationCap();
    void recomputeFitness();
    void advanceCalendar();
};
