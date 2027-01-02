#include "TickManager.h"
#include "Server.h"
#include <iostream>
#include <chrono>

bool TickManager::Create() {
    tickThread = std::thread(&TickManager::TickLoop, this);
    std::cout << "Started off the ticking thread\n";

    return true;
}
void TickManager::Terminate() {
    ThreadLooping = false;
    tickThread.join();
    std::cout << "Stopped the ticking thread\n";
}
static float LastTime = 0.0f;
void TickManager::TickLoop() {
    while(ThreadLooping) {
        auto tickStart = std::chrono::steady_clock::now();

        
        float CurrentFrame = std::chrono::duration<float>(tickStart.time_since_epoch()).count();
        DeltaTime = CurrentFrame - LastTime;
        LastTime = CurrentFrame;

        GServer->m_NetworkManager.ResendPendingReliablePackets(DeltaTime);
        
        GServer->m_EntityManager.TickEntities();

        GServer->m_NetworkManager.SendEntitiesData();


        auto tickEnd = std::chrono::steady_clock::now();
        std::chrono::duration<float> elapsed = tickEnd - tickStart;
        float timeToWait = tickDuration - elapsed.count();

        if(timeToWait > 0.0f) {
            std::this_thread::sleep_for(std::chrono::duration<float>(timeToWait));
        }
    }
}