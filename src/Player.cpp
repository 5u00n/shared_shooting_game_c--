#include "Player.h"
#include "raymath.h"

Player::Player() {
  position = (Vector3){0.0f, 2.0f, 4.0f};
  speed = 10.0f;
  mouseSensitivity = 0.003f;

  camera = {0};
  camera.position = position;
  camera.target = (Vector3){0.0f, 2.0f, 0.0f};
  camera.up = (Vector3){0.0f, 1.0f, 0.0f};
  camera.fovy = 60.0f;
  camera.projection = CAMERA_PERSPECTIVE;

  trauma = 0.0f;
  health = 100;
  damageFlash = 0.0f;

  velocity = (Vector3){0, 0, 0};
  isGrounded = false;
  yaw = 0.0f;
  pitch = 0.0f;

  DisableCursor(); // Lock cursor for FPS control
}

void Player::Update(float dt, const std::vector<Block> &blocks) {
  // Input: Rotation
  Vector2 mouseDelta = GetMouseDelta();
  yaw += mouseDelta.x * mouseSensitivity *
         -1.0f; // Invert X if needed, usually - for standard
  pitch += mouseDelta.y * mouseSensitivity * -1.0f;

  // Clamp Pitch
  if (pitch > 89.0f * DEG2RAD)
    pitch = 89.0f * DEG2RAD;
  if (pitch < -89.0f * DEG2RAD)
    pitch = -89.0f * DEG2RAD;

  // Calculate Forward Vector from Yaw/Pitch
  // Note: Raylib Y is Up.
  Vector3 forward;
  forward.x = cosf(pitch) * sinf(yaw);
  forward.y = sinf(pitch);
  forward.z = cosf(pitch) * cosf(yaw);
  forward = Vector3Normalize(forward);

  Vector3 right = Vector3CrossProduct(forward, (Vector3){0, 1, 0});
  right = Vector3Normalize(right);

  // Physics Movement Input
  Vector3 moveDir = {0};
  // WASD relative to flat forward (ignore pitch for movement)
  Vector3 flatForward = {forward.x, 0, forward.z};
  flatForward = Vector3Normalize(flatForward);

  if (IsKeyDown(KEY_W))
    moveDir = Vector3Add(moveDir, flatForward);
  if (IsKeyDown(KEY_S))
    moveDir = Vector3Subtract(moveDir, flatForward);
  if (IsKeyDown(KEY_D))
    moveDir = Vector3Add(moveDir, right);
  if (IsKeyDown(KEY_A))
    moveDir = Vector3Subtract(moveDir, right);

  // Normalize moveDir
  if (Vector3Length(moveDir) > 0.1f)
    moveDir = Vector3Normalize(moveDir);

  // Apply Movement to Velocity (Horizontal)
  velocity.x = moveDir.x * speed;
  velocity.z = moveDir.z * speed;

  // Jump
  if (IsKeyPressed(KEY_SPACE) && isGrounded) {
    velocity.y = 10.0f; // Jump force
    isGrounded = false;
  }

  // Gravity
  velocity.y -= 25.0f * dt; // Gravity

  // --- COLLISION DETECTION ---
  Vector3 originalPos = position;
  Vector3 nextPos = Vector3Add(position, Vector3Scale(velocity, dt));

  // Check X movement
  Vector3 testPosX = {nextPos.x, originalPos.y, originalPos.z};
  BoundingBox playerBoxX = {
      (Vector3){testPosX.x - 0.5f, testPosX.y - 1.0f, testPosX.z - 0.5f},
      (Vector3){testPosX.x + 0.5f, testPosX.y + 1.0f, testPosX.z + 0.5f}};

  bool collisionX = false;
  for (const auto &block : blocks) {
    // Skip invisible walls if they are meant for bullet containment only?
    // User said "invisible wall", implies they should stop player too.
    // Assuming all blocks are solid.

    BoundingBox blockBox = {(Vector3){block.position.x - block.size.x / 2,
                                      block.position.y - block.size.y / 2,
                                      block.position.z - block.size.z / 2},
                            (Vector3){block.position.x + block.size.x / 2,
                                      block.position.y + block.size.y / 2,
                                      block.position.z + block.size.z / 2}};

    if (CheckCollisionBoxes(playerBoxX, blockBox)) {
      collisionX = true;
      break;
    }
  }

  if (!collisionX) {
    position.x = nextPos.x;
  } else {
    velocity.x = 0; // Stop X momentum
  }

  // Check Z movement
  Vector3 testPosZ = {position.x, originalPos.y,
                      nextPos.z}; // Use new X if it was valid
  BoundingBox playerBoxZ = {
      (Vector3){testPosZ.x - 0.5f, testPosZ.y - 1.0f, testPosZ.z - 0.5f},
      (Vector3){testPosZ.x + 0.5f, testPosZ.y + 1.0f, testPosZ.z + 0.5f}};

  bool collisionZ = false;
  for (const auto &block : blocks) {
    BoundingBox blockBox = {(Vector3){block.position.x - block.size.x / 2,
                                      block.position.y - block.size.y / 2,
                                      block.position.z - block.size.z / 2},
                            (Vector3){block.position.x + block.size.x / 2,
                                      block.position.y + block.size.y / 2,
                                      block.position.z + block.size.z / 2}};

    if (CheckCollisionBoxes(playerBoxZ, blockBox)) {
      collisionZ = true;
      break;
    }
  }

  if (!collisionZ) {
    position.z = nextPos.z;
  } else {
    velocity.z = 0; // Stop Z momentum
  }

  // Check Y movement (Vertical)
  // For Y, we usually do it separately to handle floor logic, but let's see.
  // We already have floor logic below. Let's apply Y velocity to position.y
  // directly for now, but if we want to jump onto boxes, we need collision here
  // too.

  Vector3 testPosY = {position.x, nextPos.y, position.z};
  BoundingBox playerBoxY = {
      (Vector3){testPosY.x - 0.5f, testPosY.y - 1.0f, testPosY.z - 0.5f},
      (Vector3){testPosY.x + 0.5f, testPosY.y + 1.0f, testPosY.z + 0.5f}};

  bool collisionY = false;
  float floorHeight = 0.0f; // Default floor

  for (const auto &block : blocks) {
    BoundingBox blockBox = {(Vector3){block.position.x - block.size.x / 2,
                                      block.position.y - block.size.y / 2,
                                      block.position.z - block.size.z / 2},
                            (Vector3){block.position.x + block.size.x / 2,
                                      block.position.y + block.size.y / 2,
                                      block.position.z + block.size.z / 2}};

    if (CheckCollisionBoxes(playerBoxY, blockBox)) {
      // If we are falling and hit top of block
      if (velocity.y < 0 &&
          originalPos.y >= block.position.y + block.size.y / 2) {
        collisionY = true;
        floorHeight =
            block.position.y + block.size.y / 2 + 2.0f; // Stand on top
        break;
      }
      // Compute ceiling collision if needed
    }
  }

  if (collisionY) {
    position.y = floorHeight;
    velocity.y = 0;
    isGrounded = true;
  } else {
    position.y = nextPos.y;
    // Normal Floor Check (Hardcoded floor at -0.5 height, so y=2.0 is standing)
    if (position.y <= 2.0f) {
      position.y = 2.0f;
      velocity.y = 0;
      isGrounded = true;
    } else {
      isGrounded = false;
    }
  }

  // Arena Boundary Check
  const float ARENA_LIMIT =
      90.0f; // Sized for 200.0f arena (100 radius - 10 cushion)
  if (position.x > ARENA_LIMIT)
    position.x = ARENA_LIMIT;
  if (position.x < -ARENA_LIMIT)
    position.x = -ARENA_LIMIT;
  if (position.z > ARENA_LIMIT)
    position.z = ARENA_LIMIT;
  if (position.z < -ARENA_LIMIT)
    position.z = -ARENA_LIMIT;

  // Update Camera
  camera.position = position;
  camera.target = Vector3Add(camera.position, forward);

  // Screen Shake
  if (trauma > 0) {
    trauma -= dt;
    if (trauma < 0)
      trauma = 0;

    float shake = trauma * trauma * trauma; // Cubic falloff
    camera.target.x += (GetRandomValue(-100, 100) / 1000.0f) * shake;
    camera.target.y += (GetRandomValue(-100, 100) / 1000.0f) * shake;
    camera.target.z += (GetRandomValue(-100, 100) / 1000.0f) * shake;
  }

  if (damageFlash > 0) {
    damageFlash -= dt * 2.0f;
    if (damageFlash < 0)
      damageFlash = 0;
  }
}

