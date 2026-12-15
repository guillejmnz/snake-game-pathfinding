#include "Game.h"

#include "raylib.h"

Game::Game()
{
    Restart();
}

void Game::Update(float frameTime)
{
    for (int key = GetKeyPressed(); key != 0; key = GetKeyPressed()) {
        PressKey(key);
    }
    const bool boardReset = m_boardReset;
    m_boardReset = false;
    if (boardReset || m_paused || m_state != State::Playing) {
        return;
    }

    // The power-up lasts 10 seconds of gameplay time, independent of frame rate.
    const bool wasAi = m_aiTimer.Active();
    m_aiTimer.Tick(frameTime);
    if (wasAi && !m_aiTimer.Active()) {
        m_notice = "Power-up expired - you have control";
    }

    m_elapsed += frameTime;
    while (m_state == State::Playing && m_elapsed >= MoveInterval) {
        m_elapsed -= MoveInterval;
        Step();
    }
}

void Game::PressKey(int key)
{
    switch (key) {
    case KEY_W: case KEY_UP: case KEY_D: case KEY_RIGHT:
    case KEY_S: case KEY_DOWN: case KEY_A: case KEY_LEFT: {
        // Player input never interferes with the AI.
        if (GetMode() == Mode::Ai) {
            break;
        }
        const Cell direction = (key == KEY_W || key == KEY_UP)      ? Direction::Up
                             : (key == KEY_D || key == KEY_RIGHT) ? Direction::Right
                             : (key == KEY_S || key == KEY_DOWN)  ? Direction::Down
                                                                  : Direction::Left;
        m_snake.QueueDirection(direction);
        break;
    }
    case KEY_P:
        m_showRoute = !m_showRoute;
        break;
    case KEY_SPACE:
        if (m_state == State::Playing) {
            m_paused = !m_paused;
            if (!m_paused) {
                m_notice.clear();
            }
        }
        break;
    case KEY_R:
        Restart();
        m_boardReset = true;
        break;
    case KEY_LEFT_BRACKET:
        ChangeGridSize(-1);
        m_boardReset = true;
        break;
    case KEY_RIGHT_BRACKET:
        ChangeGridSize(1);
        m_boardReset = true;
        break;
    case KEY_ONE:
        LoadDemo(DemoScenarios::CheapestVersusShortest(m_grid),
                 "Demo 1: cheapest vs fewest moves - Space to start");
        m_boardReset = true;
        break;
    case KEY_TWO:
        LoadDemo(DemoScenarios::BlockedFruit(m_grid), "Demo 2: fruit enclosed by body - Space to start");
        m_boardReset = true;
        break;
    case KEY_THREE:
        SpawnPowerUpNow();
        break;
    default:
        break;
    }
}

void Game::Restart()
{
    m_snake.Reset(m_grid);
    m_powerUp.Clear();
    m_aiTimer.Stop();
    m_score = 0;
    m_fruitsEaten = 0;
    m_elapsed = 0.0;
    m_paused = false;
    m_notice.clear();
    m_state = m_fruit.Spawn(m_grid, m_snake.Body()) ? State::Playing : State::BoardCleared;
    RefreshPlan();
}

void Game::ChangeGridSize(int delta)
{
    const int count = static_cast<int>(GridSizes.size());
    m_gridSizeIndex = static_cast<std::size_t>((static_cast<int>(m_gridSizeIndex) + delta + count) % count);
    m_grid = Grid(GridSizes[m_gridSizeIndex]);
    Restart();
}

void Game::LoadDemo(const std::optional<DemoScenario>& scenario, const char* notice)
{
    if (!scenario) {
        m_notice = "That demo does not fit this grid size";
        return;
    }
    Restart();
    m_snake.Place(scenario->body, scenario->heading);
    m_fruit.Place(scenario->fruit);
    m_aiTimer.Activate();
    m_paused = true; // Lets the presenter explain the planned route before it runs.
    m_notice = notice;
    RefreshPlan();
}

void Game::SpawnPowerUpNow()
{
    if (m_state == State::Playing && m_powerUp.Spawn(m_grid, m_snake.Body(), m_fruit.Position())) {
        m_notice = "Power-up spawned";
        RefreshPlan();
    }
}

void Game::Step()
{
    if (GetMode() == Mode::Ai) {
        // Replan from the current state immediately before every move, then take
        // only the first move of the new route.
        m_plan = AutoPilot::Decide(m_grid, m_snake, Targets());
        if (m_plan.direction) {
            m_snake.Steer(*m_plan.direction);
        }
        // With no direction every move collides, and the normal game-over check runs.
    }

    const Cell next = m_snake.NextHead();
    const bool eatsFruit = m_fruit.Position() == next;
    const bool eatsPowerUp = m_powerUp.Position() == next;
    const bool growing = eatsFruit || eatsPowerUp;
    if (!m_grid.Contains(next) || m_grid.IsObstacle(next) || m_snake.HitsBody(next, growing)) {
        m_state = State::GameOver;
        RefreshPlan();
        return;
    }

    m_snake.Move(growing);
    if (eatsPowerUp) {
        ++m_score;
        m_powerUp.Clear();
        m_aiTimer.Activate(); // Starts AI mode, or resets the countdown to 10 seconds.
        m_notice = "Power-up! AI has control for 10 seconds";
    }
    if (eatsFruit) {
        ++m_score;
        ++m_fruitsEaten;
        if (!m_fruit.Spawn(m_grid, m_snake.Body(), m_powerUp.Position())) {
            m_state = State::BoardCleared;
        } else if (m_fruitsEaten % FruitsPerPowerUp == 0 && !m_powerUp.Position()) {
            m_powerUp.Spawn(m_grid, m_snake.Body(), m_fruit.Position());
        }
    }
    RefreshPlan();
}

void Game::RefreshPlan()
{
    if (m_state != State::Playing) {
        m_plan = {};
        m_fewestMoves = {};
        return;
    }
    // In Human mode this is only a hint; in AI mode Step() recomputes it before moving.
    m_plan = AutoPilot::Decide(m_grid, m_snake, Targets());
    m_fewestMoves = m_plan.route.Found()
        ? Pathfinder::FindFewestMovesRoute(m_grid, m_snake.Body(), m_snake.Heading(), m_plan.route.cells.back())
        : Route{};
}

std::vector<Cell> Game::Targets() const
{
    std::vector<Cell> targets;
    if (const auto fruit = m_fruit.Position()) {
        targets.push_back(*fruit);
    }
    if (const auto powerUp = m_powerUp.Position()) {
        targets.push_back(*powerUp);
    }
    return targets;
}
