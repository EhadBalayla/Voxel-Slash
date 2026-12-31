#pragma once
#include <WinSock2.h>
#include <thread>
#include <vector>
#include <unordered_map>

enum class ConnectionState : uint8_t {
    Connecting, 
    Connected,
};

struct ConnectionData {
    ConnectionState connectionState = ConnectionState::Connecting;
    sockaddr_in udpAddr;
    uint64_t ConnectionID;
};

class NetworkManager {
public:
    bool Create(char* IP, uint16_t Port);
    void Terminate();
private:
    //the networking shenanigans
    SOCKET UDPServerSocket;
    std::thread ServerThread;
    bool ThreadRunning = true;
    void ServerLoop();



    //the connection informations
    uint64_t connectionToken = 0;
    std::vector<ConnectionData> m_ConnectedClients;
    std::unordered_map<uint64_t, size_t> ConnectionIDToIndex;
    std::unordered_map<uint64_t, size_t> PackedAddressToIndex;
};