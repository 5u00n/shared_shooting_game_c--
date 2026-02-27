#ifndef NETWORKMANAGER_H
#define NETWORKMANAGER_H

#include <arpa/inet.h>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <netinet/in.h>
#include <string>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>

class NetworkManager {
public:
  NetworkManager();
  ~NetworkManager();

  bool InitServer(int port);
  bool InitClient(const std::string &ip, int port);

  void Send(const void *data, size_t size);
  void SendTo(const void *data, size_t size,
              const sockaddr_in &addr); // For server to specific client

  int Receive(void *buffer, size_t size, sockaddr_in &senderAddr);

  bool IsServer() const { return isServer; }

private:
  int sockfd;
  sockaddr_in
      serverAddr; // If client, this is target. If server, this is local bind.
  bool isServer;
};

#endif
