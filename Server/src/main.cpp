#include <iostream>
#include "Server.h"
#include <string>

int main() {
    std::string chosenIP;
    uint16_t chosenPort;
    std::cout << "Enter IP to open the server on: "; std::cin >> chosenIP;
    std::cout << "Enter a port to open the server on (usually 27015): "; std::cin >> chosenPort;
    ServerProperties props = {chosenIP.data(), chosenPort };

    Server server; //literally starts the entire actual server LMAOOOO
    if(server.Create(props)) {
        std::cout << "successfully created a server BOIIII\n";
    } else {
        std::cout << "Server creation unsuccessful\n";
        return 1;
    }
    server.m_ChunkManager.UpdateChunks(0, 0, 0, 0, 0, 0);
    while(true) {
        std::string cmd;
        std::cin >> cmd;

        if(cmd == "stop") {
            break;
        }
        else if(cmd == "list") {
            auto& playerList = server.m_NetworkManager.GetAllConnections(); //not thread safe for the moment but i dont give a fuck it works fine
            for(auto& client : playerList) {
                std::cout << client.displayName << "\n";
            }
        }
    }
    std::cout << "Shutting down server" << std::endl;
    server.Terminate();
    return 0;
}