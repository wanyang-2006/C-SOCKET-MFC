#include "server.h"
#include <iostream>
#include <sstream>

#ifdef _WIN32
static int socket_set_nonblock(SOCKET s) {
    u_long mode = 1;
    return ioctlsocket(s, FIONBIO, &mode);
}
#else
static int socket_set_nonblock(int s) {
    int flags = fcntl(s, F_GETFL, 0);
    if (flags < 0) return -1;
    return fcntl(s, F_SETFL, flags | O_NONBLOCK);
}
#endif

ChatServer::ChatServer(uint16_t port) : port_(port) {}
ChatServer::~ChatServer() { stop(); }

int ChatServer::socketClose(int fd) {
#ifdef _WIN32
    return closesocket((SOCKET)fd);
#else
    return close(fd);
#endif
}

void ChatServer::start() {
    if (running_.exchange(true)) return;
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2,2), &wsaData);
#endif

    listenFd_ = (int)socket(AF_INET, SOCK_STREAM, 0);
    if (listenFd_ < 0) {
        std::cerr << "socket failed\n";
        running_ = false;
        return;
    }

    int opt = 1;
    setsockopt(listenFd_, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port_);

    if (bind(listenFd_, (sockaddr*)&addr, sizeof(addr)) < 0) {
        std::cerr << "bind failed\n";
        socketClose(listenFd_);
        running_ = false;
        return;
    }
    if (listen(listenFd_, 16) < 0) {
        std::cerr << "listen failed\n";
        socketClose(listenFd_);
        running_ = false;
        return;
    }

    acceptThread_ = std::thread(&ChatServer::acceptLoop, this);
}

void ChatServer::stop() {
    if (!running_.exchange(false)) return;
    socketClose(listenFd_);
    if (acceptThread_.joinable()) acceptThread_.join();

#ifdef _WIN32
    WSACleanup();
#endif
}

void ChatServer::acceptLoop() {
    while (running_) {
        sockaddr_in caddr{};
        socklen_t clen = sizeof(caddr);
        int cfd = (int)accept(listenFd_, (sockaddr*)&caddr, &clen);
        if (cfd < 0) {
#ifdef _WIN32
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
#else
            if (errno == EINTR) continue;
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
#endif
            continue;
        }

        std::lock_guard<std::mutex> lk(mtx_);
        fdToClient_.emplace(cfd, ClientConn{cfd, "", ""});
        std::thread(&ChatServer::clientLoop, this, cfd).detach();
    }
}

void ChatServer::clientLoop(int fd) {
    char buf[4096];
    while (running_) {
        int n = (int)recv(fd, buf, sizeof(buf), 0);
        if (n <= 0) {
            closeFd(fd);
            break;
        }
        std::string chunk(buf, buf + n);
        bool hasNewline = false;
        {
            std::lock_guard<std::mutex> lk(mtx_);
            auto it = fdToClient_.find(fd);
            if (it == fdToClient_.end()) return;
            it->second.recvBuffer += chunk;
            size_t pos;
            while ((pos = it->second.recvBuffer.find('\n')) != std::string::npos) {
                std::string line = it->second.recvBuffer.substr(0, pos + 1);
                it->second.recvBuffer.erase(0, pos + 1);
                auto msgOpt = chat::decode(line);
                if (msgOpt) handleMessage(fd, *msgOpt);
            }
        }
    }
}

void ChatServer::closeFd(int fd) {
    std::lock_guard<std::mutex> lk(mtx_);
    auto it = fdToClient_.find(fd);
    if (it != fdToClient_.end()) {
        if (!it->second.username.empty()) {
            userToFd_.erase(it->second.username);
        }
        socketClose(fd);
        fdToClient_.erase(it);
    }
}

void ChatServer::sendToFd(int fd, const chat::Message& msg) {
    auto s = chat::encode(msg);
    send(fd, s.c_str(), (int)s.size(), 0);
}

void ChatServer::sendToUser(const std::string& user, const chat::Message& msg) {
    auto it = userToFd_.find(user);
    if (it != userToFd_.end()) {
        sendToFd(it->second, msg);
    }
}

