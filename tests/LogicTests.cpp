#include "Fruit.h"
#include "Grid.h"
#include "Pathfinder.h"
#include "Snake.h"

#include <algorithm>
#include <cstdlib>
#include <deque>
#include <iostream>
#include <string_view>

namespace {
void Check(bool condition, std::string_view scenario)
{
    if (!condition) {
        std::cerr << "FAIL: " << scenario << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void CheckPath(std::string_view scenario, const Grid& grid, const std::deque<Cell>& segments,
               Cell heading, Cell destination, int expectedMoves)
{
    const auto path = Pathfinder::FindPath(grid, segments, heading, destination);
    if (expectedMoves < 0) {
        Check(path.empty(), scenario);
    } else {
        Check(path.size() == static_cast<std::size_t>(expectedMoves + 1), scenario);
        Check(path.front() == segments.front() && path.back() == destination, scenario);
        for (std::size_t index = 1; index < path.size(); ++index) {
            const Cell cell = path[index];
            Check(Grid::Contains(cell) && !grid.IsObstacle(cell), scenario);
            Check(std::find(segments.begin(), segments.end(), cell) == segments.end(), scenario);
            const Cell step = cell + -path[index - 1];
            Check(std::find(Direction::Cardinal.begin(), Direction::Cardinal.end(), step)
                      != Direction::Cardinal.end(), scenario);
            Check(index != 1 || step != -heading, scenario);
        }
    }
    std::cout << "PASS: " << scenario << '\n';
}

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

    snake.Reset();
    snake.QueueDirection(Direction::Up);
    snake.Move(true);
    snake.QueueDirection(Direction::Left);
    snake.Move(true);
    snake.QueueDirection(Direction::Down);
    Check(snake.HitsBody(snake.NextHead(), false), "interior body collision");
    snake.Reset();
    Check(snake.Head() == start && snake.Body().size() == startLength
              && snake.NextHead() == start + Direction::Right, "snake reset");
    std::cout << "PASS: snake turns, growth, collision and reset\n";
}

void CheckFruit(const Grid& grid)
{
    Fruit fruit;
    const Snake snake;
    const auto& body = snake.Body();
    for (Cell segment : body) {
        Check(Grid::Contains(segment) && !grid.IsObstacle(segment), "valid initial snake");
    }
    for (int attempt = 0; attempt < 128; ++attempt) {
        Check(fruit.Spawn(grid, body), "fruit can spawn");
        const auto position = fruit.Position();
        Check(position && Grid::Contains(*position) && !grid.IsObstacle(*position), "valid fruit cell");
        Check(std::find(body.begin(), body.end(), *position) == body.end(), "fruit avoids snake");
    }

    std::deque<Cell> filledBoard;
    for (int index = 0; index < Grid::CellCount; ++index) {
        const Cell cell = Grid::FromIndex(index);
        if (!grid.IsObstacle(cell)) {
            filledBoard.push_back(cell);
        }
    }
    const Cell lastCell = filledBoard.back();
    filledBoard.pop_back();
    Check(fruit.Spawn(grid, filledBoard) && fruit.Position() == lastCell, "last free fruit cell");
    filledBoard.push_back(lastCell);
    Check(!fruit.Spawn(grid, filledBoard) && !fruit.Position(), "full board clears fruit");
    std::cout << "PASS: fruit spawning, last free cell and full board\n";
}
}

int main()
{
    const Grid grid;
    CheckPath("direct route", grid, {{3, 2}, {2, 2}, {1, 2}}, Direction::Right, {7, 2}, 4);
    CheckPath("multiple turns", grid, {{8, 5}}, Direction::Right, {12, 6}, 9);
    CheckPath("obstacle detour", grid, {{8, 7}}, Direction::Right, {10, 7}, 10);
    CheckPath("body detour", grid, {{4, 2}, {4, 3}, {5, 3}, {5, 2}}, Direction::Up, {6, 2}, 4);
    CheckPath("unreachable fruit", grid, {{0, 0}, {1, 0}, {1, 1}, {0, 1}}, Direction::Left, {4, 0}, -1);
    CheckPath("equally short routes", grid, {{8, 8}}, Direction::Right, {10, 8}, 12);
    CheckPath("adjacent fruit", grid, {{3, 2}, {2, 2}}, Direction::Right, {4, 2}, 1);
    CheckPath("first move cannot reverse", grid, {{3, 2}}, Direction::Right, {2, 2}, 3);
    CheckPath("same cell", grid, {{3, 2}}, Direction::Right, {3, 2}, 0);
    CheckPath("invalid destination", grid, {{3, 2}}, Direction::Right, {-1, 2}, -1);
    CheckPath("destination occupied by obstacle", grid, {{8, 7}}, Direction::Right, {9, 7}, -1);
    CheckPath("destination occupied by body", grid, {{4, 2}, {4, 3}}, Direction::Up, {4, 3}, -1);
    CheckSnake();
    CheckFruit(grid);
}
