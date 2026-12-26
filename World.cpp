#include "World.h"
#include "../organisms/Organism.h"
#include "../organisms/Species.h"
#include <cmath>
#include <algorithm>

void World::generate(int w, int h, std::mt19937& rng) {
    width = w;
    height = h;
    grid.assign(static_cast<size_t>(width) * height, Cell::Empty);
    foodPositions.clear();

    std::uniform_int_distribution<int> xd(0, width - 1);
    std::uniform_int_distribution<int> yd(0, height - 1);

    // Place one small water pool (a 2x2-ish blob).
    int wx = xd(rng), wy = yd(rng);
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            int x = wx + dx, y = wy + dy;
            if (inBounds(x, y)) grid[idx(x, y)] = Cell::Water;
        }
    }

    // Scatter a handful of obstacles.
    int obstacleCount = std::max(2, (width * height) / 60);
    for (int i = 0; i < obstacleCount; ++i) {
        int x = xd(rng), y = yd(rng);
        if (grid[idx(x, y)] == Cell::Empty) grid[idx(x, y)] = Cell::Obstacle;
    }
}

void World::loadGrid(int w, int h, const std::string& data) {
    width = w;
    height = h;
    grid.assign(static_cast<size_t>(width) * height, Cell::Empty);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            size_t i = static_cast<size_t>(y) * width + x;
            if (i >= data.size()) continue;
            char c = data[i];
            grid[idx(x, y)] = (c == 'W') ? Cell::Water : (c == 'O' ? Cell::Obstacle : Cell::Empty);
        }
    }
}

Cell World::cellAt(int x, int y) const {
    if (!inBounds(x, y)) return Cell::Obstacle;
    return grid[idx(x, y)];
}

bool World::inBounds(int x, int y) const {
    return x >= 0 && y >= 0 && x < width && y < height;
}

bool World::isWalkable(int x, int y) const {
    return inBounds(x, y) && cellAt(x, y) != Cell::Obstacle;
}

void World::seedFood(int count, std::mt19937& rng) {
    std::uniform_int_distribution<int> xd(0, width - 1);
    std::uniform_int_distribution<int> yd(0, height - 1);
    int attempts = 0;
    while (static_cast<int>(foodPositions.size()) < count && attempts < count * 20) {
        ++attempts;
        int x = xd(rng), y = yd(rng);
        if (cellAt(x, y) == Cell::Empty) foodPositions.push_back({x, y});
    }
}

void World::regenerateFood(int targetTotal, std::mt19937& rng) {
    // Regrow food gradually toward the configured target rather than
    // instantly, so scarcity presets remain meaningful.
    int deficit = targetTotal - foodCount();
    if (deficit <= 0) return;
    int toAdd = std::max(1, deficit / 20); // slow trickle
    seedFood(foodCount() + toAdd, rng);
}

bool World::consumeFoodAt(int x, int y) {
    for (size_t i = 0; i < foodPositions.size(); ++i) {
        if (foodPositions[i].x == x && foodPositions[i].y == y) {
            foodPositions.erase(foodPositions.begin() + static_cast<long>(i));
            return true;
        }
    }
    return false;
}

bool World::isWaterNear(int x, int y) const {
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx)
            if (inBounds(x + dx, y + dy) && cellAt(x + dx, y + dy) == Cell::Water)
                return true;
    return false;
}

std::optional<Position> World::nearestFood(int x, int y, int radius) const {
    std::optional<Position> best;
    double bestDist = 1e18;
    for (const auto& p : foodPositions) {
        double d = std::hypot(p.x - x, p.y - y);
        if (d <= radius && d < bestDist) { bestDist = d; best = p; }
    }
    return best;
}

std::optional<Position> World::nearestWater(int x, int y, int radius) const {
    std::optional<Position> best;
    double bestDist = 1e18;
    for (int yy = std::max(0, y - radius); yy <= std::min(height - 1, y + radius); ++yy) {
        for (int xx = std::max(0, x - radius); xx <= std::min(width - 1, x + radius); ++xx) {
            if (cellAt(xx, yy) == Cell::Water) {
                double d = std::hypot(xx - x, yy - y);
                if (d <= radius && d < bestDist) { bestDist = d; best = Position{xx, yy}; }
            }
        }
    }
    return best;
}

std::string World::render(const std::vector<Organism>& organisms,
                           const std::vector<Species>& species) const {
    std::vector<std::string> lines(height, std::string());
    std::vector<std::vector<std::string>> cells(height, std::vector<std::string>(width));

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            Cell c = cellAt(x, y);
            if (c == Cell::Water) cells[y][x] = "~";
            else if (c == Cell::Obstacle) cells[y][x] = "#";
            else cells[y][x] = ".";
        }
    }
    for (const auto& f : foodPositions) {
        if (inBounds(f.x, f.y)) cells[f.y][f.x] = "*";
    }
    for (const auto& o : organisms) {
        if (!o.alive) continue;
        if (!inBounds(o.x, o.y)) continue;
        std::string sym = "?";
        for (const auto& sp : species) {
            if (sp.id == o.speciesId) { sym = sp.symbol.empty() ? "?" : sp.symbol.substr(0, 1); break; }
        }
        cells[o.y][o.x] = sym;
    }

    std::string out;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            out += cells[y][x];
            out += " ";
        }
        out += "\n";
    }
    return out;
}
