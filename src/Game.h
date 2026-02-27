#ifndef GAME_H
#define GAME_H

#include "Common.h"
#include "Network.h"
#include "NetworkManager.h"
#include "Player.h"
#include "Renderer.h"
#include "ParticleSystem.h"
#include "CharacterModel.h"
#include "raylib.h"
#include <map>
#include <vector>

enum class GameState { MENU, PLAYING, GAME_OVER };

struct Particle {
  Vector3 position;
  Vector3 velocity;
  Color color;
  float life; // Remaining life in seconds
  float size;
};

struct RemotePlayer {
  Vector3 position;
  int deaths;
};

class Game {
public:
  Game();
  void Init();
  void Update();
  void Draw();
  void Shutdown();

  void SwitchToState(GameState newState);

  void Shoot();

private:
  void SpawnExplosion(Vector3 position, Color color);
  void UpdateParticles(float dt);

  Player player;
  std::vector<Block> mapBlocks;
  
  // New advanced systems
  AdvancedRenderer renderer;
  ParticleSystem particleSystem;
  CharacterRenderer characterRenderer;

  NetworkManager network;
  std::map<uint32_t, RemotePlayer> otherPlayers;
  float timeSinceLastPacket;

  GameState currentState;
  Font font;

  // 3D Models
  Model mapModel;
  bool mapModelLoaded;
  Texture2D wallTexture;
  Model wallModel;
  bool wallModelReady;

  Model characterModel;
  bool characterModelLoaded;

  // Demo / Training
  std::vector<RemotePlayer> demoTargets;
  std::vector<CharacterModel> demoCharacters;
};

#endif
