// CinematicFX.h - reusable procedural cinematic components for Hunter's Assassin: Protocol Zero.
// Reference implementation for raylib 5.5, C++17. Header-only. No shaders, no external assets.
//
// Every Draw function is a pure function of time t (seconds since the scene started), so the
// same frame can be reproduced exactly (scrubbing, screenshots) and everything is delta-time based:
// the caller advances t by GetFrameTime() and passes it in.
//
// The canvas preview (preview/cinematic_preview.html) uses the same constants and the same seeded
// random generator, so star and particle layouts match the preview.
//
// Call cfx::Begin2D() once before drawing cinematic geometry and cfx::End2D() afterwards:
// some shapes are built from raw triangles and back-face culling would hide clockwise ones.
#pragma once
#include "raylib.h"
#include "rlgl.h"
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace cfx {

constexpr float W = 1280.0f, H = 720.0f, TAU = 6.28318530718f, TILT = 0.16f;

// ---------------------------------------------------------------- helpers
inline float Clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
inline float Lerp(float a, float b, float k) { return a + (b - a) * k; }
inline float Win(float t, float a, float b) { return Clamp01((t - a) / (b - a)); }   // 0..1 between a and b
inline float Ease(float k) { k = Clamp01(k); return k < 0.5f ? 4 * k * k * k : 1 - powf(-2 * k + 2, 3) / 2; }
inline float EaseOut(float k) { k = Clamp01(k); return 1 - powf(1 - k, 3); }
inline float Hash(float n) { float x = sinf(n * 127.1f + 311.7f) * 43758.5453f; return x - floorf(x); }
inline Color Rgba(int r, int g, int b, float a) {
    return Color{(unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)(Clamp01(a) * 255.0f)};
}
inline Color Fade01(Color c, float a) { c.a = (unsigned char)(c.a * Clamp01(a)); return c; }

// mulberry32, identical to rng() in the preview
struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed) : s(seed) {}
    float Next() {
        s += 0x6D2B79F5u;
        uint32_t t = s;
        t = (t ^ (t >> 15)) * (t | 1u);
        t ^= t + ((t ^ (t >> 7)) * (t | 61u));
        return float(t ^ (t >> 14)) / 4294967296.0f;
    }
};

inline void Begin2D() { rlDrawRenderBatchActive(); rlDisableBackfaceCulling(); }
inline void End2D() { rlDrawRenderBatchActive(); rlEnableBackfaceCulling(); }

// Keep the reference's subpixel centers across raylib 5.5 header variants.
inline void CircleGlow(Vector2 center, float radius, Color inner, Color outer) {
    constexpr int segments = 32;
    rlCheckRenderBatchLimit(segments * 3);
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < segments; ++i) {
        const float a = TAU * i / segments;
        const float b = TAU * (i + 1) / segments;
        rlColor4ub(inner.r, inner.g, inner.b, inner.a);
        rlVertex2f(center.x, center.y);
        rlColor4ub(outer.r, outer.g, outer.b, outer.a);
        rlVertex2f(center.x + cosf(a) * radius, center.y + sinf(a) * radius);
        rlVertex2f(center.x + cosf(b) * radius, center.y + sinf(b) * radius);
    }
    rlEnd();
}

// Typewriter: the visible prefix of s when typing starts at `at` with `cps` characters per second.
inline std::string Typed(const std::string& s, float t, float at, float cps) {
    if (t <= at) return std::string();
    size_t n = (size_t)((t - at) * cps);
    return s.substr(0, n < s.size() ? n : s.size());
}

// Time dilation: 1 local hour = 70 Earth years, 365.25 days per year.
inline std::string EarthTime(double elapsedSeconds) {
    // Tolerate floating-point drift at exact calendar boundaries.
    const double years = elapsedSeconds * 70.0 / 3600.0 + 1e-10;
    const int y = static_cast<int>(floor(years));
    const int d = static_cast<int>(floor((years - y) * 365.25));
    return TextFormat("+%dy %03dd", y, d);
}

// ---------------------------------------------------------------- starfield
struct Lens { float x, y, r; };          // black hole position and shadow radius
struct Pulse { float x, y, r, amp; };    // gravity pulse ring radius and displacement

