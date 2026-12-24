// Ptero Flap rules. No Switch code here, so it can be tested on any computer.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

namespace game {

// ---- Tuning: change these to make the game easier or harder ----------------
constexpr float GRAVITY   = 1450;   // pixels per second squared
constexpr float FLAP      = -430;   // upward kick
constexpr float MAX_FALL  = 620;
constexpr float SPEED_MIN = 165, SPEED_MAX = 215, SPEED_STEP = 1.0f;   // per point
constexpr float GAP_MAX   = 200, GAP_MIN   = 158, GAP_STEP   = 1.2f;   // per point
constexpr float SPACING   = 250;    // between cacti
constexpr float MAX_SHIFT = 135;    // most a gap moves up or down between cacti
// ----------------------------------------------------------------------------

constexpr int   W = 448, H = 720, GROUND = 620, CEILING = 16;
constexpr float PX = 128;           // the ptero's fixed horizontal centre
constexpr float HIT_W = 40, HIT_H = 24;   // smaller than the picture, to be kind
constexpr int   TRUNK = 46, COUNT = 3;
constexpr float STEP = 1.0f / 120;

// ---- Skins: looks only, they all fly the same. Unlocked by best score. -----
struct SkinInfo { const char* name; int need; };
constexpr SkinInfo SKINS[] = {
    {"Rosie", 0}, {"Azure", 5}, {"Prickle", 10}, {"Ember", 20},
    {"Bones", 30}, {"Robo", 45}, {"Goldie", 65}, {"Prism", 100}};
constexpr int SKIN_COUNT = sizeof(SKINS) / sizeof(SKINS[0]);
constexpr float COUNTDOWN = 1.5f;   // 3, 2, 1 after a pause

enum class State { Ready, Playing, Paused, Dead };
struct Box { float x, y, w, h; };
struct Cactus { float x = 0, top = 0, gap = 0; uint32_t look = 0; bool passed = false; };

struct Game {
    State  state = State::Ready;
    Cactus cacti[COUNT];
    float  y = 300, vy = 0, scroll = 0, clock = 0, sinceFlap = 9, sinceDeath = 0, sky = 0, left = 0;
    int    score = 0, best = 0;
    bool   newBest = false;
    int    skin = 0;          // the one you fly as, always unlocked
    int    browse = 0;        // the one shown in the picker, may be locked
    int    unlocked = 0;      // how many skins the last run unlocked
    float  resume = 0;        // countdown after a pause
    uint32_t rng = 1;
};

inline bool isUnlocked(int skin, int best) { return skin >= 0 && skin < SKIN_COUNT && best >= SKINS[skin].need; }
inline int  unlockedCount(int best) { int n = 0; for (int i = 0; i < SKIN_COUNT; ++i) n += isUnlocked(i, best); return n; }

inline uint32_t rnd(Game& g) { g.rng ^= g.rng << 13; g.rng ^= g.rng >> 17; g.rng ^= g.rng << 5; return g.rng; }
inline float gapFor(int score)   { return std::max(GAP_MIN, GAP_MAX - score * GAP_STEP); }
inline float speedFor(int score) { return std::min(SPEED_MAX, SPEED_MIN + score * SPEED_STEP); }

inline void place(Game& g, Cactus& c, float x, float previousMiddle) {
    c.x = x; c.passed = false; c.look = rnd(g);
    c.gap = gapFor(g.score);
    const float lo = std::max(90 + c.gap / 2, previousMiddle - MAX_SHIFT);
    const float hi = std::min(GROUND - 80 - c.gap / 2, previousMiddle + MAX_SHIFT);
    c.top = lo + (hi - lo) * (rnd(g) % 1000) / 999.0f - c.gap / 2;
}

inline void reset(Game& g, uint32_t seed) {
    const int best = g.best;
    const float scroll = g.scroll;
    const int skin = g.skin;
    g = Game{};
    g.best = best; g.scroll = scroll; g.skin = g.browse = skin; g.rng = seed ? seed : 1;
    float middle = 320;
    for (int i = 0; i < COUNT; ++i) { place(g, g.cacti[i], W + 170 + i * SPACING, middle); middle = g.cacti[i].top + g.cacti[i].gap / 2; }
}

// Every solid piece of a cactus. Drawing and collisions both use this,
// so what you see is exactly what you hit.
template <class F> void parts(const Cactus& c, bool hanging, F f) {
    const float tip = hanging ? c.top : c.top + c.gap;
    const float len = hanging ? tip - CEILING : GROUND - tip;
    const auto add = [&](float x, float from, float h) {              // "from" = distance back from the tip
        return Box{c.x + x, hanging ? tip - from - h : tip + from, 0, h};
    };
    Box b = add(-TRUNK / 2.0f, 0, len); b.w = TRUNK; f(b, 0);
    const uint32_t k = c.look >> (hanging ? 8 : 0);
    for (int side = 0; side < 2; ++side) {
        const float at = 46 + ((k >> (side * 3)) & 7) * 7;
        if (!((k >> (6 + side)) & 1) || at + 60 > len) continue;       // no arm, or no room for one
        Box up  = add(side ? 31 : -47, at, 44);       up.w = 16;  f(up, 1);
        Box arm = add(side ? 21 : -47, at + 30, 14);  arm.w = 26; f(arm, 2);
    }
}

inline bool hits(const Game& g) {
    const float l = PX - HIT_W / 2, t = g.y - HIT_H / 2;
    bool hit = false;
    for (const Cactus& c : g.cacti) for (int h = 0; h < 2; ++h)
        parts(c, h, [&](const Box& b, int) { hit |= l < b.x + b.w && l + HIT_W > b.x && t < b.y + b.h && t + HIT_H > b.y; });
    return hit;
}

inline void step(Game& g) {
    g.clock += STEP; g.sinceFlap += STEP;
    if (g.state == State::Paused) {
        if (g.resume > 0 && (g.resume -= STEP) <= 0) { g.resume = 0; g.state = State::Playing; }
        return;
    }
    if (g.state == State::Dead) {
        g.sinceDeath += STEP;
        g.vy = std::min(MAX_FALL * 1.4f, g.vy + GRAVITY * STEP);
        g.y = std::min<float>(GROUND - 14, g.y + g.vy * STEP);
        return;
    }
    const float v = speedFor(g.score);
    g.scroll += v * STEP;
    if (g.scroll > 1e5f) g.scroll -= 1e5f;
    if (g.state == State::Ready) { g.y = 300 + std::sin(g.clock * 3) * 9; return; }

    g.vy = std::min(MAX_FALL, g.vy + GRAVITY * STEP);
    g.y += g.vy * STEP;
    if (g.y < CEILING + 14) { g.y = CEILING + 14; g.vy = std::max(g.vy, 0.0f); }
    for (int i = 0; i < COUNT; ++i) {
        Cactus& c = g.cacti[i];
        c.x -= v * STEP;
        if (!c.passed && c.x < PX) { c.passed = true; ++g.score; }
        if (c.x < -70) {
            const Cactus& last = g.cacti[(i + COUNT - 1) % COUNT];
            place(g, c, last.x + SPACING, last.top + last.gap / 2);
        }
    }
    const float want = g.score / 10;                                   // new sky every 10 points
    g.sky = std::min(want, g.sky + STEP * 0.7f);
    if (g.y > GROUND - 14 || hits(g)) {
        g.state = State::Dead; g.sinceDeath = 0; g.vy = -260;
        g.unlocked = unlockedCount(std::max(g.best, g.score)) - unlockedCount(g.best);
        if (g.score > g.best) { g.best = g.score; g.newBest = true; }
    }
}

inline void pause(Game& g) {                                           // also cancels a countdown
    if (g.state == State::Playing || g.state == State::Paused) { g.state = State::Paused; g.resume = 0; }
}
inline void togglePause(Game& g) {
    if (g.state == State::Paused && g.resume <= 0) g.resume = COUNTDOWN;
    else pause(g);
}
inline void browse(Game& g, int by) {                                  // pick a skin before a run
    if (g.state != State::Ready) return;
    g.browse = (g.browse + by + SKIN_COUNT) % SKIN_COUNT;
    if (isUnlocked(g.browse, g.best)) g.skin = g.browse;
}

// Fixed steps, so the game plays the same however fast the screen draws.
inline void advance(Game& g, float seconds) {
    if (seconds > 0.35f) {                                             // overlay was hidden or stalled
        pause(g);
        return;
    }
    g.left += std::max(0.0f, seconds);
    while (g.left >= STEP) { g.left -= STEP; step(g); }
}

inline void press(Game& g, uint32_t seed) {
    if (g.state == State::Dead) { if (g.sinceDeath > 0.7f) reset(g, seed); return; }
    if (g.state == State::Paused) { if (g.resume <= 0) g.resume = COUNTDOWN; return; }
    g.state = State::Playing;
    g.vy = FLAP; g.sinceFlap = 0;
}

// ---- Saved numbers (best score and chosen skin) ------------------------------------------------------------
inline bool readBest(int& out, const char* path) {
    FILE* f = fopen(path, "rb"); if (!f) return false;
    int v = 0, check = 0;
    const bool ok = fscanf(f, "ptero %d %d", &v, &check) == 2 && v >= 0 && v < 1000000 && check == v * 7 + 3;
    fclose(f);
    if (ok) out = v;
    return ok;
}
inline int loadBest(const std::string& p) { int v = 0; if (!readBest(v, p.c_str())) readBest(v, (p + ".tmp").c_str()); return v; }
inline bool saveBest(int v, const std::string& p) {
    const std::string t = p + ".tmp";
    FILE* f = fopen(t.c_str(), "wb"); if (!f) return false;
    const bool ok = fprintf(f, "ptero %d %d\n", v, v * 7 + 3) > 0;
    if (fclose(f) != 0 || !ok) return false;
    remove(p.c_str());                                                 // Switch renames don't overwrite
    return rename(t.c_str(), p.c_str()) == 0;
}

} // namespace game
