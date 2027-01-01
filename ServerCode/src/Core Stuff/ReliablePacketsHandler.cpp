#include "ReliablePacketsHandler.h"

void ReliablePacketsHandler::HandleAckPacket(char* payload) {
    ReliableAckPacket* packet = (ReliableAckPacket*)payload;
    if(pendingReliablePackets.find(packet->ReliableID) != pendingReliablePackets.end()) {
        free(pendingReliablePackets[packet->ReliableID]);
        pendingReliablePackets.erase(packet->ReliableID);
    }
}