class Starfield {
public:
    struct Star { float x, y, sz, v, a, tw, ph; int L; };
    std::vector<Star> stars;
    explicit Starfield(uint32_t seed, int n = 220) {
        Rng r(seed);
        const float SZ[3] = {0.9f, 1.3f, 1.9f}, V[3] = {3, 7, 14}, A[3] = {0.45f, 0.7f, 1.0f};
        for (int i = 0; i < n; ++i) {
            Star s{};
            s.L = i % 3;
            s.x = r.Next() * W; s.y = r.Next() * H;
            s.sz = SZ[s.L]; s.v = V[s.L];
            s.a = A[s.L] * (0.7f + 0.3f * r.Next());
            s.tw = 0.6f + r.Next() * 1.6f; s.ph = r.Next() * TAU;
            stars.push_back(s);
        }
    }
    // off = extra sideways pan in px (used for scene transitions), lens/pulse optional.
    void Draw(float t, float alpha = 1, float off = 0, const Lens* lens = nullptr, const Pulse* pulse = nullptr) const {
        if (alpha <= 0) return;
        for (const Star& s : stars) {
            float x = fmodf(s.x - s.v * t - off * (0.35f + 0.35f * s.L), W); if (x < 0) x += W;
            float y = s.y, a = alpha * s.a * (0.7f + 0.3f * sinf(t * s.tw + s.ph));
            float st = 0, ux = 0, uy = 0;
            if (lens) {
                float dx = x - lens->x, dy = y - lens->y, d = fmaxf(1.0f, sqrtf(dx * dx + dy * dy)), R = lens->r;
                if (d < R * 1.15f) continue;                       // hidden behind the shadow
                if (d < R * 3.2f) {                                // pushed outward and stretched along the ring
                    float k = R * R * 1.2f / d; x += dx / d * k; y += dy / d * k;
                    float f = 1 - d / (R * 3.2f); st = f * f * R * 0.2f; ux = -dy / d; uy = dx / d; a *= 1 + f * 0.4f;
                }
            }
            if (pulse) {
                float dx = x - pulse->x, dy = y - pulse->y, d = fmaxf(1.0f, sqrtf(dx * dx + dy * dy));
                float w = expf(-powf((d - pulse->r) / 40.0f, 2)) * pulse->amp; x += dx / d * w; y += dy / d * w;
            }
            Color c = Rgba(220, 230, 255, a);
            if (st > 0.6f) DrawLineEx({x - ux * st, y - uy * st}, {x + ux * st, y + uy * st}, s.sz * 0.8f, c);
            else DrawRectangleV({x - s.sz / 2, y - s.sz / 2}, {s.sz, s.sz}, c);
        }
    }
};

// Subtle gravity pulse every `every` seconds starting at `first`. Returns false when inactive.
inline bool GravityPulse(float t, float cx, float cy, float rs, float every, float first, Pulse& out, float& phase) {
    if (t < first) return false;
    float q = fmodf(t - first, every), D = 3.2f;
    if (q > D) return false;
    phase = q / D;
    out = Pulse{cx, cy, rs * 1.6f + phase * rs * 9.0f, 3.0f * (1 - phase)};
    return true;
}
inline void DrawPulseRing(const Pulse& p, float phase) {
    DrawRing({p.x, p.y}, p.r - 1, p.r + 1, 0, 360, 96, Rgba(255, 226, 176, 0.07f * (1 - phase)));
}

// ---------------------------------------------------------------- Acheron black hole
inline void DiskRGB(float k, int& r, int& g, int& b) {
    float q = Clamp01((k - 1.35f) / 1.3f);
    r = 255; g = (int)roundf(236 - 120 * q); b = (int)roundf(205 - 170 * q);
}

class BlackHole {
public:
    struct P { float a, k, w, sz, b; };
    std::vector<P> parts;
    explicit BlackHole(uint32_t seed) {
        Rng r(seed);
        for (int i = 0; i < 450; ++i) {
            P p{};
            p.k = 1.35f + powf(r.Next(), 0.8f) * 1.3f;
            p.a = r.Next() * TAU;
            p.w = 0.55f * powf(1.35f / p.k, 1.5f) * (0.85f + 0.3f * r.Next());   // inner particles orbit faster
            p.sz = 0.8f + r.Next() * 1.4f;
            p.b = 0.6f + 0.4f * r.Next();
            parts.push_back(p);
        }
    }

