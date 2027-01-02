#pragma once
#include "Core Stuff/Block.h"
#include <vector>

#include "../core managers/Rendering/ChunkBuffer.h"

struct ChunkMesh {
    ChunkBuffer opaqueMeshBuffer;
    uint32_t opaqueCount;
};
struct ChunkMeshData {
    std::vector<uint32_t> opaqueFaces;
};

class ClientChunk {
public:
    //chunk recreation data (for when streamed over the network)
    char* compressedBuffer = nullptr;
    int SplicesAdded = 0;
    bool CompletedReconstruction = false;
    

    //raw chunk data
    int LOD;
    int64_t ChunkX, ChunkY, ChunkZ;
    BlockType m_Blocks[32*32*32] {BlockType::Air};

    bool IsMeshed = false;
    bool IsRenderReady = false;

    bool HasAnything = false;
    bool HasOpaque = false;

    bool IsMarkedForDeletion = false;

    //functions
    void Render();

    void GenerateMeshData();
    void UploadMeshData();
    ChunkMeshData meshData;
private:
    ChunkMesh mesh; 
};