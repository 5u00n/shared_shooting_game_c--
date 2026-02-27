#ifndef PARTICLE_SYSTEM_H
#define PARTICLE_SYSTEM_H

#include "raylib.h"
#include <vector>

enum class ParticleType {
  EXPLOSION,
  SPARK,
  SMOKE,
  BLOOD,
  ENERGY,
  MUZZLE_FLASH,
  NEON_GLOW
};

struct AdvancedParticle {
  Vector3 position;
  Vector3 velocity;
  Vector3 acceleration;
  Color color;
  Color endColor;
  float life;
  float maxLife;
  float size;
  float maxSize;
  float rotation;
  float angularVelocity;
  ParticleType type;
  bool useGravity;
};

class ParticleSystem {
public:
  ParticleSystem();
  ~ParticleSystem();

  void Update(float dt);
  void Draw();

  void SpawnExplosion(Vector3 position, int count = 30);
  void SpawnMuzzleFlash(Vector3 position, Vector3 direction);
  void SpawnSmoke(Vector3 position, int count = 15);
  void SpawnNeonGlow(Vector3 position, Color color, int count = 20);
  void SpawnBloodSpatter(Vector3 position, Vector3 direction);
  void SpawnEnergyWave(Vector3 position, Color color);

  void Clear() { particles.clear(); }

  int GetParticleCount() const { return particles.size(); }

private:
  std::vector<AdvancedParticle> particles;

  void AddParticle(const AdvancedParticle &p) { particles.push_back(p); }
};

#endif
