#pragma once

#include "Grid.h"

#include <deque>
#include <optional>

// A prepared board state for the presentation, so key scenarios do not depend on
// random fruit placement.
struct DemoScenario {
    std::deque<Cell> body; // Head first.
    Cell heading;
    Cell fruit;
};

namespace DemoScenarios {
// The snake faces a fruit straight across the first hotzone. The straight line is
// the fewest-moves route but crosses the cost-5 center; the cheapest route goes around.
std::optional<DemoScenario> CheapestVersusShortest(const Grid& grid);

// The fruit is fully enclosed by the snake's body, so no route exists. The AI must
// make a safe fallback move and replan until its tail opens the enclosure.
std::optional<DemoScenario> BlockedFruit(const Grid& grid);
}
