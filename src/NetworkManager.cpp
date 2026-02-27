#include "NetworkManager.h"

NetworkManager::NetworkManager() : sockfd(-1), isServer(false) {}

NetworkManager::~NetworkManager() {
  if (sockfd >= 0) {
    close(sockfd);
  }
}

bool NetworkManager::InitServer(int port) {
  isServer = true;
  sockfd = socket(AF_INET, SOCK_DGRAM, 0);
  if (sockfd < 0) {
    std::cerr << "Failed to create socket" << std::endl;
    return false;
  }

  // Non-blocking
  fcntl(sockfd, F_SETFL, O_NONBLOCK);

  memset(&serverAddr, 0, sizeof(serverAddr));
  serverAddr.sin_family = AF_INET;
  serverAddr.sin_addr.s_addr = INADDR_ANY;
  serverAddr.sin_port = htons(port);

  if (bind(sockfd, (const sockaddr *)&serverAddr, sizeof(serverAddr)) < 0) {
    std::cerr << "Failed to bind socket" << std::endl;
    return false;
  }

  std::cout << "Server started on port " << port << std::endl;
  return true;
}

bool NetworkManager::InitClient(const std::string &ip, int port) {
  isServer = false;
  sockfd = socket(AF_INET, SOCK_DGRAM, 0);
  if (sockfd < 0) {
    std::cerr << "Failed to create socket" << std::endl;
    return false;
  }

  // Non-blocking
  fcntl(sockfd, F_SETFL, O_NONBLOCK);

  memset(&serverAddr, 0, sizeof(serverAddr));
  serverAddr.sin_family = AF_INET;
  serverAddr.sin_port = htons(port);
  if (inet_pton(AF_INET, ip.c_str(), &serverAddr.sin_addr) <= 0) {
    std::cerr << "Invalid address" << std::endl;
    return false;
  }

  std::cout << "Client initialized, target: " << ip << ":" << port << std::endl;
  return true;
}

void NetworkManager::Send(const void *data, size_t size) {
  if (sockfd < 0)
    return;
  // Client sends to serverAddr (which was set in InitClient)
  // Server doesn't use this generic Send often, usually responding to specific
  // addr
  sendto(sockfd, data, size, 0, (const sockaddr *)&serverAddr,
         sizeof(serverAddr));
}

void NetworkManager::SendTo(const void *data, size_t size,
                            const sockaddr_in &addr) {
  if (sockfd < 0)
    return;
  sendto(sockfd, data, size, 0, (const sockaddr *)&addr, sizeof(addr));
}

int NetworkManager::Receive(void *buffer, size_t size,
                            sockaddr_in &senderAddr) {
  if (sockfd < 0)
    return -1;
  socklen_t len = sizeof(senderAddr);
  return recvfrom(sockfd, buffer, size, 0, (sockaddr *)&senderAddr, &len);
}
