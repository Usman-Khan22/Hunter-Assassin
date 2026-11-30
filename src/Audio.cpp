#include "Audio.h"

#include <algorithm>
#include <string>

namespace {
constexpr float FadeDuration = 0.7f;

int Index(MusicTrack track) {
    return static_cast<int>(track);
}
}

void Audio::Initialize(const char* directory) {
    InitAudioDevice();
    ready_ = IsAudioDeviceReady();
    if (!ready_) {
        TraceLog(LOG_WARNING, "Music: audio device unavailable.");
        return;
    }

    const char* filenames[]{"cinematic.mp3", "gameplay.mp3", "victory.mp3"};
    for (int i = 0; i < 3; ++i) {
        const std::string path = std::string(directory) + "/" + filenames[i];
        if (FileExists(path.c_str())) {
            tracks_[i] = LoadMusicStream(path.c_str());
            loaded_[i] = IsMusicValid(tracks_[i]);
        }
        if (!loaded_[i]) {
            TraceLog(LOG_WARNING, "Music: cannot load %s", path.c_str());
            continue;
        }
        tracks_[i].looping = i != Index(MusicTrack::Victory);
    }
}

void Audio::StopFading() {
    if (fading_ != MusicTrack::Silent) StopMusicStream(tracks_[Index(fading_)]);
    fading_ = MusicTrack::Silent;
}

void Audio::Shutdown() {
    if (!ready_) return;
    StopFading();
    if (active_ != MusicTrack::Silent) StopMusicStream(tracks_[Index(active_)]);
    active_ = MusicTrack::Silent;
    for (int i = 0; i < 3; ++i) {
        if (loaded_[i]) UnloadMusicStream(tracks_[i]);
        loaded_[i] = false;
    }
    CloseAudioDevice();
    ready_ = false;
}

// Only the current track and a single outgoing fade can play.
void Audio::Select(MusicTrack track) {
    if (track != MusicTrack::Silent && !loaded_[Index(track)]) track = MusicTrack::Silent;
    if (track == active_) return;
    StopFading();
    if (active_ != MusicTrack::Silent) {
        if (paused_ || active_ == MusicTrack::Victory) {
            StopMusicStream(tracks_[Index(active_)]);
        } else {
            fading_ = active_;
            fadingVolume_ = volume_;
            fadeTime_ = 0;
        }
    }
    active_ = track;
    paused_ = false;
    volume_ = startVolume_ = targetVolume_ = volumeTime_ = 0;
    if (active_ != MusicTrack::Silent) {
        const Music music = tracks_[Index(active_)];
        SetMusicVolume(music, 0);
        PlayMusicStream(music);
    }
}

void Audio::RestartGameplay() {
    if (active_ != MusicTrack::Gameplay && active_ != MusicTrack::Victory) return;
    StopFading();
    StopMusicStream(tracks_[Index(active_)]);
    active_ = MusicTrack::Silent;
    paused_ = false;
}

void Audio::Update(MusicTrack track, float volume, bool pause, float deltaTime) {
    noticeTime_ = std::max(0.0f, noticeTime_ - deltaTime);
    if (!ready_) return;

    Select(track);
    if (active_ != MusicTrack::Silent) {
        const Music music = tracks_[Index(active_)];
        if (pause) {
            StopFading();
            if (!paused_) PauseMusicStream(music);
        } else {
            if (targetVolume_ != volume) {
                startVolume_ = volume_;
                targetVolume_ = volume;
                volumeTime_ = 0;
            }
            volumeTime_ = std::min(FadeDuration, volumeTime_ + deltaTime);
            volume_ = startVolume_ + (targetVolume_ - startVolume_) * volumeTime_ / FadeDuration;
            SetMusicVolume(music, muted_ ? 0 : volume_);
            if (paused_) ResumeMusicStream(music);
            UpdateMusicStream(music);
        }
        paused_ = pause;
    }
    if (fading_ != MusicTrack::Silent) {
        fadeTime_ += deltaTime;
        if (fadeTime_ >= FadeDuration) {
            StopFading();
        } else {
            const Music music = tracks_[Index(fading_)];
            SetMusicVolume(music, muted_ ? 0 : fadingVolume_ * (1 - fadeTime_ / FadeDuration));
            UpdateMusicStream(music);
        }
    }
}

void Audio::ToggleMute() {
    muted_ = !muted_;
    noticeTime_ = 1.8f;
}

const char* Audio::Notice() const {
    if (noticeTime_ <= 0) return nullptr;
    return muted_ ? "MUSIC MUTED" : "MUSIC ENABLED";
}

void Audio::DrawNotice(const char* message) {
    if (message == nullptr) return;
    const int width = MeasureText(message, 18);
    const int x = (GetScreenWidth() - width) / 2;
    DrawRectangle(x - 12, 174, width + 24, 32, Color{13, 19, 25, 230});
    DrawText(message, x, 181, 18, Color{159, 225, 203, 255});
}
