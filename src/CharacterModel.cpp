#include "CharacterModel.h"
#include "raymath.h"

CharacterRenderer::CharacterRenderer() {}

CharacterRenderer::~CharacterRenderer() {}

CharacterModel CharacterRenderer::CreateCharacter(Vector3 position,
                                                   Color teamColor,
                                                   CharacterClass charClass) {
  CharacterModel character;
  character.position = position;
  character.teamColor = teamColor;
  character.characterClass = charClass;
  character.isAlive = true;

  // Set scale based on class
  switch (charClass) {
  case CharacterClass::LIGHT:
    character.scale = 0.8f;
    break;
  case CharacterClass::MEDIUM:
    character.scale = 1.0f;
    break;
  case CharacterClass::HEAVY:
    character.scale = 1.3f;
    break;
  }

  character.rotationY = 0.0f;

  // Calculate body part positions relative to character
  character.torsoPos = position;
  character.headPos = Vector3Add(position, (Vector3){0, 0.8f * character.scale, 0});
  character.leftArmPos =
      Vector3Add(position, (Vector3){-0.6f * character.scale, 0.3f, 0});
  character.rightArmPos =
      Vector3Add(position, (Vector3){0.6f * character.scale, 0.3f, 0});
  character.leftLegPos =
      Vector3Add(position, (Vector3){-0.25f * character.scale, -0.8f, 0});
  character.rightLegPos =
      Vector3Add(position, (Vector3){0.25f * character.scale, -0.8f, 0});

  return character;
}

void CharacterRenderer::DrawCharacter(const CharacterModel &character,
                                       bool isTargetDummy) {
  if (!character.isAlive) {
    // Draw ragdoll/death pose
    DrawCube(character.position, 0.1f * character.scale, 1.5f * character.scale,
             0.4f * character.scale, Color{100, 100, 100, 100});
    return;
  }

  DrawEnhancedCharacter(character);

  if (isTargetDummy) {
    // Draw target indicator
    DrawSphere(
        Vector3Add(character.headPos, (Vector3){0, 0.2f * character.scale, 0}),
        0.1f * character.scale, YELLOW);
  }
}

void CharacterRenderer::DrawEnhancedCharacter(const CharacterModel &character) {
  float s = character.scale;
  Color bodyColor = character.teamColor;
  Color accentColor = (character.teamColor.r > 200)
                          ? (Color){0, 0, 255, 255}  // Blue accent for red team
                          : (Color){255, 0, 0, 255}; // Red accent for blue team

  // Torso - Armored/Cybernetic suit
  DrawCylinder(character.torsoPos, 0.4f * s, 0.35f * s, 1.4f * s, 16,
               bodyColor);
  DrawCylinderWires(character.torsoPos, 0.4f * s, 0.35f * s, 1.4f * s, 16,
                    (Color){200, 200, 200, 150});

  // Torso armor plates
  DrawCube(Vector3Add(character.torsoPos, (Vector3){0.45f * s + 0.05f, 0, 0}),
           0.1f * s, 1.4f * s, 0.4f * s, accentColor);
  DrawCube(Vector3Add(character.torsoPos, (Vector3){-(0.45f * s + 0.05f), 0, 0}),
           0.1f * s, 1.4f * s, 0.4f * s, accentColor);

  // Head - Helmet design
  DrawSphere(character.headPos, 0.35f * s,
             (Color){160, 160, 160, 255}); // Metallic helmet
  DrawSphereWires(character.headPos, 0.35f * s, 8, 8,
                  (Color){100, 100, 100, 200});

  // Visor - Glowing
  Vector3 visorPos = Vector3Add(character.headPos, (Vector3){0, 0, 0.25f * s});
  DrawSphere(visorPos, 0.15f * s, accentColor);
  DrawSphereWires(visorPos, 0.15f * s, 6, 6, (Color){255, 255, 255, 200});

  // Eyes - Additional detail
  Color eyeGlow = accentColor;
  eyeGlow.a = 200;
  DrawSphere(Vector3Add(visorPos, (Vector3){-0.08f * s, 0.05f * s, 0.05f * s}),
             0.05f * s, eyeGlow);
  DrawSphere(Vector3Add(visorPos, (Vector3){0.08f * s, 0.05f * s, 0.05f * s}),
             0.05f * s, eyeGlow);

  // Arms - Armor
  DrawCylinder(character.leftArmPos, 0.12f * s, 0.1f * s, 1.1f * s, 12,
               bodyColor);
  DrawCylinder(character.rightArmPos, 0.12f * s, 0.1f * s, 1.1f * s, 12,
               bodyColor);

  // Shoulder armor
  DrawSphere(Vector3Add(character.leftArmPos, (Vector3){0, 0.6f * s, 0}),
             0.2f * s, accentColor);
  DrawSphere(Vector3Add(character.rightArmPos, (Vector3){0, 0.6f * s, 0}),
             0.2f * s, accentColor);

  // Legs - Boots and armor
  DrawCylinder(character.leftLegPos, 0.15f * s, 0.12f * s, 1.2f * s, 12,
               (Color){50, 50, 50, 255}); // Dark legs
  DrawCylinder(character.rightLegPos, 0.15f * s, 0.12f * s, 1.2f * s, 12,
               (Color){50, 50, 50, 255});

  // Boots
  DrawCube(Vector3Add(character.leftLegPos, (Vector3){0, -0.7f * s, 0}),
           0.2f * s, 0.3f * s, 0.3f * s, (Color){30, 30, 30, 255});
  DrawCube(Vector3Add(character.rightLegPos, (Vector3){0, -0.7f * s, 0}),
           0.2f * s, 0.3f * s, 0.3f * s, (Color){30, 30, 30, 255});

  // Weapon - Held in right hand
  DrawWeapon(character.rightArmPos, bodyColor);
}

