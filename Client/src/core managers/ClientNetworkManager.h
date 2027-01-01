#pragma once
#include <thread>
#include <WinSock2.h>

enum class ClientConnectionState {
    Disconnected,
    Connecting,
    Connected,
};

class ClientNetworkManager {
public:
    //for starting and ending WinSock
    void InitializeNetwork();
    void ShutdownNetwork();

    void StartConnecting(const char* IP, uint16_t PORT);
    void RetryConnecting();
    void SendHeartbeat();
    void Disconnect();

    sockaddr_in currentAddress;
    ClientConnectionState connectState = ClientConnectionState::Disconnected;
    uint64_t ConnectionID = 0;
    uint64_t PlayerEntityID = 0;
    
    SOCKET UDPSocket = INVALID_SOCKET;
    std::thread NetworkThread;
    bool ThreadRunning = true;
    void NetworkThreadLoop();

    //placeholders
    char playerName[32]; //the player display name for now
};