    // Flat disk band: 13 overlapping rings, drawn in a space squashed vertically by TILT so circles
    // become the perspective ellipse. One triangle mesh with a colour per vertex: the Doppler
    // brightness (right side brighter) is interpolated smoothly and it costs one batch, not 900 calls.
    void Band(float cx, float cy, float rs, float al, float fl, bool back) const {
        const int NS = 36;                                     // slices per half ring
        rlPushMatrix(); rlTranslatef(cx, cy, 0); rlScalef(1, TILT, 1);
        rlBegin(RL_TRIANGLES);
        for (int j = 0; j < 13; ++j) {
            float k = 1.40f + j * 0.1f, base = (0.15f - j * 0.0095f) * (back ? 0.75f : 1.0f), w = rs * 0.16f;
            float r0 = k * rs - w / 2, r1 = k * rs + w / 2;
            int R, G, B; DiskRGB(k, R, G, B);
            for (int i = 0; i < NS; ++i) {
                float a0 = (back ? PI : 0.0f) + i * PI / NS, a1 = a0 + PI / NS;
                Color c0 = Rgba(R, G, B, base * (1 + 0.45f * cosf(a0)) * al * (1 + fl));
                Color c1 = Rgba(R, G, B, base * (1 + 0.45f * cosf(a1)) * al * (1 + fl));
                auto V = [](float a, float r, Color c) { rlColor4ub(c.r, c.g, c.b, c.a); rlVertex2f(cosf(a) * r, sinf(a) * r); };
                V(a0, r0, c0); V(a0, r1, c0); V(a1, r1, c1);
                V(a0, r0, c0); V(a1, r1, c1); V(a1, r0, c1);
            }
        }
        rlEnd();
        rlPopMatrix();
    }

    void Particles(float t, float cx, float cy, float rs, float al, float fl, bool back) const {
        for (const P& p : parts) {
            float a = p.a + p.w * t, s = sinf(a);
            if (back ? s >= 0 : s < 0) continue;
            float x = cx + cosf(a) * p.k * rs, y = cy + s * p.k * rs * TILT;
            int R, G, B; DiskRGB(p.k, R, G, B);
            float dop = 1 + 0.45f * cosf(a), sz = p.sz * rs / 90.0f;
            DrawRectangleV({x - sz, y - sz * 0.5f}, {sz * 2, sz}, Rgba(R, G, B, al * p.b * 0.8f * dop * (1 + fl)));
        }
    }

    // Bent image of the far side of the disk: an annulus 1.04 rs .. 1.75 rs whose colour varies
    // with angle (bright over the top, thin and faint underneath) and radius (fast falloff).
    // One triangle mesh with a colour per vertex, so it is smooth in both directions.
    static float Radial(float u) {   // same stops as the preview's radial gradient
        const float s[6][2] = {{0, 0.3f}, {0.05f, 1}, {0.17f, 0.85f}, {0.3f, 0.32f}, {0.55f, 0.07f}, {1, 0}};
        for (int i = 0; i < 5; ++i)
            if (u <= s[i + 1][0]) return Lerp(s[i][1], s[i + 1][1], (u - s[i][0]) / (s[i + 1][0] - s[i][0]));
        return 0;
    }
    static Color ArchColor(float th, float u, float al, float fl) {
        float s = sinf(th), dop = 1 + 0.4f * cosf(th);
        float a = s < 0 ? 0.92f * powf(-s, 1.15f) * dop : 0.26f * s * s * dop;
        int R, G, B; DiskRGB(1.75f + 0.75f * (1 - fabsf(s)), R, G, B);
        return Rgba(R, G, B, a * Radial(u) * al * (1 + fl));
    }
    void LensArch(float cx, float cy, float rs, float al, float fl) const {
        const int NA = 72, NR = 12;
        const float R0 = rs * 1.04f, R1 = rs * 1.75f;
        rlBegin(RL_TRIANGLES);
        for (int i = 0; i < NA; ++i) {
            float t0 = i * TAU / NA, t1 = (i + 1) * TAU / NA;
            for (int j = 0; j < NR; ++j) {
                float u0 = (float)j / NR, u1 = (float)(j + 1) / NR;
                float r0 = Lerp(R0, R1, u0), r1 = Lerp(R0, R1, u1);
                Vector2 p00{cx + cosf(t0) * r0, cy + sinf(t0) * r0}, p01{cx + cosf(t0) * r1, cy + sinf(t0) * r1};
                Vector2 p10{cx + cosf(t1) * r0, cy + sinf(t1) * r0}, p11{cx + cosf(t1) * r1, cy + sinf(t1) * r1};
                Color c00 = ArchColor(t0, u0, al, fl), c01 = ArchColor(t0, u1, al, fl);
                Color c10 = ArchColor(t1, u0, al, fl), c11 = ArchColor(t1, u1, al, fl);
                auto V = [](Vector2 p, Color c) { rlColor4ub(c.r, c.g, c.b, c.a); rlVertex2f(p.x, p.y); };
                V(p00, c00); V(p01, c01); V(p11, c11);
                V(p00, c00); V(p11, c11); V(p10, c10);
            }
        }
        rlEnd();
    }

