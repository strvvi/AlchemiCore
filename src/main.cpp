#ifdef _WIN32
#define SDL_MAIN_HANDLED
#endif

#include "GameEngine.h"

#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    EngineConfig config;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--smoke-test") {
            config.smokeTest = true;
        } else if (arg == "--headless") {
            config.headless = true;
        } else if (arg == "--capture-ui" && i + 1 < argc) {
            config.captureDir = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: alchemicore [--smoke-test] [--headless]\n";
            return 0;
        }
    }

    GameEngine engine(config);
    if (!engine.init()) {
        std::cerr << "[Fatal] Failed to initialize AlchemiCore.\n";
        return 1;
    }

    return engine.run();
}
