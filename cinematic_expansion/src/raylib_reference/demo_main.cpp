// demo_main.cpp - standalone raylib proof that the cinematic effects work with ordinary raylib calls.
// Not part of the game. Build (from this folder):
//   g++ -O2 -std=c++17 demo_main.cpp -o cinematic_demo.exe -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
// Keys: 1 menu backdrop, 2 intercepted transmission, 3 warp jump, 4 station destruction, R restart scene.
// Screenshot mode: cinematic_demo.exe --shots OUTDIR   (renders one frame per scene and exits)
#include "CinematicFX.h"
#include <cstdio>
#include <string>

using namespace cfx;

static Starfield stars(7);
static BlackHole hole(11);
static Warp warp(5);
static Debris debris(9);
static const Color TitleCol{244, 232, 210, 255}, Accent{232, 145, 58, 255}, Muted{143, 163, 184, 255}, Dim{93, 107, 120, 255};

static void MenuScene(float t, Font font) {
    const float bx = 880, by = 330, rs = 88;
    Pulse pulse{}; float phase = 0;
    bool pulsing = GravityPulse(t, bx, by, rs, 20, 8, pulse, phase);
    Lens lens{bx, by, rs};
    stars.Draw(t, 1, 0, &lens, pulsing ? &pulse : nullptr);
    hole.Draw(t, bx, by, rs);
    if (pulsing) DrawPulseRing(pulse, phase);
    Station(t, 1085, 520, 30);
    Shuttle(t, 1012, 566 + sinf(t * 0.8f) * 2, -0.15f, 0.55f, 1, 0.25f);
    DrawTextEx(font, "ACHERON SYSTEM / 2187", {120, 182}, 14, 5, Muted);
    DrawTextEx(font, "HUNTER'S ASSASSIN", {117, 214}, 56, 6, TitleCol);
    DrawTextEx(font, "PROTOCOL ZERO", {120, 288}, 20, 11, Accent);
    DrawTextEx(font, "For you, minutes.", {120, 342}, 23, 1, Muted);
    DrawTextEx(font, "For them, years.", {120, 374}, 23, 1, Muted);
    const char* items[4] = {"Enter Nexus-7", "Mission Intelligence", "Replay Transmission", "Abort Mission"};
    for (int i = 0; i < 4; ++i) {
        if (i == 0 && fmodf(t, 1.05f) < 0.8f) DrawTextEx(font, ">", {104, 456.0f + i * 46}, 23, 1, Accent);
        DrawTextEx(font, items[i], {120.0f + (i == 0 ? 12 : 0), 456.0f + i * 46}, 23, 1, i == 0 ? TitleCol : Muted);
    }
    DrawTextEx(font, "DOCKING AUTHORIZATION AVAILABLE", {140, 646}, 13, 3, Color{93, 202, 165, 255});
    DrawTextEx(font, "NEXUS-7 / ONLINE", {140, 670}, 13, 3, Dim);
}

static void TransmissionScene(float t, Font font) {
    stars.Draw(t, 0.3f);
    static const std::vector<CommLine> lines = {
        {"Experiment 42 is stable.", 1.0f, 22}, {"They're going to erase everything.", 2.8f, 22}, {"Don't let them bury the future.", 4.9f, 22}};
    float lost = Win(t, 6.9f, 7.2f);
    CommPanel(t, {230, 170, 820, 380}, ThemeIntercept(), Win(t, 0.0f, 0.6f), "INTERCEPTED TRANSMISSION  -  ORIGIN NEXUS-7",
              TextFormat("RELAY %.3f GHz  -  SIGNAL %d%%", 7.42f + sinf(t * 3) * 0.004f, (int)(23 + sinf(t * 5) * 3)),
              "SOURCE  -  PROJECT CHRONOS RESEARCH TEAM", lines, Speaking(lines, t), lost, font);
    if (lost > 0) DrawTextEx(font, "SIGNAL LOST", {560, 258}, 22, 8, Fade01(Color{226, 75, 74, 255}, lost));
}

static void WarpScene(float t) {
    float vt = 5.6f + fmodf(t, 5.0f);            // replay the victory warp window (scene clock 5.6 to 10.6)
    stars.Draw(vt, 1 - Win(vt, 6.0f, 6.4f) + Win(vt, 9.4f, 10.2f));
    warp.Draw(vt, Win(vt, 6.0f, 6.4f) * (1 - Win(vt, 9.4f, 10.2f)));
    float flash = 0.55f * fmaxf(0, 1 - fabsf(vt - 7.7f) / 0.45f);
    DrawRectangle(0, 0, (int)W, (int)H, Rgba(230, 241, 251, flash));
}

