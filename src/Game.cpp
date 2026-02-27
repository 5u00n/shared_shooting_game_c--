#include "Game.h"
#include "raymath.h"

// Particle struct is defined in Game.h

// particles vector is a member of Game class, so we don't need a global one
// here.

Game::Game() {}

void Game::Init() {
  // Initialize new rendering systems
  renderer.Init();
  particleSystem.Clear();
  
  // --- Cyber Arena Map Generation ---
  mapBlocks.clear();

  // Floor
  mapBlocks.push_back({(Vector3){0.0f, -0.5f, 0.0f},
                       (Vector3){100.0f, 1.0f, 100.0f}, DARKGRAY, false});

  // --- Generate Textures ---
  Image gridImage = GenImageChecked(256, 256, 32, 32, DARKGRAY, BLACK);
  wallTexture = LoadTextureFromImage(gridImage);
  UnloadImage(gridImage);

  Mesh cubeMesh = GenMeshCube(1.0f, 1.0f, 1.0f);
  wallModel = LoadModelFromMesh(cubeMesh);
  wallModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = wallTexture;
  wallModelReady = true;

  // Outer Walls
  float arenaSize = 200.0f;
  float wallHeight = 20.0f;
  Color neonBlue = (Color){0, 121, 241, 255};
  Color neonOrange = (Color){255, 161, 0, 255};

  // N/S/E/W Walls
  // N/S/E/W Walls (Invisible - don't add to mapBlocks for rendering, but we
  // need them for collision if we used mapBlocks for collision) Actually, we
  // use mapBlocks for collision in Shoot(). Player collision is hardcoded in
  // Player.cpp (ARENA_LIMIT). So we can just NOT add them to mapBlocks if we
  // want them invisible? Wait, if we don't add them, bullets fly through? Let's
  // add them but mark them as "invisible" in the struct? Struct has no
  // invisible flag. User asked for "invisible wall". Let's add them but we will
  // filter them out during Draw(). We can use a trick: Set alpha to 0? Or just
  // skip in Draw loop. The struct Block has `bool isNeon`. Let's assume size.y
  // > 10 is invisible wall? No that's hacky. Let's just NOT add them to visual
  // mapBlocks if we don't want to see them even in wireframe? But User said
  // "keep it but invisible". Let's add to mapBlocks but in Draw() we will skip
  // drawing them if they match boundary coords? Better: Add a `bool invisible`
  // to Block struct. But I can't change struct easily without recompile of
  // everything using it. Let's just NOT DRAW them. The Player.cpp handles
  // player containment. Shoot() handles bullet collision. If we want bullets to
  // hit invisible wall, we need them in mapBlocks. So I will add them, but in
  // Draw, I will check if they are the outer walls and skip.

  // Actually, simplest way: Just don't add them to mapBlocks, and let Player
  // limit handle containment. But then bullets go forever. Let's add them.

  mapBlocks.push_back({(Vector3){0.0f, wallHeight / 2, arenaSize / 2},
                       (Vector3){arenaSize, wallHeight, 2.0f}, neonBlue, true});
  mapBlocks.push_back({(Vector3){0.0f, wallHeight / 2, -arenaSize / 2},
                       (Vector3){arenaSize, wallHeight, 2.0f}, neonBlue, true});
  mapBlocks.push_back({(Vector3){arenaSize / 2, wallHeight / 2, 0.0f},
                       (Vector3){2.0f, wallHeight, arenaSize}, neonOrange,
                       true});
  mapBlocks.push_back({(Vector3){-arenaSize / 2, wallHeight / 2, 0.0f},
                       (Vector3){2.0f, wallHeight, arenaSize}, neonOrange,
                       true});

  // Pillars / Cover
  // Procedural Buildings / City
  for (int i = 0; i < 40; i++) {
    float x = (float)GetRandomValue(-(int)arenaSize / 2 + 10,
                                    (int)arenaSize / 2 - 10);
    float z = (float)GetRandomValue(-(int)arenaSize / 2 + 10,
                                    (int)arenaSize / 2 - 10);

    // Don't spawn too close to center (spawn area)
    if (abs(x) < 20 && abs(z) < 20)
      continue;

    float w = (float)GetRandomValue(5, 15);
    float h = (float)GetRandomValue(10, 40); // Tall buildings
    float d = (float)GetRandomValue(5, 15);

    Color buildingColor = DARKGRAY;
    if (GetRandomValue(0, 10) > 8)
      buildingColor = (Color){20, 20, 20, 255}; // Darker

    mapBlocks.push_back(
        {(Vector3){x, h / 2, z}, (Vector3){w, h, d}, buildingColor, false});

    // Add some neon trim to some buildings?
    if (GetRandomValue(0, 100) > 70) {
      mapBlocks.push_back({(Vector3){x, h - 1, z},
                           (Vector3){w + 0.2f, 0.5f, d + 0.2f}, neonOrange,
                           true});
    }
  }

  // Central Structure
  mapBlocks.push_back({(Vector3){0.0f, 1.5f, 0.0f}, (Vector3){8.0f, 3.0f, 8.0f},
                       DARKGRAY, false});
  mapBlocks.push_back({(Vector3){0.0f, 4.0f, 0.0f}, (Vector3){4.0f, 8.0f, 4.0f},
                       neonBlue, true});

  currentState = GameState::MENU;
  font = GetFontDefault(); // Replace with custom font if requested later

  // Initialize Client
  if (network.InitClient("127.0.0.1", SERVER_PORT)) {
    // Send initial connect? Or just start sending state.
    // A simple connect packet might be good to register immediately.
    PacketConnect pkt;
    pkt.header.type = PacketType::CONNECT;
    pkt.header.playerId = 0; // Unknown
    network.Send(&pkt, sizeof(pkt));
  }

  timeSinceLastPacket = 0.0f;

  // Load Models
  mapModel = LoadModel("assets/map.glb");
  mapModelLoaded = mapModel.meshCount > 0;
  characterModel = LoadModel("assets/character.glb");
  characterModelLoaded = characterModel.meshCount > 0;

  // Spawn Demo Targets (Just one for now)
  demoTargets.clear();
  demoTargets.push_back({(Vector3){0, 2, -10}, 0}); // In front of spawn
  demoTargets.push_back({(Vector3){10, 2, 0}, 0});
  demoTargets.push_back({(Vector3){-10, 2, 0}, 0});
}

