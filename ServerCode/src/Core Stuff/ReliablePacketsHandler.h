#pragma once
#include "Packets.h"
#include <unordered_map>

class ReliablePacketsHandler {
public:
    template<typename T>
    void SendReliablePacket(SOCKET socket, PacketHeader header, const T& Packet, const sockaddr_in& addr) {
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

        sendto(socket, buffer, buffSize, 0, (sockaddr*)&addr, sizeof(addr)); //a first send
    }
    void HandleAckPacket(char* payload);

    uint64_t reliablePacketsToken = 0;
    std::unordered_map<uint64_t, char*> pendingReliablePackets;
};