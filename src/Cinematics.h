#pragma once

#include "CinematicFX.h"

enum class Screen { Startup, Opening, Menu, Intelligence, Docking, Playing, Paused, Ending, Results };
enum class Ending { Extraction, Timeout, Elimination };

struct MissionStats {
    Ending outcome;
    double elapsed;
    int remaining;
    int health;
    int eliminated;
    int guardCount;
    int reinforcements;
    int cards;
    int fragments;
    int incorrectSubmissions;
    double purgeDeducted;
    int researchLogs;
};

class Cinematics {
public:
    enum FontRole { Body, Dialogue, Heading, Mono, FontCount };
    void Initialize(const char* fontDirectory);
    void Shutdown();
    void Update(float deltaTime, bool escape = false, bool space = false, int menuKey = 0);
    void Render(const char* musicNotice = nullptr) const;
    Screen ActiveScreen() const { return screen_; }
    bool ExitRequested() const { return exitRequested_; }
    bool BriefingFromPause() const { return screen_ == Screen::Intelligence && briefingReturn_ == Screen::Paused; }
    void Pause();
    bool TakeRestart();
    void BeginEnding(MissionStats stats, Vector2 playerScreen);
    bool NeedsFinalFrame() const;
    float CollapseTime() const;
    RenderTexture2D FinalFrame() const { return finalFrame_; }
    void FinishFinalFrame();
    float DockingReveal() const;
    void DrawDockingHandoff(int seconds, double elapsed) const;
    void DrawPause(int seconds, double elapsed, Color clockColor) const;
    void DrawClocks(int seconds, double elapsed, Color clockColor, float alpha = 1) const;
    Font GetFont(FontRole role) const { return fonts_[role]; }

private:
    void Go(Screen screen);
    void DrawOpening() const;
    void DrawBackdrop(bool allowPulse) const;
    void DrawMenu() const;
    void DrawIntelligence() const;
    void DrawDocking() const;
    void DrawVictory() const;
    void DrawTimeout() const;
    void DrawElimination() const;
    void DrawResults() const;
    void UpdateResults(int menuKey);
    void DrawApproach(float cue) const;
    void Text(const char* text, float x, float baseline, float size, float spacing,
              Color color, float alpha = 1, float alignment = 0, FontRole role = Body) const;
    void Caption(const char* text, float at, float cps, float x, float y, float size,
                 float alpha, float spacing = 1, FontRole role = Dialogue) const;
    void DrawPlanet(Texture2D texture, float x, float y, float radius, float alpha) const;
    static Texture2D BakePlanet(bool earth);

    Screen screen_ = Screen::Startup;
    float time_ = 0;
    bool firstUpdate_ = true;
    float backdropTime_ = 0;
    float starOffset_ = 0;
    int menuSelection_ = 0;
    float menuHighlight_[4]{1, 0, 0, 0};
    Vector2 previousMouse_{};
    bool backHovered_ = false;
    bool exitRequested_ = false;
    int pauseSelection_ = 0;
    Screen briefingReturn_ = Screen::Menu;
    bool restartRequested_ = false;
    int resultSelection_ = 0;
    MissionStats stats_{};
    Vector2 playerScreen_{};
    bool finalFrameReady_ = false;
    bool greyReady_ = false;
    bool resultsReady_ = false;

    Font fonts_[FontCount]{};
    RenderTexture2D frame_{};
    RenderTexture2D finalFrame_{};
    Texture2D greyFrame_{};
    Texture2D earth_{};
    Texture2D kharon_{};
    cfx::Starfield stars_{7};
    cfx::BlackHole hole_{11};
    cfx::Warp warp_{5};
    cfx::Debris debris_{9};
};
