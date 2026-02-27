#ifndef COMMON_H
#define COMMON_H

#include "raylib.h"

struct Block {
  Vector3 position;
  Vector3 size;
  Color color;
  bool isNeon;
};

#endif
