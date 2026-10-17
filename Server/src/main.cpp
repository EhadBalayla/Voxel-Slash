#include <iostream>
#include "Server.h"

int main() {
    std::string gatheredIP;
    std::string gatheredPort;

    std::cout << "Please enter an IP Address: ";
    std::cin >> gatheredIP;
    std::cout << "Please enter a PORT: ";
    std::cin >> gatheredPort;

    ServerProperties props = {gatheredIP.data(), gatheredPort.data() };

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
    }
    std::cout << "Shutting down server" << std::endl;
    return 0;
}