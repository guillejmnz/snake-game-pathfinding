#include "Application.h"

#include "Game.h"
#include "raylib.h"

Application::Application()
{
    InitWindow(Game::WindowWidth, Game::WindowHeight, "Snake - BFS Pathfinding");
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
        game.Draw();
        EndDrawing();
    }
}
