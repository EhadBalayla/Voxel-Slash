#pragma once
#include "Core Stuff/NetworkBase.h"


#include <string>

enum class ClientConnectionState {
    Disconnected,
    Connecting,
    Connected,
};

class ClientNetworkManager : public NetworkBase {
public:
    //for starting and ending WinSock
    void InitializeNetwork();
    void ShutdownNetwork();

    void StartConnecting(const char* IP, uint16_t PORT);
    void RetryConnecting();
    void SendHeartbeat();
    void Disconnect();

    //other send methods
    void SendInputSnapshot();

    //player info
    sockaddr_in currentAddress;
    ClientConnectionState connectState = ClientConnectionState::Disconnected;
    uint64_t ConnectionID = 0;
    uint64_t PlayerEntityID = 0;
    bool IsForwardInput = false;
    bool IsBackwardInput = false;
    bool IsLeftInput = false;
    bool IsRightInput = false;
    bool IsJumpInput = false;

    //placeholders
    char playerName[32]; //the player display name for now
    std::string IPToConnectTo;
    uint16_t PortToConnectTO;

protected:
    void OnPacket(PacketType type, char* payload, uint64_t packedAddr, sockaddr_in addr) override;
};