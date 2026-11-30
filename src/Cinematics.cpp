#include "Cinematics.h"
#include "Audio.h"

#include <stdexcept>

using namespace cfx;

namespace {
constexpr Color Space{4, 5, 10, 255};
constexpr Color Title{244, 232, 210, 255};
constexpr Color Accent{232, 145, 58, 255};
constexpr Color Muted{143, 163, 184, 255};
constexpr Color Dim{93, 107, 120, 255};
constexpr Color Success{93, 202, 165, 255};
constexpr Color Danger{226, 75, 74, 255};
constexpr Color Cool{207, 227, 245, 255};
constexpr float OpeningDuration = 42;
constexpr float StartupDuration = 2;
constexpr float MaxCinematicStep = 0.05f;
constexpr float DockingDuration = 24.7f;
constexpr float CollapseDuration = 0.36f;
constexpr float VictoryDuration = 26.2f;
constexpr float TimeoutDuration = 15.4f;
constexpr float EliminationDuration = 14.0f;
constexpr Color SoftRed{240, 149, 149, 255};
constexpr Vector2 Park{1012, 566};
constexpr Rectangle BackHit{110, 656, 300, 36};
const char* const MenuItems[] = {
    "Enter Nexus-7", "Mission Intelligence", "Replay Transmission", "Abort Mission"
};
const char* const PauseItems[] = {
    "Resume Mission", "Reinitialize Mission", "Mission Intelligence", "Return to Command"
};
const char* const ResultsItems[]{"Re-enter Nexus-7", "Return to Command", "Abort Mission"};
const std::vector<CommLine> VictoryLines{
    {"Dad?", 14, 12},
    {"I don't know when you'll hear this.", 15.2f, 22},
    {"I kept your last message. I still listen to it sometimes.", 17.3f, 22},
    {"I'm still waiting.", 20.4f, 18}
};
const std::vector<CommLine> TerminatedLines{{"Wraith is no longer responding.", 8.2f, 24}};
const std::vector<CommLine> UnansweredLines{{"Dad? Are you there?", 10.3f, 16}};
const std::vector<CommLine> EmergencyLines{
    {"Wraith? Can you hear me?", 11, 22},
    {"I've unlocked your detention cell.", 12.7f, 24},
    {"Recover Experiment 42 and reach the extraction airlock.", 14.5f, 26},
    {"You have six minutes. You're our last chance.", 16.9f, 24}
};
const std::vector<CommLine> InterceptLines{
    {"Experiment 42 is stable.", 19.0f, 22},
    {"They're going to erase everything.", 20.8f, 22},
    {"Don't let them bury the future.", 22.9f, 22}
};
const std::vector<CommLine> PersonalLines{
    {"Dad, you said this would be your last mission.", 27.0f, 22},
    {"Promise you'll come home?", 30.0f, 20},
    {"I promise.", 32.8f, 14, Cool}
};

// Hold completed captions on screen while the visual clock keeps running.
float OpeningCue(float elapsed) {
    struct Hold { float cue, seconds; };
    constexpr Hold holds[]{
        {4.8f, 1.5f}, {10.4f, 1.5f}, {16.6f, 2.0f}, {24.36f, 2.0f},
        {29.65f, 1.0f}, {33.8f, 1.5f}, {35.65f, 2.0f}
    };
    for (const Hold& hold : holds) {
        if (elapsed < hold.cue) break;
        if (elapsed < hold.cue + hold.seconds) return hold.cue;
        elapsed -= hold.seconds;
    }
    return elapsed;
}

Rectangle MenuHit(int row) {
    return {96, 446.0f + row * 46, 380, 42};
}

// Give the researcher's completed last line an extra reading beat.
float DockingCue(float elapsed) {
    if (elapsed < 18.88f) return elapsed;
    return fmaxf(18.88f, elapsed - 0.7f);
}

float InterferenceAmount(float t) {
    float tuning = 0.35f * (1 - Win(t, 18.0f, 18.9f)) * Win(t, 17.6f, 17.9f);
    float losing = 0.55f * Win(t, 24.4f, 24.9f) * (1 - Win(t, 25.4f, 26));
    return fmaxf(tuning, losing);
}

Color Mix(Color a, Color b, float weight) {
    return Rgba(static_cast<int>(Lerp(a.r, b.r, weight)),
                static_cast<int>(Lerp(a.g, b.g, weight)),
                static_cast<int>(Lerp(a.b, b.b, weight)), 1);
}

float EndingDuration(Ending outcome) {
    if (outcome == Ending::Extraction) return VictoryDuration;
    if (outcome == Ending::Timeout) return TimeoutDuration;
    return EliminationDuration;
}

void Overlay(Color color, float alpha) {
    if (alpha > 0) DrawRectangle(0, 0, static_cast<int>(W), static_cast<int>(H), Fade01(color, alpha));
}

// Adjacent rings approximate the preview's soft radial gradient without a shader.
void Vignette(Vector2 center, float inner, float outer, float alpha) {
    constexpr int rings = 30;
    for (int i = 0; i < rings; ++i) {
        const float a = i / static_cast<float>(rings);
        const float b = (i + 1) / static_cast<float>(rings);
        DrawRing(center, Lerp(inner, outer, a), Lerp(inner, outer, b), 0, 360, 64, Fade01(BLACK, alpha * a));
    }
    DrawRing(center, outer, 2000, 0, 360, 64, Fade01(BLACK, alpha));
}
}

void Cinematics::Initialize(const char* fontDirectory) {
    const char* names[] = {"Inter-Regular.ttf", "Inter-Italic.ttf", "Orbitron-Bold.ttf", "JetBrainsMono-Regular.ttf"};
    const int sizes[] = {48, 48, 96, 40};
    const Font fallback = GetFontDefault();
    int codepoints[102]{};
    for (int i = 0; i < 95; ++i) codepoints[i] = 32 + i;
    codepoints[95] = 0x00B7;
    codepoints[96] = 0x2013;
    codepoints[97] = 0x2014;
    codepoints[98] = 0x2018;
    codepoints[99] = 0x2019;
    codepoints[100] = 0x201C;
    codepoints[101] = 0x201D;
    for (int i = 0; i < FontCount; ++i) {
        fonts_[i] = fallback;
        const std::string path = std::string(fontDirectory) + "/" + names[i];
        if (FileExists(path.c_str())) {
            const Font loaded = LoadFontEx(path.c_str(), sizes[i], codepoints, 102);
            if (loaded.texture.id != 0 && loaded.texture.id != fallback.texture.id) {
                fonts_[i] = loaded;
                SetTextureFilter(loaded.texture, TEXTURE_FILTER_BILINEAR);
            }
        }
    }
    frame_ = LoadRenderTexture(static_cast<int>(W), static_cast<int>(H));
    finalFrame_ = LoadRenderTexture(static_cast<int>(W), static_cast<int>(H));
    Image grey = GenImageColor(static_cast<int>(W), static_cast<int>(H), BLACK);
    if (grey.data != nullptr) {
        greyFrame_ = LoadTextureFromImage(grey);
        UnloadImage(grey);
    }
    earth_ = BakePlanet(true);
    kharon_ = BakePlanet(false);
    if (frame_.id == 0 || finalFrame_.id == 0 || greyFrame_.id == 0 || earth_.id == 0 || kharon_.id == 0) {
        throw std::runtime_error("Unable to initialize cinematic textures.");
    }
}

void Cinematics::Shutdown() {
    const unsigned int fallbackId = GetFontDefault().texture.id;
    for (Font& font : fonts_) {
        if (font.texture.id != 0 && font.texture.id != fallbackId) UnloadFont(font);
        font = {};
    }
    if (kharon_.id != 0) UnloadTexture(kharon_);
    if (earth_.id != 0) UnloadTexture(earth_);
    if (frame_.id != 0) UnloadRenderTexture(frame_);
    if (finalFrame_.id != 0) UnloadRenderTexture(finalFrame_);
    if (greyFrame_.id != 0) UnloadTexture(greyFrame_);
}

