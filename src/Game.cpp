#include "Game.h"

#include "Pathfinder.h"
#include "raylib.h"

#include <string>

namespace {
constexpr double MoveInterval = 0.16;
constexpr Color BackgroundColor{22, 25, 28, 255};
constexpr Color GridColor{34, 38, 42, 255};
constexpr Color ObstacleColor{104, 113, 122, 255};
constexpr Color HeadColor{117, 246, 99, 255};
constexpr Color BodyColor{42, 169, 101, 255};
constexpr Color FruitColor{242, 80, 90, 255};
constexpr Color HudColor{30, 34, 38, 255};
constexpr Color PathColor{57, 220, 235, 112};

void DrawCell(Cell cell, Color color, int inset)
{
    DrawRectangle(cell.x * Game::CellSize + inset,
                  Game::HudHeight + cell.y * Game::CellSize + inset,
                  Game::CellSize - 2 * inset, Game::CellSize - 2 * inset, color);
}
}

Game::Game()
{
    Restart();
}

void Game::Update(float frameTime)
{
    bool restarted = false;
    for (int key = GetKeyPressed(); key != 0; key = GetKeyPressed()) {
        switch (key) {
        case KEY_W: case KEY_UP: m_snake.QueueDirection(Direction::Up); break;
        case KEY_D: case KEY_RIGHT: m_snake.QueueDirection(Direction::Right); break;
        case KEY_S: case KEY_DOWN: m_snake.QueueDirection(Direction::Down); break;
        case KEY_A: case KEY_LEFT: m_snake.QueueDirection(Direction::Left); break;
        case KEY_P:
            m_showPath = !m_showPath;
            RefreshPath();
            break;
        case KEY_R:
            Restart();
            restarted = true;
            break;
        default: break;
        }
    }
    if (restarted || m_state != State::Playing) {
        return;
    }

    m_elapsed += frameTime;
    while (m_state == State::Playing && m_elapsed >= MoveInterval) {
        m_elapsed -= MoveInterval;
        Step();
    }
}

void Game::Restart()
{
    m_snake.Reset();
    m_score = 0;
    m_elapsed = 0.0;
    m_state = m_fruit.Spawn(m_grid, m_snake.Body()) ? State::Playing : State::BoardCleared;
    RefreshPath();
}

void Game::Step()
{
    const Cell next = m_snake.NextHead();
    const bool growing = m_fruit.Position() == next;
    if (!Grid::Contains(next) || m_grid.IsObstacle(next) || m_snake.HitsBody(next, growing)) {
        m_state = State::GameOver;
        RefreshPath();
        return;
    }

    m_snake.Move(growing);
    if (growing) {
        ++m_score;
        if (!m_fruit.Spawn(m_grid, m_snake.Body())) {
            m_state = State::BoardCleared;
        }
    }
    RefreshPath();
}

void Game::RefreshPath()
{
    const auto fruit = m_fruit.Position();
    if (m_showPath && m_state == State::Playing && fruit) {
        m_path = Pathfinder::FindPath(m_grid, m_snake.Body(), m_snake.Heading(), *fruit);
    } else {
        m_path.clear();
    }
}

void Game::Draw() const
{
    ClearBackground(BackgroundColor);
    for (int x = 0; x < WindowWidth; x += CellSize) {
        DrawRectangle(x, HudHeight, 2, WindowHeight - HudHeight, GridColor);
    }
    for (int y = HudHeight; y < WindowHeight; y += CellSize) {
        DrawRectangle(0, y, WindowWidth, 2, GridColor);
    }

    for (int index = 0; index < Grid::CellCount; ++index) {
        const Cell cell = Grid::FromIndex(index);
        if (m_grid.IsObstacle(cell)) {
            DrawCell(cell, ObstacleColor, 1);
        }
    }

    for (Cell cell : m_path) {
        if (cell != m_snake.Head()) {
            DrawCell(cell, PathColor, 1);
        }
    }
    for (Cell cell : m_snake.Body()) {
        DrawCell(cell, cell == m_snake.Head() ? HeadColor : BodyColor, 2);
    }
    if (const auto fruit = m_fruit.Position()) {
        DrawCell(*fruit, FruitColor, 4);
    }

    DrawHud();
}

void Game::DrawHud() const
{
    DrawRectangle(0, 0, WindowWidth, HudHeight, HudColor);
    const std::string score = "Score " + std::to_string(m_score);
    DrawText(score.c_str(), 14, 5, 20, WHITE);
    DrawText("WASD / Arrows  Move     P  Toggle BFS     R  Restart     Esc  Exit", 14, 28, 20, WHITE);

    const char* pathStatus = m_showPath ? "BFS on" : "BFS off";
    if (m_showPath && m_state == State::Playing && m_path.empty()) {
        pathStatus = "BFS on - no path found";
    }
    DrawText(pathStatus, 160, 5, 20, WHITE);

    const char* message = nullptr;
    if (m_state == State::GameOver) {
        message = "Game over - press R to restart";
    } else if (m_state == State::BoardCleared) {
        message = "Board cleared - press R to restart";
    }
    if (message != nullptr) {
        DrawText(message, WindowWidth - 14 - MeasureText(message, 20), 5, 20, WHITE);
    }
}