void Player::AddTrauma(float amount) {
  trauma += amount;
  if (trauma > 1.0f)
    trauma = 1.0f;
}

void Player::TakeDamage(int amount) {
  health -= amount;
  AddTrauma(0.5f); // Hurt effect
  damageFlash = 1.0f;
}

void Player::Respawn() {
  health = 100;
  position = (Vector3){(float)GetRandomValue(-40, 40), 5.0f,
                       (float)GetRandomValue(-40, 40)};
  camera.position = position;
}

void Player::Draw() {
  // Draw player body - HIGH POLY Smooth Robot
  Vector3 pos = position;
  float scale = 1.0f;

  // Torso (Main Body) - Cylinder for smooth rounded look
  // DrawCylinder(pos, radiusTop, radiusBottom, height, slices, color)
  DrawCylinder((Vector3){pos.x, pos.y - 0.3f, pos.z}, 0.5f * scale,
               0.4f * scale, 1.4f * scale, 16, (Color){30, 100, 200, 255});
  DrawCylinderWires((Vector3){pos.x, pos.y - 0.3f, pos.z}, 0.5f * scale,
                    0.4f * scale, 1.4f * scale, 16, (Color){10, 50, 150, 255});

  // Head - Sphere for perfect roundness
  DrawSphere((Vector3){pos.x, pos.y + 0.6f, pos.z}, 0.35f * scale,
             (Color){100, 150, 255, 255});

  // Visor (glowing effect) - Flattened Sphere or Capsule? Let's use smaller
  // sphere
  DrawSphere((Vector3){pos.x, pos.y + 0.6f, pos.z + 0.25f}, 0.15f * scale,
             (Color){0, 255, 255, 200});

  // Joints (Shoulders/Hips) - Spheres
  DrawSphere((Vector3){pos.x - 0.6f, pos.y + 0.3f, pos.z}, 0.25f * scale,
             (Color){255, 150, 0, 255}); // L Shoulder
  DrawSphere((Vector3){pos.x + 0.6f, pos.y + 0.3f, pos.z}, 0.25f * scale,
             (Color){255, 150, 0, 255}); // R Shoulder
  DrawSphere((Vector3){pos.x - 0.3f, pos.y - 1.1f, pos.z}, 0.25f * scale,
             (Color){40, 40, 45, 255}); // L Hip
  DrawSphere((Vector3){pos.x + 0.3f, pos.y - 1.1f, pos.z}, 0.25f * scale,
             (Color){40, 40, 45, 255}); // R Hip

  // Limbs - Cylinders
  // Legs
  DrawCylinder((Vector3){pos.x - 0.3f, pos.y - 1.8f, pos.z}, 0.15f * scale,
               0.12f * scale, 1.2f * scale, 12, (Color){60, 60, 70, 255});
  DrawCylinder((Vector3){pos.x + 0.3f, pos.y - 1.8f, pos.z}, 0.15f * scale,
               0.12f * scale, 1.2f * scale, 12, (Color){60, 60, 70, 255});

  // Arms
  DrawCylinder((Vector3){pos.x - 0.8f, pos.y - 0.2f, pos.z}, 0.12f * scale,
               0.1f * scale, 1.1f * scale, 12, (Color){50, 120, 220, 255});
  DrawCylinder((Vector3){pos.x + 0.8f, pos.y - 0.2f, pos.z}, 0.12f * scale,
               0.1f * scale, 1.1f * scale, 12, (Color){50, 120, 220, 255});

  // Feet - Flattened Spheres (using Cylinder with same top/bottom radius and
  // low height)
  DrawCylinder((Vector3){pos.x - 0.3f, pos.y - 2.45f, pos.z + 0.1f},
               0.25f * scale, 0.3f * scale, 0.3f * scale, 12,
               (Color){40, 40, 45, 255});
  DrawCylinder((Vector3){pos.x + 0.3f, pos.y - 2.45f, pos.z + 0.1f},
               0.25f * scale, 0.3f * scale, 0.3f * scale, 12,
               (Color){40, 40, 45, 255});
}

