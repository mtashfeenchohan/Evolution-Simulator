#include "Organism.h"

std::string behaviorStateName(BehaviorState s) {
    switch (s) {
        case BehaviorState::SEARCHING: return "SEARCHING";
        case BehaviorState::MOVING: return "MOVING";
        case BehaviorState::EATING: return "EATING";
        case BehaviorState::DRINKING: return "DRINKING";
        case BehaviorState::RESTING: return "RESTING";
        case BehaviorState::FLEEING: return "FLEEING";
        case BehaviorState::HUNTING: return "HUNTING";
        case BehaviorState::ATTACKING: return "ATTACKING";
        case BehaviorState::REPRODUCING: return "REPRODUCING";
        case BehaviorState::SOCIALIZING: return "SOCIALIZING";
        case BehaviorState::SICK: return "SICK";
        case BehaviorState::DYING: return "DYING";
        case BehaviorState::DEAD: return "DEAD";
    }
    return "UNKNOWN";
}

int Organism::maxAge() const {
    // Lifespan gene [0,1] maps to a max age between 80 and 400 ticks.
    return 80 + static_cast<int>(genome.get(Trait::Lifespan) * 320.0);
}
