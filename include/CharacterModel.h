#ifndef CHARACTER_MODEL_H
#define CHARACTER_MODEL_H

#include "raylib.h"

enum class CharacterClass { LIGHT, MEDIUM, HEAVY };

struct CharacterModel {
  Vector3 position;
  Color teamColor;
  CharacterClass characterClass;
  bool isAlive;
  
  // Body parts - procedural or model-based
  Vector3 headPos;
  Vector3 torsoPos;
  Vector3 leftArmPos;
  Vector3 rightArmPos;
  Vector3 leftLegPos;
  Vector3 rightLegPos;
  
  float scale;
  float rotationY; // For looking direction
};

class CharacterRenderer {
public:
  CharacterRenderer();
  ~CharacterRenderer();

  CharacterModel CreateCharacter(Vector3 position, Color teamColor, 
                                  CharacterClass charClass);
  
  void DrawCharacter(const CharacterModel &character, bool isTargetDummy = false);
  void DrawCharacterThirdPerson(const CharacterModel &character);
  void DrawCharacterFirstPerson();
  
private:
  void DrawBasicCharacter(const CharacterModel &character, bool isTargetDummy);
  void DrawEnhancedCharacter(const CharacterModel &character);
  void DrawArmorPlates(const CharacterModel &character);
  void DrawVisor(const CharacterModel &character, bool glowing);
  void DrawWeapon(const Vector3 &position, const Color &color);
};

#endif
