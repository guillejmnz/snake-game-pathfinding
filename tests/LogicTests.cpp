#include "AiTimer.h"
#include "AutoPilot.h"
#include "DemoScenarios.h"
#include "Fruit.h"
#include "Grid.h"
#include "Pathfinder.h"
#include "Snake.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <deque>
#include <iostream>
#include <limits>
#include <random>
#include <string_view>
#include <vector>

namespace {
constexpr std::array<GridSize, 4> GridSizes{{{16, 16}, {24, 24}, {32, 30}, {40, 40}}};

void Check(bool condition, std::string_view scenario)
{
    if (!condition) {
        std::cerr << "FAIL: " << scenario << '\n';
        std::exit(EXIT_FAILURE);
    }
}

bool IsCardinalStep(Cell from, Cell to)
{
    const Cell step{to.x - from.x, to.y - from.y};
    return std::find(Direction::Cardinal.begin(), Direction::Cardinal.end(), step) != Direction::Cardinal.end();
}

// Every route the game can produce must start at the head, end at a target, move one
// cardinal step at a time, avoid barriers and the body, never reverse first, and
// report the sum of entered-cell costs.
void CheckRouteIsLegal(const Grid& grid, const std::deque<Cell>& body, Cell heading, const Route& route,
                       std::string_view scenario)
{
    Check(route.cells.front() == body.front(), scenario);
    for (std::size_t index = 1; index < route.cells.size(); ++index) {
        const Cell cell = route.cells[index];
        Check(grid.Contains(cell) && !grid.IsObstacle(cell), scenario);
        Check(std::find(body.begin(), body.end(), cell) == body.end(), scenario);
        Check(IsCardinalStep(route.cells[index - 1], cell), scenario);
        Check(index != 1 || Cell{cell.x - body.front().x, cell.y - body.front().y} != -heading, scenario);
    }
    Check(route.cost == Pathfinder::RouteCost(grid, route.cells), scenario);
}

// ---- Fewest-moves search (BFS), kept from the original project for comparison ----
void CheckFewestMoves(std::string_view scenario, const Grid& grid, const std::deque<Cell>& body, Cell heading,
                      Cell target, int expectedMoves)
{
    const Route route = Pathfinder::FindFewestMovesRoute(grid, body, heading, target);
    if (expectedMoves < 0) {
        Check(!route.Found(), scenario);
    } else {
        Check(route.Moves() == expectedMoves && route.cells.back() == target, scenario);
        CheckRouteIsLegal(grid, body, heading, route, scenario);
    }
    std::cout << "PASS: BFS " << scenario << '\n';
}

void CheckFewestMovesSearch()
{
    const Grid grid;
    CheckFewestMoves("direct route", grid, {{3, 2}, {2, 2}, {1, 2}}, Direction::Right, {7, 2}, 4);
    CheckFewestMoves("multiple turns", grid, {{8, 5}}, Direction::Right, {12, 6}, 9);
    CheckFewestMoves("obstacle detour", grid, {{8, 7}}, Direction::Right, {10, 7}, 10);
    CheckFewestMoves("body detour", grid, {{4, 2}, {4, 3}, {5, 3}, {5, 2}}, Direction::Up, {6, 2}, 4);
    CheckFewestMoves("unreachable fruit", grid, {{0, 0}, {1, 0}, {1, 1}, {0, 1}}, Direction::Left, {4, 0}, -1);
    CheckFewestMoves("first move cannot reverse", grid, {{3, 2}}, Direction::Right, {2, 2}, 3);
    CheckFewestMoves("invalid destination", grid, {{3, 2}}, Direction::Right, {-1, 2}, -1);
    CheckFewestMoves("destination is a barrier", grid, {{8, 7}}, Direction::Right, {9, 7}, -1);
}

// ---- Weighted grid and hotzones ----
void CheckHotzoneGradient()
{
    // The example hotzone from the assignment: 5 at the center, minus one per step.
    constexpr int Expected[9][9]{
        {1, 1, 1, 1, 1, 1, 1, 1, 1}, {1, 1, 1, 1, 2, 1, 1, 1, 1}, {1, 1, 1, 2, 3, 2, 1, 1, 1},
        {1, 1, 2, 3, 4, 3, 2, 1, 1}, {1, 2, 3, 4, 5, 4, 3, 2, 1}, {1, 1, 2, 3, 4, 3, 2, 1, 1},
        {1, 1, 1, 2, 3, 2, 1, 1, 1}, {1, 1, 1, 1, 2, 1, 1, 1, 1}, {1, 1, 1, 1, 1, 1, 1, 1, 1},
    };
    Grid grid = Grid::Empty({9, 9});
    grid.AddHotzone({4, 4}, Grid::HottestCost);
    for (int y = 0; y < 9; ++y) {
        for (int x = 0; x < 9; ++x) {
            Check(grid.Cost({x, y}) == Expected[y][x], "hotzone matches the assignment's gradient");
            Check(!grid.IsObstacle({x, y}), "hotzone cells stay traversable");
        }
    }
    std::cout << "PASS: hotzone gradient 5-4-3-2-1 and all cells traversable\n";
}

void CheckGridSizes()
{
    for (GridSize size : GridSizes) {
        const Grid grid(size);
        Check(grid.Columns() == size.columns && grid.Rows() == size.rows, "grid size");
        Check(grid.HotzoneCenters().size() == 4, "four hotzones at every size");
        for (int index = 0; index < grid.CellCount(); ++index) {
            const int cost = grid.Cost(grid.FromIndex(index));
            Check(cost >= Grid::NormalCost && cost <= Grid::HottestCost, "integer costs between 1 and 5");
        }
        for (Cell center : grid.HotzoneCenters()) {
            Check(grid.Cost(center) == Grid::HottestCost, "hotzone center costs 5");
        }
        Snake snake;
        snake.Reset(grid);
        for (Cell segment : snake.Body()) {
            Check(grid.Contains(segment) && !grid.IsObstacle(segment), "start position is free");
        }
        std::cout << "PASS: " << size.columns << " x " << size.rows
                  << " grid: costs 1-5, 4 hotzones, free start\n";
    }
}

// ---- Minimum-cost search (Dijkstra) ----
void CheckAssignmentExample()
{
    // Route A: 4 moves costing 1+5+5+1 = 12. Route B: 6 moves costing 6.
    Grid grid = Grid::Empty({5, 3});
    grid.SetCost({2, 1}, 5);
    grid.SetCost({3, 1}, 5);
    const std::deque<Cell> body{{0, 1}};
    const Route cheapest = Pathfinder::FindCheapestRoute(grid, body, Direction::Right, {{4, 1}});
    const Route fewest = Pathfinder::FindFewestMovesRoute(grid, body, Direction::Right, {4, 1});
    Check(fewest.Moves() == 4 && fewest.cost == 12, "fewest-moves route is Route A");
    Check(cheapest.Moves() == 6 && cheapest.cost == 6, "cheapest route is Route B");
    CheckRouteIsLegal(grid, body, Direction::Right, cheapest, "Route B is legal");
    std::cout << "PASS: assignment example, Route A cost 12 vs Route B cost 6\n";
}

void CheckTargetSelectionAndTail()
{
    Grid grid = Grid::Empty({9, 1});
    const std::deque<Cell> body{{4, 0}};
    Route route = Pathfinder::FindCheapestRoute(grid, body, Direction::Up, {{7, 0}, {0, 0}});
    Check(route.cells.back() == Cell{7, 0} && route.cost == 3, "nearer target when costs are equal");
    grid.SetCost({5, 0}, 5);
    route = Pathfinder::FindCheapestRoute(grid, body, Direction::Up, {{7, 0}, {0, 0}});
    Check(route.cells.back() == Cell{0, 0} && route.cost == 4, "cheaper target when a hotzone is in the way");

    const Grid open = Grid::Empty({6, 6});
    const std::deque<Cell> coiled{{1, 0}, {1, 1}, {0, 1}, {0, 0}};
    Check(!Pathfinder::FindCheapestRoute(open, coiled, Direction::Up, {{0, 0}}).Found(),
          "the tail is an obstacle");
    Check(!Pathfinder::FindCheapestRoute(open, coiled, Direction::Up, {{0, 1}}).Found(),
          "a body cell is an obstacle");
    std::cout << "PASS: target selection by cost, body and tail are obstacles\n";
}

// Reference answer by repeated relaxation (Bellman-Ford). Slow but obviously correct.
int ReferenceCheapestCost(const Grid& grid, const std::deque<Cell>& body, Cell target)
{
    constexpr int Unreached = std::numeric_limits<int>::max();
    std::vector<bool> blocked(static_cast<std::size_t>(grid.CellCount()), false);
    for (std::size_t index = 1; index < body.size(); ++index) {
        blocked[grid.Index(body[index])] = true;
    }
    std::vector<int> best(static_cast<std::size_t>(grid.CellCount()), Unreached);
    best[grid.Index(body.front())] = 0;
    for (bool changed = true; changed;) {
        changed = false;
        for (int index = 0; index < grid.CellCount(); ++index) {
            if (best[index] == Unreached) {
                continue;
            }
            for (Cell direction : Direction::Cardinal) {
                const Cell next = grid.FromIndex(index) + direction;
                if (!grid.Contains(next) || grid.IsObstacle(next) || blocked[grid.Index(next)]) {
                    continue;
                }
                const int cost = best[index] + grid.Cost(next);
                if (cost < best[grid.Index(next)]) {
                    best[grid.Index(next)] = cost;
                    changed = true;
                }
            }
        }
    }
    return best[grid.Index(target)];
}

void CheckAgainstReference()
{
    std::mt19937 random(230);
    constexpr int Trials = 2000;
    int reachable = 0;
    for (int trial = 0; trial < Trials; ++trial) {
        Grid grid = Grid::Empty({8, 7});
        for (int index = 0; index < grid.CellCount(); ++index) {
            const Cell cell = grid.FromIndex(index);
            grid.SetCost(cell, std::uniform_int_distribution<int>(1, 5)(random));
            grid.SetObstacle(cell, std::uniform_int_distribution<int>(0, 9)(random) == 0);
        }
        // A random self-avoiding body of length 2 to 8.
        std::deque<Cell> body{{std::uniform_int_distribution<int>(0, 7)(random),
                               std::uniform_int_distribution<int>(0, 6)(random)}};
        grid.SetObstacle(body.front(), false);
        const int length = std::uniform_int_distribution<int>(2, 8)(random);
        while (static_cast<int>(body.size()) < length) {
            const Cell next = body.back() + Direction::Cardinal[std::uniform_int_distribution<int>(0, 3)(random)];
            if (!grid.Contains(next) || std::find(body.begin(), body.end(), next) != body.end()) {
                break;
            }
            grid.SetObstacle(next, false);
            body.push_back(next);
        }
        if (body.size() < 2) {
            continue;
        }
        // The neck is behind the head, so a reversal would enter the body anyway.
        const Cell heading{body[0].x - body[1].x, body[0].y - body[1].y};
        const Cell target = grid.FromIndex(std::uniform_int_distribution<int>(0, grid.CellCount() - 1)(random));

        const Route route = Pathfinder::FindCheapestRoute(grid, body, heading, {target});
        const int expected = ReferenceCheapestCost(grid, body, target);
        const bool targetUsable = !grid.IsObstacle(target)
            && std::find(body.begin() + 1, body.end(), target) == body.end();
        if (!targetUsable || expected == std::numeric_limits<int>::max()) {
            Check(!route.Found(), "no route when the reference finds none");
            continue;
        }
        ++reachable;
        Check(route.Found() && route.cost == expected, "Dijkstra cost equals the reference minimum");
        Check(route.cells.back() == target, "route ends at the target");
        CheckRouteIsLegal(grid, body, heading, route, "random route is legal");
    }
    std::cout << "PASS: Dijkstra matches a brute-force minimum on " << Trials << " random weighted boards ("
              << reachable << " reachable)\n";
}

// ---- AI decisions ----
void CheckAutoPilot()
{
    // Uses the first move of the cheapest route.
    const Grid open = Grid::Empty({8, 8});
    Snake snake;
    snake.Place({{2, 2}, {1, 2}, {0, 2}}, Direction::Right);
    AiDecision decision = AutoPilot::Decide(open, snake, {{5, 2}});
    Check(!decision.usedFallback && decision.direction == Direction::Right, "AI takes the route's first move");

    // No legal move: every direction leaves the board or reverses.
    const Grid tiny = Grid::Empty({2, 1});
    snake.Place({{1, 0}, {0, 0}}, Direction::Right);
    decision = AutoPilot::Decide(tiny, snake, {});
    Check(decision.usedFallback && !decision.direction, "no direction when every move collides");
    std::cout << "PASS: AI follows the route's first move; no move when trapped\n";

    for (GridSize size : GridSizes) {
        const Grid grid(size);

        // Demo 1: the cheapest route differs from the fewest-moves route.
        const auto demo = DemoScenarios::CheapestVersusShortest(grid);
        Check(demo.has_value(), "demo 1 fits every grid size");
        const Route cheapest = Pathfinder::FindCheapestRoute(grid, demo->body, demo->heading, {demo->fruit});
        const Route fewest = Pathfinder::FindFewestMovesRoute(grid, demo->body, demo->heading, demo->fruit);
        Check(cheapest.Found() && fewest.Found(), "demo 1 has routes");
        Check(cheapest.cost < fewest.cost && cheapest.Moves() > fewest.Moves(), "cheapest is not shortest");
        std::cout << "PASS: " << size.columns << " x " << size.rows << " demo 1: cheapest " << cheapest.Moves()
                  << " moves / cost " << cheapest.cost << " vs fewest " << fewest.Moves() << " moves / cost "
                  << fewest.cost << '\n';

        // Demo 2: enclosed fruit. Fallback moves keep the snake alive until a route opens.
        const auto blocked = DemoScenarios::BlockedFruit(grid);
        Check(blocked.has_value(), "demo 2 fits every grid size");
        Snake ai;
        ai.Place(blocked->body, blocked->heading);
        decision = AutoPilot::Decide(grid, ai, {blocked->fruit});
        Check(!decision.route.Found() && decision.usedFallback && decision.direction, "fallback when enclosed");
        int fallbackMoves = 0;
        bool ate = false;
        for (int step = 0; step < 60 && !ate; ++step) {
            decision = AutoPilot::Decide(grid, ai, {blocked->fruit});
            Check(decision.direction.has_value(), "demo 2 always has a move");
            fallbackMoves += decision.usedFallback ? 1 : 0;
            ai.Steer(*decision.direction);
            const Cell next = ai.NextHead();
            ate = next == blocked->fruit;
            Check(grid.Contains(next) && !grid.IsObstacle(next) && !ai.HitsBody(next, ate), "demo 2 move is safe");
            ai.Move(ate);
        }
        Check(ate, "AI reaches the enclosed fruit once the tail opens a route");
        std::cout << "PASS: " << size.columns << " x " << size.rows << " demo 2: " << fallbackMoves
                  << " fallback moves, then the fruit is eaten\n";
    }
}

// Lets the AI play many games. Whenever it returns a direction, the move must be
// legal and collision-free; it may only lose when no legal move exists.
void CheckLongAiRuns()
{
    for (GridSize size : GridSizes) {
        const Grid grid(size);
        Snake snake;
        snake.Reset(grid);
        Fruit fruit;
        fruit.Spawn(grid, snake.Body());
        int eaten = 0;
        int games = 1;
        for (int step = 0; step < 5000; ++step) {
            const AiDecision decision = AutoPilot::Decide(grid, snake, {*fruit.Position()});
            if (decision.direction) {
                Check(*decision.direction != -snake.Heading(), "AI never reverses");
                snake.Steer(*decision.direction);
            }
            const Cell next = snake.NextHead();
            const bool growing = next == fruit.Position();
            const bool collides = !grid.Contains(next) || grid.IsObstacle(next) || snake.HitsBody(next, growing);
            Check(!(decision.direction && collides), "AI move never collides when a direction is given");
            if (collides) {
                ++games;
                snake.Reset(grid);
                fruit.Spawn(grid, snake.Body());
                continue;
            }
            snake.Move(growing);
            if (growing) {
                ++eaten;
                if (!fruit.Spawn(grid, snake.Body())) {
                    break;
                }
            }
        }
        std::cout << "PASS: " << size.columns << " x " << size.rows << " AI: 5000 steps, " << eaten
                  << " fruit eaten, " << games << " game(s), no illegal move\n";
    }
}

void CheckAiTimer()
{
    AiTimer timer;
    Check(!timer.Active(), "game starts in Human mode");
    timer.Activate();
    Check(timer.Active() && timer.Remaining() == AiTimer::Duration, "power-up starts 10 s of AI");
    timer.Tick(9.5f);
    Check(timer.Active(), "still AI after 9.5 s");
    timer.Activate();
    Check(timer.Remaining() == AiTimer::Duration, "a second power-up resets the countdown to 10 s");
    timer.Tick(10.0f);
    Check(!timer.Active() && timer.Remaining() == 0.0f, "control returns after 10 s");
    timer.Tick(1.0f);
    Check(timer.Remaining() == 0.0f, "timer never goes negative");
    std::cout << "PASS: AI timer lasts 10 s, resets on a second power-up, then ends\n";
}

// ---- Snake and fruit, kept from the original project ----
void CheckSnake()
{
    Snake snake;
    const Cell start = snake.Head();
    const auto startLength = snake.Body().size();
    snake.QueueDirection(Direction::Left);
    Check(snake.NextHead() == start + Direction::Right, "reverse rejected");
    snake.QueueDirection(Direction::Up);
    snake.QueueDirection(Direction::Down);
    snake.QueueDirection(Direction::Left);
    Check(snake.NextHead() == start + Direction::Up, "only one turn buffered per tick");

    snake.Move(true);
    Check(snake.Body().size() == startLength + 1 && snake.Heading() == Direction::Up, "growth and heading");
    snake.QueueDirection(Direction::Left);
    snake.Move(false);
    snake.QueueDirection(Direction::Down);
    Check(snake.NextHead() == snake.Body().back(), "tail fixture");
    Check(!snake.HitsBody(snake.NextHead(), false), "tail vacates on regular move");
    Check(snake.HitsBody(snake.NextHead(), true), "tail remains on growing move");

    snake.Steer(-snake.Heading());
    Check(snake.NextHead() == snake.Head() + Direction::Down, "AI steering cannot reverse either");

    snake.Reset();
    Check(snake.Head() == start && snake.Body().size() == startLength
              && snake.NextHead() == start + Direction::Right, "snake reset");
    std::cout << "PASS: snake turns, growth, collision and reset\n";
}

void CheckFruit()
{
    for (GridSize size : GridSizes) {
        const Grid grid(size);
        Fruit fruit;
        Fruit powerUp;
        Snake snake;
        snake.Reset(grid);
        const auto& body = snake.Body();
        for (int attempt = 0; attempt < 128; ++attempt) {
            Check(fruit.Spawn(grid, body), "fruit can spawn");
            Check(powerUp.Spawn(grid, body, fruit.Position()), "power-up can spawn");
            for (const auto& position : {fruit.Position(), powerUp.Position()}) {
                Check(position && grid.Contains(*position) && !grid.IsObstacle(*position), "valid fruit cell");
                Check(std::find(body.begin(), body.end(), *position) == body.end(), "fruit avoids the snake");
            }
            Check(fruit.Position() != powerUp.Position(), "power-up avoids the regular fruit");
        }
    }

    const Grid grid;
    Fruit fruit;
    std::deque<Cell> filledBoard;
    for (int index = 0; index < grid.CellCount(); ++index) {
        if (!grid.IsObstacle(grid.FromIndex(index))) {
            filledBoard.push_back(grid.FromIndex(index));
        }
    }
    const Cell lastCell = filledBoard.back();
    filledBoard.pop_back();
    Check(fruit.Spawn(grid, filledBoard) && fruit.Position() == lastCell, "last free fruit cell");
    Check(!fruit.Spawn(grid, filledBoard, lastCell) && !fruit.Position(), "no cell left besides the avoided one");
    filledBoard.push_back(lastCell);
    Check(!fruit.Spawn(grid, filledBoard) && !fruit.Position(), "full board clears fruit");
    std::cout << "PASS: fruit and power-up spawn on free cells at every size; full board\n";
}
}

int main()
{
    CheckFewestMovesSearch();
    CheckHotzoneGradient();
    CheckGridSizes();
    CheckAssignmentExample();
    CheckTargetSelectionAndTail();
    CheckAgainstReference();
    CheckAutoPilot();
    CheckLongAiRuns();
    CheckAiTimer();
    CheckSnake();
    CheckFruit();
    std::cout << "All logic tests passed\n";
}
