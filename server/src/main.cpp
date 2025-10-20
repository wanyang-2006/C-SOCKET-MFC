#include "server.h"
#include <iostream>
#include <csignal>

int main(int argc, char** argv) {
    uint16_t port = 5555;
    if (argc > 1) {
        port = static_cast<uint16_t>(std::stoi(argv[1]));
    }
    ChatServer server(port);
    server.start();
    std::cout << "Chat server started on port " << port << "\n";

    std::signal(SIGINT, [](int){ std::cout << "\nStopping...\n"; });

    // Run until killed
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    return 0;
}
