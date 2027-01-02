#include "ChunkManager.h"

#include "../Core Stuff/Chunk.h"

#include <algorithm>
#include <cmath>
#include <iostream>

#include "../Server.h"

#define SERVER_TEMP_LOD_COUNT 1 //defining a temporary LOD count for the server, until i'll add a setting for otherwise
#define SERVER_TEMP_RENDER_DISTANCE 2 //defining a temporary render distance for the server, until i'll add a setting for otherwise

bool ChunkManager::Create() {
    m_ChunkProvider.StartupProvider(SERVER_TEMP_LOD_COUNT);

    std::cout << "Started all the worker threads for chunk generation" << std::endl;

    return true;
}
void ChunkManager::Terminate() {


    std::cout << "Ended the chunk manager" << std::endl;
}



void ChunkManager::UpdateChunks(int64_t ChunkX, int64_t ChunkY, int64_t ChunkZ) {
    for (int r = 0; r <= SERVER_TEMP_RENDER_DISTANCE; ++r) {

	    for (int dx = -r; dx <= r; ++dx) {
	    	for (int dy = -r; dy <= r; ++dy) {
                for(int dz = -r; dz <= r; ++dz) {
	    		    if (dx != r && dy != r && dz != r && dx != -r && dy != -r && dz != -r) continue;
	    		    
                    Chunk* c = m_ChunkProvider.ProvideChunk(dx, dy, dz, 0);
                    m_ChunkGenerator.GenerateChunk(c);  
                    m_ChunkGenerator.ReplaceBlocks(c);                
                }
	        }
	    }
	}
}



ChunkProvider& ChunkManager::GetChunkProvider() {
    return m_ChunkProvider;
}
ChunkGenerator& ChunkManager::GetChunkGenerator() {
    return m_ChunkGenerator;
}

BlockType ChunkManager::GetBlockAt(int64_t x, int64_t y, int64_t z) {
    int64_t ChunkX = (int64_t)std::floor((double)x / Chunk_Length);
    int64_t ChunkY = (int64_t)std::floor((double)y / Chunk_Length);
    int64_t ChunkZ = (int64_t)std::floor((double)z / Chunk_Length);

    int LocalX = x - ChunkX * Chunk_Length;
    int LocalY = y - ChunkY * Chunk_Length;
    int LocalZ = z - ChunkZ * Chunk_Length;

    return m_ChunkProvider.ProvideChunk(ChunkX, ChunkY, ChunkZ, 0)->m_Blocks[IndexAt(LocalX, LocalY, LocalZ)];
}