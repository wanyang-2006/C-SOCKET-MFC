#pragma once
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <thread>
#include <mutex>
#include <optional>
#include <atomic>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#endif

#include "chat/protocol.h"

class ChatServer {
public:
    explicit ChatServer(uint16_t port);
    ~ChatServer();

    void start();
    void stop();

private:
    struct UserInfo {
        std::string password;
        std::unordered_set<std::string> friends;
    };

    struct ClientConn {
        int fd;
        std::string username; // empty until logged in/registered
        std::string recvBuffer;
    };

    struct GroupInfo {
        std::unordered_set<std::string> members;
    };

    uint16_t port_;
    std::atomic<bool> running_{false};
    std::thread acceptThread_;
    std::mutex mtx_;

    int listenFd_ = -1;
    std::unordered_map<int, ClientConn> fdToClient_;
    std::unordered_map<std::string, int> userToFd_;
    std::unordered_map<std::string, UserInfo> users_;
    std::unordered_map<std::string, GroupInfo> groups_;

    void acceptLoop();
    void clientLoop(int fd);
    void closeFd(int fd);

    void handleMessage(int fd, const chat::Message& msg);

    void sendToFd(int fd, const chat::Message& msg);
    void sendToUser(const std::string& user, const chat::Message& msg);
    void broadcastToGroup(const std::string& group, const chat::Message& msg);

    static int socketClose(int fd);
};
