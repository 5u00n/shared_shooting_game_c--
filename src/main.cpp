#include "Game.h"
#include "raylib.h"

int main() {
  // Initialization
  const int screenWidth = 1280;
  const int screenHeight = 720;

  InitWindow(screenWidth, screenHeight, "VoxelArena - Multiplayer Shooter");

  // Ensure 60 FPS
  SetTargetFPS(60);

  Game game;
  game.Init();

  // Main game loop
  while (!WindowShouldClose()) {
    game.Update();
    game.Draw();
  }

  // De-Initialization
  game.Shutdown();
  CloseWindow();

  return 0;
}
