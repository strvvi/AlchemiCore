#include "BotBridge.h"

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <cstring>

#ifndef _WIN32
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace {

#ifndef _WIN32
void setNonBlocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags >= 0) {
        fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    }
}
#endif

bool extractJsonString(const std::string& json, const char* key, std::string& out) {
    std::string pat = std::string("\"") + key + "\"";
    size_t pos = json.find(pat);
    if (pos == std::string::npos) return false;
    pos = json.find(':', pos + pat.size());
    if (pos == std::string::npos) return false;
    size_t q1 = json.find('"', pos + 1);
    if (q1 == std::string::npos) return false;
    size_t q2 = json.find('"', q1 + 1);
    if (q2 == std::string::npos) return false;
    out = json.substr(q1 + 1, q2 - q1 - 1);
    return true;
}

bool extractJsonNumber(const std::string& json, const char* key, double& out) {
    std::string pat = std::string("\"") + key + "\"";
    size_t pos = json.find(pat);
    if (pos == std::string::npos) return false;
    pos = json.find(':', pos + pat.size());
    if (pos == std::string::npos) return false;
    ++pos;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t')) ++pos;
    if (pos >= json.size()) return false;
    char* endPtr = nullptr;
    out = std::strtod(json.c_str() + pos, &endPtr);
    return endPtr != (json.c_str() + pos);
}

} // namespace

BotBridge::~BotBridge() {
    stop();
}

bool BotBridge::start(int port) {
#ifndef _WIN32
    if (listenFd >= 0) return true;

    listenFd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listenFd < 0) return false;

    int opt = 1;
    ::setsockopt(listenFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    setNonBlocking(listenFd);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // 127.0.0.1 only
    addr.sin_port = htons(static_cast<uint16_t>(port));

    if (::bind(listenFd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        ::close(listenFd);
        listenFd = -1;
        return false;
    }

    if (::listen(listenFd, 2) < 0) {
        ::close(listenFd);
        listenFd = -1;
        return false;
    }
    return true;
#else
    (void)port;
    return false;
#endif
}

void BotBridge::stop() {
#ifndef _WIN32
    closeClient();
    if (listenFd >= 0) {
        ::close(listenFd);
        listenFd = -1;
    }
#endif
}

void BotBridge::closeClient() {
#ifndef _WIN32
    if (clientFd >= 0) {
        ::close(clientFd);
        clientFd = -1;
    }
#endif
    recvBuffer.clear();
    currentCmd = BotCommand{};
    lastCommandAge = 999.0f;
}

void BotBridge::clearOneShotActions() {
    currentCmd.skill = false;
    currentCmd.dash = false;
    currentCmd.stasis = false;
    currentCmd.reqStart = false;
    currentCmd.reqBuySlot = -1;
    currentCmd.reqBuyClutch = -1;
    currentCmd.reqSwapClutch = -1;
    currentCmd.reqCloseShop = false;
    currentCmd.reqNextChapter = false;
}

void BotBridge::poll(float dt) {
#ifndef _WIN32
    if (listenFd < 0) return;

    lastCommandAge += dt;

    // Accept incoming external bot connection (replace old if any)
    sockaddr_in clientAddr{};
    socklen_t clientLen = sizeof(clientAddr);
    int newFd = ::accept(listenFd, reinterpret_cast<sockaddr*>(&clientAddr), &clientLen);
    if (newFd >= 0) {
        closeClient();
        clientFd = newFd;
        setNonBlocking(clientFd);
        int one = 1;
        ::setsockopt(clientFd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
#ifdef SO_NOSIGPIPE
        ::setsockopt(clientFd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof(one));
#endif
        lastCommandAge = 0.0f;
    }

    if (clientFd < 0) return;

    char buf[4096];
    for (int iter = 0; iter < 8; ++iter) {
        ssize_t n = ::recv(clientFd, buf, sizeof(buf), 0);
        if (n > 0) {
            recvBuffer.append(buf, static_cast<size_t>(n));
            if (recvBuffer.size() > 65536) {
                recvBuffer.erase(0, recvBuffer.size() - 8192);
            }
        } else if (n == 0) {
            closeClient();
            return;
        } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                break;
            }
            closeClient();
            return;
        }
    }

    size_t nl = std::string::npos;
    while ((nl = recvBuffer.find('\n')) != std::string::npos) {
        std::string line = recvBuffer.substr(0, nl);
        recvBuffer.erase(0, nl + 1);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) {
            processLine(line);
        }
    }
#else
    (void)dt;
#endif
}

void BotBridge::processLine(const std::string& line) {
    std::string cmd;
    if (!extractJsonString(line, "cmd", cmd)) return;

    lastCommandAge = 0.0f;
    double val = 0.0;

    if (cmd == "control") {
        currentCmd.active = true;
        if (extractJsonNumber(line, "mx", val)) currentCmd.moveX = static_cast<float>(val);
        if (extractJsonNumber(line, "my", val)) currentCmd.moveY = static_cast<float>(val);
        if (extractJsonNumber(line, "ax", val)) currentCmd.aimX = static_cast<float>(val);
        if (extractJsonNumber(line, "ay", val)) currentCmd.aimY = static_cast<float>(val);
        if (extractJsonNumber(line, "fire", val)) currentCmd.fire = (val != 0.0);
        if (extractJsonNumber(line, "elem", val)) currentCmd.element = static_cast<int>(val);
        if (extractJsonNumber(line, "skill", val) && val != 0.0) currentCmd.skill = true;
        if (extractJsonNumber(line, "dash", val) && val != 0.0) currentCmd.dash = true;
        if (extractJsonNumber(line, "stasis", val) && val != 0.0) currentCmd.stasis = true;
    } else if (cmd == "start") {
        currentCmd.active = true;
        currentCmd.reqStart = true;
        if (extractJsonNumber(line, "char", val)) currentCmd.startChar = static_cast<int>(val);
        if (extractJsonNumber(line, "chapter", val)) currentCmd.startChapter = static_cast<int>(val);
    } else if (cmd == "buy") {
        currentCmd.active = true;
        if (extractJsonNumber(line, "slot", val)) currentCmd.reqBuySlot = static_cast<int>(val);
    } else if (cmd == "buy_clutch") {
        currentCmd.active = true;
        if (extractJsonNumber(line, "slot", val)) currentCmd.reqBuyClutch = static_cast<int>(val);
    } else if (cmd == "swap_clutch") {
        currentCmd.active = true;
        if (extractJsonNumber(line, "slot", val)) currentCmd.reqSwapClutch = static_cast<int>(val);
    } else if (cmd == "close_shop") {
        currentCmd.active = true;
        currentCmd.reqCloseShop = true;
    } else if (cmd == "next_chapter") {
        currentCmd.active = true;
        currentCmd.reqNextChapter = true;
    } else if (cmd == "release") {
        currentCmd.active = false;
    }
}

void BotBridge::sendStateJson(const std::string& jsonLine) {
#ifndef _WIN32
    if (clientFd < 0) return;
    std::string payload = jsonLine;
    if (payload.empty() || payload.back() != '\n') payload.push_back('\n');
#ifdef MSG_NOSIGNAL
    ssize_t sent = ::send(clientFd, payload.data(), payload.size(), MSG_NOSIGNAL);
#else
    ssize_t sent = ::send(clientFd, payload.data(), payload.size(), 0);
#endif
    if (sent < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
        closeClient();
    }
#else
    (void)jsonLine;
#endif
}
