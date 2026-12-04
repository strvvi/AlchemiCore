#include "NetworkManager.h"

#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace {
constexpr uint32_t PKT_MAGIC = 0x414C4348u; // "ALCH"
constexpr float PEER_TIMEOUT_SEC = 4.5f;

// Pure-C++ IPv4 helpers (immune to MinGW/Windows SDK _WIN32_WINNT header-order quirks)
bool parseIpv4(const std::string& ip, in_addr& outAddr) {
    unsigned int a = 0, b = 0, c = 0, d = 0;
    char extra = 0;
    if (std::sscanf(ip.c_str(), "%u.%u.%u.%u%c", &a, &b, &c, &d, &extra) != 4) return false;
    if (a > 255 || b > 255 || c > 255 || d > 255) return false;
    uint32_t hostOrder = (a << 24) | (b << 16) | (c << 8) | d;
    outAddr.s_addr = htonl(hostOrder);
    return true;
}

std::string formatIpv4(const in_addr& addr) {
    uint32_t h = ntohl(addr.s_addr);
    char buf[32]{};
    std::snprintf(buf, sizeof(buf), "%u.%u.%u.%u",
                  (h >> 24) & 0xFFu, (h >> 16) & 0xFFu, (h >> 8) & 0xFFu, h & 0xFFu);
    return std::string(buf);
}

#ifdef _WIN32
using SockLenType = int;
using RecvResult = int;
void ensureNetSubsystemInit() {
    static bool wsaReady = false;
    if (!wsaReady) {
        WSADATA wsa{};
        if (WSAStartup(MAKEWORD(2, 2), &wsa) == 0) {
            wsaReady = true;
        }
    }
}
void closeSocketHandle(uintptr_t fd) {
    closesocket(static_cast<SOCKET>(fd));
}
bool setNonBlocking(uintptr_t fd) {
    u_long mode = 1;
    return ioctlsocket(static_cast<SOCKET>(fd), FIONBIO, &mode) == 0;
}
void sleepMs(unsigned int ms) {
    Sleep(ms);
}
#else
using SockLenType = socklen_t;
using RecvResult = ssize_t;
void ensureNetSubsystemInit() {}
void closeSocketHandle(int fd) {
    close(fd);
}
bool setNonBlocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) return false;
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
}
void sleepMs(unsigned int ms) {
    usleep(ms * 1000u);
}
#endif

enum PacketType : uint8_t {
    PKT_BEACON = 1,
    PKT_HELLO = 2,
    PKT_LOBBY_STATE = 3,
    PKT_CLIENT_INPUT = 4,
    PKT_GAME_SNAPSHOT = 5,
    PKT_COOP_SNAPSHOT = 6
};

#pragma pack(push, 1)
struct PacketHeader {
    uint32_t magic;
    uint8_t type;
};

struct BeaconWire {
    PacketHeader hdr;
    uint8_t hostChar;
    uint8_t isCoopRoom;
    uint16_t gamePort;
};

struct HelloWire {
    PacketHeader hdr;
    uint8_t clientChar;
};

struct LobbyStateWire {
    PacketHeader hdr;
    uint8_t hostChar;
    uint8_t clientChar;
    uint8_t matchStarted;
    uint8_t isCoopRoom;
    uint8_t hardMode;
    uint32_t matchSeq;
};

struct InputWire {
    PacketHeader hdr;
    NetInputPacket payload;
};

struct SnapshotWire {
    PacketHeader hdr;
    NetDuelSnapshot payload;
};

struct CoopSnapshotWire {
    PacketHeader hdr;
    NetCoopSnapshot payload;
};
#pragma pack(pop)
} // namespace

NetworkManager::~NetworkManager() {
    closeSockets();
}

