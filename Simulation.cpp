#include "Simulation.h"
#include "../evolution/Selection.h"
#include "../evolution/Reproduction.h"
#include "../evolution/Mutation.h"
#include "../evolution/EvolutionManager.h"
#include <cmath>
#include <algorithm>
#include <sstream>

static void moveToward(Organism& o, int tx, int ty, int maxDist, const World& world) {
    for (int step = 0; step < maxDist; ++step) {
        int dx = (tx > o.x) - (tx < o.x);
        int dy = (ty > o.y) - (ty < o.y);
        int nx = o.x + dx, ny = o.y + dy;
        if (world.isWalkable(nx, ny)) { o.x = nx; o.y = ny; }
        else break;
        if (o.x == tx && o.y == ty) break;
    }
}

static void moveAway(Organism& o, int fx, int fy, int maxDist, const World& world) {
    for (int step = 0; step < maxDist; ++step) {
        int dx = (o.x > fx) - (o.x < fx);
        int dy = (o.y > fy) - (o.y < fy);
        if (dx == 0 && dy == 0) dx = 1;
        int nx = o.x + dx, ny = o.y + dy;
        if (world.isWalkable(nx, ny)) { o.x = nx; o.y = ny; }
        else break;
    }
}

static void wander(Organism& o, std::mt19937& rng, const World& world) {
    std::uniform_int_distribution<int> d(-1, 1);
    int nx = o.x + d(rng), ny = o.y + d(rng);
    if (world.isWalkable(nx, ny)) { o.x = nx; o.y = ny; }
}

void Simulation::init(unsigned seedValue) {
    seed = seedValue;
    rng.seed(seed);
    tick = 0;
    generation = 1;
    year = 0;
    births = deaths = predatorKills = mutationEvents = 0;
    nextOrganismId = 1;
    nextSpeciesId = 1;
    organisms.clear();
    species.clear();
    eventLog.clear();
}

int Simulation::addSpecies(Species sp) {
    sp.id = nextSpeciesId++;
    if (sp.generationCreated <= 0) sp.generationCreated = generation;
    species.push_back(sp);
    return sp.id;
}

void Simulation::spawnPopulation(int speciesId, int count) {
    Species* sp = findSpecies(speciesId);
    if (!sp) return;
    std::uniform_int_distribution<int> xd(0, std::max(0, world.width - 1));
    std::uniform_int_distribution<int> yd(0, std::max(0, world.height - 1));
    for (int i = 0; i < count; ++i) {
        Organism o;
        o.id = nextOrganismId++;
        o.speciesId = speciesId;
        o.generation = generation;
        o.genome = Genome::fromBase(sp->baseGenome, rng);
        for (int attempt = 0; attempt < 50; ++attempt) {
            int x = xd(rng), y = yd(rng);
            if (world.isWalkable(x, y)) { o.x = x; o.y = y; break; }
        }
        o.energy = 65.0;
        o.health = 100.0;
        o.hydration = 80.0;
        organisms.push_back(o);
    }
}

Organism* Simulation::findOrganism(int id) {
    for (auto& o : organisms) if (o.id == id) return &o;
    return nullptr;
}

Species* Simulation::findSpecies(int id) {
    for (auto& s : species) if (s.id == id) return &s;
    return nullptr;
}

const Species* Simulation::findSpecies(int id) const {
    for (const auto& s : species) if (s.id == id) return &s;
    return nullptr;
}

int Simulation::livingPopulation() const {
    int n = 0;
    for (const auto& o : organisms) if (o.alive) ++n;
    return n;
}

void Simulation::logEvent(const std::string& text) {
    std::ostringstream oss;
    oss << "Generation " << generation << ": " << text;
    eventLog.push_back(oss.str());
    if (eventLog.size() > 2000) eventLog.erase(eventLog.begin(), eventLog.begin() + 500);
}

void Simulation::advanceCalendar() {
    ++tick;
    int cycle = std::max(1, env.dayLength);
    if (tick % cycle == 0) {
        int seasonIdx = static_cast<int>(env.season);
        seasonIdx = (seasonIdx + 1) % 4;
        env.season = static_cast<Season>(seasonIdx);
        env.applySeasonalEffects();
        if (env.season == Season::Spring) ++year;
    }
}

