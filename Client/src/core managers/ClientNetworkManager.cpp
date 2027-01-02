#include "ClientNetworkManager.h"
#include "Core Stuff/Packets.h"

#include <ws2tcpip.h>
#pragma comment(lib, "Ws2_32.lib")

#undef CreateWindow

#include <iostream>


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

    NetworkThread = std::thread(&ClientNetworkManager::NetworkThreadLoop, this);
}
void ClientNetworkManager::ShutdownNetwork() {

}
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

    SendPacket<ClientToServerHandshake>(UDPSocket, header, packet, currentAddress);
}
void ClientNetworkManager::SendHeartbeat() {
    ClientToServerDiconnectionPacket packet;
    packet.ConnectionID = ConnectionID;

    PacketHeader header;
    header.type = PacketType::Heartbeat;

    SendPacket<ClientToServerDiconnectionPacket>(UDPSocket, header, packet, currentAddress);
}
void ClientNetworkManager::Disconnect() {
    ClientToServerDiconnectionPacket packet;
    packet.ConnectionID = ConnectionID;

    PacketHeader header;
    header.type = PacketType::ClientToServerDisconnection;

    SendPacket<ClientToServerDiconnectionPacket>(UDPSocket, header, packet, currentAddress);

    connectState = ClientConnectionState::Disconnected;
}

#include "app.h"
char clientRecieveBuff[1400];
void ClientNetworkManager::NetworkThreadLoop() {
    while(ThreadRunning) {
        sockaddr_in addr;
        size_t len = sizeof(addr);
        recvfrom(UDPSocket, clientRecieveBuff, sizeof(clientRecieveBuff), 0, (sockaddr*)&addr, (int*)&len);

        PacketHeader* header = (PacketHeader*)clientRecieveBuff;
        char* payload = (char*)((PacketHeader*)clientRecieveBuff + 1);

        if(header->IsReliable) {
            std::cout << "Client got a reliable packet, sending back an ACK packet\n";
            
            payload = clientRecieveBuff + sizeof(PacketHeader) + sizeof(ReliablePacketHeader);

            ReliablePacketHeader* reliableHeader = (ReliablePacketHeader*)(clientRecieveBuff + sizeof(PacketHeader));

            PacketHeader ackHeader;
            ackHeader.type = PacketType::ReliableAck;

            ReliableAckPacket relPacket;
            relPacket.ReliableID = reliableHeader->ReliableID;

            SendPacket<ReliableAckPacket>(UDPSocket, ackHeader, relPacket, addr);
        }

        switch(header->type) {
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
            case PacketType::ReliableAck: {
                reliablePacketsHandler.HandleAckPacket(payload);
                break;
            }
            case PacketType::EntityPacketType: {
                EntityPacket* packet = (EntityPacket*)payload;
                if(packet->EntityID == PlayerEntityID) {
                    GApp->m_MPWorld->m_ClientEntityManager.playerPos = packet->pos;
                    GApp->m_MPWorld->m_ClientEntityManager.playerRot = packet->rot;
                }
                break;
            }
            case PacketType::ChunkPacketType: {
                ChunkPacket* packet = (ChunkPacket*)payload;
                GApp->m_MPWorld->m_ClientChunkManager.AddNewChunk(glm::i64vec3(packet->ChunkX, packet->ChunkY, packet->ChunkZ), nullptr, false, packet->LOD);
                std::cout << "the Client got a chunk at: X - " << packet->ChunkX << ", Y - " << packet->ChunkY << ", Z - " << packet->ChunkZ << ", LOD - " << packet->LOD << "\n";
                break;
            }
        }
    }
}