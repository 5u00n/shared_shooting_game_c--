#include "Network.h"
#include "NetworkManager.h"
#include <iostream>
#include <map>
#include <vector>

struct ConnectedPlayer {
  sockaddr_in addr;
  uint32_t id;
  Vector3 position;
};

// Simple ID generator
uint32_t nextPlayerId = 1;

int main() {
  NetworkManager net;
  if (!net.InitServer(SERVER_PORT)) {
    return 1;
  }

  std::map<uint32_t, ConnectedPlayer> players;
  // Map address to ID to check if known
  // Note: sockaddr_in comparison is bit tricky, simplistic approach here:
  // Just iterating players to find match for simplicity in this small scope.

  uint8_t buffer[MAX_PACKET_SIZE];
  bool running = true;

  while (running) {
    sockaddr_in sender;
    int bytesReceived = net.Receive(buffer, MAX_PACKET_SIZE, sender);

    if (bytesReceived > 0) {
      PacketHeader *header = (PacketHeader *)buffer;

      // Check if existing player
      uint32_t senderId = 0;
      bool known = false;
      for (auto &pair : players) {
        if (pair.second.addr.sin_addr.s_addr == sender.sin_addr.s_addr &&
            pair.second.addr.sin_port == sender.sin_port) {
          known = true;
          senderId = pair.first;
          break;
        }
      }

      if (!known) {
        // New player!
        senderId = nextPlayerId++;
        ConnectedPlayer newPlayer;
        newPlayer.addr = sender;
        newPlayer.id = senderId;
        newPlayer.position = {0};
        players[senderId] = newPlayer;

        std::cout << "Player " << senderId << " connected!" << std::endl;

        // Keep the ID in the packet header correct for broadcasts if needed?
        // Actually the client doesn't know its ID yet. We should tell it?
        // For this simple UDP, we just accept whatever.
        // But wait, the Client sends ID=0 initially.
      }

      if (header->type == PacketType::PLAYER_STATE) {
        PacketPlayerState *state = (PacketPlayerState *)buffer;
        if (known) {
          players[senderId].position = state->position;
          // std::cout << "Player " << senderId << " moved to " <<
          // state->position.x << std::endl;

          // Broadcast to others
          state->header.playerId = senderId; // Ensure ID is correct
          for (auto &pair : players) {
            if (pair.first != senderId) {
              net.SendTo(state, sizeof(PacketPlayerState), pair.second.addr);
            }
          }
        }
      } else if (header->type == PacketType::SHOOT) {
        PacketShoot *shoot = (PacketShoot *)buffer;
        shoot->header.playerId = senderId;
        // Broadcast shoot event
        for (auto &pair : players) {
          if (pair.first != senderId) {
            net.SendTo(shoot, sizeof(PacketShoot), pair.second.addr);
          }
        }
      }
    }

    // Basic sleep to prevent cpu hog
    usleep(1000); // 1ms
  }

  return 0;
}
