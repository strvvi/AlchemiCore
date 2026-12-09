#pragma once

#include "CharacterProfile.h"
#include "ElementType.h"
#include "Vec2.h"

#include <cstdint>
#include <string>
#include <vector>

enum class DuelMode : uint8_t {
    VS_AI = 0,
    LOCAL_2P = 1,
    NET_HOST = 2,
    NET_CLIENT = 3
};

enum class NetRole : uint8_t {
    NONE = 0,
    HOST = 1,
    CLIENT = 2
};

enum class NetShopAction : uint8_t {
    NONE = 0,
    BUY_STD = 1,      // slot 0..5
    SELL_STD = 2,     // slot 0..5
    BUY_CLUTCH = 3,   // slot 0..2
    SELL_CLUTCH = 4
};

// Action bitmask inside NetInputPacket
constexpr uint16_t NET_ACT_SHOOT      = 1u << 0;
constexpr uint16_t NET_ACT_DASH       = 1u << 1;
constexpr uint16_t NET_ACT_ULT        = 1u << 2;
constexpr uint16_t NET_ACT_STASIS     = 1u << 3;
constexpr uint16_t NET_ACT_CYCLE_NEXT = 1u << 4;
constexpr uint16_t NET_ACT_CYCLE_PREV = 1u << 5;

// SFX bitmask inside NetDuelSnapshot
constexpr uint16_t NET_SFX_SHOOT   = 1u << 0;
constexpr uint16_t NET_SFX_HIT     = 1u << 1;
constexpr uint16_t NET_SFX_COIN    = 1u << 2;
constexpr uint16_t NET_SFX_BUY     = 1u << 3;
constexpr uint16_t NET_SFX_DASH    = 1u << 4;
constexpr uint16_t NET_SFX_ULT     = 1u << 5;
constexpr uint16_t NET_SFX_ELECTRO = 1u << 6;
constexpr uint16_t NET_SFX_COMBUST = 1u << 7;
constexpr uint16_t NET_SFX_STEAM   = 1u << 8;
constexpr uint16_t NET_SFX_VICTORY = 1u << 9;

struct NetInputPacket {
    uint32_t seq = 0;
    float moveX = 0.0f;
    float moveY = 0.0f;
    float aimX = 640.0f;
    float aimY = 360.0f;
    uint16_t actionMask = 0;   // One-shot / held actions
    uint8_t setElement = 0;    // 0 = none, 1..4 = ElementType
    uint8_t shopAction = 0;    // NetShopAction
    uint8_t shopSlot = 0;
    uint8_t selectedChar = 0;  // CharacterId (synced in lobby too)
    uint8_t skinId = 0;        // Equipped skin ID for selectedChar
    uint8_t emoteId = 0;       // 0 = none, 1..8 = trigger emote (emoteId - 1)
};

struct NetFighterSnap {
    uint8_t charId = 0;
    uint8_t skinId = 0;
    uint8_t activeEmote = 0;   // 0 = none, 1..8 = showing emote (activeEmote - 1)
    uint8_t currentElement = 1;
    uint8_t attachedElement = 0;
    uint8_t statusFlags = 0; // bit0:alive, bit1:invuln, bit2:stasis, bit3:reviving, bit4:dashing
    float x = 0.0f;
    float y = 0.0f;
    float aimX = 640.0f;
    float aimY = 360.0f;
    float hp = 100.0f;
    float maxHp = 100.0f;
    float respawnTimer = 0.0f;
    float skillCd = 0.0f;
    float dashCd = 0.0f;
    int32_t gold = 0;
    int16_t kills = 0;
    int16_t deaths = 0;
    int16_t minionKills = 0;
    uint8_t itemLevels[8]{0, 0, 0, 0, 0, 0, 0, 0};
    uint8_t clutchGearId = 0;
    uint8_t clutchCdSec[3]{0, 0, 0};
};

struct NetMinionSnap {
    uint8_t team = 0;
    uint8_t ranged = 0;
    uint8_t attachedElement = 0;
    uint8_t hitFlash = 0;
    float x = 0.0f;
    float y = 0.0f;
    float hp = 0.0f;
    float maxHp = 1.0f;
};

struct NetProjSnap {
    uint8_t team = 0;
    uint8_t fromTower = 0;
    uint8_t element = 0;
    uint8_t radius = 7;
    float x = 0.0f;
    float y = 0.0f;
};

