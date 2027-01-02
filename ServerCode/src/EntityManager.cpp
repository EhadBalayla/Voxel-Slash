#include "EntityManager.h"
#include "Server.h"
#include <iostream>


void EntityManager::TickEntities() {
    std::lock_guard<std::mutex> lock(enttArrMTX);

    for(auto& e : entities) {
        e.Data.Tick(&e);
    }
}
void EntityManager::SendEntitiesData() {
    std::lock_guard<std::mutex> lock(enttArrMTX);
    for(auto& e : entities) {
        EntityPacket data;
        data.EntityID = e.ID;
        data.pos = e.Position;
        data.rot = e.Rotation;

        GServer->m_NetworkManager.SendAllClientsAPacket<EntityPacket>(PacketType::EntityPacketType, data, false);
    }
}

uint64_t EntityManager::SpawnEntity(std::string EntityID, glm::dvec3 Position, float Rotation) {
    //assuming the type always exists, cause i am too lazy for the moment to add simple check
    auto& registery = GServer->m_Registery.GetEntityRegistery();
    EntityData data = registery[EntityID];

    Entity entity;
    entity.ID = NextEntityID;
    entity.Position = Position;
    entity.Rotation = Rotation;
    entity.Data = data;

    entity.ExtraData = data.CreateExtraData();

    {
        std::lock_guard<std::mutex> lock(enttArrMTX);
        entities.push_back(entity);
    }

    //sending every client that we officially spawned an entity
        {
            EntityAddPacket packet;
            packet.EntityID = entity.ID;
            GServer->m_NetworkManager.SendAllClientsAPacket<EntityAddPacket>(PacketType::EntityAddPacketType, packet, true);
        }

    uint64_t currentID = NextEntityID;
    NextEntityID++;

    idToIdx[currentID] = entities.size() - 1;

    return currentID;
}
void EntityManager::DeleteEntity(uint64_t id) {
    std::lock_guard<std::mutex> lock(enttArrMTX);

    auto it = idToIdx.find(id);
    if(it == idToIdx.end()) return;

    size_t idx = it->second;

    free(entities[idx].ExtraData);

    if(idx != entities.size() - 1) {
        std::swap(entities[idx], entities.back());
        idToIdx[entities[idx].ID] = idx;
    }

    entities.pop_back();
    idToIdx.erase(it);

}
Entity& EntityManager::GetEntity(uint64_t id) {
    std::lock_guard<std::mutex> lock(enttArrMTX);
    return entities[idToIdx[id]];
}
std::vector<Entity>& EntityManager::GetAllEntities() {
    return entities;
}
std::unordered_map<uint64_t, size_t>& EntityManager::GetIDToIDX() {
    return idToIdx;
}