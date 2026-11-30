#pragma once

#include "raylib.h"

enum class MusicTrack { Cinematic, Gameplay, Victory, Silent };

class Audio {
public:
    void Initialize(const char* directory);
    void Shutdown();
    void Update(MusicTrack track, float volume, bool pause, float deltaTime);
    void RestartGameplay();
    void ToggleMute();
    void UpdateMorse(char pulse, bool lit);
    const char* Notice() const;
    static void DrawNotice(const char* message);

private:
    void Select(MusicTrack track);
    void StopFading();

    Music tracks_[3]{};
    Sound morse_[2]{};
    bool morseActive_ = false;
    bool loaded_[3]{};
    bool ready_ = false;
    bool muted_ = false;
    bool paused_ = false;
    float noticeTime_ = 0;

    MusicTrack active_ = MusicTrack::Silent;
    MusicTrack fading_ = MusicTrack::Silent;
    float volume_ = 0;
    float startVolume_ = 0;
    float targetVolume_ = 0;
    float volumeTime_ = 0;
    float fadingVolume_ = 0;
    float fadeTime_ = 0;
};