void Cinematics::Go(Screen screen) {
    if (screen_ == Screen::Results && screen != Screen::Results) {
        stats_ = {};
        finalFrameReady_ = false;
        greyReady_ = false;
    }
    screen_ = screen;
    time_ = 0;
    previousMouse_ = GetMousePosition();
}

void Cinematics::Pause() {
    pauseSelection_ = 0;
    Go(Screen::Paused);
}

bool Cinematics::TakeRestart() {
    const bool requested = restartRequested_;
    restartRequested_ = false;
    return requested;
}

void Cinematics::BeginEnding(MissionStats stats, Vector2 playerScreen) {
    stats_ = stats;
    playerScreen_ = {fminf(W, fmaxf(0, playerScreen.x)), fminf(H, fmaxf(0, playerScreen.y))};
    finalFrameReady_ = false;
    greyReady_ = false;
    resultsReady_ = false;
    resultSelection_ = 0;
    Go(Screen::Ending);
}

bool Cinematics::NeedsFinalFrame() const {
    return screen_ == Screen::Ending && stats_.outcome != Ending::Extraction && !finalFrameReady_;
}

float Cinematics::CollapseTime() const {
    if (stats_.outcome != Ending::Elimination) return 0;
    return fminf(time_, CollapseDuration);
}

void Cinematics::FinishFinalFrame() {
    if (stats_.outcome == Ending::Elimination) {
        if (time_ < CollapseDuration) return;
        // A single readback after the collapse supplies the grayscale cross-fade.
        Image image = LoadImageFromTexture(finalFrame_.texture);
        if (image.data != nullptr) {
            ImageColorGrayscale(&image);
            ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            if (image.data != nullptr && image.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                UpdateTexture(greyFrame_, image.data);
                greyReady_ = true;
            }
            UnloadImage(image);
        }
    }
    finalFrameReady_ = true;
}

void Cinematics::UpdateResults(int menuKey) {
    const bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const Vector2 mouse = GetMousePosition();
    const bool moved = mouse.x != previousMouse_.x || mouse.y != previousMouse_.y;
    previousMouse_ = mouse;
    if (!resultsReady_) {
        const int keys[]{KEY_SPACE, KEY_ESCAPE, KEY_ENTER, KEY_KP_ENTER, KEY_R, KEY_UP, KEY_DOWN, KEY_W, KEY_S};
        for (int key : keys) if (IsKeyDown(key)) return;
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) return;
        resultsReady_ = true;
        return;
    }
    if (menuKey == KEY_UP || menuKey == KEY_W || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        resultSelection_ = (resultSelection_ + 2) % 3;
    } else if (menuKey == KEY_DOWN || menuKey == KEY_S || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        resultSelection_ = (resultSelection_ + 1) % 3;
    }
    bool clickedItem = false;
    for (int i = 0; i < 3; ++i) {
        if ((moved || clicked) && CheckCollisionPointRec(mouse, {96, 552.0f + 42 * i, 385, 40})) {
            resultSelection_ = i;
            clickedItem = clicked;
        }
    }
    const bool retry = menuKey == KEY_R || IsKeyPressed(KEY_R);
    if (!retry && !clickedItem && menuKey != KEY_ENTER && menuKey != KEY_KP_ENTER &&
        !IsKeyPressed(KEY_ENTER) && !IsKeyPressed(KEY_KP_ENTER)) return;
    if (retry || resultSelection_ == 0) {
        restartRequested_ = true;
        Go(Screen::Playing);
    } else if (resultSelection_ == 1) {
        menuSelection_ = 0;
        Go(Screen::Menu);
    } else {
        exitRequested_ = true;
    }
}

void Cinematics::Update(float deltaTime, bool escape, bool space, int menuKey) {
    escape = escape || IsKeyPressed(KEY_ESCAPE);
    space = space || IsKeyPressed(KEY_SPACE);
    // Discard the startup frame's initialization time and never catch up after a stall.
    if (firstUpdate_) {
        firstUpdate_ = false;
        deltaTime = 0;
    }
    deltaTime = fminf(deltaTime, MaxCinematicStep);
    time_ += deltaTime;
    if (screen_ == Screen::Ending) {
        if (escape || space || time_ >= EndingDuration(stats_.outcome)) Go(Screen::Results);
        return;
    }
    if (screen_ == Screen::Results) {
        UpdateResults(menuKey);
        return;
    }
    if (screen_ == Screen::Startup || screen_ == Screen::Opening) {
        const bool skip = space || escape;
        if (skip || (screen_ == Screen::Opening && OpeningCue(time_) >= OpeningDuration)) {
            backdropTime_ = 0;
            starOffset_ = 0;
            if (!skip) {
                backdropTime_ = time_;
                starOffset_ = 1000;
            }
            Go(Screen::Menu);
        } else if (screen_ == Screen::Startup && time_ >= StartupDuration) {
            Go(Screen::Opening);
        }
        return;
    }

    backdropTime_ += deltaTime;
    if (screen_ == Screen::Docking) {
        if (space || escape || time_ >= DockingDuration) {
            Go(Screen::Playing);
        }
        return;
    }
    const Vector2 mouse = GetMousePosition();
    const bool mouseMoved = mouse.x != previousMouse_.x || mouse.y != previousMouse_.y;
    previousMouse_ = mouse;
    const bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const bool confirm = menuKey == KEY_ENTER || menuKey == KEY_KP_ENTER ||
                         IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
    if (screen_ == Screen::Intelligence) {
        backHovered_ = CheckCollisionPointRec(mouse, BackHit);
        if (escape || confirm || (clicked && backHovered_)) Go(briefingReturn_);
        return;
    }

    const bool paused = screen_ == Screen::Paused;
    if (paused && escape) {
        Go(Screen::Playing);
        return;
    }
    int& selection = paused ? pauseSelection_ : menuSelection_;

    if (menuKey == KEY_UP || menuKey == KEY_W || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        selection = (selection + 3) % 4;
    } else if (menuKey == KEY_DOWN || menuKey == KEY_S || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        selection = (selection + 1) % 4;
    }

    bool clickedItem = false;
    for (int row = 0; row < 4; ++row) {
        const Rectangle hit = paused ? Rectangle{470, 312.0f + row * 45, 340, 41} : MenuHit(row);
        if ((mouseMoved || clicked) && CheckCollisionPointRec(mouse, hit)) {
            selection = row;
            clickedItem = clicked;
        }
    }
    for (int row = 0; row < 4; ++row) {
        float target = 0;
        if (row == menuSelection_) target = 1;
        menuHighlight_[row] = Lerp(menuHighlight_[row], target, 1 - expf(-12 * deltaTime));
    }

    if (!confirm && !clickedItem) return;
    if (paused) {
        if (selection == 0 || selection == 1) {
            restartRequested_ = selection == 1;
            Go(Screen::Playing);
        } else if (selection == 2) {
            briefingReturn_ = Screen::Paused;
            backHovered_ = false;
            Go(Screen::Intelligence);
        } else {
            menuSelection_ = 0;
            Go(Screen::Menu);
        }
        return;
    }
    if (menuSelection_ == 0) {
        Go(Screen::Docking);
    } else if (menuSelection_ == 1) {
        briefingReturn_ = Screen::Menu;
        backHovered_ = false;
        Go(Screen::Intelligence);
    } else if (menuSelection_ == 2) {
        menuSelection_ = 0;
        Go(Screen::Opening);
    } else {
        exitRequested_ = true;
    }
}

void Cinematics::Text(const char* text, float x, float baseline, float size, float spacing,
                      Color color, float alpha, float alignment, FontRole role) const {
    if (alpha <= 0) return;
    const Font font = fonts_[role];
    if (alignment != 0) x -= alignment * MeasureTextEx(font, text, size, spacing).x;
    DrawTextEx(font, text, {x, baseline - size * 0.85f}, size, spacing, Fade01(color, alpha));
}

void Cinematics::Caption(const char* text, float at, float cps, float x, float y, float size,
                         float alpha, float spacing, FontRole role) const {
    const float cue = OpeningCue(time_);
    if (cue <= at || alpha <= 0) return;
    const std::string shown = Typed(text, cue, at, cps);
    Text(shown.c_str(), x, y, size, spacing, Title, alpha, 0, role);
}

