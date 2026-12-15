#pragma once

#include "AiTimer.h"
#include "AutoPilot.h"
#include "DemoScenarios.h"
#include "Fruit.h"
#include "Grid.h"
#include "Pathfinder.h"
#include "Snake.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

// Game state and rules: input, fixed movement steps, fruit, score, the AI power-up
// and the active grid size. Drawing lives in GameView.
class Game {
public:
    enum class State { Playing, GameOver, BoardCleared };
    enum class Mode { Human, Ai };

    static constexpr double MoveInterval = 0.16;
    // A power-up appears after this many regular fruits, if none is on the board.
    static constexpr int FruitsPerPowerUp = 3;
    static constexpr std::array<GridSize, 4> GridSizes{{{16, 16}, {24, 24}, {32, 30}, {40, 40}}};
    static constexpr std::size_t DefaultGridSize = 2;

    Game();

    void Update(float frameTime);
    // Applies one key press (a Raylib key code). Update() feeds it the keyboard;
    // a capture tool can feed it scripted presses.
    void PressKey(int key);

    const Grid& GetGrid() const { return m_grid; }
    const Snake& GetSnake() const { return m_snake; }
    std::optional<Cell> FruitPosition() const { return m_fruit.Position(); }
    std::optional<Cell> PowerUpPosition() const { return m_powerUp.Position(); }
    State GetState() const { return m_state; }
    Mode GetMode() const { return m_aiTimer.Active() ? Mode::Ai : Mode::Human; }
    float AiTimeLeft() const { return m_aiTimer.Remaining(); }
    int Score() const { return m_score; }
    bool Paused() const { return m_paused; }
    bool ShowRoute() const { return m_showRoute; }
    // The cheapest route from the current state, and the fewest-moves route to the
    // same target for comparison.
    const AiDecision& Plan() const { return m_plan; }
    const Route& FewestMovesRoute() const { return m_fewestMoves; }
    const std::string& Notice() const { return m_notice; }

private:
    void Restart();
    void ChangeGridSize(int delta);
    void LoadDemo(const std::optional<DemoScenario>& scenario, const char* notice);
    void SpawnPowerUpNow();
    void Step();
    void RefreshPlan();
    std::vector<Cell> Targets() const;

    std::size_t m_gridSizeIndex = DefaultGridSize;
    Grid m_grid{GridSizes[DefaultGridSize]};
    Snake m_snake;
    Fruit m_fruit;
    Fruit m_powerUp;
    AiTimer m_aiTimer;
    State m_state = State::Playing;
    int m_score = 0;
    int m_fruitsEaten = 0;
    double m_elapsed = 0.0;
    bool m_paused = false;
    bool m_boardReset = false; // Skips movement on the frame the board was replaced.
    bool m_showRoute = true;
    AiDecision m_plan;
    Route m_fewestMoves;
    std::string m_notice;
};
