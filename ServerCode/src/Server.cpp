#include "Server.h"

Server* GServer = nullptr;

Server::Server() {
    GServer = this;
}

bool Server::Create(ServerProperties& properties) {
    if(!m_NetworkManager.Create(properties.IP, properties.PORT)) return false;
    if(!m_ChunkManager.Create()) return false;
    if(!m_TickManager.Create()) return false;

    return true;
}
void Server::Terminate() {
    m_TickManager.Terminate();
    m_ChunkManager.Terminate();
    m_NetworkManager.Terminate();
}