std::string NetworkManager::detectLocalIpAddress() {
    ensureNetSubsystemInit();
#ifdef _WIN32
    // Non-sending UDP route lookup to determine active LAN IPv4 address cleanly on Windows
    SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s == INVALID_SOCKET) return "127.0.0.1";
    sockaddr_in remote{};
    remote.sin_family = AF_INET;
    remote.sin_port = htons(53);
    parseIpv4("8.8.8.8", remote.sin_addr);
    std::string result = "127.0.0.1";
    if (connect(s, reinterpret_cast<sockaddr*>(&remote), sizeof(remote)) == 0) {
        sockaddr_in local{};
        int len = sizeof(local);
        if (getsockname(s, reinterpret_cast<sockaddr*>(&local), &len) == 0) {
            result = formatIpv4(local.sin_addr);
        }
    }
    closesocket(s);
    return result;
#else
    struct ifaddrs* ifaddr = nullptr;
    if (getifaddrs(&ifaddr) != 0 || !ifaddr) {
        return "127.0.0.1";
    }

    std::string fallback = "127.0.0.1";
    std::string best;
    for (struct ifaddrs* ifa = ifaddr; ifa != nullptr; ifa = ifa->ifa_next) {
        if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET) continue;
        auto* sin = reinterpret_cast<struct sockaddr_in*>(ifa->ifa_addr);
        char buf[INET_ADDRSTRLEN]{};
        if (!inet_ntop(AF_INET, &sin->sin_addr, buf, sizeof(buf))) continue;
        std::string ip(buf);
        if (ip == "127.0.0.1" || ip.rfind("169.254.", 0) == 0) continue;

        std::string name(ifa->ifa_name ? ifa->ifa_name : "");
        if (name == "en0" || name == "en1") {
            best = ip;
            break;
        }
        if (fallback == "127.0.0.1") {
            fallback = ip;
        }
    }
    freeifaddrs(ifaddr);
    return !best.empty() ? best : fallback;
#endif
}

void NetworkManager::closeSockets() {
    if (gameSock != INVALID_SOCK) {
        closeSocketHandle(gameSock);
        gameSock = INVALID_SOCK;
    }
    if (discSock != INVALID_SOCK) {
        closeSocketHandle(discSock);
        discSock = INVALID_SOCK;
    }
}

void NetworkManager::disconnect() {
    closeSockets();
    role = NetRole::NONE;
    connected = false;
    timedOut = false;
    peerAddrValid = false;
    peerIpBe = 0;
    peerPortBe = 0;
    peerIp.clear();
    statusText.clear();
    discoveredRooms.clear();
    hasPendingInput = false;
    hasPendingSnap = false;
    hasPendingCoopSnap = false;
    lastAppliedInputSeq = 0;
    lastSnapTick = 0;
    lastCoopSnapTick = 0;
    timeSinceLastPeerPkt = 0.0f;
    lobbyState = NetLobbyState{};
}

bool NetworkManager::startHost(uint16_t gamePort, uint16_t discoveryPort) {
    ensureNetSubsystemInit();
    disconnect();
    role = NetRole::HOST;
    activeGamePort = gamePort;
    activeDiscPort = discoveryPort;
    localIp = detectLocalIpAddress();

    gameSock = static_cast<SocketHandle>(socket(AF_INET, SOCK_DGRAM, 0));
    if (gameSock == INVALID_SOCK) {
        statusText = "無法建立區網通訊埠";
        role = NetRole::NONE;
        return false;
    }

    int reuse = 1;
    setsockopt(gameSock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse), sizeof(reuse));
    setNonBlocking(gameSock);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(gamePort);
    if (bind(gameSock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        closeSockets();
        role = NetRole::NONE;
        statusText = "連接埠 " + std::to_string(gamePort) + " 已被佔用";
        return false;
    }

    // Separate broadcast socket for LAN auto-discovery beacons
    discSock = static_cast<SocketHandle>(socket(AF_INET, SOCK_DGRAM, 0));
    if (discSock != INVALID_SOCK) {
        int bcast = 1;
        setsockopt(discSock, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&bcast), sizeof(bcast));
        setNonBlocking(discSock);
    }

    beaconTimer = 0.0f;
    statusText = "已開房！本機 IP：" + localIp + "（等待紅方加入...）";
    return true;
}

