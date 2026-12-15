#pragma once

class Game;

// Draws a Game with Raylib: the weighted board, routes, snake, fruit and the side panel.
class GameView {
public:
    // A message strip on top, the board area below it, and the side panel on the right.
    static constexpr int BoardSize = 800;
    static constexpr int BannerHeight = 40;
    static constexpr int PanelWidth = 360;
    static constexpr int WindowWidth = BoardSize + PanelWidth;
    static constexpr int WindowHeight = BannerHeight + BoardSize;

    static void Draw(const Game& game);
};
