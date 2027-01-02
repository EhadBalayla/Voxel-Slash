#pragma once
#include <unordered_map>
#include <unordered_set>
#include <thread>
#include <mutex>
#include <queue>
#include <condition_variable>

#include <glm/glm.hpp>

#include "Chunks/ChunkProvider.h"

class ClientChunk;
class ClientChunkManager {
public:
    ClientChunkManager();
    ~ClientChunkManager();

    ClientChunk* CreateChunk(glm::i64vec3 coords, int LOD); //creates an empty chunk that needs to be filled before finalizing
    void RemoveChunk(glm::i64vec3 coords, int LOD);
    std::unordered_map<glm::i64vec3, ClientChunk*>& GetLoadedChunks(int LOD);
    ClientChunk* GetChunk(glm::i64vec3 coords, int LOD);

    void RenderChunks(); //simply put... renders all chunks that are render ready

    void PushMesh(ClientChunk* c);
private:
    std::unordered_map<glm::i64vec3, ClientChunk*> LoadedChunks[6];
    std::mutex LoadedChunksMTX[6];
    bool HasAllNeighbors(glm::i64vec3 coords, int LOD);

    void PushRenderReady(ClientChunk* c);

    bool ThreadRunning = true;
    void MeshWorkerLoop();
    std::thread MeshWorkerThread;
    std::queue<ClientChunk*> MeshQueue;
    std::mutex MeshMTX;
    std::condition_variable MeshCV;

    std::queue<ClientChunk*> RenderReadyQueue;
    std::mutex RenderReadyMTX;
    std::vector<ClientChunk*> RenderReadyChunks;
};