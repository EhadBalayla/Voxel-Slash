#pragma once
//literally a header file for declaring all packets LMAO
#include <glm/glm.hpp>

enum class PacketType : uint8_t {
    ClientToServerHandshake,
    ServerToClientHandshake,
    ClientToServerDisconnection,
    Heartbeat,

    ReliableAck,

    ChunkPacketType,
    EntityPacketType,
    ChatMessage,
    InputPacketType,
    EntityAddPacketType,
};

constexpr int ChunkSpliceSize = 1100; //the size of a splice of a chunk to fit within the range of a UDP packet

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
    char SplitBuffer[ChunkSpliceSize];
};
struct InputStatePacket {
    uint64_t ConnectionID;
    bool ForwardInput;
    bool BackwardInput;
    bool LeftInput;
    bool RightInput;
    bool JumpInput;
};
struct EntityAddPacket {
    uint64_t EntityID = 0;
};
#pragma pack(pop)