bool NetworkManager::startClientDiscovery(uint16_t discoveryPort) {
    ensureNetSubsystemInit();
    disconnect();
    role = NetRole::CLIENT;
    activeDiscPort = discoveryPort;
    localIp = detectLocalIpAddress();

    discSock = static_cast<SocketHandle>(socket(AF_INET, SOCK_DGRAM, 0));
    if (discSock != INVALID_SOCK) {
        int reuse = 1;
        setsockopt(discSock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse), sizeof(reuse));
#if defined(SO_REUSEPORT) && !defined(_WIN32)
        setsockopt(discSock, SOL_SOCKET, SO_REUSEPORT, reinterpret_cast<const char*>(&reuse), sizeof(reuse));
#endif
        setNonBlocking(discSock);

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons(discoveryPort);
        if (bind(discSock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
            closeSocketHandle(discSock);
            discSock = INVALID_SOCK;
        }
    }

    statusText = "正在搜尋區網房間，或直接輸入房主 IP 連線";
    return true;
}

bool NetworkManager::connectToHost(const std::string& hostIp, uint16_t gamePort) {
    ensureNetSubsystemInit();
    if (role != NetRole::CLIENT) {
        startClientDiscovery(activeDiscPort);
    }

    in_addr parsed{};
    if (!parseIpv4(hostIp, parsed)) {
        statusText = "IP 格式錯誤：" + hostIp;
        return false;
    }

    if (gameSock != INVALID_SOCK) {
        closeSocketHandle(gameSock);
        gameSock = INVALID_SOCK;
    }

    gameSock = static_cast<SocketHandle>(socket(AF_INET, SOCK_DGRAM, 0));
    if (gameSock == INVALID_SOCK) {
        statusText = "無法建立連線 Socket";
        return false;
    }
    setNonBlocking(gameSock);

    peerIpBe = parsed.s_addr;
    peerPortBe = htons(gamePort);
    peerAddrValid = true;
    peerIp = hostIp;
    connected = false;
    timedOut = false;
    timeSinceLastPeerPkt = 0.0f;
    helloTimer = 0.0f;
    lastSnapTick = 0;
    lastCoopSnapTick = 0;
    statusText = "正在連線至 " + hostIp + "...";
    return true;
}

void NetworkManager::broadcastDiscoveryBeacon(CharacterId hostChar, bool isCoopRoom) {
    if (discSock == INVALID_SOCK) return;

    BeaconWire pkt{};
    pkt.hdr.magic = PKT_MAGIC;
    pkt.hdr.type = PKT_BEACON;
    pkt.hostChar = static_cast<uint8_t>(hostChar);
    pkt.isCoopRoom = isCoopRoom ? 1 : 0;
    pkt.gamePort = activeGamePort;

    sockaddr_in bcastAddr{};
    bcastAddr.sin_family = AF_INET;
    bcastAddr.sin_port = htons(activeDiscPort);
    bcastAddr.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    sendto(discSock, reinterpret_cast<const char*>(&pkt), static_cast<int>(sizeof(pkt)), 0,
           reinterpret_cast<sockaddr*>(&bcastAddr), sizeof(bcastAddr));

    // Also send to 127.0.0.1 so same-machine dual-window testing discovers the room instantly!
    sockaddr_in loAddr{};
    loAddr.sin_family = AF_INET;
    loAddr.sin_port = htons(activeDiscPort);
    parseIpv4("127.0.0.1", loAddr.sin_addr);
    sendto(discSock, reinterpret_cast<const char*>(&pkt), static_cast<int>(sizeof(pkt)), 0,
           reinterpret_cast<sockaddr*>(&loAddr), sizeof(loAddr));
}

void NetworkManager::sendLobbyState(CharacterId hostChar, CharacterId clientChar, bool matchStarted, uint32_t matchSeq,
                                    bool isCoopRoom, bool hardMode) {
    if (role != NetRole::HOST || gameSock == INVALID_SOCK || !peerAddrValid) return;

    LobbyStateWire pkt{};
    pkt.hdr.magic = PKT_MAGIC;
    pkt.hdr.type = PKT_LOBBY_STATE;
    pkt.hostChar = static_cast<uint8_t>(hostChar);
    pkt.clientChar = static_cast<uint8_t>(clientChar);
    pkt.matchStarted = matchStarted ? 1 : 0;
    pkt.isCoopRoom = isCoopRoom ? 1 : 0;
    pkt.hardMode = hardMode ? 1 : 0;
    pkt.matchSeq = matchSeq;

    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_addr.s_addr = peerIpBe;
    dest.sin_port = peerPortBe;
    sendto(gameSock, reinterpret_cast<const char*>(&pkt), static_cast<int>(sizeof(pkt)), 0,
           reinterpret_cast<sockaddr*>(&dest), sizeof(dest));
}