void ChatServer::broadcastToGroup(const std::string& group, const chat::Message& msg) {
    auto gIt = groups_.find(group);
    if (gIt == groups_.end()) return;
    for (const auto& member : gIt->second.members) {
        sendToUser(member, msg);
    }
}

void ChatServer::handleMessage(int fd, const chat::Message& msg) {
    std::lock_guard<std::mutex> lk(mtx_);
    auto& conn = fdToClient_.at(fd);

    auto type = msg.type;

    auto replyOk = [&](const std::string& t){ chat::Message r{t, {}}; chat::setField(r, "ok", "1"); sendToFd(fd, r); };
    auto replyErr = [&](const std::string& t, const std::string& e){ chat::Message r{t, {}}; chat::setField(r, "ok", "0"); chat::setField(r, "error", e); sendToFd(fd, r); };

    if (type == "REGISTER") {
        auto username = chat::getField(msg, "username").value_or("");
        auto password = chat::getField(msg, "password").value_or("");
        if (username.empty() || password.empty()) {
            replyErr("REGISTER_ACK", "用户名或密码为空");
            return;
        }
        if (users_.count(username)) {
            replyErr("REGISTER_ACK", "用户已存在");
            return;
        }
        users_[username] = UserInfo{password, {}};
        conn.username = username;
        userToFd_[username] = fd;
        replyOk("REGISTER_ACK");
        return;
    }
    if (type == "LOGIN") {
        auto username = chat::getField(msg, "username").value_or("");
        auto password = chat::getField(msg, "password").value_or("");
        auto it = users_.find(username);
        if (it == users_.end() || it->second.password != password) {
            replyErr("LOGIN_ACK", "用户名或密码错误");
            return;
        }
        conn.username = username;
        userToFd_[username] = fd;
        replyOk("LOGIN_ACK");
        return;
    }

    if (conn.username.empty()) {
        replyErr("ERROR", "请先登录");
        return;
    }

    if (type == "ADD_FRIEND") {
        auto target = chat::getField(msg, "target").value_or("");
        if (!users_.count(target)) { replyErr("ADD_FRIEND_ACK", "好友不存在"); return; }
        users_[conn.username].friends.insert(target);
        users_[target].friends.insert(conn.username);
        replyOk("ADD_FRIEND_ACK");
        // notify target if online
        chat::Message n{"FRIEND_ADDED", {}}; chat::setField(n, "user", conn.username);
        sendToUser(target, n);
        return;
    }

    if (type == "CREATE_GROUP") {
        auto group = chat::getField(msg, "group").value_or("");
        if (group.empty()) { replyErr("CREATE_GROUP_ACK", "群名不能为空"); return; }
        if (groups_.count(group)) { replyErr("CREATE_GROUP_ACK", "群已存在"); return; }
        GroupInfo g; g.members.insert(conn.username);
        groups_[group] = std::move(g);
        replyOk("CREATE_GROUP_ACK");
        return;
    }

    if (type == "JOIN_GROUP") {
        auto group = chat::getField(msg, "group").value_or("");
        auto itg = groups_.find(group);
        if (itg == groups_.end()) { replyErr("JOIN_GROUP_ACK", "群不存在"); return; }
        itg->second.members.insert(conn.username);
        replyOk("JOIN_GROUP_ACK");
        return;
    }

    if (type == "SEND_MSG") {
        auto scope = chat::getField(msg, "scope").value_or("user"); // user/group
        auto to = chat::getField(msg, "to").value_or("");
        auto body = chat::getField(msg, "body").value_or("");
        if (scope == "user") {
            chat::Message m{"RECV_MSG", {}}; chat::setField(m, "from", conn.username); chat::setField(m, "body", body);
            sendToUser(to, m);
            replyOk("SEND_MSG_ACK");
            return;
        } else if (scope == "group") {
            chat::Message m{"RECV_GROUP_MSG", {}}; chat::setField(m, "from", conn.username); chat::setField(m, "group", to); chat::setField(m, "body", body);
            broadcastToGroup(to, m);
            replyOk("SEND_MSG_ACK");
            return;
        }
        replyErr("SEND_MSG_ACK", "无效的范围");
        return;
    }

    chat::Message e{"ERROR", {}}; chat::setField(e, "error", "未知类型"); sendToFd(fd, e);
}
