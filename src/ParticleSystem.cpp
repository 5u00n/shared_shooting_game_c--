#include "ParticleSystem.h"
#include "raymath.h"

ParticleSystem::ParticleSystem() {}

ParticleSystem::~ParticleSystem() { particles.clear(); }

void ParticleSystem::Update(float dt) {
  for (auto it = particles.begin(); it != particles.end();) {
    // Update life
    it->life -= dt;

    // Apply velocity
    it->position = Vector3Add(it->position, Vector3Scale(it->velocity, dt));

    // Apply acceleration
    it->velocity = Vector3Add(it->velocity, Vector3Scale(it->acceleration, dt));

    // Apply gravity if enabled
    if (it->useGravity) {
      it->velocity.y -= 9.8f * dt;
    }

    // Update size
    if (it->maxLife > 0) {
      float life_ratio = it->life / it->maxLife;
      it->size = it->maxSize * life_ratio;

      // Fade color
      it->color.a = (unsigned char)(255.0f * life_ratio);
    }

    // Update rotation
    it->rotation += it->angularVelocity * dt;

    // Remove dead particles
    if (it->life <= 0) {
      it = particles.erase(it);
    } else {
      ++it;
    }
  }
}

void ParticleSystem::Draw() {
  for (const auto &p : particles) {
    switch (p.type) {
    case ParticleType::EXPLOSION:
    case ParticleType::SPARK:
    case ParticleType::SMOKE:
    case ParticleType::ENERGY:
      DrawCube(p.position, p.size, p.size, p.size, p.color);
      break;
    case ParticleType::MUZZLE_FLASH:
      DrawSphere(p.position, p.size, p.color);
      break;
    case ParticleType::NEON_GLOW:
      DrawSphere(p.position, p.size, p.color);
      break;
    case ParticleType::BLOOD:
      DrawCube(p.position, p.size * 0.5f, p.size * 0.5f, p.size * 0.5f,
               p.color);
      break;
    }
  }
}

void ParticleSystem::SpawnExplosion(Vector3 position, int count) {
  for (int i = 0; i < count; i++) {
    AdvancedParticle p;
    p.position = position;
    p.velocity = (Vector3){
        (float)GetRandomValue(-100, 100) / 10.0f,
        (float)GetRandomValue(-100, 100) / 10.0f,
        (float)GetRandomValue(-100, 100) / 10.0f,
    };
    p.acceleration = Vector3Zero();

    // Color variation: Orange to yellow to red
    if (i % 3 == 0) {
      p.color = (Color){255, 200, 0, 255};    // Bright yellow
      p.endColor = (Color){255, 100, 0, 0};
    } else if (i % 3 == 1) {
      p.color = (Color){255, 100, 0, 255};    // Orange
      p.endColor = (Color){200, 50, 0, 0};
    } else {
      p.color = (Color){255, 50, 0, 255};     // Red
      p.endColor = (Color){100, 0, 0, 0};
    }

    p.life = 1.0f;
    p.maxLife = 1.0f;
    p.size = 0.4f;
    p.maxSize = 0.4f;
    p.rotation = (float)GetRandomValue(0, 360);
    p.angularVelocity = (float)GetRandomValue(-360, 360);
    p.type = ParticleType::EXPLOSION;
    p.useGravity = true;

    AddParticle(p);
  }
}

void ParticleSystem::SpawnMuzzleFlash(Vector3 position, Vector3 direction) {
  int count = 8;
  for (int i = 0; i < count; i++) {
    AdvancedParticle p;
    p.position = position;
    p.velocity = Vector3Scale(direction, (float)GetRandomValue(50, 150));
    p.velocity.x += (float)GetRandomValue(-30, 30);
    p.velocity.y += (float)GetRandomValue(-30, 30);
    p.velocity.z += (float)GetRandomValue(-30, 30);

    p.color = (Color){255, 255, 200, 255};
    p.endColor = (Color){255, 150, 0, 0};

    p.life = 0.15f;
    p.maxLife = 0.15f;
    p.size = 0.2f;
    p.maxSize = 0.2f;
    p.rotation = (float)GetRandomValue(0, 360);
    p.angularVelocity = (float)GetRandomValue(-720, 720);
    p.type = ParticleType::MUZZLE_FLASH;
    p.useGravity = false;

    AddParticle(p);
  }
}

