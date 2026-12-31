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
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    PacketType packet = PacketType::ClientToServerHandshake;
    sendto(UDPSocket, (char*)&packet, 1, 0, (sockaddr*)&addr, (int)sizeof(addr));

    connectState = ClientConnectionState::Connecting;
}
void ClientNetworkManager::RetryConnecting() {
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(27015);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    PacketType packet = PacketType::ClientToServerHandshake;
    sendto(UDPSocket, (char*)&packet, 1, 0, (sockaddr*)&addr, (int)sizeof(addr));
}
void ClientNetworkManager::Disconnect() {
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(27015);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    ClientToServerDiconnectionPacket packet;
    packet.ConnectionID = ConnectionID;
    sendto(UDPSocket, (char*)&packet, sizeof(packet), 0, (sockaddr*)&addr, (int)sizeof(addr));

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

        PacketType type = (PacketType)clientRecieveBuff[0];

        switch(type) {
            case PacketType::ServerToClientHandshake: {
                ServerToClientHandshakePacket* packet = (ServerToClientHandshakePacket*)clientRecieveBuff;
                ConnectionID = packet->ConnectionID;
                PlayerEntityID = packet->PlayerEntityID;

                connectState = ClientConnectionState::Connected;
                std::cout << "I managed to connect to the server with a connection ID of - " << ConnectionID << "\n";
                break;
            }
            case PacketType::EntityPacketType: {
                std::cout << "got a entity packet\n";

                EntityPacket* packet = (EntityPacket*)clientRecieveBuff;
                if(packet->EntityID == PlayerEntityID) {
                    GApp->m_MPWorld->m_ClientEntityManager.playerPos = packet->pos;
                    GApp->m_MPWorld->m_ClientEntityManager.playerRot = packet->rot;
                }
                break;
            }
        }
    }
}