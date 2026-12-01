#pragma once

#include "Fruit.h"
#include "Grid.h"
#include "Snake.h"

#include <vector>

class Game {
public:
    static constexpr int CellSize = 25;
    static constexpr int HudHeight = 2 * CellSize;
    static constexpr int WindowWidth = Grid::Columns * CellSize;
    static constexpr int WindowHeight = HudHeight + Grid::Rows * CellSize;

    Game();

    void Update(float frameTime);
    void Draw() const;

private:
    enum class State { Playing, GameOver, BoardCleared };

    void Restart();
    void Step();
    void RefreshPath();
    void DrawHud() const;

    Grid m_grid;
    Snake m_snake;
    Fruit m_fruit;
    State m_state = State::Playing;
    int m_score = 0;
    double m_elapsed = 0.0;
    bool m_showPath = false;
    std::vector<Cell> m_path;
};
