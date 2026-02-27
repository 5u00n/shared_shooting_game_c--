#ifndef PLAYER_H
#define PLAYER_H

#include "Common.h"
#include "raylib.h"
#include "raymath.h"
#include <vector>

class Player {
public:
  Player();
  void Update(float dt, const std::vector<struct Block> &blocks);
  void Draw();       // Draw self (for 3rd person or debug)
  void DrawUI();     // Draw crosshair, health, etc.
  void DrawWeapon(); // Draw first-person weapon

  Camera3D GetCamera() const { return camera; }
  Vector3 GetPosition() const { return position; }
  void SetPosition(Vector3 pos) {
    position = pos;
    camera.position = pos;
    camera.target = Vector3Add(position, (Vector3){0, 0, 1});
  } // Simple reset

  void AddTrauma(float amount);
  void TakeDamage(int amount);
  bool IsDead() const { return health <= 0; }
  void Respawn();
  int GetHealth() const { return health; }

  int deaths = 0;

private:
  Vector3 position;
  Camera3D camera;
  float speed;
  float mouseSensitivity;
  float trauma;
  int health;

  float gunBobTimer;
  float damageFlash;

  // Physics
  Vector3 velocity;
  bool isGrounded;

  // Camera State
  float yaw;
  float pitch;
};

#endif