void NetworkManager::sendClientLobbyHello(CharacterId clientChar) {
    if (role != NetRole::CLIENT || gameSock == INVALID_SOCK || !peerAddrValid) return;

    HelloWire pkt{};
    pkt.hdr.magic = PKT_MAGIC;
    pkt.hdr.type = PKT_HELLO;
    pkt.clientChar = static_cast<uint8_t>(clientChar);

    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_addr.s_addr = peerIpBe;
    dest.sin_port = peerPortBe;
    sendto(gameSock, reinterpret_cast<const char*>(&pkt), static_cast<int>(sizeof(pkt)), 0,
           reinterpret_cast<sockaddr*>(&dest), sizeof(dest));
}

void NetworkManager::sendClientInput(const NetInputPacket& input) {
    if (role != NetRole::CLIENT || gameSock == INVALID_SOCK || !peerAddrValid) return;

    InputWire pkt{};
    pkt.hdr.magic = PKT_MAGIC;
    pkt.hdr.type = PKT_CLIENT_INPUT;
    pkt.payload = input;

    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_addr.s_addr = peerIpBe;
    dest.sin_port = peerPortBe;
    sendto(gameSock, reinterpret_cast<const char*>(&pkt), static_cast<int>(sizeof(pkt)), 0,
           reinterpret_cast<sockaddr*>(&dest), sizeof(dest));
}

void NetworkManager::sendSnapshot(const NetDuelSnapshot& snap) {
    if (role != NetRole::HOST || gameSock == INVALID_SOCK || !peerAddrValid) return;

    SnapshotWire pkt{};
    pkt.hdr.magic = PKT_MAGIC;
    pkt.hdr.type = PKT_GAME_SNAPSHOT;
    pkt.payload = snap;

    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_addr.s_addr = peerIpBe;
    dest.sin_port = peerPortBe;
    sendto(gameSock, reinterpret_cast<const char*>(&pkt), static_cast<int>(sizeof(pkt)), 0,
           reinterpret_cast<sockaddr*>(&dest), sizeof(dest));
}

void NetworkManager::sendCoopSnapshot(const NetCoopSnapshot& snap) {
    if (role != NetRole::HOST || gameSock == INVALID_SOCK || !peerAddrValid) return;

    CoopSnapshotWire pkt{};
    pkt.hdr.magic = PKT_MAGIC;
    pkt.hdr.type = PKT_COOP_SNAPSHOT;
    pkt.payload = snap;

    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_addr.s_addr = peerIpBe;
    dest.sin_port = peerPortBe;
    sendto(gameSock, reinterpret_cast<const char*>(&pkt), static_cast<int>(sizeof(pkt)), 0,
           reinterpret_cast<sockaddr*>(&dest), sizeof(dest));
}

