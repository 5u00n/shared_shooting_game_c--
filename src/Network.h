#ifndef NETWORK_H
#define NETWORK_H

#include "raylib.h" // For Vector3
#include <cstdint>

// Port
const int SERVER_PORT = 12345;

enum class PacketType : uint8_t { CONNECT = 0, PLAYER_STATE, SHOOT };

#pragma pack(push, 1)
struct PacketHeader {
  PacketType type;
  uint32_t playerId;
};

struct PacketConnect {
  PacketHeader header;
  // can add name or other info here
};

struct PacketPlayerState {
  PacketHeader header;
  Vector3 position;
  int deaths;
};

struct PacketShoot {
  PacketHeader header;
  Vector3 origin;
  Vector3 direction;
};
#pragma pack(pop)

// Maximum packet size for buffer
const int MAX_PACKET_SIZE = 1024;

#endif
