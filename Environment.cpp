#include "Environment.h"

std::string seasonName(Season s) {
    switch (s) {
        case Season::Spring: return "Spring";
        case Season::Summer: return "Summer";
        case Season::Autumn: return "Autumn";
        case Season::Winter: return "Winter";
    }
    return "?";
}

std::string terrainTypeName(TerrainType t) {
    switch (t) {
        case TerrainType::Plains: return "Plains";
        case TerrainType::Forest: return "Forest";
        case TerrainType::Desert: return "Desert";
        case TerrainType::Wetland: return "Wetland";
        case TerrainType::Tundra: return "Tundra";
    }
    return "?";
}

void Environment::applySeasonalEffects() {
    switch (season) {
        case Season::Spring: temperature = 20.0; humidity = 55.0; break;
        case Season::Summer: temperature = 30.0; humidity = 40.0; break;
        case Season::Autumn: temperature = 18.0; humidity = 60.0; break;
        case Season::Winter: temperature = 5.0;  humidity = 45.0; break;
    }
}