void Player::DrawWeapon() {
  float bobOffsetX = sinf(gunBobTimer) * 0.03f;
  float bobOffsetY = cosf(gunBobTimer * 2.0f) * 0.02f;

  Vector3 forward = Vector3Subtract(camera.target, camera.position);
  forward = Vector3Normalize(forward);

  Vector3 right = Vector3CrossProduct(forward, (Vector3){0, 1, 0});
  right = Vector3Normalize(right);

  Vector3 up = (Vector3){0, 1, 0};

  // Weapon Position relative to camera
  Vector3 weaponPos = camera.position;
  weaponPos = Vector3Add(weaponPos, Vector3Scale(forward, 0.5f)); // Forward
  weaponPos = Vector3Add(weaponPos, Vector3Scale(right, 0.2f));   // Right
  weaponPos = Vector3Add(weaponPos, Vector3Scale(up, -0.2f));     // Down

  // Apply Bob
  weaponPos = Vector3Add(weaponPos, Vector3Scale(right, bobOffsetX));
  weaponPos = Vector3Add(weaponPos, Vector3Scale(up, bobOffsetY));

  // Draw Weapon Parts
  DrawCube(weaponPos, 0.1f, 0.1f, 0.4f, DARKGRAY); // Barrel

  Vector3 bodyPos = Vector3Add(weaponPos, Vector3Scale(forward, -0.1f));
  bodyPos = Vector3Add(bodyPos, Vector3Scale(up, -0.05f));
  DrawCube(bodyPos, 0.15f, 0.2f, 0.2f, GRAY); // Body
}

void Player::DrawUI() {
  if (damageFlash > 0) {
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                  Fade(RED, damageFlash * 0.5f));
  }

  DrawText("+", GetScreenWidth() / 2 - 5, GetScreenHeight() / 2 - 5, 20, GREEN);

  // Health Bar
  DrawRectangle(10, GetScreenHeight() - 40, 200, 20, RED);
  DrawRectangle(10, GetScreenHeight() - 40, health * 2, 20, GREEN);
  DrawRectangleLines(10, GetScreenHeight() - 40, 200, 20, BLACK);
  DrawText(TextFormat("HP: %d", health), 220, GetScreenHeight() - 40, 20,
           BLACK);
}
