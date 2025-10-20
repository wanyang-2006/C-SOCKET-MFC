#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <stdio.h>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <unordered_map>

#pragma comment(lib, "Ws2_32.lib")

static const int SERVER_PORT = 5555;
static const int MAX_CLIENTS = 128;

struct ClientInfo {
    SOCKET socket;
    std::string name; // simple nickname
};

std::mutex g_clientsMutex;
std::vector<ClientInfo> g_clients;

void broadcastMessage(const std::string& msg, SOCKET except = INVALID_SOCKET) {
    std::lock_guard<std::mutex> lock(g_clientsMutex);
    for (auto& c : g_clients) {
        if (c.socket != except) {
            int len = (int)msg.size();
            send(c.socket, (const char*)&len, sizeof(len), 0);
            send(c.socket, msg.c_str(), len, 0);
        }
    }
}

void sendToClient(SOCKET s, const std::string& msg) {
    int len = (int)msg.size();
    send(s, (const char*)&len, sizeof(len), 0);
    send(s, msg.c_str(), len, 0);
}

void removeClient(SOCKET s) {
    std::lock_guard<std::mutex> lock(g_clientsMutex);
    for (auto it = g_clients.begin(); it != g_clients.end(); ++it) {
        if (it->socket == s) {
            closesocket(it->socket);
            g_clients.erase(it);
            break;
        }
    }
}

void handleClient(SOCKET clientSocket) {
    char nameBuf[64] = {0};
    // Protocol: first message is client's nickname (length-prefixed)
    int nameLen = 0;
    int recvd = recv(clientSocket, (char*)&nameLen, sizeof(nameLen), MSG_WAITALL);
    if (recvd <= 0) { removeClient(clientSocket); return; }
    if (nameLen <= 0 || nameLen >= (int)sizeof(nameBuf)) { removeClient(clientSocket); return; }
    recvd = recv(clientSocket, nameBuf, nameLen, MSG_WAITALL);
    if (recvd <= 0) { removeClient(clientSocket); return; }
    std::string nickname(nameBuf, nameLen);

    {
        std::lock_guard<std::mutex> lock(g_clientsMutex);
        g_clients.push_back({clientSocket, nickname});
    }

    broadcastMessage("[系统] " + nickname + " 已上线");

    // message loop
    while (true) {
        int len = 0;
        int r = recv(clientSocket, (char*)&len, sizeof(len), MSG_WAITALL);
        if (r <= 0) break;
        if (len <= 0 || len > 4096) { break; }
        std::string msg(len, '\0');
        r = recv(clientSocket, &msg[0], len, MSG_WAITALL);
        if (r <= 0) break;

        // Simple commands:
        // @all: group message
        // @name: private message to a friend
        if (msg.rfind("@all ", 0) == 0) {
            std::string body = msg.substr(5);
            broadcastMessage(nickname + ": " + body, INVALID_SOCKET);
        } else if (msg.rfind("@", 0) == 0) {
            size_t sp = msg.find(' ');
            if (sp != std::string::npos) {
                std::string target = msg.substr(1, sp - 1);
                std::string body = msg.substr(sp + 1);
                SOCKET targetSock = INVALID_SOCKET;
                {
                    std::lock_guard<std::mutex> lock(g_clientsMutex);
                    for (auto& c : g_clients) {
                        if (c.name == target) { targetSock = c.socket; break; }
                    }
                }
                if (targetSock != INVALID_SOCKET) {
                    sendToClient(targetSock, "[私信] " + nickname + ": " + body);
                } else {
                    sendToClient(clientSocket, "[系统] 未找到好友: " + target);
                }
            }
        } else {
            // default broadcast to all
            broadcastMessage(nickname + ": " + msg, clientSocket);
        }
    }

    broadcastMessage("[系统] " + nickname + " 已下线", clientSocket);
    removeClient(clientSocket);
}

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        printf("WSAStartup failed\n");
        return 1;
    }

    SOCKET listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSocket == INVALID_SOCKET) {
        printf("socket failed\n");
        WSACleanup();
        return 1;
    }

    sockaddr_in service{};
    service.sin_family = AF_INET;
    service.sin_addr.s_addr = htonl(INADDR_ANY);
    service.sin_port = htons(SERVER_PORT);

    int opt = 1; setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

    if (bind(listenSocket, (SOCKADDR*)&service, sizeof(service)) == SOCKET_ERROR) {
        printf("bind failed\n");
        closesocket(listenSocket);
        WSACleanup();
        return 1;
    }

    if (listen(listenSocket, SOMAXCONN) == SOCKET_ERROR) {
        printf("listen failed\n");
        closesocket(listenSocket);
        WSACleanup();
        return 1;
    }

    printf("ChatServer listening on port %d...\n", SERVER_PORT);

    std::vector<std::thread> threads;
    while (true) {
        sockaddr_in clientAddr{}; int addrLen = sizeof(clientAddr);
        SOCKET clientSocket = accept(listenSocket, (SOCKADDR*)&clientAddr, &addrLen);
        if (clientSocket == INVALID_SOCKET) { continue; }
        if ((int)g_clients.size() >= MAX_CLIENTS) { closesocket(clientSocket); continue; }
        threads.emplace_back(handleClient, clientSocket);
        threads.back().detach();
    }

    closesocket(listenSocket);
    WSACleanup();
    return 0;
}
