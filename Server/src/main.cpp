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
    }
    std::cout << "Shutting down server" << std::endl;
    return 0;
}