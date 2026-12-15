#include "GameView.h"

#include "Game.h"
#include "raylib.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>

namespace {
constexpr Color BackgroundColor{18, 20, 24, 255};
constexpr Color GridLineColor{24, 27, 31, 255};
constexpr Color PanelColor{28, 31, 37, 255};
constexpr Color MutedText{150, 158, 170, 255};
constexpr Color ObstacleColor{120, 128, 138, 255};
constexpr Color HumanHeadColor{117, 246, 99, 255};
constexpr Color HumanBodyColor{42, 169, 101, 255};
constexpr Color AiHeadColor{206, 168, 255, 255};
constexpr Color AiBodyColor{140, 92, 236, 255};
constexpr Color FruitColor{255, 72, 96, 255};
constexpr Color PowerUpColor{186, 120, 255, 255};
constexpr Color CheapestRouteColor{64, 224, 240, 255};
constexpr Color FewestMovesColor{250, 228, 90, 210};
constexpr Color HumanModeBox{30, 72, 44, 255};
constexpr Color AiModeBox{74, 42, 118, 255};

// Index = traversal cost. Cost 1 is a normal cell; 2 to 5 warm up toward red.
constexpr std::array<Color, 6> CostColors{{
    {0, 0, 0, 0},
    {38, 42, 48, 255},
    {98, 80, 38, 255},
    {152, 102, 36, 255},
    {206, 104, 40, 255},
    {232, 60, 52, 255},
}};
constexpr std::array<const char*, 6> CostNames{{"", "normal", "low", "moderate", "high", "hottest"}};

struct Layout {
    int cell;
    int originX;
    int originY;

    explicit Layout(const Grid& grid)
        : cell(std::min(GameView::BoardSize / grid.Columns(), GameView::BoardSize / grid.Rows()))
        , originX((GameView::BoardSize - cell * grid.Columns()) / 2)
        , originY(GameView::BannerHeight + (GameView::BoardSize - cell * grid.Rows()) / 2)
    {
    }

    Rectangle Rect(Cell c, float inset) const
    {
        return {originX + c.x * cell + inset, originY + c.y * cell + inset, cell - 2 * inset, cell - 2 * inset};
    }

