#pragma once
#include "Packets.h"
#include <unordered_map>
#include <thread>
#include <mutex>
#include <WinSock2.h>

constexpr int DEFAULT_RECIEVE_BUFFER_SIZE = 1400;
struct PendingReliablePacket {
    char* EntirePacket;
    size_t PacketSize;
    float time = 0.0f;
    sockaddr_in addr;
};

//the network base class doesn't include creating the socket because the server or client create it differently
class NetworkBase {
protected:
    void StartNetworkThread();
    void CloseNetworkThread();

    virtual void OnPacket(PacketType type, char* payload, uint64_t packedAddr, sockaddr_in addr) = 0;

    SOCKET UDPSocket;
private:
    //reliable packets shenanigans
    void HandleAckPacket(char* payload);
    uint64_t reliablePacketsToken = 0;
    std::unordered_map<uint64_t, PendingReliablePacket> pendingReliablePackets;
    std::mutex reliableMTX; //this mutex specifically guards the pendingReliablePackets hashmap



    //the networking shenanigans
    std::thread NetThread;
    char recieveBuff[DEFAULT_RECIEVE_BUFFER_SIZE];
    bool ThreadRunning = true;
    void NetLoop();



public:
    virtual ~NetworkBase() = default;

    //the packet sending methods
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

        PendingReliablePacket pendingPacket;
        pendingPacket.EntirePacket = buffer;
        pendingPacket.PacketSize = buffSize;
        pendingPacket.addr = addr;

        {
            std::lock_guard<std::mutex> lock(reliableMTX);
            pendingReliablePackets[reliablePacketsToken] = pendingPacket;
        }

        ++reliablePacketsToken;

        sendto(UDPSocket, buffer, buffSize, 0, (sockaddr*)&addr, sizeof(addr)); //a first send
    }
    template<typename T>
    void SendPacket(PacketHeader header, const T& packet, const sockaddr_in& addr) {
        char buffer[sizeof(PacketHeader) + sizeof(T)];

        *(PacketHeader*)buffer = header;
        memcpy(buffer + sizeof(PacketHeader), &packet, sizeof(T));
    
        sendto(UDPSocket, buffer, sizeof(PacketHeader) + sizeof(T), 0, (sockaddr*)&addr, sizeof(addr));
    }
    void ResendPendingReliablePackets(float DeltaTime);
};