// Bake the clipped planet surface and lighting once. Only position, scale and opacity animate.
Texture2D Cinematics::BakePlanet(bool earth) {
    constexpr int Size = 384;
    constexpr float Radius = 140;
    struct Blob { float x, y, rx, ry, c, s; };
    Blob blobs[14]{};
    Rng random(42);
    for (Blob& blob : blobs) {
        blob.x = (random.Next() * 2 - 1) * 1.2f;
        blob.y = random.Next() * 1.6f - 0.8f;
        blob.rx = 0.12f + random.Next() * 0.22f;
        blob.ry = 0.07f + random.Next() * 0.14f;
        const float angle = random.Next() * 3;
        blob.c = cosf(angle);
        blob.s = sinf(angle);
    }
    const Color bands[]{{74,63,58,255}, {90,76,69,255}, {107,91,80,255}, {83,70,63,255},
                        {122,104,90,255}, {94,80,72,255}, {70,60,55,255}};
    Image image = GenImageColor(Size, Size, BLANK);
    if (image.data == nullptr) return {};
    for (int row = 0; row < Size; ++row) {
        for (int col = 0; col < Size; ++col) {
            const float x = (col + 0.5f - Size / 2) / Radius;
            const float y = (row + 0.5f - Size / 2) / Radius;
            const float distance = sqrtf(x * x + y * y);
            Color pixel = BLANK;
            if (distance <= 1.005f) {
                const Color night{2,4,10,255};
                if (earth) {
                    const float dx = x + 0.42f;
                    const float dy = y + 0.37f;
                    const float light = Win(sqrtf(dx * dx + dy * dy), 0.1f, 1.4f);
                    pixel = Mix(Color{79,147,214,255}, Color{9,28,54,255}, light);
                    for (int i = 0; i < 14; ++i) {
                        const Blob& b = blobs[i];
                        const float u = ((x - b.x) * b.c + (y - b.y) * b.s) / b.rx;
                        const float v = (-(x - b.x) * b.s + (y - b.y) * b.c) / b.ry;
                        const float edge = 1 - Win(u*u + v*v, 0.88f, 1.03f);
                        if (i < 9) pixel = Mix(pixel, Color{64,118,82,255}, edge * 0.6f);
                        else pixel = Mix(pixel, Color{235,242,250,255}, edge * 0.32f);
                    }
                    const float sunAxis = x * 0.81f + y * 0.58f;
                    pixel = Mix(pixel, night, 0.85f * Win(sunAxis, -0.15f, 0.32f)
                                            + 0.12f * Win(sunAxis, 0.32f, 0.9f));
                    pixel = Mix(pixel, Color{140,190,240,255},
                                Win(distance, 0.975f, 1.002f) * Win(-sunAxis, 0.25f, 0.7f) * 0.6f);
                } else {
                    const int band = static_cast<int>(Win(y + 0.014f * sinf(x * 5 + y * 8), -1, 1) * 15.99f);
                    pixel = Mix(bands[band % 7], night, 0.1f + 0.87f * Win(0.65f * x + 0.55f * y, -0.55f, 0.8f));
                    pixel = Mix(pixel, bands[4], Win(distance, 0.975f, 1.005f) * Win(-x-y, 0.4f, 1.3f) * 0.35f);
                }
                pixel = Fade01(pixel, 1 - Win(distance, 0.998f, 1.008f));
            } else if (earth && distance < 1.35f) {
                pixel = Rgba(100,160,230, 0.28f * (1 - Win(distance, 0.95f, 1.35f)));
            }
            ImageDrawPixel(&image, col, row, pixel);
        }
    }
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    if (texture.id != 0) SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
    return texture;
}

void Cinematics::DrawPlanet(Texture2D texture, float x, float y, float radius, float alpha) const {
    if (alpha <= 0) return;
    const float half = radius * (192.0f / 140.0f);
    DrawTexturePro(texture, {0, 0, 384, 384}, {x - half, y - half, half * 2, half * 2},
                   {0, 0}, 0, Fade01(WHITE, alpha));
}

void Cinematics::DrawBackdrop(bool allowPulse) const {
    const float t = backdropTime_;
    const Lens lens{880, 330, 88};
    Pulse pulse{};
    float phase = 0;
    const bool pulsing = allowPulse && GravityPulse(time_, lens.x, lens.y, lens.r, 20, 8, pulse, phase);
    stars_.Draw(t, 1, starOffset_, &lens, pulsing ? &pulse : nullptr);
    DrawPlanet(kharon_, 1192, 104, 40, 0.5f);
    hole_.Draw(t, lens.x, lens.y, lens.r);
    if (pulsing) {
        DrawPulseRing(pulse, phase);
        Text("GRAVITATIONAL WAVE DETECTED  -  STRAIN 3.1e-19", 1240, 42, 16, 1, Muted, sinf(PI * phase), 1, Mono);
    }
    Station(t, 1085, 520, 30);
    Shuttle(t, Park.x, Park.y + sinf(t * 0.8f) * 2, -0.15f, 0.55f, 1, 0.25f);
}

void Cinematics::DrawApproach(float t) const {
    const float arrival = Ease(Win(t, 36.6f, 41.6f));
    Station(time_, Lerp(1100, 1085, arrival), 520, 30, Win(t, 36.4f, 37.4f));
    const Vector2 start{300, 760}, turn{620, 520};
    const float progress = EaseOut(Win(t, 36.8f, 41.8f));
    Vector2 position = Bezier(start, turn, Park, progress);
    const Vector2 ahead = Bezier(start, turn, Park, fminf(progress + 0.01f, 1));
    float heading = -0.15f;
    if (progress <= 0.99f) heading = atan2f(ahead.y - position.y, ahead.x - position.x);
    position.y += sinf(time_ * 0.8f) * 2 * Win(t, 41.8f, 42);

    // Reconstruct 31 past positions from the scene clock, independent of frame rate.
    const float trailAlpha = Win(t, 36.8f, 37.4f) * (1 - Win(t, 41, 42));
    Vector2 previous = start;
    for (int i = 0; i <= 30; ++i) {
        const float sample = t - (30 - i) * 0.04f;
        const Vector2 point = Bezier(start, turn, Park, EaseOut(Win(sample, 36.8f, 41.8f)));
        if (i > 0 && (point.x != previous.x || point.y != previous.y)) {
            DrawLineEx(previous, point, 2, Rgba(133, 183, 235, trailAlpha * 0.75f * i / 31));
        }
        previous = point;
    }
    Shuttle(time_, position.x, position.y, heading, Lerp(1.4f, 0.55f, progress),
            Win(t, 36.6f, 37.2f), Lerp(1, 0.25f, progress));
    const float captionAlpha = 1 - Win(t, 40.8f, 41.5f);
    Caption("One operative. One mission.", 37.6f, 24, 120, 300, 30, captionAlpha);
    Caption("Codename: Wraith.", 39, 16, 120, 350, 34, captionAlpha, 2, Heading);
}