    // flare: 0 normally, up to ~0.7 while the station debris falls in.
    void Draw(float t, float cx, float cy, float rs, float al = 1, float fl = 0) const {
        if (al <= 0) return;
        CircleGlow(Vector2{cx, cy}, rs * 2.6f, Rgba(232, 145, 58, 0.13f * al * (1 + fl)), Rgba(232, 145, 58, 0));
        Band(cx, cy, rs, al, fl, true);
        Particles(t, cx, cy, rs, al, fl, true);
        LensArch(cx, cy, rs, al, fl);
        DrawCircleV({cx, cy}, rs, Rgba(0, 0, 0, al));
        float f = 0.92f + 0.08f * sinf(t * 2.1f);
        DrawRing({cx, cy}, rs * 1.0275f, rs * 1.0725f, 0, 360, 96, Rgba(243, 176, 98, 0.38f * al * f));
        float w = fmaxf(1.0f, rs * 0.016f);
        DrawRing({cx, cy}, rs * 1.016f - w / 2, rs * 1.016f + w / 2, 0, 360, 96, Rgba(255, 226, 176, 0.85f * al * f));
        Band(cx, cy, rs, al, fl, false);
        Particles(t, cx, cy, rs, al, fl, false);
    }
};

// ---------------------------------------------------------------- Nexus-7 station (s = ring radius)
inline void GlowLight(float x, float y, float r, Color c) {
    CircleGlow(Vector2{x, y}, r * 4, Fade01(c, 0.8f), Fade01(c, 0));
    DrawCircleV({x, y}, r, c);
}
inline void Station(float t, float x, float y, float s, float al = 1, Color dock = Color{93, 202, 165, 255}, bool alarm = false) {
    if (al <= 0) return;
    auto C = [al](int r, int g, int b, float a = 1) { return Rgba(r, g, b, a * al); };
    rlPushMatrix(); rlTranslatef(x, y, 0);
    DrawRectangleV({-1.95f * s, -0.035f * s}, {3.9f * s, 0.07f * s}, C(95, 113, 132));                 // spine
    for (int sx = -1; sx <= 1; sx += 2) for (int sy = -1; sy <= 1; sy += 2) {                            // solar panels
        float px = sx > 0 ? 1.2f * s : -1.85f * s, py = sy > 0 ? 0.08f * s : -0.40f * s;
        Rectangle r{px, py, 0.65f * s, 0.32f * s};
        DrawRectangleRec(r, C(29, 43, 66));
        DrawRectangleLinesEx(r, fmaxf(0.6f, s * 0.02f), C(88, 112, 140));
        for (int i = 1; i < 4; ++i) DrawLineEx({px + i * 0.1625f * s, py}, {px + i * 0.1625f * s, py + 0.32f * s}, fmaxf(0.6f, s * 0.02f), C(88, 112, 140));
        DrawRectangleV({px + 0.3f * s, sy > 0 ? 0.035f * s : -0.08f * s}, {0.05f * s, 0.045f * s}, C(95, 113, 132));
    }
    DrawRectangleV({0.32f * s, -0.08f * s}, {0.34f * s, 0.16f * s}, C(129, 147, 166));                  // modules
    DrawRectangleV({-0.66f * s, -0.08f * s}, {0.34f * s, 0.16f * s}, C(129, 147, 166));
    DrawRectangleV({1.9f * s, -0.075f * s}, {0.26f * s, 0.15f * s}, C(147, 165, 184));                  // docking module
    DrawRectangleV({2.13f * s, -0.045f * s}, {0.05f * s, 0.09f * s}, C(42, 51, 64));
    rlPushMatrix(); rlRotatef(t * 0.22f * RAD2DEG, 0, 0, 1);                                            // rotating ring
    for (int i = 0; i < 4; ++i) {
        float a = i * TAU / 4;
        DrawLineEx({cosf(a) * 0.2f * s, sinf(a) * 0.2f * s}, {cosf(a) * 0.95f * s, sinf(a) * 0.95f * s}, 0.035f * s, C(125, 142, 160));
    }
    DrawRing({0, 0}, s * 0.945f, s * 1.055f, 0, 360, 64, C(159, 180, 200));
    DrawRing({0, 0}, s * 0.99f, s * 1.01f, 0, 360, 64, C(59, 74, 90));
    for (int i = 0; i < 8; ++i) {
        rlPushMatrix(); rlRotatef(i * 45.0f + 22.5f, 0, 0, 1); rlTranslatef(s, 0, 0);
        DrawRectangleV({-0.07f * s, -0.11f * s}, {0.14f * s, 0.22f * s}, C(184, 199, 214));
        DrawRectangleV({-0.02f * s, -0.05f * s}, {0.04f * s, 0.1f * s}, C(244, 232, 210, 0.55f));
        rlPopMatrix();
    }
    rlPopMatrix();
    DrawCircleV({0, 0}, 0.2f * s, C(159, 180, 200));                                                     // hub
    DrawCircleV({0, 0}, 0.1f * s, C(42, 51, 64));
    DrawCircleV({0, 0}, 0.05f * s, C(200, 212, 223));
    float lr = fmaxf(1.5f, 0.045f * s);
    bool redOn = alarm ? fmodf(t, 0.8f) < 0.4f : fmodf(t, 1.0f) < 0.12f;
    bool dockOn = alarm ? fmodf(t, 0.8f) < 0.4f : 0.6f + 0.4f * sinf(t * 3) > 0.25f;
    if (redOn) GlowLight(-1.95f * s, 0, lr, Fade01(Color{226, 75, 74, 255}, al));
    if (dockOn) GlowLight(2.18f * s, 0, lr, Fade01(dock, al));
    if (alarm && fmodf(t + 0.4f, 0.8f) < 0.4f) GlowLight(0, -s * 1.06f, lr, Fade01(Color{226, 75, 74, 255}, al));
    rlPopMatrix();
}
inline Vector2 StationPort(float x, float y, float s) { return {x + 2.18f * s, y}; }