struct NetEffectSnap {
    uint8_t kind = 0; // 1=shockwave, 2=lightning, 3=laser, 4=steam, 5=burst
    uint8_t element = 0;
    float x1 = 0.0f;
    float y1 = 0.0f;
    float x2 = 0.0f; // or radius for shockwave/steam
    float y2 = 0.0f;
};

struct NetDuelSnapshot {
    uint32_t tick = 0;
    float matchTime = 0.0f;
    uint8_t matchOver = 0;
    uint8_t winnerTeam = 0;
    uint8_t cutInActive = 0;
    uint8_t cutInCharId = 0;
    float cutInTimer = 0.0f;
    float blueTowerHp = 650.0f;
    float blueTowerMaxHp = 650.0f;
    float redTowerHp = 650.0f;
    float redTowerMaxHp = 650.0f;
    uint16_t sfxMask = 0;

    NetFighterSnap p1;
    NetFighterSnap p2;

    static constexpr int MAX_MINIONS = 36;
    static constexpr int MAX_PROJS = 60;
    static constexpr int MAX_EFFECTS = 10;

    uint8_t minionCount = 0;
    uint8_t projCount = 0;
    uint8_t effectCount = 0;
    NetMinionSnap minions[MAX_MINIONS];
    NetProjSnap projs[MAX_PROJS];
    NetEffectSnap effects[MAX_EFFECTS];
};

struct DiscoveredRoom {
    std::string ip;
    CharacterId hostChar = CharacterId::CHIIKAWA;
    uint8_t isCoopRoom = 0; // 0 = Duel, 1 = Co-op Story
    float lastSeenAge = 0.0f;
};

struct NetLobbyState {
    CharacterId hostChar = CharacterId::CHIIKAWA;
    CharacterId clientChar = CharacterId::USAGI;
    bool matchStarted = false;
    bool isCoopRoom = false;
    bool hardMode = false;
    uint32_t matchSeq = 0;
};

struct NetCoopEnemySnap {
    uint8_t kind = 0; // 0=Fast, 1=Tank, 2=Split, 3=Spitter, 4=Shield, 5=Healer, 6=Dasher, 7=Ward, 8=VoidRift, 9=Boss
    uint8_t attachedElement = 0;
    uint8_t wardElement = 0;
    uint8_t flags = 0; // bit0:shieldActive/enraged, bit1:hitFlash, bit2:emerging/windup, bit3:enrageShield
    float x = 0.0f;
    float y = 0.0f;
    float radius = 14.0f;
    float hp = 1.0f;
    float maxHp = 1.0f;
};

struct NetCoopHazardSnap {
    float x = 0.0f;
    float y = 0.0f;
    float radius = 62.0f;
    float progress = 0.5f; // 0..1
};

struct NetCoopPowerUpSnap {
    uint8_t type = 0; // 0=HEAL, 1=SHIELD
    float x = 0.0f;
    float y = 0.0f;
};

struct NetCoopSnapshot {
    uint32_t tick = 0;
    uint8_t chapter = 1;
    uint8_t wave = 1;
    uint8_t phase = 0; // 0=COMBAT, 1=WAVE_REST, 2=CHAPTER_CLEAR, 3=VICTORY, 4=GAME_OVER
    uint8_t hardMode = 0;
    uint8_t bossesSpawned = 0;
    uint8_t bossesTarget = 2;
    uint8_t cutInActive = 0;
    uint8_t cutInCharId = 0;
    float cutInTimer = 0.0f;
    float waveTimer = 25.0f;
    uint8_t spawningDone = 0;
    int32_t score = 0;
    int16_t combo = 0;
    int16_t maxCombo = 0;
    int32_t totalReactions = 0;
    float reactorHp = 100.0f;
    float reactorMaxHp = 100.0f;
    uint8_t reactorShielded = 0;
    uint16_t sfxMask = 0;

    NetFighterSnap p1;
    NetFighterSnap p2;
    uint8_t p1Beingrescued = 0;
    uint8_t p2Beingrescued = 0;

    static constexpr int MAX_ENEMIES = 44;
    static constexpr int MAX_PROJS = 64;
    static constexpr int MAX_HAZARDS = 8;
    static constexpr int MAX_POWERUPS = 6;
    static constexpr int MAX_EFFECTS = 10;