void Cinematics::DrawOpening() const {
    const float t = OpeningCue(time_);
    // All six beats share one clock, including the intervals where beats overlap.
    const float offset = 620 * Ease(Win(t, 4.9f, 6.6f)) + 380 * Ease(Win(t, 36.2f, 37.6f));
    const float spaceAlpha = 1 - Win(t, 17.6f, 18.4f) + Win(t, 36.4f, 37.4f);
    const float holeAlpha = Win(t, 6, 8.8f);
    Lens lens{820, 340, Lerp(82, 96, Ease(Win(t, 6, 17.5f)))};
    if (t >= 26) {
        const float settle = Ease(Win(t, 36.4f, 41.8f));
        lens = {Lerp(820, 880, settle), Lerp(340, 330, settle), Lerp(96, 88, settle)};
    }
    const Lens fadingLens{lens.x, lens.y, lens.r * holeAlpha};
    const Lens* starLens = nullptr;
    if (holeAlpha > 0.05f && spaceAlpha > 0.05f) starLens = &fadingLens;
    stars_.Draw(time_, Win(t, 0, 2.2f) * Lerp(0.25f, 1, spaceAlpha), offset, starLens);

    if (t < 7) {
        const float pan = Win(t, 4.9f, 6.6f);
        DrawPlanet(earth_, 830 - t * 4 - 520 * pan * pan * pan, 390, 175,
                   Win(t, 0.8f, 3) * (1 - Win(t, 5.4f, 6.6f)));
        const float captionAlpha = 1 - Win(t, 5.4f, 5.9f);
        Caption("2187.", 1.1f, 6, 150, 318, 42, captionAlpha, 4, Heading);
        Caption("Humanity was running out of time.", 2.3f, 26, 150, 368, 28, captionAlpha);
    }
    if (t > 5.5f && spaceAlpha > 0) {
        if (t < 36) {
            DrawPlanet(kharon_, 640, 140, 60, 0.85f * Win(t, 11.6f, 13.2f) * (1 - Win(t, 17, 17.6f)));
        } else {
            DrawPlanet(kharon_, 1192, 104, 40, 0.5f * Win(t, 37, 41.5f));
        }
        hole_.Draw(time_, lens.x, lens.y, lens.r, holeAlpha * spaceAlpha);
        if (t < 26) {
            Station(time_, Lerp(1060, 1030, EaseOut(Win(t, 11.8f, 15))), 520, 34, Win(t, 11.8f, 13.5f) * spaceAlpha);
        }
    }

    const float searchCaption = 1 - Win(t, 11.1f, 11.6f);
    Caption("Beyond the solar system, we searched for", 7.2f, 32, 120, 560, 28, searchCaption);
    Caption("a way to overcome the limits of distance.", 8.6f, 32, 120, 600, 28, searchCaption);

    if (t > 11.5f && t < 17.7f) {
        const float captionAlpha = 1 - Win(t, 16.9f, 17.4f);
        Caption("Forty-one experiments failed.", 13, 26, 120, 580, 28, captionAlpha);
        Caption("The forty-second changed everything.", 15, 26, 120, 620, 28, captionAlpha);
        const float a = Win(t, 11.8f, 12.6f) * (1 - Win(t, 17.0f, 17.5f));
        Text("PROJECT CHRONOS", 80, 92, 32, 2, Accent, a, 0, Heading);
        Text("NEXUS-7 RESEARCH STATION  -  ACHERON SYSTEM", 80, 120, 16, 1, Muted, a, 0, Mono);
        const int failures = 1 + static_cast<int>(40 * Win(t, 12.4f, 14.6f));
        const bool stable = t >= 15.4f;
        if (t >= 12.4f && !stable) {
            Text(TextFormat("EXPERIMENT %03d   STATUS  FAILED", failures), 80, 150, 18, 1, Danger, a, 0, Mono);
        } else if (stable) {
            Text("EXPERIMENT 042   STATUS  STABLE", 80, 150, 18, 1, Success,
                 a * (0.85f + 0.15f * sinf(time_ * 8)), 0, Mono);
        }
        for (int i = 0; i < 42; ++i) {
            Color cell{31, 42, 54, 255};
            if (i < failures && t >= 12.4f) cell = Fade01(Danger, 0.75f);
            if (i == 41 && stable) cell = Success;
            DrawRectangle(80 + i * 9, 166, 6, 10, Fade01(cell, a * 0.7f));
        }
    }

    if (t > 17.4f && t < 26.4f) {
        const float a = Win(t, 17.8f, 18.6f) * (1 - Win(t, 25.6f, 26.3f));
        const float lost = Win(t, 24.9f, 25.2f);
        CommPanel(t, time_, {230, 170, 820, 380}, ThemeIntercept(), a,
                  "INTERCEPTED TRANSMISSION  -  ORIGIN NEXUS-7",
                  TextFormat("RELAY %.3f GHz  -  SIGNAL %.0f%%", 7.42f + sinf(time_ * 3) * 0.004f, 23 + sinf(time_ * 5) * 3),
                  "SOURCE  -  PROJECT CHRONOS RESEARCH TEAM", InterceptLines, Speaking(InterceptLines, t), lost, fonts_[Mono], fonts_[Dialogue]);
        Text("SIGNAL LOST", W / 2, 299, 22, 4, Danger, a * lost, 0.5f, Mono);
    }
    if (t > 25.8f && t < 36.8f) {
        const float fadeOut = 1 - Win(t, 35.9f, 36.5f);
        const float a = Win(t, 26, 26.8f) * fadeOut;
        const bool reply = t >= 32.4f;
        CommTheme theme = ThemePersonal();
        const char* channel = "EARTH  -  HOME";
        if (reply) {
            channel = "WRAITH  -  REPLY";
            theme.wave = {133, 183, 235, 255};
        }
        CommPanel(t, time_, {230, 150, 820, 380}, theme, a, "PERSONAL MESSAGE  -  RECORDED ON EARTH",
                  "FOR: WRAITH", channel, PersonalLines, Speaking(PersonalLines, t), 0, fonts_[Mono], fonts_[Dialogue]);
        Text("ACHERON PROXIMITY   -   1 LOCAL HOUR = 70 EARTH YEARS", W / 2, 584, 18, 1, Accent,
             Win(t, 34, 34.8f) * fadeOut, 0.5f, Mono);
        Text("Every hour near Nexus-7 costs seventy years at home.", W / 2, 620, 26, 1, Title,
             Win(t, 34.6f, 35.3f) * fadeOut, 0.5f, Dialogue);
    }
    if (t > 36.2f) DrawApproach(t);
    if (t > 1 && t < 41) {
        Text("ESC / SPACE   skip prologue", 1244, 692, 16, 1, Muted, 0.8f * Win(t, 1, 2), 1, Mono);
    }
}

void Cinematics::DrawMenu() const {
    DrawBackdrop(true);
    Text("ACHERON SYSTEM / 2187", 120, 161, 16, 3, Muted, Win(time_, 0, 0.8f), 0, Mono);
    const float titleAlpha = Win(time_, 0.15f, 0.95f);
    Text("HUNTER'S", 117, 235, 68, 2, Title, titleAlpha, 0, Heading);
    Text("ASSASSIN", 117, 303, 68, 2, Title, titleAlpha, 0, Heading);
    Text("PROTOCOL ZERO", 120, 341, 24, 7, Accent, Win(time_, 0.3f, 1.1f), 0, Heading);
    Text("For you, minutes.", 120, 385, 24, 1, Muted, Win(time_, 0.5f, 1.3f), 0, Dialogue);
    Text("For them, years.", 120, 415, 24, 1, Muted, Win(time_, 0.65f, 1.45f), 0, Dialogue);
    for (int row = 0; row < 4; ++row) {
        const float a = Win(time_, 0.8f + row * 0.12f, 1.6f + row * 0.12f);
        const float x = 120 - 16 * (1 - a) + 12 * menuHighlight_[row];
        const float y = 476 + row * 46;
        if (row == menuSelection_ && fmodf(time_, 1.05f) < 0.8f) {
            Text(">", x - 24, y, 24, 1, Accent, a);
        }
        Text(MenuItems[row], x, y, 26, 1, Mix(Muted, Title, menuHighlight_[row]), a);
    }
    const float a = Win(time_, 1.4f, 2.2f);
    float dotAlpha = a;
    if (fmodf(time_, 1.6f) >= 1.1f) dotAlpha *= 0.25f;
    DrawCircle(126, 653, 4, Fade01(Success, dotAlpha));
    Text("DOCKING AUTHORIZATION AVAILABLE", 140, 658, 16, 1, Success, a, 0, Mono);
    Text("NEXUS-7 / ONLINE", 140, 682, 16, 1, Muted, a, 0, Mono);
    Text("UP / DOWN  SELECT     ENTER  CONFIRM", 1240, 682, 16, 1, Muted, a * 0.8f, 1, Mono);
}