// ---------------------------------------------------------------- Wraith's shuttle (nose points +X)
inline void Poly(const Vector2* p, int n, Color c) {   // convex polygon as a triangle fan
    for (int i = 1; i + 1 < n; ++i) DrawTriangle(p[0], p[i], p[i + 1], c);
}
inline void Shuttle(float t, float x, float y, float angRad, float s, float al = 1, float flame = 1) {
    if (al <= 0) return;
    rlPushMatrix(); rlTranslatef(x, y, 0); rlRotatef(angRad * RAD2DEG, 0, 0, 1); rlScalef(s, s, 1);
    if (flame > 0) {
        float n = 0.75f + 0.25f * Hash(floorf(t * 30)), L = (10 + 8 * n) * flame;
        DrawTriangle({-11, -3.2f}, {-11 - L, 0}, {-11, 3.2f}, Rgba(133, 183, 235, 0.85f * al));
        DrawTriangle({-11, -1.6f}, {-11 - L * 0.55f, 0}, {-11, 1.6f}, Rgba(230, 241, 251, 0.95f * al));
    }
    Vector2 w1[4] = {{-2, -4.6f}, {-8, -9}, {-10.5f, -9}, {-8, -4.6f}};
    Vector2 w2[4] = {{-2, 4.6f}, {-8, 9}, {-10.5f, 9}, {-8, 4.6f}};
    Vector2 body[7] = {{13, 0}, {5, -4.2f}, {-7, -5}, {-11, -3}, {-11, 3}, {-7, 5}, {5, 4.2f}};
    Vector2 glass[5] = {{10, 0}, {6, -2.2f}, {4, -1.6f}, {4, 1.6f}, {6, 2.2f}};
    Poly(w1, 4, Rgba(159, 176, 192, al)); Poly(w2, 4, Rgba(159, 176, 192, al));
    Poly(body, 7, Rgba(214, 222, 230, al)); Poly(glass, 5, Rgba(29, 58, 74, al));
    DrawRectangleV({-6, -0.6f}, {6, 1.2f}, Rgba(232, 145, 58, al));
    rlPopMatrix();
}
// Engine trail from past positions (oldest first).
inline void Trail(const std::vector<Vector2>& pts, float al, float width = 2) {
    for (size_t i = 1; i < pts.size(); ++i)
        DrawLineEx(pts[i - 1], pts[i], width, Rgba(133, 183, 235, (float)i / pts.size() * 0.75f * al));
}
inline Vector2 Bezier(Vector2 a, Vector2 b, Vector2 c, float k) {
    return {Lerp(Lerp(a.x, b.x, k), Lerp(b.x, c.x, k), k), Lerp(Lerp(a.y, b.y, k), Lerp(b.y, c.y, k), k)};
}

