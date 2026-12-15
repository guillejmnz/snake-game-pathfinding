#include "Application.h"

#include "Game.h"
#include "GameView.h"
#include "raylib.h"

Application::Application()
{
    InitWindow(GameView::WindowWidth, GameView::WindowHeight, "AI Snake - Dijkstra on a weighted grid");
    SetTargetFPS(60);
}

Application::~Application()
{
    CloseWindow();
}

void Application::Run()
{
    Game game;
    while (!WindowShouldClose()) {
        game.Update(GetFrameTime());
        BeginDrawing();
        GameView::Draw(game);
        EndDrawing();
    }
}