void Cinematics::DrawIntelligence() const {
    DrawBackdrop(false);
    const float a = Win(time_, 0, 0.6f);
    DrawRectangle(0, 0, static_cast<int>(W), static_cast<int>(H), Fade01(Space, Lerp(0.65f, 0.9f, a)));
    Text("MISSION INTELLIGENCE", 100, 93, 38, 2, Title, a, 0, Heading);
    Text("NEXUS-7  -  BRIEFING FILE  -  OPERATIVE WRAITH", 100, 125, 16, 1, Muted, a, 0, Mono);

    const char* sections[] = {"OBJECTIVES", "CONTROLS", "TIME DILATION", "EXTRACTION REQUIREMENTS"};
    const Vector2 anchors[]{{100, 178}, {668, 178}, {100, 396}, {668, 463}};
    for (int i = 0; i < 4; ++i) {
        const Vector2 p = anchors[i];
        Text(sections[i], p.x, p.y, 17, 2, Accent, a, 0, Mono);
        DrawRectangleV({p.x, p.y + 12}, {510, 1}, Fade01(Dim, a * 0.5f));
    }
    const char* objectives[] = {"Escape the detention cells", "Authenticate Servers and Security research",
                                "Retrieve Experiment 42 at the\nControl terminal", "Reach the extraction airlock"};
    const int objectiveRows[]{222, 258, 294, 352};
    for (int i = 0; i < 4; ++i) {
        Text(TextFormat("%02d", i + 1), 100, objectiveRows[i], 16, 1, Accent, a, 0, Mono);
        Text(objectives[i], 137, objectiveRows[i], 21, 0, Title, a);
    }
    const char* keys[] = {"W A S D", "SPACE", "E", "Q", "L-SHIFT", "M", "ESC", "F3"};
    const char* actions[] = {"Movement", "Knife attack", "Interact", "Invisibility",
                             "Speed boost", "Minimap", "Pause / close terminal", "Debug overlay"};
    for (int i = 0; i < 8; ++i) {
        const float y = 219 + i * 29;
        const float width = fmaxf(32, MeasureTextEx(fonts_[Mono], keys[i], 16, 1).x + 16);
        DrawRectangleLinesEx({668, y - 18, width, 25}, 1, Fade01(Color{58,74,92,255}, a));
        Text(keys[i], 668 + width / 2, y, 16, 1, Title, a, 0.5f, Mono);
        Text(actions[i], 778, y, 20, 0, Muted, a);
    }

    Text("1 LOCAL HOUR  =  70 EARTH YEARS", 100, 438, 18, 1, Title, a, 0, Mono);
    Text("About 7.1 Earth days pass for every second\nyou spend inside.", 100, 470, 20, 0, Muted, a);
    Text("A full six-minute mission costs\n7 Earth years.", 100, 530, 20, 0, Muted, a);
    Text("Extraction window: 06:00.\nBoth clocks freeze during pause.", 100, 590, 20, 0, Muted, a);

    Text("Each solved cipher reveals a two-digit fragment.", 668, 497, 19, 0, Muted, a);
    Text("Control requires both cards and both fragments.", 668, 526, 19, 0, Muted, a);
    Text("Enter Temporal first, then Horizon.", 668, 555, 19, 0, Muted, a);
    Text("Incorrect submissions accelerate the purge.", 668, 584, 19, 0, Accent, a);
    Text("Recovering the archive does not stop Protocol Zero.", 668, 613, 19, 0, Muted, a);
    Text("Corrupted scientific records may contain recoverable backup signals.", 100, 629, 16, 0, Muted, a);
    Text("Use the integrated Morse reference to interpret partial hints.", 100, 650, 16, 0, Muted, a);
    Text("Optional research logs document Project Chronos and Protocol Zero.", 668, 640, 16, 0, Muted, a);
    float backX = 120;
    Color backColor = Muted;
    if (backHovered_) {
        backX += 6;
        backColor = Title;
    }
    const char* back = briefingReturn_ == Screen::Paused ? "<  RETURN TO PAUSE" : "<  RETURN TO COMMAND";
    Text(back, backX, 680, 16, 2, backColor, a, 0, Mono);
    Text("ESC", backX + 245, 680, 16, 1, Muted, a, 0, Mono);
}

void Cinematics::DrawDocking() const {
    const float t = DockingCue(time_);
    if (t >= 10.6f) {
        const float alpha = Win(t, 10.6f, 11) * (1 - Win(t, 19.2f, 19.8f));
        CommPanel(t, backdropTime_, {190, 150, 900, 390}, ThemeEmergency(), alpha,
                  "EMERGENCY CHANNEL  -  SOURCE UNKNOWN",
                  TextFormat("SIGNAL %.0f%%  -  DEVICE DAMAGED", 12 + sinf(backdropTime_ * 4) * 2),
                  "SURVIVING RESEARCHER  -  NEXUS-7 INTERNAL", EmergencyLines,
                  Speaking(EmergencyLines, t), 0, fonts_[Mono], fonts_[Dialogue]);
        return;
    }

    constexpr Vector2 station{1085, 520};
    const float zoomProgress = Ease(Win(t, 0.3f, 3.8f));
    const float zoom = 1 + 2.4f * zoomProgress;
    rlPushMatrix();
    rlTranslatef(Lerp(station.x, W / 2, zoomProgress), Lerp(station.y, H / 2, zoomProgress), 0);
    rlScalef(zoom, zoom, 1);
    rlTranslatef(-station.x, -station.y, 0);
    const Lens lens{880, 330, 88};
    stars_.Draw(backdropTime_, 1, starOffset_, &lens);
    DrawPlanet(kharon_, 1192, 104, 40, 0.5f);
    hole_.Draw(backdropTime_, lens.x, lens.y, lens.r);
    Station(backdropTime_, station.x, station.y, 30, 1, t >= 6.2f ? Danger : Success, t >= 7.6f);
    const Vector2 port = StationPort(station.x, station.y, 30);
    const Vector2 turn{1180, 610}, dock{port.x + 6.6f, port.y};
    const float progress = Ease(Win(t, 0.6f, 3.4f));
    const Vector2 position = Bezier(Park, turn, dock, progress);
    const Vector2 ahead = Bezier(Park, turn, dock, fminf(progress + 0.02f, 1));
    Vector2 previous = Park;
    for (int i = 0; i <= 24; ++i) {
        const float sample = t - (24 - i) * 0.04f;
        const Vector2 point = Bezier(Park, turn, dock, Ease(Win(sample, 0.6f, 3.4f)));
        if (i > 0 && (point.x != previous.x || point.y != previous.y)) {
            DrawLineEx(previous, point, 0.8f, Rgba(133, 183, 235, 0.65f * i / 24 * (1 - Win(t, 3.2f, 3.8f))));
        }
        previous = point;
    }
    float heading = PI;
    if (progress < 0.97f) heading = atan2f(ahead.y - position.y, ahead.x - position.x);
    Shuttle(backdropTime_, position.x, position.y, heading, 0.55f, 1, progress < 0.97f ? 0.6f : 0);
    rlPopMatrix();

    const float menuFade = 1 - Win(t, 0, 0.6f);
    if (menuFade > 0) {
        Text("HUNTER'S", 117, 235, 68, 2, Title, menuFade, 0, Heading);
        Text("ASSASSIN", 117, 303, 68, 2, Title, menuFade, 0, Heading);
        Text("PROTOCOL ZERO", 120, 341, 24, 7, Accent, menuFade, 0, Heading);
    }
    const float readout = (1 - Win(t, 7.6f, 8)) * Win(t, 3.4f, 3.8f);
    if (readout > 0) {
        DrawRectangle(100, 452, 485, 202, Fade01(Space, readout * 0.85f));
        Text("NEXUS-7 / DOCKING CONTROL", 120, 480, 16, 2, Muted, readout, 0, Mono);
        const char* lines[]{"ESTABLISHING CONNECTION...", "DOCKING CONFIRMED",
                            "VERIFYING OPERATIVE IDENTITY...", "IDENTITY MISMATCH",
                            "UNAUTHORIZED OPERATIVE DETECTED"};
        const float starts[]{3.6f, 4.4f, 5.2f, 6.2f, 6.9f};
        const Color colors[]{Success, Title, Success, Accent, Danger};
        for (int i = 0; i < 5; ++i) {
            const std::string line = Typed(lines[i], t, starts[i], 40);
            Text(line.c_str(), 120, 516 + 30 * i, 17, 1, colors[i], readout, 0, Mono);
        }
    }
    if (t > 7.6f) {
        DrawRectangle(0, 0, static_cast<int>(W), static_cast<int>(H), Fade01(BLACK, 0.6f * Win(t, 7.6f, 7.9f)));
        const float pulse = 0.30f * expf(-fmaxf(0, t - 7.7f) * 3) + 0.05f * (1 + sinf(t * PI));
        DrawRectangle(0, 0, static_cast<int>(W), static_cast<int>(H), Fade01(Danger, pulse));
        const Color softRed{240, 149, 149, 255};
        const std::string aegis = Typed("AEGIS SECURITY SYSTEM", t, 7.8f, 40);
        const std::string terminated = Typed("COMMUNICATION TERMINATED", t, 8.8f, 40);
        Text(aegis.c_str(), W / 2, 300, 18, 4, softRed, 1, 0.5f, Mono);
        const float alpha = Win(t, 8, 8.1f);
        const float glitch = 1 - Win(t, 8, 8.5f);
        if (alpha * glitch > 0) {
            const float offset = 12 * (Hash(floorf(backdropTime_ * 24)) - 0.5f);
            Text("PROTOCOL ZERO ACTIVATED", W / 2 + offset, 364, 43, 3, Danger, alpha * glitch, 0.5f, Heading);
        }
        Text("PROTOCOL ZERO ACTIVATED", W / 2, 362, 43, 3, RAYWHITE, alpha, 0.5f, Heading);
        Text(terminated.c_str(), W / 2, 412, 18, 4, softRed, 1, 0.5f, Mono);
    }
}

