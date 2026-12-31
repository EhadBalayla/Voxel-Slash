#pragma once
//literally a header file for declaring all packets LMAO

#include "Chunk.h"
#include <glm/glm.hpp>

enum class PacketType : uint8_t {
    ClientToServerHandshake,
    ServerToClientHandshake,
    ClientToServerDisconnection,

    EntityPacketType
};

#pragma pack(push, 1)
struct ServerToClientHandshakePacket {
    PacketType type = PacketType::ServerToClientHandshake;
    uint64_t ConnectionID = 0;
    uint64_t PlayerEntityID = 0;
};
struct ClientToServerDiconnectionPacket {
    PacketType type = PacketType::ClientToServerDisconnection;
    uint64_t ConnectionID = 0;
};
struct EntityPacket {
    PacketType type = PacketType::EntityPacketType;
    uint64_t EntityID;
    glm::dvec3 pos;
    float rot;
};
struct InputStatePacket {
    PacketType type;
    uint64_t ConnectionID;
    bool ForwardInput;
    bool BackwardInput;
    bool LeftInput;
    bool RightInput;
};
#pragma pack(pop)