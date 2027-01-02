#pragma once
#include <WinSock2.h>
#include <thread>
#include <mutex>
#include <vector>

#include "Core Stuff/ReliablePacketsHandler.h"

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

class NetworkManager {
public:
    bool Create(char* IP, uint16_t Port);
    void Terminate();

    std::vector<ConnectionData>& GetAllConnections() {return m_ConnectedClients;}

    //those methods are temporary and i am not sure if i want to replicate the same code i had before but for now i'll just get it
    void SendEntitiesData();
    void SendAClientAllChunks(uint64_t ConnectionID);
    void SendClientAChunk(Chunk* chunk, const ConnectionData& connection);
private:
    //the networking shenanigans
    SOCKET UDPServerSocket;
    std::thread ServerThread;
    bool ThreadRunning = true;
    void ServerLoop();
    ReliablePacketsHandler reliablePacketsHandler;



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
};