float Cinematics::DockingReveal() const {
    const float t = DockingCue(time_);
    if (screen_ != Screen::Docking || t < 19.9f) return -1;
    return Win(t, 21.7f, 23);
}

void Cinematics::DrawClocks(int seconds, double elapsed, Color clockColor, float alpha) const {
    constexpr Color panel{13, 19, 25, 235};
    DrawRectangle(450, 14, 380, 66, Fade01(panel, alpha));
    DrawRectangleLines(450, 14, 380, 66, Fade01(Muted, alpha * 0.35f));
    DrawRectangle(640, 24, 1, 46, Fade01(Muted, alpha * 0.35f));
    Text("PURGE COUNTDOWN", 545, 36, 14, 1, Muted, alpha, 0.5f, Mono);
    Text("EARTH TIME", 735, 36, 14, 1, Muted, alpha, 0.5f, Mono);
    Text(TextFormat("%02d:%02d", seconds / 60, seconds % 60), 545, 70, 34, 1, clockColor, alpha, 0.5f, Mono);
    Text(EarthTime(elapsed).c_str(), 735, 69, 28, 1, Cool, alpha, 0.5f, Mono);
}

void Cinematics::DrawDockingHandoff(int seconds, double elapsed) const {
    const float t = DockingCue(time_);
    const float movement = Ease(Win(t, 21.6f, 22.9f));
    const float alpha = Win(t, 19.9f, 20.5f) * (1 - Win(t, 22.55f, 22.9f));
    DrawClocks(seconds, elapsed, RAYWHITE, Win(t, 22.55f, 22.9f));
    Text("PURGE COUNTDOWN", Lerp(640, 545, movement), Lerp(270, 36, movement),
         Lerp(18, 14, movement), 2, Accent, alpha, 0.5f, Mono);
    Text(TextFormat("%02d:%02d", seconds / 60, seconds % 60), Lerp(640, 545, movement),
         Lerp(372, 70, movement), Lerp(104, 34, movement), 1, RAYWHITE, alpha, 0.5f, Mono);
    Text("EARTH TIME", Lerp(640, 735, movement), Lerp(440, 36, movement),
         Lerp(16, 14, movement), 2, Muted, alpha, 0.5f, Mono);
    Text(EarthTime(elapsed).c_str(), Lerp(640, 735, movement), Lerp(476, 69, movement),
         28, 1, Cool, alpha, 0.5f, Mono);
    Text("CONTROL GRANTED  -  BOTH CLOCKS START NOW", 640, 140, 16, 2, Success,
         Win(t, 23.4f, 23.6f), 0.5f, Mono);
}

void Cinematics::DrawPause(int seconds, double elapsed, Color clockColor) const {
    const float a = Win(time_, 0, 0.35f);
    DrawRectangle(0, 0, static_cast<int>(W), static_cast<int>(H), Fade01(Space, 0.78f));
    Text("MISSION SUSPENDED", 640, 236, 42, 4, Title, a, 0.5f, Heading);
    Text("ALL CLOCKS FROZEN", 640, 272, 16, 3, Muted, a, 0.5f, Mono);
    for (int i = 0; i < 4; ++i) {
        const float y = 341 + i * 45;
        const bool selected = i == pauseSelection_;
        Text(PauseItems[i], 640, y, 25, 1, selected ? Title : Muted, a, 0.5f);
        if (selected && fmodf(time_, 1.05f) < 0.8f) Text(">", 474, y, 25, 1, Accent, a);
    }
    DrawRectangle(420, 526, 440, 1, Fade01(Muted, a * 0.5f));
    Text("PURGE COUNTDOWN", 530, 566, 14, 2, Muted, a, 0.5f, Mono);
    Text("EARTH TIME", 750, 566, 14, 2, Muted, a, 0.5f, Mono);
    Text(TextFormat("%02d:%02d", seconds / 60, seconds % 60), 530, 603, 32, 1, clockColor, a, 0.5f, Mono);
    Text(EarthTime(elapsed).c_str(), 750, 603, 28, 1, Cool, a, 0.5f, Mono);
    Text("1 local hour = 70 Earth years", 640, 643, 18, 1, Muted, a, 0.5f, Dialogue);
}