void Game::Update() {
  if (currentState == GameState::MENU) {
    if (IsKeyPressed(KEY_ENTER)) {
      SwitchToState(GameState::PLAYING);
    }
    // Allow player to move/look around in menu (Demo Mode)
    float dt = GetFrameTime();
    player.Update(dt, mapBlocks);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      player.AddTrauma(0.5f);
      Shoot();
    }

    UpdateParticles(dt);
    return;
  }

  float dt = GetFrameTime();
  player.Update(dt, mapBlocks);

  if (IsKeyPressed(KEY_ESCAPE)) {
    SwitchToState(GameState::MENU);
  }

  if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    player.AddTrauma(0.5f);
    Shoot();
  }

  UpdateParticles(dt);

  // Networking
  timeSinceLastPacket += dt;
  if (timeSinceLastPacket > 0.05f) { // 20 PPS
    PacketPlayerState pkt;
    pkt.header.type = PacketType::PLAYER_STATE;
    pkt.header.playerId = 0; // Server will assign/ignore for now
    pkt.position = player.GetPosition();
    pkt.deaths = player.deaths; // Send our death count
    network.Send(&pkt, sizeof(pkt));
    timeSinceLastPacket = 0.0f;
  }

  // Receive
  uint8_t buffer[MAX_PACKET_SIZE];
  sockaddr_in sender;
  while (true) {
    int bytes = network.Receive(buffer, MAX_PACKET_SIZE, sender);
    if (bytes <= 0)
      break;

    PacketHeader *header = (PacketHeader *)buffer;
    if (header->type == PacketType::PLAYER_STATE) {
      PacketPlayerState *state = (PacketPlayerState *)buffer;
      // Don't process our own echo if server echoes everything (server should
      // filter, but checks here connect us) But we don't know our ID yet. For
      // now, accept all non-zero IDs as others?
      if (state->header.playerId != 0) {
        otherPlayers[state->header.playerId].position = state->position;
        otherPlayers[state->header.playerId].deaths = state->deaths;
      }
    } else if (header->type == PacketType::SHOOT) {
      PacketShoot *shoot = (PacketShoot *)buffer;
      SpawnExplosion(shoot->origin, RED); // Enemy shoot

      // Check if we were hit
      Ray shotRay;
      shotRay.position = shoot->origin;
      shotRay.direction = shoot->direction;

      BoundingBox myBox = {(Vector3){player.GetPosition().x - 0.5f,
                                     player.GetPosition().y - 1.0f,
                                     player.GetPosition().z - 0.5f},
                           (Vector3){player.GetPosition().x + 0.5f,
                                     player.GetPosition().y + 1.0f,
                                     player.GetPosition().z + 0.5f}};

      RayCollision hit = GetRayCollisionBox(shotRay, myBox);
      if (hit.hit) {
        player.TakeDamage(10);
        if (player.IsDead()) {
          player.Respawn();
        }
      }
      // Maybe add sound?
    }
  }
}

