#pragma once
#include <thread>
#include <WinSock2.h>
#include <unordered_map>

#include "Core Stuff/Packets.h" //temporary, will remove after successully making reliable packets 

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

    //temporary for reliability until i will figure things out more
    void ResendReliablePackets(char* PacketBuffer);
    void HandleAckPacket();
    template<typename T>
    void SendReliablePacket(PacketHeader header, const T& Packet, const sockaddr_in& addr) {
        header.IsReliable = true;

        ReliablePacketHeader reliableHeader;
        reliableHeader.ReliableID = reliablePacketsToken;
        reliableHeader.payloadSize = sizeof(T);

        size_t buffSize = sizeof(header) + sizeof(reliableHeader) + sizeof(T);
        char* buffer = (char*)malloc(sizeof(header) + sizeof(reliableHeader) + sizeof(T));
        memcpy(buffer, &header, sizeof(header));
        memcpy(buffer + sizeof(header), &reliableHeader, sizeof(reliableHeader));
        memcpy(buffer + sizeof(header) + sizeof(reliableHeader), &Packet, sizeof(T));

        pendingReliablePackets[reliablePacketsToken] = buffer;

        ++reliablePacketsToken;

        sendto(UDPSocket, buffer, buffSize, 0, (sockaddr*)&addr, sizeof(addr)); //a first send
    }
    uint64_t reliablePacketsToken = 0;
    std::unordered_map<uint64_t, char*> pendingReliablePackets;
};