    Vector2 Center(Cell c) const
    {
        return {originX + (c.x + 0.5f) * cell, originY + (c.y + 0.5f) * cell};
    }
};

void DrawBoard(const Grid& grid, const Layout& layout)
{
    DrawRectangle(layout.originX, layout.originY, layout.cell * grid.Columns(), layout.cell * grid.Rows(),
                  GridLineColor);
    const int digitSize = layout.cell / 2;
    for (int index = 0; index < grid.CellCount(); ++index) {
        const Cell cell = grid.FromIndex(index);
        if (grid.IsObstacle(cell)) {
            DrawRectangleRec(layout.Rect(cell, 1), ObstacleColor);
            continue;
        }
        const int cost = grid.Cost(cell);
        DrawRectangleRec(layout.Rect(cell, 1), CostColors[cost]);
        if (cost > Grid::NormalCost && layout.cell >= 20) {
            // Print the cost so the gradient can be read exactly, not only by color.
            const char* text = TextFormat("%d", cost);
            const Vector2 center = layout.Center(cell);
            DrawText(text, static_cast<int>(center.x) - MeasureText(text, digitSize) / 2,
                     static_cast<int>(center.y) - digitSize / 2, digitSize, Color{255, 255, 255, 110});
        }
    }
}

void DrawRoutes(const Game& game, const Layout& layout)
{
    const float outline = std::max(1.0f, layout.cell / 12.0f);
    const auto& fewest = game.FewestMovesRoute().cells;
    for (std::size_t index = 1; index < fewest.size(); ++index) {
        DrawRectangleLinesEx(layout.Rect(fewest[index], outline), outline, FewestMovesColor);
    }
    const auto& cheapest = game.Plan().route.cells;
    const float dot = std::max(3.0f, layout.cell / 3.0f);
    for (std::size_t index = 1; index < cheapest.size(); ++index) {
        const Vector2 center = layout.Center(cheapest[index]);
        DrawRectangleV({center.x - dot / 2, center.y - dot / 2}, {dot, dot}, CheapestRouteColor);
    }
}

void DrawFruit(Cell cell, const Layout& layout)
{
    const Vector2 center = layout.Center(cell);
    const float radius = layout.cell * 0.36f;
    DrawCircleV(center, radius, FruitColor);
    DrawCircleLinesV(center, radius, RAYWHITE);
}

void DrawPowerUp(Cell cell, const Layout& layout)
{
    const Vector2 center = layout.Center(cell);
    const float pulse = 0.42f + 0.06f * std::sin(static_cast<float>(GetTime()) * 6.0f);
    const float radius = layout.cell * pulse;
    DrawPoly(center, 4, radius, 0.0f, PowerUpColor);
    DrawPolyLinesEx(center, 4, radius, 0.0f, std::max(1.0f, layout.cell / 14.0f), RAYWHITE);
    if (layout.cell >= 24) {
        const int size = layout.cell / 3;
        DrawText("AI", static_cast<int>(center.x) - MeasureText("AI", size) / 2,
                 static_cast<int>(center.y) - size / 2, size, RAYWHITE);
    }
}

void DrawSnake(const Game& game, const Layout& layout)
{
    const bool ai = game.GetMode() == Game::Mode::Ai;
    const auto& body = game.GetSnake().Body();
    for (auto it = body.rbegin(); it != body.rend(); ++it) {
        const bool head = it == std::prev(body.rend());
        const Color color = head ? (ai ? AiHeadColor : HumanHeadColor) : (ai ? AiBodyColor : HumanBodyColor);
        DrawRectangleRec(layout.Rect(*it, head ? 1.0f : 2.0f), color);
    }
}

void DrawBanner(const Game& game)
{
    const char* text = nullptr;
    if (game.GetState() == Game::State::GameOver) {
        text = "Game over - press R to restart";
    } else if (game.GetState() == Game::State::BoardCleared) {
        text = "Board cleared - press R to restart";
    } else if (!game.Notice().empty()) {
        text = game.Notice().c_str();
    } else if (game.Paused()) {
        text = "Paused - press Space to resume";
    }
    DrawRectangle(0, 0, GameView::BoardSize, GameView::BannerHeight, Color{12, 13, 16, 255});
    if (text == nullptr) {
        return;
    }
    if (game.GetState() != Game::State::Playing) {
        DrawRectangle(0, GameView::BannerHeight, GameView::BoardSize, GameView::BoardSize, Color{0, 0, 0, 140});
    }
    DrawText(text, (GameView::BoardSize - MeasureText(text, 20)) / 2, 10, 20, RAYWHITE);
}

class PanelWriter {
public:
    explicit PanelWriter(int x)
        : m_x(x)
    {
    }

    void Text(const char* text, int size, Color color, int gap = 6)
    {
        DrawText(text, m_x, m_y, size, color);
        m_y += size + gap;
    }

    void Heading(const char* text)
    {
        m_y += 6;
        Text(text, 16, MutedText, 6);
    }

    // A small swatch drawn by `drawSwatch(rect)`, followed by a label.
    template <typename DrawSwatch>
    void Item(const char* text, DrawSwatch drawSwatch, Color color = RAYWHITE)
    {
        drawSwatch(Rectangle{static_cast<float>(m_x), static_cast<float>(m_y), 18.0f, 18.0f});
        DrawText(text, m_x + 28, m_y + 1, 16, color);
        m_y += 23;
    }

