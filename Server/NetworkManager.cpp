#include "NetworkManager.h"
#include "Core Stuff/Packets.h"
#include "Core Stuff/Chunk.h"


#include <iostream>

//helper method
inline uint64_t PackAddress(const sockaddr_in& addr) {
    return (static_cast<uint64_t>(addr.sin_addr.s_addr) << 16) |
            static_cast<uint64_t>(addr.sin_port);
}


bool NetworkManager::Create(char* IP, uint16_t Port) {
    std::cout << "Server will start on IP: " << IP << ", and PORT: " << Port <<"\n";

    WSADATA wsaData;

    int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if(iResult != 0) {
        std::cout << "WSAStartup failed: " << iResult << std::endl;
        return false;
    }



    //actually starting up the server socket
    UDPSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if(UDPSocket == INVALID_SOCKET) {
        std::cout << "Couldn't create the server socket because: " << WSAGetLastError() << std::endl;
        WSACleanup();
        return false;
    }
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(Port);

    iResult = bind(UDPSocket, (sockaddr*)&addr, sizeof(addr));
    if(iResult != 0) {
        std::cout << "Couldn't bind the server socket because: " << WSAGetLastError() << std::endl;
        closesocket(UDPSocket);
        WSACleanup();
        return false;
    }

    StartNetworkThread();

    std::cout << "Networking part of the server created successfully\n";
    return true;
}
void NetworkManager::Terminate() {
    closesocket(UDPSocket);
    CloseNetworkThread();

    WSACleanup();
}

#include "Server.h"

void NetworkManager::SendEntitiesData() {
    std::lock_guard<std::mutex> lock(ClientsMutex);
    if(m_ConnectedClients.empty()) return;

    for(auto& client : m_ConnectedClients) {
        if(client.connectionState == ConnectionState::Connected) { //again i know it isn't thread safe, but i mean i do not really care i just want to get it running first, then i will have mutexes or some shit
            for(auto& e : GServer->m_EntityManager.GetAllEntities()) {
                EntityPacket data;
                data.EntityID = e.ID;
                data.pos = e.Position;
                data.rot = e.Rotation;

                PacketHeader header;
                header.type = PacketType::EntityPacketType;

                SendPacket<EntityPacket>(header, data, client.udpAddr);
            }
        }
    }
}
#include <zlib.h>
void NetworkManager::SendClientAChunk(Chunk* chunk, const ConnectionData& connection) {
    PacketHeader header;
    header.type = PacketType::ChunkPacketType;


    uLongf comp_size = compressBound(VOXEL_ARRAY_SIZE);
    char* buffer = (char*)malloc(comp_size);

    compress2((Bytef*)buffer, &comp_size, (const Bytef*)chunk->m_Blocks, VOXEL_ARRAY_SIZE, Z_BEST_SPEED);

    int splitCount = 1;
    if (comp_size > ChunkSpliceSize) {
        splitCount = static_cast<int>((comp_size + ChunkSpliceSize - 1) / ChunkSpliceSize);
    }

    ChunkPacket packet;
    packet.LOD = chunk->LOD;
    packet.ChunkX = chunk->ChunkX;
    packet.ChunkY = chunk->ChunkY;
    packet.ChunkZ = chunk->ChunkZ;
    packet.total_compressed_size = comp_size;
    packet.totalSplitCount = splitCount;

    for(int i = 0; i < splitCount; ++i) {
        packet.SpliceIndex = i;

        size_t offset = static_cast<size_t>(i) * static_cast<size_t>(ChunkSpliceSize);
        size_t remaining = static_cast<size_t>(comp_size) - offset;
        size_t sizeToCopy = remaining < static_cast<size_t>(ChunkSpliceSize) ? remaining : static_cast<size_t>(ChunkSpliceSize);
        memcpy(packet.SplitBuffer, buffer + i * ChunkSpliceSize, sizeToCopy); 

        SendReliablePacket<ChunkPacket>(header, packet, connection.udpAddr);
    }

    free(buffer);
}
void NetworkManager::SendAClientAllChunks(uint64_t ConnectionID) {
    ConnectionData& connection = m_ConnectedClients[ConnectionIDToIndex[ConnectionID]];

    for(auto& pair : GServer->m_ChunkManager.GetChunkProvider().GetAllChunks(0)) {
        SendClientAChunk(pair.second, connection);
    }
}


void NetworkManager::OnPacket(PacketType type, char* payload, uint64_t packedAddr, sockaddr_in addr) {
    switch(type) {
        case PacketType::ClientToServerHandshake: {
            HandleClientToServerHandshake(payload, packedAddr, addr);
            break;
        }
        case PacketType::ClientToServerDisconnection: {
            HandleClientToServerDisconnection(payload, packedAddr);
            break;
        }
        case PacketType::Heartbeat: {
            HandleHeartbeat(payload);
            break;
        }
        case PacketType::ChatMessage: {
            std::cout << "this is a chat message\n";
            break;
        }
        case PacketType::InputPacketType: {
            HandleInputSnapshot(payload);
            break;
        }
    }
}



