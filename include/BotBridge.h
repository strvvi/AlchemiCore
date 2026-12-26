#pragma once

#include "Vec2.h"
#include <string>

struct BotCommand {
    bool active = false;
    // Continuous combat controls
    float moveX = 0.0f;
    float moveY = 0.0f;
    float aimX = 640.0f;
    float aimY = 360.0f;
    bool fire = false;
    int element = 0; // 0 = no change, 1..4 = FIRE/WATER/ELECTRIC/ACID
    bool skill = false;
    bool dash = false;
    bool stasis = false;

    // One-shot discrete actions
    bool reqStart = false;
    int startChar = 2; // Default USAGI
    int startChapter = 1;
    int reqBuySlot = -1;
    int reqBuyClutch = -1;
    int reqSwapClutch = -1;
    bool reqCloseShop = false;
    bool reqNextChapter = false;
};

// Lightweight non-blocking local TCP JSON bridge (127.0.0.1:47291)
// Allows an external bot software to read exact internal game state and send control commands.
class BotBridge {
public:
    static constexpr int DEFAULT_PORT = 47291;

    BotBridge() = default;
    ~BotBridge();

    BotBridge(const BotBridge&) = delete;
    BotBridge& operator=(const BotBridge&) = delete;

    bool start(int port = DEFAULT_PORT);
    void stop();

    // Accept new client & read any pending command lines (non-blocking)
    void poll(float dt);

    // Send a newline-delimited JSON state snapshot to the connected bot
    void sendStateJson(const std::string& jsonLine);

    bool isClientConnected() const { return clientFd >= 0; }
    bool isBotControlling() const { return clientFd >= 0 && lastCommandAge < 1.5f && currentCmd.active; }

    const BotCommand& getCommand() const { return currentCmd; }
    void clearOneShotActions();

private:
    void closeClient();
    void processLine(const std::string& line);

    int listenFd = -1;
    int clientFd = -1;
    std::string recvBuffer;
    BotCommand currentCmd{};
    float lastCommandAge = 999.0f;
};