static void DestructionScene(float t) {
    const float bx = 640, by = 330, rs = 80, baseA = 0.5f, baseR = 300;
    float e = fmodf(t, 8.0f) - 0.6f;             // explosion 0.6 s into each 8 s loop
    Lens lens{bx, by, rs};
    stars.Draw(t, 1, 0, &lens);
    float flare = 0.7f * fmaxf(0, sinf(PI * Win(e, 1.6f, 5.2f)));
    hole.Draw(t, bx, by, rs, 1, flare);
    float sx = bx + cosf(baseA) * baseR, sy = by + sinf(baseA) * baseR * 0.42f;
    if (e < 0) Station(t, sx, sy, 34, 1, Color{226, 75, 74, 255}, true);
    else {
        debris.Draw(e, bx, by, rs, baseA, baseR);
        float b = 1 - Win(e, 0, 0.6f);
        if (b > 0) DrawCircleGradient(Vector2{sx, sy}, 30 + 90 * (1 - b), Rgba(255, 236, 200, b), Rgba(250, 199, 117, 0));
    }
}

static void DrawScene(int scene, float t, Font font) {
    ClearBackground(Color{4, 5, 10, 255});
    Begin2D();
    if (scene == 1) MenuScene(t, font);
    else if (scene == 2) TransmissionScene(t, font);
    else if (scene == 3) WarpScene(t);
    else DestructionScene(t);
    End2D();
}

int main(int argc, char** argv) {
    bool shots = argc >= 3 && std::string(argv[1]) == "--shots";
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    if (shots) SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow((int)W, (int)H, "Protocol Zero - raylib cinematic reference");
    SetTargetFPS(60);
    Font font = GetFontDefault();   // the game should load an OFL font with LoadFontEx (see the guide)
    RenderTexture2D frame = LoadRenderTexture((int)W, (int)H);

    if (shots) {
        struct Shot { int scene; float t; const char* name; };
        const Shot list[] = {{1, 5.2f, "raylib_menu.png"}, {1, 9.0f, "raylib_menu_pulse.png"}, {2, 5.6f, "raylib_transmission.png"},
                             {3, 1.2f, "raylib_warp.png"}, {4, 3.0f, "raylib_destruction.png"}};
        for (const Shot& s : list) {
            BeginTextureMode(frame); DrawScene(s.scene, s.t, font); EndTextureMode();
            BeginDrawing(); ClearBackground(BLACK); EndDrawing();   // keep the window responsive
            Image img = LoadImageFromTexture(frame.texture);
            ImageFlipVertical(&img);
            ExportImage(img, TextFormat("%s/%s", argv[2], s.name));
            UnloadImage(img);
        }
        UnloadRenderTexture(frame); CloseWindow(); return 0;
    }

    if (argc >= 2 && std::string(argv[1]) == "--bench") {      // unthrottled frame cost per scene
        SetTargetFPS(0);
        for (int scene = 1; scene <= 4; ++scene) {
            const int N = 600; double start = GetTime();
            for (int i = 0; i < N; ++i) {
                BeginTextureMode(frame); DrawScene(scene, 2.0f + i / 60.0f, font); EndTextureMode();
                BeginDrawing(); DrawTextureRec(frame.texture, {0, 0, W, -H}, {0, 0}, WHITE); EndDrawing();
            }
            double ms = (GetTime() - start) * 1000.0 / N;
            printf("scene %d: %.2f ms/frame (%.0f fps uncapped)\n", scene, ms, 1000.0 / ms);
        }
        UnloadRenderTexture(frame); CloseWindow(); return 0;
    }

    int scene = 1; float t = 0;
    while (!WindowShouldClose()) {
        t += GetFrameTime();                       // every animation is driven by this delta-time clock
        for (int k = 1; k <= 4; ++k) if (IsKeyPressed(KEY_ZERO + k)) { scene = k; t = 0; }
        if (IsKeyPressed(KEY_R)) t = 0;
        BeginTextureMode(frame); DrawScene(scene, t, font); EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTextureRec(frame.texture, {0, 0, W, -H}, {0, 0}, WHITE);
        if (scene == 2) Interference(frame, 0.55f * Win(t, 6.4f, 6.9f) * (1 - Win(t, 7.4f, 8.0f)), t);
        DrawText("1 menu   2 transmission   3 warp   4 destruction   R restart", 12, 698, 14, Color{93, 107, 120, 255});
        DrawFPS(1200, 8);
        EndDrawing();
    }
    UnloadRenderTexture(frame);
    CloseWindow();
    return 0;
}