void NetworkManager::HandleClientToServerHandshake(char* payload, uint64_t packedAddr, const sockaddr_in& addr) {
    if(PackedAddressToIndex.find(packedAddr) == PackedAddressToIndex.end()) { //this means the connection is a brand new one
        ClientToServerHandshake* packet = (ClientToServerHandshake*)payload;
        
        ConnectionData newConnection;
        newConnection.udpAddr = addr;
        memcpy(newConnection.displayName, packet->displayName, sizeof(ClientToServerHandshake));
        newConnection.ConnectionID = connectionToken;
        newConnection.PlayerEntityID = GServer->m_EntityManager.SpawnEntity("Player", glm::dvec3(10.0));

        {
            std::lock_guard<std::mutex> lock(ClientsMutex);
            m_ConnectedClients.push_back(newConnection);
            ConnectionIDToIndex[newConnection.ConnectionID] = m_ConnectedClients.size() - 1;
            PackedAddressToIndex[packedAddr] = m_ConnectedClients.size() - 1;
        }

        std::cout << "A Client Connected With Connection ID - " << newConnection.ConnectionID << "\n";

        ++connectionToken;



        //sends back to the client a packet for a handshake back
        PacketHeader packetHeader;
        packetHeader.type = PacketType::ServerToClientHandshake;

        ServerToClientHandshakePacket BackPacket;
        BackPacket.ConnectionID = newConnection.ConnectionID;
        BackPacket.PlayerEntityID = newConnection.PlayerEntityID;
        SendPacket<ServerToClientHandshakePacket>(packetHeader, BackPacket, addr);
    }
    else { //this means the connection already exists but is still in a "Connecting" state on the client side hence why it is repeating the packet
        PacketHeader packetHeader;
        packetHeader.type = PacketType::ServerToClientHandshake;

        ServerToClientHandshakePacket BackPacket;
        BackPacket.ConnectionID = m_ConnectedClients[PackedAddressToIndex[packedAddr]].ConnectionID;
        BackPacket.PlayerEntityID = m_ConnectedClients[PackedAddressToIndex[packedAddr]].PlayerEntityID;
        SendPacket<ServerToClientHandshakePacket>(packetHeader, BackPacket, addr);
    }
}
void NetworkManager::HandleClientToServerDisconnection(char* payload, uint64_t packedAddr) {
    ClientToServerDiconnectionPacket* packet = (ClientToServerDiconnectionPacket*)payload;

    {
        std::lock_guard<std::mutex> lock(ClientsMutex);
        size_t index = ConnectionIDToIndex[packet->ConnectionID];
        ConnectionIDToIndex.erase(packet->ConnectionID);
        PackedAddressToIndex.erase(packedAddr);

        if(m_ConnectedClients.size() - 1 == index) {
            m_ConnectedClients.pop_back();
        }
        else {
            ConnectionData& LastClient = m_ConnectedClients.back();
            m_ConnectedClients[index] = LastClient;
            ConnectionIDToIndex[LastClient.ConnectionID] = index;
            m_ConnectedClients.pop_back();
        }
    }
                
    std::cout << "A Client Disconnected With Connection ID - " << packet->ConnectionID << "\n";
}
void NetworkManager::HandleHeartbeat(char* payload) {
    ClientToServerDiconnectionPacket* packet = (ClientToServerDiconnectionPacket*)payload;
    ConnectionData& connection = m_ConnectedClients[ConnectionIDToIndex[packet->ConnectionID]];
    if(connection.connectionState == ConnectionState::Connecting) {
        connection.connectionState = ConnectionState::Connected;

        SendAClientAllChunks(connection.ConnectionID);
    }

    PacketHeader packetHeader;
    packetHeader.type = PacketType::Heartbeat;
    
    SendPacket<ClientToServerDiconnectionPacket>(packetHeader, *packet, connection.udpAddr);
}
#include "Entities/PlayerEntity.h"
void NetworkManager::HandleInputSnapshot(char* payload) {
    InputStatePacket* packet = (InputStatePacket*)payload;

    ConnectionData& connection = m_ConnectedClients[ConnectionIDToIndex[packet->ConnectionID]];
    Entity playerEntity = GServer->m_EntityManager.GetEntity(connection.PlayerEntityID);

    PlayerData* playerData = (PlayerData*)playerEntity.ExtraData;
    playerData->IsForward = packet->ForwardInput;
    playerData->IsBackward = packet->BackwardInput;
    playerData->IsLeft = packet->LeftInput;
    playerData->IsRight = packet->RightInput;
    playerData->IsJump = packet->JumpInput;
}