void Cinematics::DrawVictory() const {
    const float t = time_;
    const float space = 1 - Win(t, 6, 6.6f);
    if (space > 0) {
        const Lens lens{900, 250, 70};
        stars_.Draw(t, space, 0, &lens);
        hole_.Draw(t, lens.x, lens.y, lens.r, space);
        Station(t, 330, 470, 40, space);
        const Vector2 port = StationPort(330, 470, 40);
        const Vector2 start{port.x + 10, port.y}, turn{760, 600}, end{1420, 140};
        const float progress = powf(Win(t, 2.4f, 5.9f), 1.6f);
        const Vector2 position = Bezier(start, turn, end, progress);
        const Vector2 ahead = Bezier(start, turn, end, fminf(1, progress + 0.01f));
        Vector2 previous = start;
        for (int i = 0; i <= 40; ++i) {
            const float sample = t - (40 - i) * 0.035f;
            const Vector2 point = Bezier(start, turn, end, powf(Win(sample, 2.4f, 5.9f), 1.6f));
            if (i > 0 && (point.x != previous.x || point.y != previous.y)) {
                DrawLineEx(previous, point, 2.2f, Rgba(133, 183, 235, space * 0.75f * i / 41));
            }
            previous = point;
        }
        float heading = 0;
        if (progress > 0 && progress < 1) heading = atan2f(ahead.y - position.y, ahead.x - position.x);
        Shuttle(t, position.x, position.y, heading, 1.5f, space, t < 2.4f ? 0.2f : 1);
    }
    warp_.Draw(t, Win(t, 6, 6.4f) * (1 - Win(t, 9.4f, 10.2f)));
    Overlay(Color{230, 241, 251, 255}, 0.55f * fmaxf(0, 1 - fabsf(t - 7.7f) / 0.45f));

    if (t < 2.4f) {
        const int half = static_cast<int>(640 * (1 - Ease(Win(t, 0.9f, 2.4f))));
        if (half > 0) {
            for (int i = 0; i < 2; ++i) {
                const int x = i == 0 ? 0 : 1280 - half;
                DrawRectangle(x, 0, half, 720, Color{27, 33, 43, 255});
                for (int y = 120; y < 720; y += 240) {
                    DrawRectangle(x, y, half, 4, Color{37, 45, 57, 255});
                }
                for (int y = 60; y < 720 && half > 75; y += 120) {
                    DrawCircle(x + 30, y, 3, Color{47, 56, 70, 255});
                    DrawCircle(x + half - 36, y, 3, Color{47, 56, 70, 255});
                }
                const int width = half < 30 ? half : 30;
                const int edge = i == 0 ? half - width : x;
                DrawRectangle(edge, 0, width, 720, Color{27, 18, 6, 255});
                BeginScissorMode(edge, 0, width, 720);
                for (int y = -26; y < 720; y += 26) {
                    DrawLineEx({static_cast<float>(edge), static_cast<float>(y)},
                               {static_cast<float>(edge + width), y + 15.0f}, 8, Color{186, 117, 23, 255});
                }
                EndScissorMode();
            }
        }
        const std::string label = Typed("EXTRACTION AUTHORIZED", t, 0.15f, 30);
        Text(label.c_str(), 640, 368, 22, 5, Success, 1 - Win(t, 0.9f, 1.4f), 0.5f, Mono);
    }
    if (t > 8.4f) {
        const float arriving = Win(t, 8.6f, 10.2f);
        stars_.Draw(t, arriving);
        DrawPlanet(earth_, 930, 380, Lerp(130, 150, Win(t, 8.6f, 13)),
                   arriving * (1 - 0.6f * Win(t, 13, 13.8f)));
    }
    if (t > 9.6f && t < 13.5f) {
        const float a = Win(t, 9.6f, 10) * (1 - Win(t, 13, 13.5f));
        const float progress = Ease(Win(t, 10, 12.6f));
        Text(progress < 1 ? "EXPERIMENT 42 - UPLOADING" : "EXPERIMENT 42 - UPLOADED",
             120, 300, 20, 2, Success, a, 0, Mono);
        DrawRectangle(120, 324, 420, 6, Fade01(Color{28, 42, 51, 255}, a));
        DrawRectangle(120, 324, static_cast<int>(420 * progress), 6, Fade01(Success, a));
        Text(TextFormat("%d%%", progress < 1 ? static_cast<int>(progress * 100) : 100),
             540, 356, 16, 1, Muted, a, 1, Mono);
        Text("RELAY - EARTH DEEP-SPACE ARRAY", 120, 356, 15, 1, Muted, a, 0, Mono);
        Text("TRANSFER COMPLETE", 120, 420, 34, 3, Success,
             Win(t, 12.7f, 13.1f) * (1 - Win(t, 13, 13.5f)), 0, Heading);
    }
    if (t > 13 && t < 22.4f) {
        const std::string earth = "EARTH TIME " + EarthTime(stats_.elapsed);
        CommPanel(t, t, {230, 150, 820, 400}, ThemePersonal(), Win(t, 13, 13.8f) * (1 - Win(t, 21.8f, 22.4f)),
                  "PERSONAL MESSAGE - RECEIVED FROM EARTH", earth.c_str(), "EARTH - HOME", VictoryLines,
                  Speaking(VictoryLines, t), 0, fonts_[Mono], fonts_[Dialogue]);
    }
    Text("Some promises transcend time.", 640, 372, 34, 1, Title,
         Win(t, 22.3f, 23.3f) * (1 - Win(t, 25.4f, 26.1f)), 0.5f, Dialogue);
}

void Cinematics::DrawTimeout() const {
    const float t = time_;
    if (t < 2.7f) {
        const float shake = 3 * (1 - Win(t, 0, 1.6f));
        const float seed = floorf(t * 30);
        DrawTextureRec(finalFrame_.texture, {0, 0, W, -H},
                       {(Hash(seed) - 0.5f) * 2 * shake, (Hash(seed + 7) - 0.5f) * 2 * shake}, WHITE);
        Overlay(Danger, 0.16f + 0.04f * sinf(t * TAU * 0.6f));
        Vignette({640, 360}, 260, 760, 0.8f);
        Text("00:00", 640, 370, 110, 2, RAYWHITE, Win(t, 0.2f, 0.5f), 0.5f, Mono);
        const std::string warning = Typed("PROTOCOL ZERO COMPLETE", t, 0.8f, 30);
        Text(warning.c_str(), 640, 430, 22, 7, SoftRed, 1, 0.5f, Mono);
        return;
    }
    const Lens lens{640, 330, 80};
    const Vector2 station{640 + 300 * cosf(0.5f), 330 + 126 * sinf(0.5f)};
    const float explosion = t - 3;
    stars_.Draw(t, 1, 0, &lens);
    hole_.Draw(t, lens.x, lens.y, lens.r, 1, 0.7f * sinf(PI * Win(t, 4.6f, 8.2f)));
    if (explosion < 0) Station(t, station.x, station.y, 34, 1, Danger, true);
    else {
        debris_.Draw(explosion, lens.x, lens.y, lens.r, 0.5f, 300);
        const float flash = 1 - Win(explosion, 0, 0.6f);
        if (flash > 0) CircleGlow(station, 30 + 90 * (1 - flash), Rgba(255, 236, 200, flash), BLANK);
    }
    Overlay(WHITE, 0.7f * (1 - Win(t, 2.7f, 3.1f)));
    const float fade = 1 - Win(t, 14.8f, 15.4f);
    Overlay(BLACK, 0.82f * Win(t, 8.4f, 9.2f));
    if (t > 8.9f) {
        const float a = Win(t, 8.9f, 9.1f) * fade;
        const float glitch = 1 - Win(t, 8.9f, 9.4f);
        Text("SIGNAL LOST", 640 + 14 * glitch * (Hash(floorf(t * 24)) - 0.5f), 254,
             46, 5, Danger, a * glitch, 0.5f, Heading);
        Text("SIGNAL LOST", 640, 252, 46, 5, Title, a, 0.5f, Heading);
        Text("NEXUS-7 DESTROYED", 640, 292, 18, 4, SoftRed, Win(t, 9.3f, 9.6f) * fade, 0.5f, Mono);
        const char* lines[]{"Experiment 42 was erased.", "Earth kept waiting. The signal never came.",
                            "The promise remained unfulfilled."};
        const float starts[]{9.9f, 11, 12.6f};
        for (int i = 0; i < 3; ++i) {
            const std::string line = Typed(lines[i], t, starts[i], i == 2 ? 24 : 26);
            Text(line.c_str(), 640, 362 + 40 * i, 26, 1, Title, fade, 0.5f, Dialogue);
        }
        const std::string earth = "EARTH TIME ELAPSED   " + EarthTime(stats_.elapsed);
        Text(earth.c_str(), 640, 506, 17, 2, Muted, Win(t, 13.6f, 14) * fade, 0.5f, Mono);
    }
}

void Cinematics::DrawElimination() const {
    const float t = time_;
    stars_.Draw(t, Win(t, 2.6f, 4));
    if (t < 5.8f) {
        const float pull = Ease(Win(t, 2.4f, 5.2f));
        const float scale = 1 - 0.7f * pull;
        const float a = 1 - Win(t, 4.4f, 5.6f);
        const Rectangle dest{playerScreen_.x * (1 - scale), playerScreen_.y * (1 - scale), W * scale, H * scale};
        DrawTexturePro(finalFrame_.texture, {0, 0, W, -H}, dest, {}, 0, Fade01(WHITE, a));
        if (greyReady_) {
            DrawTexturePro(greyFrame_, {0, 0, W, -H}, dest, {}, 0, Rgba(204, 204, 204, a * Win(t, 0.5f, 2.3f)));
        } else {
            DrawRectangleRec(dest, Fade01(BLACK, a * 0.4f * Win(t, 0.5f, 2.3f)));
        }
        if (t > 0.6f && a > 0) {
            const float radius = Lerp(900, 230, Ease(Win(t, 0.6f, 3)));
            Vignette({Lerp(playerScreen_.x, 640, pull), Lerp(playerScreen_.y, 360, pull)},
                     radius * 0.35f, radius, 0.95f * a);
        }
    }
    if (t > 6.2f && t < 9.8f) {
        const float a = Win(t, 6.3f, 6.9f) * (1 - Win(t, 9.2f, 9.8f));
        const float lost = Win(t, 7.6f, 7.9f);
        const float heartbeat = 1 - Win(t, 6.6f, 7.6f);
        CommPanel(t, t, {230, 150, 820, 360}, ThemeTerminated(), a,
                  "OPERATIVE WRAITH / CONNECTION TERMINATED", "VITALS - NONE",
                  "SUIT TELEMETRY - BIOMETRIC LINK", TerminatedLines, 0,
                  t >= 7.6f ? 1 : 0, fonts_[Mono], fonts_[Dialogue], heartbeat);
        Text("SIGNAL LOST", 640, 284, 22, 4, SoftRed, a * lost, 0.5f, Mono);
    }
    if (t > 9.6f) {
        const float fade = 1 - Win(t, 13.4f, 14);
        const float a = Win(t, 9.7f, 10.3f) * fade;
        CommPanel(t, t, {290, 170, 700, 270}, ThemePersonal(), a, "INCOMING - PERSONAL MESSAGE - EARTH",
                  fmodf(t, 1.2f) < 0.8f ? "NO RESPONSE" : "", "EARTH - HOME", UnansweredLines,
                  Speaking(UnansweredLines, t), 0, fonts_[Mono], fonts_[Dialogue]);
        const int elapsed = static_cast<int>(stats_.elapsed);
        const std::string earth = "EARTH TIME ELAPSED  " + EarthTime(stats_.elapsed) +
                                  TextFormat("     -     MISSION TIME  %02d:%02d", elapsed / 60, elapsed % 60);
        Text(earth.c_str(), 640, 500, 17, 1, Muted, Win(t, 11.6f, 12) * fade, 0.5f, Mono);
    }
}

