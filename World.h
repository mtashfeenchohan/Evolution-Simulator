#pragma once
#include <vector>
#include <string>
#include <optional>
#include <random>

struct Organism; // fwd decl
struct Species;

enum class Cell { Empty, Water, Obstacle };

struct Position { int x; int y; };

// The world is a grid. Static terrain (water / obstacles) is fixed at
// generation time. Food is dynamic: a set of positions each holding one
// unit of food, consumed by organisms and regenerated over time.
class World {
public:
    int width = 40;
    int height = 12;

    void generate(int w, int h, std::mt19937& rng);

    // Restores the grid from a saved string of 'E'/'W'/'O' characters
    // (row-major), used by SaveSystem::load for exact terrain restoration.
    void loadGrid(int w, int h, const std::string& data);

    Cell cellAt(int x, int y) const;
    bool inBounds(int x, int y) const;
    bool isWalkable(int x, int y) const; // not an obstacle

    void seedFood(int count, std::mt19937& rng);
    void regenerateFood(int targetTotal, std::mt19937& rng);
    bool consumeFoodAt(int x, int y);          // returns true if food was there
    int foodCount() const { return static_cast<int>(foodPositions.size()); }

    bool isWaterNear(int x, int y) const;      // adjacent-or-on water tile

    std::optional<Position> nearestFood(int x, int y, int radius) const;
    std::optional<Position> nearestWater(int x, int y, int radius) const;

    std::string render(const std::vector<Organism>& organisms,
                        const std::vector<Species>& species) const;

    std::vector<Position> foodPositions;

private:
    std::vector<Cell> grid; // row-major, size width*height
    int idx(int x, int y) const { return y * width + x; }
};
