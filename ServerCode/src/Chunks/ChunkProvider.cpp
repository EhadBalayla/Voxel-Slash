#include "ChunkProvider.h"
#include "../Core Stuff/Chunk.h"
#include "ChunkManager.h"
#include <iostream>


ChunkProvider::ChunkProvider(ChunkManager* manager) : owningManager(manager) {}
ChunkProvider::~ChunkProvider() {}

void ChunkProvider::StartupProvider(int LODCount) {
    chunks.resize(LODCount);
}

Chunk* ChunkProvider::ProvideChunk(int64_t ChunkX, int64_t ChunkY, int64_t ChunkZ, int LOD) {
    {
        std::lock_guard<std::mutex> lock(MTX[LOD]);
        if(IsValidChunk(ChunkX, ChunkY, ChunkZ, LOD)) {
            Chunk* c = chunks[LOD][glm::i64vec3(ChunkX, ChunkY, ChunkZ)];
            return c;
        }
    }

    Chunk* c = LoadNewChunk(ChunkX, ChunkY, ChunkZ, LOD);
    {
        std::lock_guard<std::mutex> lock(MTX[LOD]);
        chunks[LOD][glm::i64vec3(ChunkX, ChunkY, ChunkZ)] = c;
    }
    return c;
}
#include "../Server.h"
std::unordered_map<glm::i64vec3, Chunk*>& ChunkProvider::GetAllChunks(int LOD) {
    return chunks[LOD];
}





bool ChunkProvider::IsValidChunk(int64_t ChunkX, int64_t ChunkY, int64_t ChunkZ, int LOD) {
    return chunks[LOD].find(glm::i64vec3(ChunkX, ChunkY, ChunkZ)) != chunks[LOD].end();
}
Chunk* ChunkProvider::LoadNewChunk(int64_t ChunkX, int64_t ChunkY, int64_t ChunkZ, int LOD) {
    Chunk* c = new Chunk;
    c->ChunkX = ChunkX;
    c->ChunkY = ChunkY;
    c->ChunkZ = ChunkZ;
    c->LOD = LOD;

    return c;
}