void Game::Shoot() {
  Camera3D cam = player.GetCamera();
  Ray ray = {0};
  ray.position = cam.position;

  // Calculate forward vector manually since GetCameraForward might be missing
  Vector3 forward = Vector3Subtract(cam.target, cam.position);
  forward = Vector3Normalize(forward);
  ray.direction = forward;

  RayCollision collision = {0};
  collision.distance = 1000.0f; // Max range
  collision.hit = false;

  // Check collision with map blocks
  // Note: Iterating all blocks is fine for < 1000 blocks. For optimization,
  // use octree later.
  for (const auto &block : mapBlocks) {
    BoundingBox box = {(Vector3){block.position.x - block.size.x / 2,
                                 block.position.y - block.size.y / 2,
                                 block.position.z - block.size.z / 2},
                       (Vector3){block.position.x + block.size.x / 2,
                                 block.position.y + block.size.y / 2,
                                 block.position.z + block.size.z / 2}};

    RayCollision boxHit = GetRayCollisionBox(ray, box);
    if (boxHit.hit && boxHit.distance < collision.distance) {
      collision = boxHit;
    }
  }

  // Muzzle flash effect
  particleSystem.SpawnMuzzleFlash(ray.position, ray.direction);

  if (collision.hit) {
    // Explosion and spark effects
    particleSystem.SpawnExplosion(collision.point, ORANGE);
    particleSystem.SpawnNeonGlow(collision.point, (Color){255, 100, 0, 255}, 15);

    PacketShoot pkt;
    pkt.header.type = PacketType::SHOOT;
    pkt.header.playerId = 0;
    pkt.origin = ray.position;
    pkt.direction = ray.direction;

    network.Send(&pkt, sizeof(pkt));
  }
}

void Game::SpawnExplosion(Vector3 position, Color color) {
  // Use advanced particle system
  particleSystem.SpawnExplosion(position, 30);
  particleSystem.SpawnSmoke(position, 15);
  particleSystem.SpawnNeonGlow(position, (Color){0, 200, 255, 255}, 20);
}

void Game::UpdateParticles(float dt) {
  // Use advanced particle system
  particleSystem.Update(dt);
}