void CharacterRenderer::DrawArmorPlates(const CharacterModel &character) {
  // Knee armor
  float s = character.scale;
  Color armorColor = (character.teamColor.r > 200) ? BLUE : RED;

  DrawCube(Vector3Add(character.leftLegPos, (Vector3){0, -0.2f * s, 0}),
           0.25f * s, 0.15f * s, 0.35f * s, armorColor);
  DrawCube(Vector3Add(character.rightLegPos, (Vector3){0, -0.2f * s, 0}),
           0.25f * s, 0.15f * s, 0.35f * s, armorColor);
}

void CharacterRenderer::DrawVisor(const CharacterModel &character,
                                   bool glowing) {
  float s = character.scale;
  Color visorGlow = glowing ? YELLOW : (Color){0, 255, 200, 255};
  Vector3 visorPos = Vector3Add(character.headPos, (Vector3){0, 0, 0.25f * s});
  DrawSphere(visorPos, 0.15f * s, visorGlow);
}

void CharacterRenderer::DrawWeapon(const Vector3 &position, const Color &color) {
  // Simple rifle design
  Vector3 barrelPos = Vector3Add(position, (Vector3){0.3f, -0.1f, 0});
  Vector3 stockPos = Vector3Add(position, (Vector3){-0.2f, 0, 0});

  // Gun body
  DrawCube(Vector3Add(position, (Vector3){0.05f, -0.05f, 0})), 0.4f, 0.08f, 0.08f,
           (Color){80, 80, 80, 255});

  // Barrel
  DrawCylinder(barrelPos, 0.04f, 0.035f, 0.3f, 8, (Color){40, 40, 40, 255});

  // Stock
  DrawCube(stockPos, 0.2f, 0.06f, 0.08f, (Color){100, 100, 100, 255});

  // Scope/Sight
  DrawCube(Vector3Add(position, (Vector3){0.05f, 0.1f, 0})), 0.1f, 0.05f, 0.05f,
           (Color){120, 120, 120, 255});

  // Muzzle glow
  DrawSphere(barrelPos, 0.05f, (Color){255, 100, 0, 100});
}

void CharacterRenderer::DrawCharacterThirdPerson(
    const CharacterModel &character) {
  DrawCharacter(character, false);
}

void CharacterRenderer::DrawCharacterFirstPerson() {
  // Draw weapon in first-person view
  Vector3 weaponPos = (Vector3){0.3f, -0.3f, -0.5f};
  DrawWeapon(weaponPos, (Color){100, 100, 100, 255});
}

void CharacterRenderer::DrawBasicCharacter(const CharacterModel &character,
                                            bool isTargetDummy) {
  // Fallback to simple cylindrical character
  float s = character.scale;
  Color bodyColor = character.teamColor;

  // Torso
  DrawCylinder(character.torsoPos, 0.5f * s, 0.4f * s, 1.4f * s, 16,
               bodyColor);
  DrawCylinderWires(character.torsoPos, 0.5f * s, 0.4f * s, 1.4f * s, 16,
                    WHITE);

  // Head
  DrawSphere(character.headPos, 0.35f * s, (Color){220, 220, 220, 255});

  // Visor
  Vector3 visorPos = Vector3Add(character.headPos, (Vector3){0, 0, 0.25f * s});
  Color visorColor = isTargetDummy ? YELLOW : (Color){0, 255, 200, 255};
  DrawSphere(visorPos, 0.15f * s, visorColor);

  // Limbs
  DrawCylinder(character.leftLegPos, 0.15f * s, 0.12f * s, 1.2f * s, 12,
               DARKGRAY);
  DrawCylinder(character.rightLegPos, 0.15f * s, 0.12f * s, 1.2f * s, 12,
               DARKGRAY);
  DrawCylinder(character.leftArmPos, 0.12f * s, 0.1f * s, 1.1f * s, 12,
               bodyColor);
  DrawCylinder(character.rightArmPos, 0.12f * s, 0.1f * s, 1.1f * s, 12,
               bodyColor);
}
