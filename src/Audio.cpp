#include "Audio.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace {
constexpr float FadeDuration = 0.7f;

int Index(MusicTrack track) {
    return static_cast<int>(track);
}

// A quiet sine wave with six-millisecond ramps at both ends.
Sound MakeMorseTone(int units) {
    constexpr int rate = 22000;
    constexpr int samplesPerUnit = 3960;
    constexpr int ramp = 132;
    const int count = samplesPerUnit * units;
    short samples[3 * samplesPerUnit]{};
    for (int i = 0; i < count; ++i) {
        const int edge = std::min(i, count - 1 - i);
        const float envelope = std::min(1.0f, static_cast<float>(edge) / ramp);
        samples[i] = static_cast<short>(25000 * envelope *
                     std::sin(2.0 * 3.141592653589793 * 650.0 * i / rate));
    }
    Wave wave{static_cast<unsigned int>(count), rate, 16, 1, samples};
    return LoadSoundFromWave(wave);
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
    morse_[0] = MakeMorseTone(1);
    morse_[1] = MakeMorseTone(3);
    for (Sound sound : morse_) {
        if (IsSoundValid(sound)) SetSoundVolume(sound, 0.20f);
        else TraceLog(LOG_WARNING, "Audio: Morse tone unavailable.");
    }
}

void Audio::StopFading() {
    if (fading_ != MusicTrack::Silent) StopMusicStream(tracks_[Index(fading_)]);
    fading_ = MusicTrack::Silent;
}

void Audio::Shutdown() {
    if (!ready_) return;
    UpdateMorse(0, false);
    for (Sound sound : morse_) if (IsSoundValid(sound)) UnloadSound(sound);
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
    if (muted_) UpdateMorse(0, false);
    noticeTime_ = 1.8f;
}

void Audio::UpdateMorse(char pulse, bool lit) {
    if (!ready_) return;
    if (morseActive_ && (!lit || muted_ || pulse != 0)) {
        for (Sound sound : morse_) if (IsSoundValid(sound)) StopSound(sound);
        morseActive_ = false;
    }
    if (lit && !muted_ && (pulse == '.' || pulse == '-')) {
        const Sound sound = morse_[pulse == '-' ? 1 : 0];
        if (IsSoundValid(sound)) {
            PlaySound(sound);
            morseActive_ = true;
        }
    }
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