void NetworkManager::poll(float dt, CharacterId localChar, bool matchStarted, uint32_t matchSeq,
                          bool isCoopRoom, bool hardMode) {
    if (role == NetRole::NONE) return;

    // 1) Discovery beacons (Host broadcasts; Client listens)
    if (role == NetRole::HOST && !matchStarted) {
        beaconTimer -= dt;
        if (beaconTimer <= 0.0f) {
            beaconTimer = 0.6f;
            broadcastDiscoveryBeacon(localChar, isCoopRoom);
        }
    } else if (role == NetRole::CLIENT && discSock != INVALID_SOCK) {
        for (auto& room : discoveredRooms) room.lastSeenAge += dt;
        discoveredRooms.erase(
            std::remove_if(discoveredRooms.begin(), discoveredRooms.end(),
                           [](const DiscoveredRoom& r) { return r.lastSeenAge > 3.0f; }),
            discoveredRooms.end());

        uint8_t buf[128];
        sockaddr_in from{};
        SockLenType fromLen = sizeof(from);
        while (true) {
            RecvResult n = recvfrom(discSock, reinterpret_cast<char*>(buf), static_cast<int>(sizeof(buf)), 0,
                                    reinterpret_cast<sockaddr*>(&from), &fromLen);
            if (n < static_cast<RecvResult>(sizeof(BeaconWire))) break;
            const auto* bw = reinterpret_cast<const BeaconWire*>(buf);
            if (bw->hdr.magic != PKT_MAGIC || bw->hdr.type != PKT_BEACON) continue;

            std::string sip = formatIpv4(from.sin_addr);
            CharacterId hChar = static_cast<CharacterId>(std::min<uint8_t>(bw->hostChar, 3));

            bool found = false;
            for (auto& room : discoveredRooms) {
                if (room.ip == sip) {
                    room.hostChar = hChar;
                    room.isCoopRoom = bw->isCoopRoom;
                    room.lastSeenAge = 0.0f;
                    found = true;
                    break;
                }
            }
            if (!found && discoveredRooms.size() < 4) {
                discoveredRooms.push_back({sip, hChar, bw->isCoopRoom, 0.0f});
            }
        }
    }

    // 2) Keep-alive lobby packets
    if (role == NetRole::CLIENT && peerAddrValid && !matchStarted) {
        helloTimer -= dt;
        if (helloTimer <= 0.0f) {
            helloTimer = 0.25f;
            sendClientLobbyHello(localChar);
        }
    } else if (role == NetRole::HOST && connected && !matchStarted) {
        helloTimer -= dt;
        if (helloTimer <= 0.0f) {
            helloTimer = 0.20f;
            sendLobbyState(localChar, lobbyState.clientChar, false, matchSeq, isCoopRoom, hardMode);
        }
    }

    // 3) Drain incoming game packets
    if (gameSock != INVALID_SOCK) {
        uint8_t buf[8192];
        sockaddr_in from{};
        SockLenType fromLen = sizeof(from);
        while (true) {
            RecvResult n = recvfrom(gameSock, reinterpret_cast<char*>(buf), static_cast<int>(sizeof(buf)), 0,
                                    reinterpret_cast<sockaddr*>(&from), &fromLen);
            if (n < static_cast<RecvResult>(sizeof(PacketHeader))) break;

            const auto* hdr = reinterpret_cast<const PacketHeader*>(buf);
            if (hdr->magic != PKT_MAGIC) continue;

            if (role == NetRole::HOST) {
                if (hdr->type == PKT_HELLO && n >= static_cast<RecvResult>(sizeof(HelloWire))) {
                    const auto* hw = reinterpret_cast<const HelloWire*>(buf);
                    peerIpBe = from.sin_addr.s_addr;
                    peerPortBe = from.sin_port;
                    peerAddrValid = true;
                    connected = true;
                    timedOut = false;
                    timeSinceLastPeerPkt = 0.0f;
                    peerIp = formatIpv4(from.sin_addr);
                    lobbyState.hostChar = localChar;
                    lobbyState.clientChar = static_cast<CharacterId>(std::min<uint8_t>(hw->clientChar, 3));
                    statusText = "隊友已連線 (" + peerIp + ")！按 [SPACE] 開始！";
                    sendLobbyState(localChar, lobbyState.clientChar, matchStarted, matchSeq, isCoopRoom, hardMode);
                } else if (hdr->type == PKT_CLIENT_INPUT && n >= static_cast<RecvResult>(sizeof(InputWire))) {
                    const auto* iw = reinterpret_cast<const InputWire*>(buf);
                    if (peerAddrValid && from.sin_addr.s_addr == peerIpBe) {
                        peerPortBe = from.sin_port;
                        connected = true;
                        timedOut = false;
                        timeSinceLastPeerPkt = 0.0f;
                        if (iw->payload.seq >= lastAppliedInputSeq) {
                            // Preserve one-shot action bits if multiple packets arrive in one frame
                            uint16_t mergedMask = hasPendingInput ? (latestInput.actionMask | iw->payload.actionMask) : iw->payload.actionMask;
                            uint8_t keptShopAct = (iw->payload.shopAction != 0) ? iw->payload.shopAction : (hasPendingInput ? latestInput.shopAction : 0);
                            uint8_t keptShopSlot = (iw->payload.shopAction != 0) ? iw->payload.shopSlot : (hasPendingInput ? latestInput.shopSlot : 0);
                            uint8_t keptElem = (iw->payload.setElement != 0) ? iw->payload.setElement : (hasPendingInput ? latestInput.setElement : 0);

                            latestInput = iw->payload;
                            latestInput.actionMask = mergedMask;
                            latestInput.shopAction = keptShopAct;
                            latestInput.shopSlot = keptShopSlot;
                            latestInput.setElement = keptElem;
                            lastAppliedInputSeq = iw->payload.seq;
                            hasPendingInput = true;
                        }
                    }
                }
            } else if (role == NetRole::CLIENT) {
                if (hdr->type == PKT_LOBBY_STATE && n >= static_cast<RecvResult>(sizeof(LobbyStateWire))) {
                    const auto* lw = reinterpret_cast<const LobbyStateWire*>(buf);
                    connected = true;
                    timedOut = false;
                    timeSinceLastPeerPkt = 0.0f;
                    lobbyState.hostChar = static_cast<CharacterId>(std::min<uint8_t>(lw->hostChar, 3));
                    lobbyState.clientChar = static_cast<CharacterId>(std::min<uint8_t>(lw->clientChar, 3));
                    lobbyState.matchStarted = (lw->matchStarted != 0);
                    lobbyState.isCoopRoom = (lw->isCoopRoom != 0);
                    lobbyState.hardMode = (lw->hardMode != 0);
                    lobbyState.matchSeq = lw->matchSeq;
                    statusText = "已連上房主 (" + peerIp + ")！等待房主開始";
                } else if (hdr->type == PKT_GAME_SNAPSHOT && n >= static_cast<RecvResult>(sizeof(SnapshotWire))) {
                    const auto* sw = reinterpret_cast<const SnapshotWire*>(buf);
                    connected = true;
                    timedOut = false;
                    timeSinceLastPeerPkt = 0.0f;
                    if (sw->payload.tick >= lastSnapTick) {
                        uint16_t mergedSfx = hasPendingSnap ? (latestSnap.sfxMask | sw->payload.sfxMask) : sw->payload.sfxMask;
                        latestSnap = sw->payload;
                        latestSnap.sfxMask = mergedSfx;
                        lastSnapTick = sw->payload.tick;
                        hasPendingSnap = true;
                    }
                } else if (hdr->type == PKT_COOP_SNAPSHOT && n >= static_cast<RecvResult>(sizeof(CoopSnapshotWire))) {
                    const auto* cw = reinterpret_cast<const CoopSnapshotWire*>(buf);
                    connected = true;
                    timedOut = false;
                    timeSinceLastPeerPkt = 0.0f;
                    if (cw->payload.tick >= lastCoopSnapTick) {
                        uint16_t mergedSfx = hasPendingCoopSnap ? (latestCoopSnap.sfxMask | cw->payload.sfxMask) : cw->payload.sfxMask;
                        latestCoopSnap = cw->payload;
                        latestCoopSnap.sfxMask = mergedSfx;
                        lastCoopSnapTick = cw->payload.tick;
                        hasPendingCoopSnap = true;
                    }
                }
            }
        }
    }

    // 4) Peer timeout detection
    if (connected) {
        timeSinceLastPeerPkt += dt;
        if (timeSinceLastPeerPkt > PEER_TIMEOUT_SEC) {
            connected = false;
            timedOut = true;
            statusText = "連線逾時已中斷，請重新連線";
        }
    }
}

