#include "ClientNetworkManager.h"
#include "Core Stuff/Packets.h"
#include <zlib.h>
#include "app.h"
#include "../ClientSideStuff/ClientChunk.h"
#include "Core Stuff/Chunk.h"

#include <iostream>

#undef CreateWindow

void ClientNetworkManager::InitializeNetwork() {
    WSADATA wsaData;

    int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if(iResult != 0) {
        std::cout << "WSAStartup failed: " << iResult << std::endl;
        return;
    }


    UDPSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if(UDPSocket == INVALID_SOCKET) {
        WSACleanup();
        return;
    }

    StartNetworkThread();
}
void ClientNetworkManager::ShutdownNetwork() {

}
#include <ws2tcpip.h>
void ClientNetworkManager::StartConnecting(const char* IP, uint16_t PORT) {
    currentAddress = {};
    currentAddress.sin_family = AF_INET;
    currentAddress.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &currentAddress.sin_addr);

    connectState = ClientConnectionState::Connecting;
}
void ClientNetworkManager::RetryConnecting() {
    PacketHeader header;
    header.type = PacketType::ClientToServerHandshake;

    ClientToServerHandshake packet;
    memcpy(packet.displayName, playerName, sizeof(playerName));

    SendPacket<ClientToServerHandshake>(header, packet, currentAddress);
}
void ClientNetworkManager::SendHeartbeat() {
    ClientToServerDiconnectionPacket packet;
    packet.ConnectionID = ConnectionID;

    PacketHeader header;
    header.type = PacketType::Heartbeat;

    SendPacket<ClientToServerDiconnectionPacket>(header, packet, currentAddress);
}
void ClientNetworkManager::Disconnect() {
    ClientToServerDiconnectionPacket packet;
    packet.ConnectionID = ConnectionID;

    PacketHeader header;
    header.type = PacketType::ClientToServerDisconnection;

    SendPacket<ClientToServerDiconnectionPacket>(header, packet, currentAddress);

    connectState = ClientConnectionState::Disconnected;
}

void ClientNetworkManager::SendInputSnapshot() {
    InputStatePacket packet;
    packet.ConnectionID = ConnectionID;
    packet.ForwardInput = IsForwardInput;
    packet.BackwardInput = IsBackwardInput;
    packet.LeftInput = IsLeftInput;
    packet.RightInput = IsRightInput;
    packet.JumpInput = IsJumpInput;

    PacketHeader header;
    header.type = PacketType::InputPacketType;

    SendPacket<InputStatePacket>(header, packet, currentAddress);
}


void ClientNetworkManager::OnPacket(PacketType type, char* payload, uint64_t packedAddr, sockaddr_in addr) {
    switch(type) {
        case PacketType::ServerToClientHandshake: {
            ServerToClientHandshakePacket* packet = (ServerToClientHandshakePacket*)payload;
            ConnectionID = packet->ConnectionID;
            PlayerEntityID = packet->PlayerEntityID;
            connectState = ClientConnectionState::Connected;
            break;
        }
        case PacketType::Heartbeat: {
            break;
        }
        case PacketType::EntityPacketType: {
            EntityPacket* packet = (EntityPacket*)payload;
            if(packet->EntityID == PlayerEntityID) {
                GApp->m_MPWorld->m_ClientEntityManager.playerPos = packet->pos;
                GApp->m_MPWorld->m_ClientEntityManager.playerRot = packet->rot;
            }
            else {
                auto& map = GApp->m_MPWorld->m_ClientEntityManager.otherEntities;
                auto& scndMap = GApp->m_MPWorld->m_ClientEntityManager.EntityIDToIndex;
                for (auto it = map.begin(); it != map.end(); ++it) {
                    ClientEntityData& entity = *it;
                    if (entity.ID == packet->EntityID) {
                        entity.pos = packet->pos;
                        entity.rot = packet->rot;
                    }
                }
            }
            break;
        }
        case PacketType::ChunkPacketType: {

            ChunkPacket* packet = (ChunkPacket*)payload;
            ClientChunk* chunk = GApp->m_MPWorld->m_ClientChunkManager.CreateChunk(glm::i64vec3(packet->ChunkX, packet->ChunkY, packet->ChunkZ), packet->LOD);
            if(chunk->CompletedReconstruction) break;

            if(chunk->SplicesAdded == 0) {
                chunk->compressedBuffer = (char*)malloc(packet->total_compressed_size);
            }

            size_t sizeToCopy = ChunkSpliceSize;
            if(packet->SpliceIndex == packet->totalSplitCount - 1) {
                sizeToCopy = packet->total_compressed_size - packet->SpliceIndex * ChunkSpliceSize;
            }

            memcpy(chunk->compressedBuffer + packet->SpliceIndex * ChunkSpliceSize, packet->SplitBuffer, sizeToCopy);
            ++chunk->SplicesAdded;

            if(chunk->SplicesAdded == packet->totalSplitCount) {
                
                uLongf sze = VOXEL_ARRAY_SIZE;
                uncompress((Bytef*)chunk->m_Blocks, &sze, (Bytef*)chunk->compressedBuffer, (uLong)packet->total_compressed_size);
                free(chunk->compressedBuffer);
                chunk->compressedBuffer = nullptr;
                chunk->CompletedReconstruction = true;

                //and from here on the chunk can finally be added to meshing
                GApp->m_MPWorld->m_ClientChunkManager.PushMesh(chunk);
            }
            break;
        }
        case PacketType::EntityAddPacketType: {
            EntityAddPacket* packet = (EntityAddPacket*)payload;

            if(packet->EntityID != PlayerEntityID) {
                auto& map = GApp->m_MPWorld->m_ClientEntityManager.otherEntities;
                auto& scndMap = GApp->m_MPWorld->m_ClientEntityManager.EntityIDToIndex;

                ClientEntityData newEntity;
                newEntity.ID = packet->EntityID;
                map.push_back(newEntity);
                scndMap[packet->EntityID] = map.size() - 1;
            }
            break;
        }
    }
}