void Cinematics::DrawResults() const {
    const bool won = stats_.outcome == Ending::Extraction;
    const bool timeout = stats_.outcome == Ending::Timeout;
    const float a = Win(time_, 0, 0.5f);
    stars_.Draw(time_, won ? 0.9f : 0.45f);
    if (won) DrawPlanet(earth_, 1010, 380, 120, 0.8f);
    if (timeout) hole_.Draw(time_, 1000, 360, 60, 0.35f);
    const Color accent = won ? Success : SoftRed;
    const char* subtitle = won ? "EXPERIMENT 42 RECOVERED" : "OPERATIVE WRAITH - CONNECTION TERMINATED";
    const char* closing = won ? "They tried to bury the future. You brought it home." : "Wraith is no longer responding.";
    if (timeout) {
        subtitle = "PROTOCOL ZERO COMPLETE - NEXUS-7 DESTROYED";
        closing = "The promise remained unfulfilled.";
    }
    Text(won ? "EXTRACTION SUCCESSFUL" : "MISSION FAILED", 120, 123, 40, 4, accent, a, 0, Heading);
    Text(subtitle, 122, 157, 16, 2, accent, a, 0, Mono);
    Text(closing, 120, 205, 24, 1, Title, Win(time_, 0.2f, 0.8f), 0, Dialogue);
    const int elapsed = static_cast<int>(stats_.elapsed);
    const char* labels[]{"MISSION DURATION", "EARTH TIME ELAPSED", "PURGE TIME REMAINING", "HEALTH REMAINING",
                         "GUARDS ELIMINATED", "REINFORCEMENTS SPAWNED", "ACCESS CARDS RECOVERED",
                         "AUTHORIZATION FRAGMENTS", "INCORRECT AUTHENTICATIONS", "PURGE TIME LOST",
                         "EXPERIMENT 42 TRANSMISSION", "RESEARCH LOGS ACCESSED"};
    const std::string values[]{
        TextFormat("%02d:%02d", elapsed / 60, elapsed % 60), EarthTime(stats_.elapsed),
        TextFormat("%02d:%02d", stats_.remaining / 60, stats_.remaining % 60),
        TextFormat("%d / 3", stats_.health), TextFormat("%d / %d", stats_.eliminated, stats_.guardCount),
        TextFormat("%d", stats_.reinforcements), TextFormat("%d / 2", stats_.cards),
        TextFormat("%d / 2", stats_.fragments), TextFormat("%d", stats_.incorrectSubmissions),
        TextFormat("%.2f s", stats_.purgeDeducted), won ? "COMPLETE" : "NOT TRANSMITTED", TextFormat("%d / 4", stats_.researchLogs)
    };
    for (int i = 0; i < 12; ++i) {
        const float y = 234 + 26 * i;
        const float row = Win(time_, 0.08f * i, 0.48f + 0.08f * i);
        Text(labels[i], 120, y, 15, 1, Muted, row, 0, Mono);
        Text(values[i].c_str(), 662, y, 19, 1, i == 1 ? Cool : Title, row, 1, Mono);
        DrawRectangle(120, static_cast<int>(y + 8), 542, 1, Fade01(Muted, 0.28f * row));
    }
    for (int i = 0; i < 3; ++i) {
        const float y = 581 + 42 * i;
        const float itemAlpha = Win(time_, 0.25f + i * 0.1f, 0.75f + i * 0.1f);
        const bool selected = i == resultSelection_;
        if (selected && fmodf(time_, 1.05f) < 0.8f) Text(">", 96, y, 24, 1, accent, itemAlpha);
        Text(ResultsItems[i], selected ? 132 : 120, y, 25, 1, selected ? Title : Muted, itemAlpha);
    }
    Text("R  RE-ENTER", 1240, 681, 16, 1, Muted, a, 1, Mono);
}

void Cinematics::Render(const char* musicNotice) const {
    // Render offscreen only when interference needs to sample the completed frame.
    float interference = 0;
    if (screen_ == Screen::Opening) interference = InterferenceAmount(OpeningCue(time_));
    const bool docking = screen_ == Screen::Docking;
    const bool ending = screen_ == Screen::Ending;
    const float cue = DockingCue(time_);
    if (docking) {
        if (cue < 10.6f) interference = 0.5f * Win(cue, 9.3f, 9.6f) * (1 - Win(cue, 10.2f, 10.6f));
        else interference = (0.12f + 0.5f * Win(cue, 18.9f, 19.4f)) * (1 - Win(cue, 19.5f, 19.9f));
    }
    if (ending && stats_.outcome == Ending::Elimination) {
        interference = 0.45f * Win(time_, 4.2f, 4.5f) * (1 - Win(time_, 5, 5.5f));
    }
    if (ending && stats_.outcome == Ending::Timeout) {
        interference = 0.28f * Win(time_, 8.4f, 8.9f) * (1 - Win(time_, 9.3f, 9.55f));
    }
    if (interference > 0.01f) {
        BeginTextureMode(frame_);
        ClearBackground(docking && cue >= 10.6f ? BLACK : Space);
        Begin2D();
        if (ending && stats_.outcome == Ending::Elimination) DrawElimination();
        else if (ending) DrawTimeout();
        else if (docking) DrawDocking();
        else DrawOpening();
        End2D();
        EndTextureMode();

        BeginDrawing();
        ClearBackground(Space);
        DrawTextureRec(frame_.texture, {0, 0, W, -H}, {0, 0}, WHITE);
        Interference(frame_, interference, time_);
        if (docking && cue < 10.6f) DrawRectangle(0, 0, 1280, 720, Fade01(BLACK, Win(cue, 9.6f, 10.4f)));
        Audio::DrawNotice(musicNotice);
        EndDrawing();
        return;
    }

    BeginDrawing();
    if (screen_ == Screen::Startup) ClearBackground(BLACK);
    else ClearBackground(Space);
    Begin2D();
    if (screen_ == Screen::Opening) DrawOpening();
    else if (screen_ == Screen::Menu) DrawMenu();
    else if (screen_ == Screen::Intelligence) DrawIntelligence();
    else if (screen_ == Screen::Results) DrawResults();
    else if (ending) {
        if (stats_.outcome == Ending::Extraction) DrawVictory();
        else if (stats_.outcome == Ending::Timeout) DrawTimeout();
        else DrawElimination();
    }
    else if (docking) {
        DrawDocking();
        if (cue >= 10.4f && cue < 10.6f) DrawRectangle(0, 0, 1280, 720, BLACK);
    }
    End2D();
    Audio::DrawNotice(musicNotice);
    EndDrawing();
}
