#pragma once
#include "NetworkManager.h"
#include "TickManager.h"
#include "Chunks/ChunkManager.h"
#include "EntityManager.h"
#include "Registery.h"

struct ServerProperties {
    char* IP;
    uint16_t PORT;
};

class Server {
public:
    Server();

    bool Create(ServerProperties& properties);
    void Terminate();

    NetworkManager m_NetworkManager;
    EntityManager m_EntityManager; //this one specifically is a data holder for entities, it doesn't create threads
    ChunkManager m_ChunkManager;
    Registery m_Registery;
    TickManager m_TickManager;
};

extern Server* GServer;