void Simulation::updateNeedsAndAging(Organism& o) {
    if (!o.alive) return;
    ++o.age;

    double metabolism = o.genome.get(Trait::Metabolism);
    double energyLoss = 0.6 + metabolism * 1.4;
    o.energy -= energyLoss;

    double waterReq = o.genome.get(Trait::WaterRequirement);
    double hydrationLoss = 0.5 + waterReq * 1.0 + std::max(0.0, (env.temperature - 25.0)) * 0.05;
    o.hydration -= hydrationLoss;

    o.energy = std::clamp(o.energy, 0.0, 100.0);
    o.hydration = std::clamp(o.hydration, 0.0, 100.0);

    if (o.energy <= 0.0) o.health -= 3.0;      // starvation
    if (o.hydration <= 0.0) o.health -= 3.0;   // dehydration

    if (o.age >= o.maxAge()) o.health -= 2.0;  // old age

    double tempDelta = std::fabs(env.temperature - 22.0);
    double tolerance = o.genome.get(Trait::TemperatureTolerance);
    if (tempDelta > 15.0) {
        double exposure = (tempDelta - 15.0) * (1.0 - tolerance) * 0.15;
        o.health -= exposure;
    }

    if (o.infected) {
        o.health -= env.severity * (1.0 - o.genome.get(Trait::DiseaseResistance) * 0.5);
    }

    o.health = std::clamp(o.health, 0.0, 100.0);
}

void Simulation::decideAndAct(Organism& o) {
    if (!o.alive) return;
    const Species* sp = findSpecies(o.speciesId);
    if (!sp) return;

    double visionGene = o.genome.get(Trait::Vision);
    int visionRadius = 2 + static_cast<int>(visionGene * 6.0);
    double speedGene = o.genome.get(Trait::Speed);
    int moveDist = 1 + static_cast<int>(speedGene * 2.0);

    bool hungry = o.energy < 60.0;
    bool thirsty = o.hydration < 55.0;

    int threatId = -1; double threatDist = 1e9;
    int preyId = -1; double preyDist = 1e9;

    if (sp->type != SpeciesType::Predator) {
        for (auto& other : organisms) {
            if (!other.alive || other.id == o.id) continue;
            const Species* osp = findSpecies(other.speciesId);
            if (!osp || osp->type != SpeciesType::Predator) continue;
            double d = std::hypot(other.x - o.x, other.y - o.y);
            if (d <= visionRadius && d < threatDist) { threatDist = d; threatId = other.id; }
        }
    }
    if (sp->type == SpeciesType::Predator || sp->type == SpeciesType::Omnivore) {
        for (auto& other : organisms) {
            if (!other.alive || other.id == o.id) continue;
            const Species* osp = findSpecies(other.speciesId);
            if (!osp || osp->type == SpeciesType::Predator) continue;
            double d = std::hypot(other.x - o.x, other.y - o.y);
            double camo = other.genome.get(Trait::Camouflage);
            double effectiveVision = visionRadius * (1.0 - camo * 0.5);
            if (d <= effectiveVision && d < preyDist) { preyDist = d; preyId = other.id; }
        }
    }

    auto foodPos = world.nearestFood(o.x, o.y, visionRadius);
    auto waterPos = world.nearestWater(o.x, o.y, visionRadius);

    if (threatId != -1) {
        o.state = BehaviorState::FLEEING;
        Organism* threat = findOrganism(threatId);
        int fx = threat ? threat->x : o.x, fy = threat ? threat->y : o.y;
        moveAway(o, fx, fy, moveDist, world);
        o.lastAction = "ESCAPE from #" + std::to_string(threatId);
    } else if (preyId != -1 && (sp->type == SpeciesType::Predator || hungry)) {
        o.state = BehaviorState::HUNTING;
        Organism* prey = findOrganism(preyId);
        if (prey) moveToward(o, prey->x, prey->y, moveDist, world);
        o.lastAction = "CHASE -> PREY #" + std::to_string(preyId);
    } else if (thirsty && o.hydration < 25.0 && waterPos) {
        o.state = BehaviorState::DRINKING;
        moveToward(o, waterPos->x, waterPos->y, moveDist, world);
        o.lastAction = "SEARCH -> WATER";
    } else if (hungry && foodPos && sp->type != SpeciesType::Predator) {
        o.state = BehaviorState::SEARCHING;
        moveToward(o, foodPos->x, foodPos->y, moveDist, world);
        o.lastAction = "MOVE -> FOOD";
    } else if (thirsty && waterPos) {
        o.state = BehaviorState::MOVING;
        moveToward(o, waterPos->x, waterPos->y, moveDist, world);
        o.lastAction = "MOVE -> WATER";
    } else if (!hungry && !thirsty && o.genome.get(Trait::Curiosity) > 0.5) {
        o.state = BehaviorState::SOCIALIZING;
        wander(o, rng, world);
        o.lastAction = "WANDER";
    } else {
        o.state = BehaviorState::RESTING;
        o.lastAction = "REST";
    }

    // Eating / drinking resolution after movement.
    if (world.consumeFoodAt(o.x, o.y)) {
        double efficiency = 0.5 + o.genome.get(Trait::FoodEfficiency) * 0.9;
        double before = o.energy;
        o.energy = std::clamp(o.energy + 25.0 * efficiency, 0.0, 100.0);
        o.state = BehaviorState::EATING;
        o.lastAction = "ATE FOOD (" + std::to_string(static_cast<int>(before)) + " -> " +
                        std::to_string(static_cast<int>(o.energy)) + ")";
    }
    if (world.isWaterNear(o.x, o.y) && o.hydration < 95.0) {
        o.hydration = std::clamp(o.hydration + 20.0, 0.0, 100.0);
        if (o.state != BehaviorState::EATING) o.state = BehaviorState::DRINKING;
    }
}

