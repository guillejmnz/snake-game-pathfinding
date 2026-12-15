#pragma once

#include "Grid.h"
#include "Pathfinder.h"
#include "Snake.h"

#include <optional>
#include <vector>

struct AiDecision {
    // Cheapest route to the chosen target. Empty when every target is unreachable.
    Route route;
    // The single move to make now. Empty when every move collides.
    std::optional<Cell> direction;
    // True when no route exists and the move is a collision-free fallback.
    bool usedFallback = false;
};

// Decides one movement step for the AI-controlled snake from the current state.
// The game calls Decide immediately before every step, so the route is replanned
// for the current body, grid and fruit each time and only its first move is used.
class AutoPilot {
public:
    static AiDecision Decide(const Grid& grid, const Snake& snake, const std::vector<Cell>& targets);
};