    int X() const { return m_x; }
    int Y() const { return m_y; }
    void Skip(int pixels) { m_y += pixels; }

private:
    int m_x;
    int m_y = 18;
};

void DrawPanel(const Game& game)
{
    DrawRectangle(GameView::BoardSize, 0, GameView::PanelWidth, GameView::WindowHeight, PanelColor);
    PanelWriter panel(GameView::BoardSize + 22);
    const int width = GameView::PanelWidth - 44;

    panel.Text("AI SNAKE", 30, RAYWHITE, 4);
    panel.Text("Dijkstra on a weighted grid", 16, MutedText, 14);
    panel.Text(TextFormat("Score  %d", game.Score()), 24, RAYWHITE, 14);

    // Mode and countdown.
    const bool ai = game.GetMode() == Game::Mode::Ai;
    const int boxY = panel.Y();
    DrawRectangle(panel.X(), boxY, width, 72, ai ? AiModeBox : HumanModeBox);
    DrawText(ai ? "MODE: AI" : "MODE: HUMAN", panel.X() + 12, boxY + 10, 24, RAYWHITE);
    if (ai) {
        DrawText(TextFormat("Time left  %.1f s", game.AiTimeLeft()), panel.X() + 12, boxY + 38, 18, RAYWHITE);
        const float fraction = game.AiTimeLeft() / AiTimer::Duration;
        DrawRectangle(panel.X(), boxY + 66, static_cast<int>(width * fraction), 6, PowerUpColor);
    } else {
        DrawText("Eat the AI diamond: 10 s of AI", panel.X() + 12, boxY + 40, 16, Color{200, 230, 205, 255});
    }
    panel.Skip(84);

    const Grid& grid = game.GetGrid();
    panel.Text(TextFormat("Grid  %d x %d", grid.Columns(), grid.Rows()), 18, RAYWHITE, 4);

    // Route and its cost.
    panel.Heading(ai ? "AI ROUTE (replanned every move)" : "CHEAPEST ROUTE (hint)");
    const AiDecision& plan = game.Plan();
    const Route& fewest = game.FewestMovesRoute();
    if (game.GetState() != Game::State::Playing) {
        panel.Text("-", 16, MutedText);
    } else if (plan.route.Found()) {
        const bool toPowerUp = game.PowerUpPosition() == plan.route.cells.back();
        panel.Text(toPowerUp ? "Target  power-up" : "Target  fruit", 16, RAYWHITE);
        panel.Item(TextFormat("Cheapest   %d moves, cost %d", plan.route.Moves(), plan.route.cost),
                   [](Rectangle r) { DrawRectangleRec({r.x + 5, r.y + 5, 8, 8}, CheapestRouteColor); });
        panel.Item(TextFormat("Fewest     %d moves, cost %d", fewest.Moves(), fewest.cost),
                   [](Rectangle r) { DrawRectangleLinesEx(r, 2, FewestMovesColor); });
        if (fewest.cost > plan.route.cost) {
            panel.Text(TextFormat("Going around saves %d cost", fewest.cost - plan.route.cost), 16,
                       CheapestRouteColor);
        }
    } else {
        panel.Text("No route to any fruit", 16, FruitColor);
        panel.Text(plan.direction ? "Fallback: safe move, then replan" : "No legal move left", 16, RAYWHITE);
    }
    panel.Text(game.ShowRoute() ? "Overlay on  (P)" : "Overlay off  (P)", 16, MutedText);

    // Legend.
    panel.Heading("CELL COST (cost of entering the cell)");
    for (int cost = Grid::NormalCost; cost <= Grid::HottestCost; ++cost) {
        panel.Item(TextFormat("%d  %s", cost, CostNames[cost]), [cost](Rectangle r) {
            DrawRectangleRec(r, CostColors[cost]);
            DrawRectangleLinesEx(r, 1, MutedText);
        });
    }
    panel.Item("Fruit", [](Rectangle r) { DrawCircle(static_cast<int>(r.x + 9), static_cast<int>(r.y + 9), 8, FruitColor); });
    panel.Item("AI power-up", [](Rectangle r) { DrawPoly({r.x + 9, r.y + 9}, 4, 10, 0, PowerUpColor); });
    panel.Item("Barrier (blocks movement)", [](Rectangle r) { DrawRectangleRec(r, ObstacleColor); });

    panel.Heading("CONTROLS");
    panel.Text("WASD / Arrows  steer (Human)", 16, RAYWHITE, 3);
    panel.Text("Space  pause     P  route overlay", 16, RAYWHITE, 3);
    panel.Text("R  restart        [ ]  grid size", 16, RAYWHITE, 3);
    panel.Text("1  demo: cheapest vs fewest", 16, RAYWHITE, 3);
    panel.Text("2  demo: fruit enclosed by body", 16, RAYWHITE, 3);
    panel.Text("3  spawn power-up    Esc  quit", 16, RAYWHITE, 3);
}
}

void GameView::Draw(const Game& game)
{
    ClearBackground(BackgroundColor);
    const Layout layout(game.GetGrid());
    DrawBoard(game.GetGrid(), layout);
    if (game.ShowRoute()) {
        DrawRoutes(game, layout);
    }
    if (const auto fruit = game.FruitPosition()) {
        DrawFruit(*fruit, layout);
    }
    if (const auto powerUp = game.PowerUpPosition()) {
        DrawPowerUp(*powerUp, layout);
    }
    DrawSnake(game, layout);
    DrawBanner(game);
    DrawPanel(game);
}