bool NetworkManager::consumeLatestInput(NetInputPacket& outInput) {
    if (!hasPendingInput) return false;
    outInput = latestInput;
    hasPendingInput = false;
    latestInput.actionMask = 0;
    latestInput.shopAction = 0;
    latestInput.setElement = 0;
    return true;
}

bool NetworkManager::consumeLatestSnapshot(NetDuelSnapshot& outSnap) {
    if (!hasPendingSnap) return false;
    outSnap = latestSnap;
    hasPendingSnap = false;
    return true;
}

bool NetworkManager::consumeLatestCoopSnapshot(NetCoopSnapshot& outSnap) {
    if (!hasPendingCoopSnap) return false;
    outSnap = latestCoopSnap;
    hasPendingCoopSnap = false;
    return true;
}

bool NetworkManager::runLoopbackSelfTest() {
    constexpr uint16_t TEST_GAME_PORT = 17777;
    constexpr uint16_t TEST_DISC_PORT = 17778;

    NetworkManager host;
    NetworkManager client;
    if (!host.startHost(TEST_GAME_PORT, TEST_DISC_PORT)) return false;
    if (!client.startClientDiscovery(TEST_DISC_PORT)) return false;
    if (!client.connectToHost("127.0.0.1", TEST_GAME_PORT)) return false;

    // 1) Lobby handshake + discovery
    for (int i = 0; i < 15; ++i) {
        host.poll(0.05f, CharacterId::CHIIKAWA, false, 1);
        client.poll(0.05f, CharacterId::MOMONGA, false, 1);
        sleepMs(3);
    }
    bool handshakeOk = host.isConnected() && client.isConnected() &&
                       (host.getLobbyState().clientChar == CharacterId::MOMONGA) &&
                       (client.getLobbyState().hostChar == CharacterId::CHIIKAWA);

    // 2) Input packet Client -> Host
    NetInputPacket inPkt{};
    inPkt.seq = 1;
    inPkt.moveX = -1.0f;
    inPkt.aimX = 320.0f;
    inPkt.aimY = 410.0f;
    inPkt.actionMask = NET_ACT_SHOOT | NET_ACT_ULT;
    client.sendClientInput(inPkt);
    sleepMs(5);
    host.poll(0.016f, CharacterId::CHIIKAWA, true, 1);

    NetInputPacket recIn{};
    bool inputOk = host.consumeLatestInput(recIn) &&
                   (recIn.seq == 1) &&
                   ((recIn.actionMask & NET_ACT_SHOOT) != 0) &&
                   (recIn.aimX == 320.0f);

    // 3) Snapshot packet Host -> Client
    NetDuelSnapshot snap{};
    snap.tick = 42;
    snap.matchTime = 12.5f;
    snap.blueTowerHp = 510.0f;
    snap.redTowerHp = 495.0f;
    snap.p1.gold = 88;
    snap.p2.gold = 96;
    snap.sfxMask = NET_SFX_ELECTRO;
    host.sendSnapshot(snap);
    sleepMs(5);
    client.poll(0.016f, CharacterId::MOMONGA, true, 1);

    NetDuelSnapshot recSnap{};
    bool snapOk = client.consumeLatestSnapshot(recSnap) &&
                  (recSnap.tick == 42) &&
                  (recSnap.p2.gold == 96) &&
                  ((recSnap.sfxMask & NET_SFX_ELECTRO) != 0);

    // 4) Co-op Snapshot packet Host -> Client
    NetCoopSnapshot coopSnap{};
    coopSnap.tick = 77;
    coopSnap.chapter = 3;
    coopSnap.wave = 5;
    coopSnap.score = 12340;
    coopSnap.p1.gold = 65;
    coopSnap.p2.gold = 50;
    host.sendCoopSnapshot(coopSnap);
    sleepMs(5);
    client.poll(0.016f, CharacterId::MOMONGA, true, 1, true, false);
    NetCoopSnapshot recCoop{};
    bool coopSnapOk = client.consumeLatestCoopSnapshot(recCoop) &&
                      (recCoop.tick == 77) &&
                      (recCoop.chapter == 3) &&
                      (recCoop.score == 12340);

    host.disconnect();
    client.disconnect();
    return handshakeOk && inputOk && snapOk && coopSnapOk;
}
