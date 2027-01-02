#include "NetworkBase.h"
#pragma comment(lib, "Ws2_32.lib")

void NetworkBase::StartNetworkThread() {
    NetThread = std::thread(&NetworkBase::NetLoop, this);
}
void NetworkBase::CloseNetworkThread() {
    ThreadRunning = false;
    NetThread.join();
}

void NetworkBase::HandleAckPacket(char* payload) {
    ReliableAckPacket* packet = (ReliableAckPacket*)payload;
    std::lock_guard<std::mutex> lock(reliableMTX);
    if(pendingReliablePackets.find(packet->ReliableID) != pendingReliablePackets.end()) {
        free(pendingReliablePackets[packet->ReliableID].EntirePacket);
        pendingReliablePackets.erase(packet->ReliableID);
    }
}



inline uint64_t PackAddress(const sockaddr_in& addr) {
    return (static_cast<uint64_t>(addr.sin_addr.s_addr) << 16) |
            static_cast<uint64_t>(addr.sin_port);
}
void NetworkBase::NetLoop() {
    while(ThreadRunning) {
        sockaddr_in addr;
        size_t len = sizeof(addr);
        recvfrom(UDPSocket, recieveBuff, sizeof(recieveBuff), 0, (sockaddr*)&addr, (int*)&len);

        uint64_t packedAddr = PackAddress(addr);
        PacketHeader* header = (PacketHeader*)recieveBuff;
        char* payload = (char*)((PacketHeader*)recieveBuff + 1);


        //handle reliability
        if(header->IsReliable) {
            payload = recieveBuff + sizeof(PacketHeader) + sizeof(ReliablePacketHeader);
            ReliablePacketHeader* reliableHeader = (ReliablePacketHeader*)(recieveBuff + sizeof(PacketHeader));

            PacketHeader ackHeader;
            ackHeader.type = PacketType::ReliableAck;

            ReliableAckPacket relPacket;
            relPacket.ReliableID = reliableHeader->ReliableID;

            SendPacket<ReliableAckPacket>(ackHeader, relPacket, addr);
        }

        if(header->type == PacketType::ReliableAck) {
            HandleAckPacket(payload);
            continue;
        }
        //-------------
    

        OnPacket(header->type, payload,packedAddr, addr);
    }
}


void NetworkBase::ResendPendingReliablePackets(float DeltaTime) {
    std::lock_guard<std::mutex> lock(reliableMTX);
    for(auto& pair : pendingReliablePackets) {
        PendingReliablePacket& packet = pair.second;    
        packet.time += DeltaTime;

        if(packet.time > 0.1f) {
            packet.time = 0.0f;

            sendto(UDPSocket, packet.EntirePacket, packet.PacketSize, 0, (sockaddr*)&packet.addr, sizeof(packet.addr));
        }
    }
}