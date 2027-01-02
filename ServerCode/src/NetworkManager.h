#pragma once
#include "Core Stuff/NetworkBase.h"
#include <vector>



class Chunk;
enum class ConnectionState : uint8_t {
    Connecting, 
    Connected,
};

struct ConnectionData {
    ConnectionState connectionState = ConnectionState::Connecting;
    sockaddr_in udpAddr;
    char displayName[32];
    uint64_t ConnectionID;
    uint64_t PlayerEntityID;
};

class NetworkManager : public NetworkBase {
public:
    bool Create(char* IP, uint16_t Port);
    void Terminate();

    std::vector<ConnectionData>& GetAllConnections() {return m_ConnectedClients;}

    //those methods are temporary and i am not sure if i want to replicate the same code i had before but for now i'll just get it
    void SendAClientAllEntities(uint64_t ConnectionID);
    void SendAClientAllChunks(uint64_t ConnectionID);
    void SendClientAChunk(Chunk* chunk, const ConnectionData& connection);

    template<typename T>
    void SendAllClientsAPacket(PacketType type, const T& Packet, bool IsReliable = false) {
        std::lock_guard<std::mutex> lock(ClientsMutex);
        if(m_ConnectedClients.empty()) return;

        for(auto& Client : m_ConnectedClients) {
            if(Client.connectionState == ConnectionState::Connected) { //if the client is either still connecting or timed out then HELL NAH bro
                PacketHeader header;
                header.type = type;

                if(IsReliable)
                    SendReliablePacket<T>(header, Packet, Client.udpAddr);
                else
                    SendPacket<T>(header, Packet, Client.udpAddr);
            }
        }
    }
protected:
    void OnPacket(PacketType type, char* payload, uint64_t packedAddr, sockaddr_in addr) override;
private:

    //the connection informations
    uint64_t connectionToken = 0;
    std::vector<ConnectionData> m_ConnectedClients;
    std::unordered_map<uint64_t, size_t> ConnectionIDToIndex;
    std::unordered_map<uint64_t, size_t> PackedAddressToIndex;
    std::mutex ClientsMutex;



    //methods to handle each packet type
    void HandleClientToServerHandshake(char* payload, uint64_t packedAddr, const sockaddr_in& addr);
    void HandleClientToServerDisconnection(char* payload, uint64_t packedAddr);
    void HandleHeartbeat(char* payload);
    void HandleInputSnapshot(char* payload);
};