#pragma once

#include <SDL_mixer.h>
#include <map>
#include <string>

class AudioManager {
public:
    AudioManager() = default;
    ~AudioManager();

    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    bool init(bool headless);
    void playSfx(const std::string& name);
    void playBgm(const std::string& trackName);
    void stopBgm();
    void toggleMute();
    void shutdown();

    bool isEnabled() const { return audioEnabled; }
    bool isMuted() const { return muted; }

private:
    void loadClip(const std::string& name, const std::string& filename, int volume = MIX_MAX_VOLUME / 2);
    void loadBgm(const std::string& name, const std::string& filename);

    bool audioEnabled = false;
    bool mixerOpened = false;
    bool muted = false;
    std::string currentBgm;
    std::map<std::string, Mix_Chunk*> clips;
    std::map<std::string, Mix_Music*> bgms;
};