// ---------------------------------------------------------------- communication panel
struct CommTheme { Color acc, dim, wave, line; };
inline CommTheme ThemeIntercept() { return {{159, 225, 203, 255}, {93, 138, 110, 255}, {93, 202, 165, 255}, {159, 225, 203, 255}}; }
inline CommTheme ThemePersonal() { return {{244, 232, 210, 255}, {156, 138, 108, 255}, {250, 199, 117, 255}, {244, 232, 210, 255}}; }
inline CommTheme ThemeEmergency() { return {{207, 227, 245, 255}, {107, 127, 147, 255}, {133, 183, 235, 255}, {230, 241, 251, 255}}; }
inline CommTheme ThemeTerminated() { return {{240, 149, 149, 255}, {138, 90, 90, 255}, {226, 75, 74, 255}, {211, 209, 199, 255}}; }
struct CommLine { std::string text; float at, cps; Color color = BLANK; };

// Panel frame, header, waveform and typed lines. speak = 0..1 (waveform amplitude), flat = 0..1.
inline void CommPanel(float cue, float motion, Rectangle r, const CommTheme& th, float a, const char* header,
                      const char* right, const char* channel, const std::vector<CommLine>& lines,
                      float speak, float flat, Font mono, Font dialogue, float heartbeat = 0) {
    if (a <= 0) return;
    DrawRectangleRec(r, Rgba(5, 8, 12, 0.9f * a));
    DrawRectangleLinesEx(r, 1, Fade01(th.dim, 0.55f * a));
    const float L = 16;
    Vector2 cs[4] = {{r.x, r.y}, {r.x + r.width, r.y}, {r.x, r.y + r.height}, {r.x + r.width, r.y + r.height}};
    for (int i = 0; i < 4; ++i) {
        float dx = (i % 2 == 0) ? 1.0f : -1.0f, dy = (i < 2) ? 1.0f : -1.0f;
        DrawLineEx(cs[i], {cs[i].x + dx * L, cs[i].y}, 1.5f, Fade01(th.acc, a));
        DrawLineEx(cs[i], {cs[i].x, cs[i].y + dy * L}, 1.5f, Fade01(th.acc, a));
    }
    DrawTextEx(mono, header, {r.x + 26, r.y + 24}, 15, 1, Fade01(th.acc, a));
    Vector2 rw = MeasureTextEx(mono, right, 15, 1);
    DrawTextEx(mono, right, {r.x + r.width - 26 - rw.x, r.y + 24}, 15, 1, Fade01(th.acc, a));
    float wy = r.y + 98, wh = 34, x0 = r.x + 26, x1 = r.x + r.width - 26;
    int n = (int)((x1 - x0) / 3);
    DrawLineEx({x0, wy}, {x1, wy}, 1, Fade01(th.dim, 0.25f * a));
    Vector2 prev{};
    float fr = floorf(motion * 20);
    for (int i = 0; i <= n; ++i) {
        float xx = x0 + i * 3, env = sinf(PI * i / n), A = 0.06f + 0.94f * speak;
        float v = A * env * (0.55f * sinf(xx * 0.045f + motion * 9) + 0.3f * sinf(xx * 0.11f - motion * 13) +
                             0.35f * (Hash(i + fr * 977) - 0.5f) * (0.3f + speak));
        if (heartbeat > 0) {
            const float p = fmodf(i * 0.027f - motion * 1.4f + 32, 1);
            v = heartbeat * (0.2f * (1 - fabsf(Win(p, 0.33f, 0.43f) * 2 - 1))
                - 0.95f * (1 - fabsf(Win(p, 0.43f, 0.51f) * 2 - 1))
                + 0.4f * (1 - fabsf(Win(p, 0.51f, 0.6f) * 2 - 1)));
        }
        v *= 1 - flat;
        Vector2 p{xx, wy + v * wh};
        if (i) DrawLineEx(prev, p, 1.6f, Fade01(th.wave, a));
        prev = p;
    }
    DrawTextEx(mono, channel, {x0, r.y + 146}, 16, 1, Fade01(th.acc, a * 0.75f));
    float ly = r.y + 184;
    for (const CommLine& ln : lines) {
        std::string s = Typed(ln.text, cue, ln.at, ln.cps);
        if (!s.empty()) DrawTextEx(dialogue, s.c_str(), {x0, ly}, 28, 1, Fade01(ln.color.a > 0 ? ln.color : th.line, a));
        if (cue >= ln.at) ly += 44;
    }
}
// Waveform speaking envelope for a set of lines (1 while a line types, eases off afterwards).
inline float Speaking(const std::vector<CommLine>& lines, float t) {
    float s = 0;
    for (const CommLine& ln : lines) {
        float e = ln.at + ln.text.size() / ln.cps;
        s = fmaxf(s, fminf(Win(t, ln.at - 0.1f, ln.at + 0.15f), 1 - Win(t, e + 0.1f, e + 0.5f)));
    }
    return s;
}

