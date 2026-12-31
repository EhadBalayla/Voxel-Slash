#pragma once
//literally a header file for declaring all packets LMAO

#include "Chunk.h"
#include <glm/glm.hpp>

enum class PacketType : uint8_t {
    ClientToServerHandshake,
    ServerToClientHandshake,
    ClientToServerDisconnection,
    Heartbeat,

    EntityPacketType
};

#pragma pack(push, 1)
struct ServerToClientHandshakePacket {
    uint64_t ConnectionID = 0;
    uint64_t PlayerEntityID = 0;
};
struct ClientToServerDiconnectionPacket {
    uint64_t ConnectionID = 0;
};
struct EntityPacket {
    uint64_t EntityID;
    glm::dvec3 pos;
    float rot;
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
void SendPacket(SOCKET socket, PacketType type, const T& packet, const sockaddr_in& addr) {
    char buffer[sizeof(PacketType) + sizeof(T)];

    *(PacketType*)buffer = type;
    memcpy(buffer + sizeof(PacketType), &packet, sizeof(T));
    
    sendto(socket, buffer, sizeof(PacketType) + sizeof(T), 0, (sockaddr*)&addr, sizeof(addr));
}