    uint8_t enemyCount = 0;
    uint8_t projCount = 0;
    uint8_t hazardCount = 0;
    uint8_t powerUpCount = 0;
    uint8_t effectCount = 0;
    NetCoopEnemySnap enemies[MAX_ENEMIES];
    NetProjSnap projs[MAX_PROJS];
    NetCoopHazardSnap hazards[MAX_HAZARDS];
    NetCoopPowerUpSnap powerUps[MAX_POWERUPS];
    NetEffectSnap effects[MAX_EFFECTS];
};

class NetworkManager {
public:
    static constexpr uint16_t DEFAULT_GAME_PORT = 7777;
    static constexpr uint16_t DEFAULT_DISCOVERY_PORT = 7778;

    NetworkManager() = default;
    ~NetworkManager();

    NetworkManager(const NetworkManager&) = delete;
    NetworkManager& operator=(const NetworkManager&) = delete;

    bool startHost(uint16_t gamePort = DEFAULT_GAME_PORT, uint16_t discoveryPort = DEFAULT_DISCOVERY_PORT);
    bool startClientDiscovery(uint16_t discoveryPort = DEFAULT_DISCOVERY_PORT);
    bool connectToHost(const std::string& hostIp, uint16_t gamePort = DEFAULT_GAME_PORT);
    void disconnect();

    // Called every frame in lobby or match
    void poll(float dt, CharacterId localHostChar, bool matchStarted, uint32_t matchSeq,
              bool isCoopRoom = false, bool hardMode = false);

    // Host <-> Client sends
    void sendLobbyState(CharacterId hostChar, CharacterId clientChar, bool matchStarted, uint32_t matchSeq,
                        bool isCoopRoom = false, bool hardMode = false);
    void sendClientLobbyHello(CharacterId clientChar);
    void sendClientInput(const NetInputPacket& input);
    void sendSnapshot(const NetDuelSnapshot& snap);
    void sendCoopSnapshot(const NetCoopSnapshot& snap);

    // Consumers
    bool consumeLatestInput(NetInputPacket& outInput);
    bool consumeLatestSnapshot(NetDuelSnapshot& outSnap);
    bool consumeLatestCoopSnapshot(NetCoopSnapshot& outSnap);

    NetRole getRole() const { return role; }
    bool isConnected() const { return connected; }
    bool hasTimedOut() const { return timedOut; }
    const std::string& getLocalIp() const { return localIp; }
    const std::string& getPeerIp() const { return peerIp; }
    const std::string& getStatusText() const { return statusText; }
    const NetLobbyState& getLobbyState() const { return lobbyState; }
    const std::vector<DiscoveredRoom>& getDiscoveredRooms() const { return discoveredRooms; }

    static std::string detectLocalIpAddress();
    static bool runLoopbackSelfTest();

private:
    void closeSockets();
    void broadcastDiscoveryBeacon(CharacterId hostChar, bool isCoopRoom = false);

#ifdef _WIN32
    using SocketHandle = uintptr_t;
    static constexpr SocketHandle INVALID_SOCK = ~static_cast<SocketHandle>(0);
#else
    using SocketHandle = int;
    static constexpr SocketHandle INVALID_SOCK = -1;
#endif

    NetRole role = NetRole::NONE;
    SocketHandle gameSock = INVALID_SOCK;
    SocketHandle discSock = INVALID_SOCK;
    uint16_t activeGamePort = DEFAULT_GAME_PORT;
    uint16_t activeDiscPort = DEFAULT_DISCOVERY_PORT;

    bool connected = false;
    bool timedOut = false;
    bool peerAddrValid = false;
    uint32_t peerIpBe = 0;
    uint16_t peerPortBe = 0;

    float timeSinceLastPeerPkt = 0.0f;
    float beaconTimer = 0.0f;
    float helloTimer = 0.0f;

    std::string localIp = "127.0.0.1";
    std::string peerIp;
    std::string statusText;

    NetLobbyState lobbyState;
    std::vector<DiscoveredRoom> discoveredRooms;

    bool hasPendingInput = false;
    NetInputPacket latestInput;
    uint32_t lastAppliedInputSeq = 0;

    bool hasPendingSnap = false;
    NetDuelSnapshot latestSnap;
    uint32_t lastSnapTick = 0;

    bool hasPendingCoopSnap = false;
    NetCoopSnapshot latestCoopSnap;
    uint32_t lastCoopSnapTick = 0;
};