// ---------------------------------------------------------------- interference (post effect)
// Copies thin horizontal strips of the finished frame sideways and adds faint noise lines.
// `frame` is the RenderTexture the scene was drawn into. Call after drawing the frame to the screen.
inline void Interference(const RenderTexture2D& frame, float amt, float t) {
    if (amt <= 0.01f) return;
    float fr = floorf(t * 24); int n = (int)(3 + amt * 9);
    for (int i = 0; i < n; ++i) {
        float y = floorf(Hash(fr * 31 + i) * H), hh = 3 + floorf(Hash(fr * 17 + i * 3) * 22 * amt);
        hh = fminf(hh, H - y);
        float dx = (Hash(fr * 7 + i * 11) - 0.5f) * 70 * amt;
        // render textures are stored upside down: read rows (H - y - hh) and flip with a negative height
        DrawTextureRec(frame.texture, Rectangle{0, H - y - hh, W, -hh}, {dx, y}, WHITE);
    }
    for (int i = 0; i < n * 3; ++i) {
        float y = Hash(fr * 13 + i * 5) * H; int v = (int)(120 + Hash(fr + i * 7) * 120);
        DrawRectangleV({0, y}, {W, 1 + Hash(i + fr) * 2}, Rgba(v, v, v, 0.12f * amt));
    }
}

