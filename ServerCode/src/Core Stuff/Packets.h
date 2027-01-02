#pragma once
//literally a header file for declaring all packets LMAO

#include "Chunk.h"
#include <glm/glm.hpp>

enum class PacketType : uint8_t {
    ClientToServerHandshake,
    ServerToClientHandshake,
    ClientToServerDisconnection,
    Heartbeat,

    ReliableAck,

    ChunkPacketType,
    EntityPacketType,
    ChatMessage
};

#pragma pack(push, 1)
//the header of the packet which includes the packet type and some more info
struct PacketHeader {
    PacketType type;
    bool IsReliable = false;
};
struct ReliablePacketHeader {
    uint64_t ReliableID = 0; //the ID from the perspective of the sender of course
    size_t payloadSize;
};

//the actual different payloads
struct ClientToServerHandshake {
    char displayName[32]; //the name of the player
};
struct ServerToClientHandshakePacket {
    uint64_t ConnectionID = 0;
    uint64_t PlayerEntityID = 0;
};
struct ClientToServerDiconnectionPacket {
    uint64_t ConnectionID = 0;
};
struct ReliableAckPacket {
    uint64_t ReliableID = 0;
};
struct EntityPacket {
    uint64_t EntityID;
    glm::dvec3 pos;
    float rot;
};
struct ChunkPacket {
    int32_t LOD;
    int64_t ChunkX, ChunkY, ChunkZ;

    size_t total_compressed_size;
    int32_t totalSplitCount = 0;
    int32_t SpliceIndex = 0;
    char SplitBuffer[1100];
};
struct InputStatePacket {
    uint64_t ConnectionID;
    bool ForwardInput;
    bool BackwardInput;
    bool LeftInput;
    bool RightInput;
};
#pragma pack(pop)

#include <WinSock2.h>
template<typename T>
void SendPacket(SOCKET socket, PacketHeader header, const T& packet, const sockaddr_in& addr) {
    char buffer[sizeof(PacketHeader) + sizeof(T)];

    *(PacketHeader*)buffer = header;
    memcpy(buffer + sizeof(PacketHeader), &packet, sizeof(T));
    
    sendto(socket, buffer, sizeof(PacketHeader) + sizeof(T), 0, (sockaddr*)&addr, sizeof(addr));
}