void Game::Draw() {
  BeginDrawing();
  ClearBackground((Color){10, 10, 20, 255}); // Dark space background

  if (currentState == GameState::MENU) {
    // Render 3D World in Background
    BeginMode3D(player.GetCamera());

    // Add ambient lighting with multiple light sources
    renderer.BeginLighting();
    renderer.AddPointLight((Vector3){50, 50, 50}, (Vector3){1.0f, 1.0f, 0.9f}, 2.0f, 100.0f);
    renderer.AddPointLight((Vector3){-50, 40, -50}, (Vector3){0.0f, 0.8f, 1.0f}, 1.5f, 80.0f);
    renderer.EndLighting();

    // Draw Map blocks with enhanced colors and neon accents
    for (const auto &block : mapBlocks) {
      if (block.size.y == 20.0f && block.isNeon)
        continue; // Invisible walls

      // Enhanced color for neon elements
      Color drawColor = block.color;
      if (block.isNeon) {
        // Make neon brighter
        drawColor.r = (drawColor.r * 150) / 100;
        drawColor.g = (drawColor.g * 150) / 100;
        drawColor.b = (drawColor.b * 150) / 100;
      }

      DrawCube(block.position, block.size.x, block.size.y, block.size.z, drawColor);

      if (block.isNeon) {
        // Bright wireframe for neon elements
        DrawCubeWires(block.position, block.size.x, block.size.y, block.size.z, WHITE);
      }
    }

    // Draw Grid
    DrawGrid(100, 1.0f);

    // Draw Demo Targets with enhanced character models
    for (size_t i = 0; i < demoTargets.size(); i++) {
      CharacterModel dummyChar = characterRenderer.CreateCharacter(
          demoTargets[i].position, RED, CharacterClass::MEDIUM);
      characterRenderer.DrawCharacter(dummyChar, true);
    }

    // Draw Player Weapon
    player.DrawWeapon();

    // Draw particles
    particleSystem.Draw();

    EndMode3D();

    // Glowing Menu UI Overlay
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                  (Color){0, 0, 0, 120}); // More opaque background
    
    // Neon-style title
    DrawText("VOXEL ARENA", 260, 150, 100, (Color){0, 255, 200, 255});
    DrawRectangleLines(260, 150, 760, 110, (Color){0, 255, 200, 200});
    
    DrawText("DEMO MODE", 330, 200, 40, (Color){255, 100, 200, 255});
    DrawText("PRESS ENTER TO JOIN MULTIPLAYER", 200, 350, 32, (Color){100, 200, 255, 255});
    DrawText("WASD to Move, Space to Jump, Click to Shoot", 150, 400, 24, LIGHTGRAY);
    DrawText("Tab for Scoreboard", 450, 500, 20, GRAY);

    // Animated crosshair
    float crosshairPulse = 10.0f + 5.0f * sinf(GetTime() * 3.0f);
    DrawCircleLines(GetScreenWidth() / 2, GetScreenHeight() / 2, crosshairPulse, (Color){0, 255, 100, 200});
    DrawLine(GetScreenWidth() / 2 - 20, GetScreenHeight() / 2, GetScreenWidth() / 2 + 20, GetScreenHeight() / 2, (Color){0, 255, 100, 150});
    DrawLine(GetScreenWidth() / 2, GetScreenHeight() / 2 - 20, GetScreenWidth() / 2, GetScreenHeight() / 2 + 20, (Color){0, 255, 100, 150});

  } else if (currentState == GameState::PLAYING) {
    BeginMode3D(player.GetCamera());

    // Advanced Lighting with multiple point lights
    renderer.BeginLighting();
    renderer.AddPointLight((Vector3){0, 30, 0}, (Vector3){0.8f, 0.8f, 1.0f}, 2.5f, 150.0f);
    renderer.AddPointLight((Vector3){50, 20, 50}, (Vector3){1.0f, 0.6f, 0.0f}, 1.5f, 100.0f);
    renderer.AddPointLight((Vector3){-50, 20, -50}, (Vector3){0.0f, 1.0f, 0.8f}, 1.5f, 100.0f);
    renderer.EndLighting();

    // Draw Map with enhanced visuals
    for (const auto &block : mapBlocks) {
      // Skip invisible boundary walls
      if (block.size.y == 20.0f && block.isNeon)
        continue;

      Color blockColor = block.color;
      
      // Enhance neon elements with brightness
      if (block.isNeon) {
        blockColor.r = (blockColor.r * 180) / 100;
        blockColor.g = (blockColor.g * 180) / 100;
        blockColor.b = (blockColor.b * 180) / 100;
      }

      DrawCube(block.position, block.size.x, block.size.y, block.size.z, blockColor);

      if (block.isNeon) {
        DrawCubeWires(block.position, block.size.x, block.size.y, block.size.z, WHITE);
      }
    }

    // Floor Grid for depth perception
    DrawGrid(100, 1.0f);

    // Draw Other Players with enhanced character models
    for (const auto &pair : otherPlayers) {
      Color teamColor = (pair.first % 2 == 0) ? BLUE : RED;
      CharacterModel otherChar = characterRenderer.CreateCharacter(
          pair.second.position, teamColor, CharacterClass::MEDIUM);
      characterRenderer.DrawCharacter(otherChar, false);
    }

    // Draw Particles
    particleSystem.Draw();

    // Draw Player self
    player.Draw();
    player.DrawWeapon();

    EndMode3D();

    // HUD and UI
    player.DrawUI();

    // Advanced Crosshair with reticle
    int screenW = GetScreenWidth();
    int screenH = GetScreenHeight();
    
    DrawCircleLines(screenW / 2, screenH / 2, 12, (Color){0, 255, 100, 200});
    DrawLine(screenW / 2 - 25, screenH / 2, screenW / 2 - 15, screenH / 2, (Color){0, 255, 100, 255});
    DrawLine(screenW / 2 + 25, screenH / 2, screenW / 2 + 15, screenH / 2, (Color){0, 255, 100, 255});
    DrawLine(screenW / 2, screenH / 2 - 25, screenW / 2, screenH / 2 - 15, (Color){0, 255, 100, 255});
    DrawLine(screenW / 2, screenH / 2 + 25, screenW / 2, screenH / 2 + 15, (Color){0, 255, 100, 255});

    // Health indicator
    int healthBarWidth = 200;
    int healthBarHeight = 20;
    int healthX = 20;
    int healthY = screenH - 50;
    
    DrawRectangleLines(healthX, healthY, healthBarWidth, healthBarHeight, WHITE);
    int healthWidth = (player.GetHealth() * healthBarWidth) / 100;
    Color healthColor = (player.GetHealth() > 50) ? GREEN : ((player.GetHealth() > 25) ? YELLOW : RED);
    DrawRectangle(healthX + 2, healthY + 2, healthWidth - 4, healthBarHeight - 4, healthColor);
    DrawText(TextFormat("HEALTH: %d", player.GetHealth()), healthX, healthY - 25, 16, WHITE);

    // SCOREBOARD
    if (IsKeyDown(KEY_TAB)) {
      int boardX = 100;
      int boardY = 100;
      int boardW = GetScreenWidth() - 200;
      int boardH = GetScreenHeight() - 200;
      
      DrawRectangle(boardX, boardY, boardW, boardH, (Color){0, 0, 0, 220});
      DrawRectangleLines(boardX, boardY, boardW, boardH, (Color){0, 255, 200, 255});
      
      DrawText("SCOREBOARD", boardX + 20, boardY + 20, 30, (Color){0, 255, 200, 255});

      int y = boardY + 70;
      DrawText("PLAYER", boardX + 30, y, 20, YELLOW);
      DrawText("DEATHS", boardX + boardW - 150, y, 20, YELLOW);
      y += 40;

      // Draw Self
      DrawText("YOU", boardX + 30, y, 20, GREEN);
      DrawText(TextFormat("%d", player.deaths), boardX + boardW - 140, y, 20, WHITE);
      y += 35;

      // Draw Others
      for (const auto &pair : otherPlayers) {
        DrawText(TextFormat("Player %d", pair.first), boardX + 30, y, 20, WHITE);
        DrawText(TextFormat("%d", pair.second.deaths), boardX + boardW - 140, y, 20, WHITE);
        y += 35;
      }
    }

    DrawFPS(10, 10);
  }

  EndDrawing();
}

void Game::SwitchToState(GameState newState) {
  currentState = newState;
  if (newState == GameState::PLAYING) {
    DisableCursor();
    player.Respawn();
  } else {
    EnableCursor();
  }
}

void Game::Shutdown() {
  renderer.Shutdown();
  particleSystem.Clear();
  
  if (mapModelLoaded)
    UnloadModel(mapModel);
  if (wallModelReady) {
    UnloadModel(wallModel);
    UnloadTexture(wallTexture);
  }
  if (characterModelLoaded)
    UnloadModel(characterModel);
}
