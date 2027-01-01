#include <iostream>
#include "Server.h"

int main() {

    ServerProperties props = {"127.0.0.1", 27015 };

    Server server; //literally starts the entire actual server LMAOOOO
    if(server.Create(props)) {
        std::cout << "successfully created a server BOIIII\n";
    } else {
        std::cout << "Server creation unsuccessful\n";
        return 1;
    }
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