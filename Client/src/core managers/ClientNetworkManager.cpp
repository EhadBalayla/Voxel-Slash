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

    memset(playerName, 0, sizeof(playerName));
    playerName[0] = 'D';
    playerName[1] = 'a';
    playerName[2] = 'n';
    playerName[3] = 'i';
    playerName[4] = 'e';
    playerName[5] = 'l';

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

    std::cout << "So i ended up disconnecting from the server\n";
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

        switch(header->type) {
            case PacketType::ServerToClientHandshake: {
                ServerToClientHandshakePacket* packet = (ServerToClientHandshakePacket*)payload;
                ConnectionID = packet->ConnectionID;
                PlayerEntityID = packet->PlayerEntityID;

                connectState = ClientConnectionState::Connected;
                std::cout << "I managed to connect to the server with a connection ID of - " << ConnectionID << "\n";
                break;
            }
            case PacketType::Heartbeat: {
                std::cout << "recieved a heartbeat packet from the server\n";
                break;
            }
            case PacketType::ReliableAck: {
                ReliableAckPacket* packet = (ReliableAckPacket*)payload;
                if(pendingReliablePackets.find(packet->ReliableID) != pendingReliablePackets.end()) {
                    free(pendingReliablePackets[packet->ReliableID]);
                    pendingReliablePackets.erase(packet->ReliableID);
                }
                std::cout << "client recieved an ACK packet for a reliable packet they previously sent\n";
                break;
            }
            case PacketType::EntityPacketType: {
                std::cout << "got a entity packet\n";

                EntityPacket* packet = (EntityPacket*)payload;
                if(packet->EntityID == PlayerEntityID) {
                    GApp->m_MPWorld->m_ClientEntityManager.playerPos = packet->pos;
                    GApp->m_MPWorld->m_ClientEntityManager.playerRot = packet->rot;
                }
                break;
            }
        }
    }
}



void ClientNetworkManager::ResendReliablePackets(char* PacketBuffer) {

}
void ClientNetworkManager::HandleAckPacket() {
    
}