void Simulation::resolvePredation() {
    std::uniform_real_distribution<double> chance(0.0, 1.0);
    for (auto& predator : organisms) {
        if (!predator.alive) continue;
        const Species* psp = findSpecies(predator.speciesId);
        if (!psp || psp->type != SpeciesType::Predator) continue;
        if (predator.state != BehaviorState::HUNTING) continue;

        for (auto& prey : organisms) {
            if (!prey.alive || prey.id == predator.id) continue;
            const Species* preysp = findSpecies(prey.speciesId);
            if (!preysp || preysp->type == SpeciesType::Predator) continue;
            int dx = std::abs(prey.x - predator.x), dy = std::abs(prey.y - predator.y);
            if (dx > 1 || dy > 1) continue; // must be adjacent to attack

            double predatorPower = predator.genome.get(Trait::Strength) * 0.5 +
                                    predator.genome.get(Trait::Speed) * 0.3 +
                                    predator.genome.get(Trait::Vision) * 0.2;
            double preyPower = prey.genome.get(Trait::Speed) * 0.5 +
                                prey.genome.get(Trait::Camouflage) * 0.3 +
                                (prey.energy / 100.0) * 0.2;
            double successChance = std::clamp(0.5 + (predatorPower - preyPower) * 0.6, 0.05, 0.9);

            predator.state = BehaviorState::ATTACKING;
            if (chance(rng) < successChance) {
                prey.alive = false;
                prey.state = BehaviorState::DEAD;
                predator.energy = std::clamp(predator.energy + 35.0, 0.0, 100.0);
                ++predatorKills;
                ++deaths;
                logEvent("#" + std::to_string(predator.id) + " hunted #" + std::to_string(prey.id));
            } else {
                predator.lastAction = "ATTACK MISSED";
            }
            break; // one attack attempt per predator per tick
        }
    }
}

void Simulation::resolveDisease() {
    if (!env.diseaseEnabled) return;
    std::uniform_real_distribution<double> chance(0.0, 1.0);

    // Spontaneous infection from environmental pressure.
    for (auto& o : organisms) {
        if (!o.alive || o.infected) continue;
        double resistance = o.genome.get(Trait::DiseaseResistance);
        if (chance(rng) < env.diseasePressure * 0.02 * (1.0 - resistance)) {
            o.infected = true;
            o.diseaseSeverity = 0.2;
            o.state = BehaviorState::SICK;
            logEvent("Virus V-01 appeared in #" + std::to_string(o.id));
        }
    }

    // Proximity transmission.
    for (auto& a : organisms) {
        if (!a.alive || !a.infected) continue;
        for (auto& b : organisms) {
            if (!b.alive || b.infected || b.id == a.id) continue;
            int dx = std::abs(a.x - b.x), dy = std::abs(a.y - b.y);
            if (dx > 1 || dy > 1) continue;
            double resistance = b.genome.get(Trait::DiseaseResistance);
            double transmission = env.infectionRate * (1.0 - resistance);
            if (chance(rng) < transmission) {
                b.infected = true;
                b.diseaseSeverity = 0.2;
                b.state = BehaviorState::SICK;
                logEvent("#" + std::to_string(a.id) + " infected #" + std::to_string(b.id));
            }
        }
    }

    // Progression: recovery or death for currently infected organisms.
    for (auto& o : organisms) {
        if (!o.alive || !o.infected) continue;
        if (chance(rng) < env.recoveryRate * (0.5 + o.genome.get(Trait::DiseaseResistance))) {
            o.infected = false;
            o.diseaseSeverity = 0.0;
        } else if (chance(rng) < env.mortalityRate * (1.0 - o.genome.get(Trait::DiseaseResistance) * 0.5)) {
            o.alive = false;
            o.state = BehaviorState::DEAD;
            ++deaths;
            logEvent("#" + std::to_string(o.id) + " died from disease");
        } else {
            o.diseaseSeverity = std::min(1.0, o.diseaseSeverity + 0.05);
        }
    }
}

