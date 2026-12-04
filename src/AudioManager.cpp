#include "AudioManager.h"
#include <SDL.h>
#include <iostream>
#include <vector>

AudioManager::~AudioManager() {
    shutdown();
}

bool AudioManager::init(bool headless) {
    if (headless) {
        audioEnabled = false;
        return true;
    }

    if (Mix_OpenAudio(22050, MIX_DEFAULT_FORMAT, 2, 1024) < 0) {
        std::cerr << "[Warning] Mix_OpenAudio failed (" << Mix_GetError()
                  << "). Running in silent mode.\n";
        audioEnabled = false;
        return false;
    }

    mixerOpened = true;
    audioEnabled = true;
    Mix_AllocateChannels(24);
    Mix_VolumeMusic(MIX_MAX_VOLUME / 3); // Balanced BGM volume under SFX

    loadClip("shoot",    "shoot.wav",    MIX_MAX_VOLUME / 3);
    loadClip("electro",  "electro.wav",  MIX_MAX_VOLUME / 2);
    loadClip("combust",  "combust.wav",  MIX_MAX_VOLUME / 2);
    loadClip("steam",    "steam.wav",    MIX_MAX_VOLUME / 2);
    loadClip("hit",      "hit.wav",      MIX_MAX_VOLUME / 2);
    loadClip("wave",     "wave.wav",     MIX_MAX_VOLUME / 2);
    loadClip("coin",     "coin.wav",     MIX_MAX_VOLUME / 3);
    loadClip("buy",      "buy.wav",      MIX_MAX_VOLUME / 2);
    loadClip("dash",     "dash.wav",     MIX_MAX_VOLUME / 2);
    loadClip("ult",      "ult.wav",      static_cast<int>(MIX_MAX_VOLUME * 0.65f));
    loadClip("victory",  "victory.wav",  static_cast<int>(MIX_MAX_VOLUME * 0.65f));
    loadClip("gameover", "gameover.wav", static_cast<int>(MIX_MAX_VOLUME * 0.65f));

    loadBgm("battle", "bgm_battle.wav");
    loadBgm("boss",   "bgm_boss.wav");

    return true;
}

void AudioManager::loadClip(const std::string& name, const std::string& filename, int volume) {
    std::vector<std::string> candidates;
    if (char* basePath = SDL_GetBasePath()) {
        candidates.push_back(std::string(basePath) + "assets/sfx/" + filename);
        SDL_free(basePath);
    }
    candidates.push_back("assets/sfx/" + filename);

    for (const auto& path : candidates) {
        Mix_Chunk* chunk = Mix_LoadWAV(path.c_str());
        if (chunk) {
            Mix_VolumeChunk(chunk, volume);
            clips[name] = chunk;
            return;
        }
    }
    std::cerr << "[Warning] Could not load SFX '" << filename << "'.\n";
}

void AudioManager::loadBgm(const std::string& name, const std::string& filename) {
    std::vector<std::string> candidates;
    if (char* basePath = SDL_GetBasePath()) {
        candidates.push_back(std::string(basePath) + "assets/sfx/" + filename);
        SDL_free(basePath);
    }
    candidates.push_back("assets/sfx/" + filename);

    for (const auto& path : candidates) {
        Mix_Music* mus = Mix_LoadMUS(path.c_str());
        if (mus) {
            bgms[name] = mus;
            return;
        }
    }
    std::cerr << "[Warning] Could not load BGM '" << filename << "'.\n";
}

void AudioManager::playSfx(const std::string& name) {
    if (!audioEnabled || muted) return;
    auto it = clips.find(name);
    if (it != clips.end() && it->second) {
        Mix_PlayChannel(-1, it->second, 0);
    }
}

void AudioManager::playBgm(const std::string& trackName) {
    if (!audioEnabled) return;
    if (currentBgm == trackName && Mix_PlayingMusic()) {
        return;
    }
    auto it = bgms.find(trackName);
    if (it != bgms.end() && it->second) {
        currentBgm = trackName;
        Mix_PlayMusic(it->second, -1);
        Mix_VolumeMusic(muted ? 0 : (MIX_MAX_VOLUME / 3));
    }
}

void AudioManager::stopBgm() {
    if (!audioEnabled) return;
    Mix_HaltMusic();
    currentBgm.clear();
}

void AudioManager::toggleMute() {
    if (!audioEnabled) return;
    muted = !muted;
    Mix_VolumeMusic(muted ? 0 : (MIX_MAX_VOLUME / 3));
}

void AudioManager::shutdown() {
    if (mixerOpened) {
        Mix_HaltMusic();
    }
    for (auto& kv : clips) {
        if (kv.second) Mix_FreeChunk(kv.second);
    }
    clips.clear();

    for (auto& kv : bgms) {
        if (kv.second) Mix_FreeMusic(kv.second);
    }
    bgms.clear();
    currentBgm.clear();

    if (mixerOpened) {
        Mix_CloseAudio();
        mixerOpened = false;
    }
    audioEnabled = false;
}