// ---------------------------------------------------------------- warp jump
class Warp {
public:
    struct S { float x, y, z; };
    std::vector<S> s; std::vector<float> dist;   // integrated distance table, 240 samples per second
    explicit Warp(uint32_t seed, float duration = 40) {
        Rng r(seed);
        for (int i = 0; i < 360; ++i) { S a{}; a.x = r.Next() * 2 - 1; a.y = (r.Next() * 2 - 1) * 0.6f; a.z = r.Next(); s.push_back(a); }
        float d = 0; dist.push_back(0);
        for (int i = 1; i <= (int)(duration * 240); ++i) { d += Speed(i / 240.0f) / 240.0f; dist.push_back(d); }
    }
    // Speed curve in "depth units per second", relative to the victory scene clock.
    static float Speed(float t) {
        if (t < 6) return 0.12f;
        if (t < 7.6f) return 0.12f + 2.4f * Ease(Win(t, 6, 7.4f));
        return 0.05f + 2.47f * (1 - Ease(Win(t, 7.6f, 9.4f)));
    }
    void Draw(float t, float alpha) const {
        if (alpha <= 0) return;
        size_t idx = (size_t)fmaxf(0, fminf((float)dist.size() - 1, roundf(t * 240)));
        float D = dist[idx], v = Speed(t);
        for (const S& st : s) {
            float z = fmodf(st.z - D, 1.0f); if (z < 0) z += 1; if (z < 0.02f) continue;
            float pz = fminf(1, z + v * 0.07f);
            Vector2 a{W / 2 + st.x / pz * 220, H / 2 + st.y / pz * 220}, b{W / 2 + st.x / z * 220, H / 2 + st.y / z * 220};
            DrawLineEx(a, b, (1 - z) * 2.6f, Rgba(200, 220, 255, (1 - z) * alpha));
        }
    }
};

// ---------------------------------------------------------------- station destruction debris
class Debris {
public:
    struct D { float a0, r0, d, sz, rot, spin, vx, vy; };
    std::vector<D> p;
    explicit Debris(uint32_t seed) {
        Rng r(seed);
        for (int i = 0; i < 46; ++i) {
            float ang = r.Next() * TAU, sp = 30 + r.Next() * 60;
            D d{};
            d.a0 = (r.Next() - 0.5f) * 0.24f; d.r0 = (r.Next() - 0.5f) * 36; d.d = r.Next() * 0.9f; d.sz = 2 + r.Next() * 4.5f;
            d.rot = r.Next() * TAU; d.spin = (r.Next() - 0.5f) * 8; d.vx = cosf(ang) * sp; d.vy = sinf(ang) * sp;
            p.push_back(d);
        }
    }
    // e = seconds since the explosion. baseAngle/baseR = station position around the hole (y squashed by 0.42).
    void Draw(float e, float cx, float cy, float rs, float baseAngle, float baseR) const {
        for (const D& q : p) {
            float pr = powf(Ease(Win(e - q.d, 0, 4.4f)), 1.3f);
            float r = Lerp(baseR + q.r0, rs * 0.9f, pr);
            if (r < rs * 1.02f) continue;                                    // swallowed
            float a = baseAngle + q.a0 + 0.35f * e + 3.2f * pr * pr;          // spins faster as it falls
            float bo = (1 - expf(-3 * e)) / 3;                                // initial outward burst
            float x = cx + cosf(a) * r + q.vx * bo, y = cy + sinf(a) * r * 0.42f + q.vy * bo;
            if (sinf(a) < 0 && (x - cx) * (x - cx) + (y - cy) * (y - cy) < rs * rs) continue;   // behind the shadow
            float st = 1 + 2.6f * pr * pr, hot = Clamp01((pr - 0.45f) / 0.4f);
            float rotDeg = (st > 1.6f ? a + PI / 2 : q.rot + q.spin * e) * RAD2DEG;
            float al = 1 - 0.6f * Clamp01((pr - 0.75f) / 0.25f);
            Color c = hot > 0 ? Rgba((int)Lerp(136, 240, hot), (int)Lerp(135, 162, hot), (int)Lerp(128, 74, hot), al)
                              : Rgba(136, 135, 128, al);
            Rectangle rc{x, y, q.sz * st, q.sz};
            DrawRectanglePro(rc, {q.sz * st / 2, q.sz / 2}, rotDeg, c);
            if (hot > 0.3f) DrawRectanglePro({x, y, q.sz * st + 4, q.sz + 4}, {(q.sz * st + 4) / 2, (q.sz + 4) / 2}, rotDeg, Rgba(250, 199, 117, hot * 0.5f * al));
        }
    }
};

}  // namespace cfx