void Simulation::resolveReproduction() {
    std::vector<Organism> newborns;
    std::vector<int> usedThisTick;

    for (size_t i = 0; i < organisms.size(); ++i) {
        Organism& a = organisms[i];
        if (!a.alive || !Reproduction::canReproduce(a)) continue;
        if (std::find(usedThisTick.begin(), usedThisTick.end(), a.id) != usedThisTick.end()) continue;

        Organism* bestPartner = nullptr;
        double bestDist = 1e18;
        for (size_t j = 0; j < organisms.size(); ++j) {
            if (i == j) continue;
            Organism& b = organisms[j];
            if (!b.alive || b.speciesId != a.speciesId) continue;
            if (!Reproduction::canReproduce(b)) continue;
            if (std::find(usedThisTick.begin(), usedThisTick.end(), b.id) != usedThisTick.end()) continue;
            int dx = std::abs(a.x - b.x), dy = std::abs(a.y - b.y);
            if (dx > 2 || dy > 2) continue;
            double reproChance = (a.genome.get(Trait::ReproductionRate) + b.genome.get(Trait::ReproductionRate)) / 2.0;
            std::uniform_real_distribution<double> chance(0.0, 1.0);
            if (chance(rng) > reproChance) continue;
            double d = std::hypot(dx, dy);
            if (d < bestDist) { bestDist = d; bestPartner = &b; }
        }

        if (bestPartner) {
            auto result = Reproduction::reproduce(a, *bestPartner, rng);
            result.child.id = nextOrganismId++;
            newborns.push_back(result.child);
            usedThisTick.push_back(a.id);
            usedThisTick.push_back(bestPartner->id);
            a.energy -= 20.0;
            bestPartner->energy -= 20.0;
            a.children.push_back(result.child.id);
            bestPartner->children.push_back(result.child.id);
            a.state = BehaviorState::REPRODUCING;
            bestPartner->state = BehaviorState::REPRODUCING;
            ++births;
            mutationEvents += static_cast<long>(result.mutations.size());

            std::ostringstream oss;
            oss << "#" << a.id << " and #" << bestPartner->id << " produced child #" << result.child.id
                << " (Generation " << (a.generation) << " -> " << result.child.generation << ")";
            logEvent(oss.str());
            if (!result.mutations.empty()) {
                std::ostringstream mo;
                mo << "Mutation detected in #" << result.child.id;
                logEvent(mo.str());
            }
        }
    }

    for (auto& child : newborns) organisms.push_back(child);
}

void Simulation::resolveDeaths() {
    for (auto& o : organisms) {
        if (o.alive && o.health <= 0.0) {
            o.alive = false;
            o.state = BehaviorState::DEAD;
            ++deaths;
        }
    }
}

void Simulation::enforcePopulationCap() {
    int living = livingPopulation();
    if (living <= env.populationLimit) return;
    // Cull the least fit living organisms until back under the cap.
    std::vector<int> idxs;
    for (size_t i = 0; i < organisms.size(); ++i) if (organisms[i].alive) idxs.push_back(static_cast<int>(i));
    std::sort(idxs.begin(), idxs.end(), [&](int a, int b) {
        return organisms[a].fitness < organisms[b].fitness;
    });
    int toRemove = living - env.populationLimit;
    for (int k = 0; k < toRemove && k < static_cast<int>(idxs.size()); ++k) {
        organisms[idxs[k]].alive = false;
        organisms[idxs[k]].state = BehaviorState::DEAD;
        ++deaths;
    }
}

void Simulation::recomputeFitness() {
    for (auto& o : organisms) {
        if (o.alive) o.fitness = Selection::calculateFitness(o, env);
    }
}

void Simulation::step() {
    advanceCalendar();
    world.regenerateFood(env.foodQuantity, rng);

    for (auto& o : organisms) updateNeedsAndAging(o);
    for (auto& o : organisms) decideAndAct(o);

    resolvePredation();
    resolveDisease();
    resolveReproduction();
    resolveDeaths();
    enforcePopulationCap();
    recomputeFitness();

    int maxGen = generation;
    for (const auto& o : organisms) if (o.alive) maxGen = std::max(maxGen, o.generation);
    generation = maxGen;

    if (tick % 10 == 0) {
        auto divergeLogs = EvolutionManager::checkSpeciesDivergence(organisms, species, generation, rng);
        for (auto& l : divergeLogs) logEvent(l);
        auto extinctLogs = EvolutionManager::checkExtinctions(organisms, species, generation);
        for (auto& l : extinctLogs) logEvent(l);
    }

    lastActiveIds.clear();
    int count = 0;
    for (const auto& o : organisms) {
        if (o.alive) { lastActiveIds.push_back(o.id); if (++count >= 8) break; }
    }
}