void ParticleSystem::SpawnSmoke(Vector3 position, int count) {
  for (int i = 0; i < count; i++) {
    AdvancedParticle p;
    p.position = position;
    p.velocity = (Vector3){
        (float)GetRandomValue(-20, 20) / 10.0f,
        (float)GetRandomValue(10, 40) / 10.0f,
        (float)GetRandomValue(-20, 20) / 10.0f,
    };
    p.acceleration = (Vector3){0, 5.0f, 0}; // Drift upward

    p.color = (Color){100, 100, 100, 200};
    p.endColor = (Color){50, 50, 50, 0};

    p.life = 2.0f;
    p.maxLife = 2.0f;
    p.size = 0.5f;
    p.maxSize = 0.5f;
    p.rotation = (float)GetRandomValue(0, 360);
    p.angularVelocity = (float)GetRandomValue(-180, 180);
    p.type = ParticleType::SMOKE;
    p.useGravity = false;

    AddParticle(p);
  }
}

void ParticleSystem::SpawnNeonGlow(Vector3 position, Color color, int count) {
  for (int i = 0; i < count; i++) {
    AdvancedParticle p;
    p.position = position;
    float angle = (float)i / (float)count * 360.0f * DEG2RAD;
    float speed = (float)GetRandomValue(20, 60);
    p.velocity = (Vector3){cosf(angle) * speed, (float)GetRandomValue(-40, 40),
                           sinf(angle) * speed};

    p.color = color;
    p.endColor = Color{color.r / 2, color.g / 2, color.b / 2, 0};

    p.life = 1.5f;
    p.maxLife = 1.5f;
    p.size = 0.3f;
    p.maxSize = 0.3f;
    p.rotation = (float)GetRandomValue(0, 360);
    p.angularVelocity = (float)GetRandomValue(-360, 360);
    p.type = ParticleType::NEON_GLOW;
    p.useGravity = true;

    AddParticle(p);
  }
}

void ParticleSystem::SpawnBloodSpatter(Vector3 position, Vector3 direction) {
  int count = 12;
  for (int i = 0; i < count; i++) {
    AdvancedParticle p;
    p.position = position;
    p.velocity = Vector3Scale(direction, (float)GetRandomValue(30, 80));
    p.velocity.x += (float)GetRandomValue(-30, 30);
    p.velocity.y += (float)GetRandomValue(-30, 30);

    p.color = (Color){200, 20, 20, 200};
    p.endColor = (Color){80, 0, 0, 0};

    p.life = 2.0f;
    p.maxLife = 2.0f;
    p.size = 0.15f;
    p.maxSize = 0.15f;
    p.rotation = (float)GetRandomValue(0, 360);
    p.angularVelocity = (float)GetRandomValue(-360, 360);
    p.type = ParticleType::BLOOD;
    p.useGravity = true;

    AddParticle(p);
  }
}

void ParticleSystem::SpawnEnergyWave(Vector3 position, Color color) {
  int count = 25;
  for (int i = 0; i < count; i++) {
    AdvancedParticle p;
    p.position = position;

    float angle = (float)i / (float)count * 2.0f * 3.14159f;
    float speed = 30.0f;
    p.velocity = (Vector3){cosf(angle) * speed, 0, sinf(angle) * speed};

    p.color = color;
    p.endColor = Color{(unsigned char)(color.r / 2), (unsigned char)(color.g / 2),
                       (unsigned char)(color.b / 2), 0};

    p.life = 1.0f;
    p.maxLife = 1.0f;
    p.size = 0.25f;
    p.maxSize = 0.25f;
    p.rotation = angle * RAD2DEG;
    p.angularVelocity = 0;
    p.type = ParticleType::ENERGY;
    p.useGravity = false;

    AddParticle(p);
  }
}
