#include "ClientChunkManager.h"
#include "ClientChunk.h"

#include "../core managers/app.h"

#include "../core/Utilities.h"

ClientChunkManager::ClientChunkManager() {
    MeshWorkerThread = std::thread(&ClientChunkManager::MeshWorkerLoop, this);
}
ClientChunkManager::~ClientChunkManager() {
    ThreadRunning = false;
    MeshCV.notify_all();
    MeshWorkerThread.join();
}

ClientChunk* ClientChunkManager::CreateChunk(glm::i64vec3 coords, int LOD) {
    auto& MAP = GetLoadedChunks(LOD);
    {
        std::lock_guard<std::mutex> lock(LoadedChunksMTX[LOD]);
        if(MAP.find(coords) != MAP.end()) return MAP[coords];
    }

    ClientChunk* c = new ClientChunk;
    c->ChunkX = coords.x;
    c->ChunkY = coords.y;
    c->ChunkZ = coords.z;
    c->LOD = LOD;

    {
        std::lock_guard<std::mutex> lock(LoadedChunksMTX[LOD]);
        MAP[coords] = c;
    }

    return c;
}
void ClientChunkManager::RemoveChunk(glm::i64vec3 coords, int LOD) {
    auto& MAP = GetLoadedChunks(LOD);

    ClientChunk* c;
    {
        std::lock_guard<std::mutex> lock(LoadedChunksMTX[LOD]);
        c = MAP[coords];
    }

    if(!c->IsMeshed) {
        MAP.erase(coords);
        return;
    }
    c->IsMarkedForDeletion = true;
    {
        MAP.erase(coords);
    }
}
std::unordered_map<glm::i64vec3, ClientChunk*>& ClientChunkManager::GetLoadedChunks(int LOD) {
    return LoadedChunks[LOD];
}
ClientChunk* ClientChunkManager::GetChunk(glm::i64vec3 coords, int LOD) {
    auto& MAP = GetLoadedChunks(LOD);
    std::lock_guard<std::mutex> lock(LoadedChunksMTX[LOD]);
    if(MAP.find(coords) != MAP.end()) return MAP[coords];
    return nullptr;
}
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
void ClientChunkManager::RenderChunks() {
    //all of this is a placeholder
    for(auto& pair : LoadedChunks[0]) {
        GApp->m_BoxOutlineShader.Bind();
        ClientChunk* c = pair.second;

        glm::vec3 ChunkPos = {c->ChunkX * 32, c->ChunkY * 32, c->ChunkZ * 32};
        glm::mat4 mat = glm::translate(glm::mat4(1.0f), ChunkPos);
        mat = glm::scale(mat, glm::vec3(32.0f));

        GApp->m_ChunkRenderer.SetTrans(mat);
        VkDescriptorSet sets[] = { GApp->m_ChunkRenderer.GetChunksSet(GContext->currentFrame) };
        vkCmdBindDescriptorSets(GApp->m_Renderer.GetFrameCommandBuffer(), VK_PIPELINE_BIND_POINT_GRAPHICS, GApp->m_ChunkRenderer.GetChunksPipelineLayout(), 0, 1, sets, 0, nullptr);        
        vkCmdDraw(GApp->m_Renderer.GetFrameCommandBuffer(), 24, 1, 0, 0);

        GApp->m_OpaqueShader.Bind();
        if(!c->IsRenderReady) {
            c->IsRenderReady = true;
            c->UploadMeshData();
        }
        else {  
            //if(c->IsMarkedForDeletion) {
                //continue;
                //temporarily erase chunk without erasing RAM or freeing VRAM cause i am NOT dealing with Vulkan syncronization issues at THIS moment in time okay no fucking way.
            //}
            //if(c->LOD > 0 && !ShouldLODRender(c)) continue;

            c->Render();
        
        }
    }
}

bool ClientChunkManager::HasAllNeighbors(glm::i64vec3 coords, int LOD) {
    static glm::i64vec3 offsets[6] = {
        {1, 0, 0}, {-1, 0, 0},
        {0, 1, 0}, {0, -1, 0},
        {0, 0, 1}, {0, 0, -1}
    };

    auto& MAP = GetLoadedChunks(LOD);
    std::lock_guard<std::mutex> lock(LoadedChunksMTX[LOD]);
    for (auto& of : offsets) {
        if (MAP.find(coords + of) == MAP.end()) return false;
    }
    return true;
}


void ClientChunkManager::PushMesh(ClientChunk* c) {
    c->IsMeshed = true;
    {
        std::unique_lock<std::mutex> lock(MeshMTX);
        MeshQueue.push(c);
    }
    MeshCV.notify_one();
}
void ClientChunkManager::PushRenderReady(ClientChunk* c) {
    std::lock_guard<std::mutex> lock(RenderReadyMTX);
    RenderReadyQueue.push(c);
}

void ClientChunkManager::MeshWorkerLoop() {
    while(ThreadRunning) {
        ClientChunk* c;

        {
            std::unique_lock<std::mutex> lock(MeshMTX);

            MeshCV.wait(lock, [this] { return !MeshQueue.empty() || !ThreadRunning; });

            if (!ThreadRunning) return;

            c = MeshQueue.front();
            MeshQueue.pop();
        }

        c->GenerateMeshData();
        PushRenderReady(c);
    }
}