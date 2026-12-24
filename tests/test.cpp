// g++ -std=c++20 -O2 -Isource tests/test.cpp -o pterotest && ./pterotest
#include "draw.hpp"
#include <vector>
using namespace game;
static int fails = 0;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); ++fails; } } while (0)

struct Image {
    std::vector<uint8_t> d = std::vector<uint8_t>(W * H * 3); FILE* t = nullptr; int rects = 0; bool bad = false;
    void rect(int x, int y, int w, int h, draw::Rgb q) {
        ++rects; if (w <= 0 || h <= 0 || y < -60 || y + h > H + 40 || q.r > 15 || q.g > 15 || q.b > 15) { if (!bad) printf("bad rect %d %d %d %d\n", x, y, w, h); bad = true; }
        for (int j = std::max(y, 0); j < std::min(y + h, H); ++j) for (int i = std::max(x, 0); i < std::min(x + w, W); ++i) {
            uint8_t* p = &d[(j * W + i) * 3]; p[0] = q.r * 17; p[1] = q.g * 17; p[2] = q.b * 17; } }
    void centre(const char* s, int x, int y, int z, draw::Rgb q) { if (t) fprintf(t, "%d %d %d %d %d %d %s\n", x, y, z, q.r * 17, q.g * 17, q.b * 17, s); }
};
// A simple player: flap when about to sink below the middle of the next gap.
static bool wants(const Game& g) {
    const Cactus* n = nullptr;
    for (const Cactus& c : g.cacti) if (c.x > PX - 72 && (!n || c.x < n->x)) n = &c;
    const float below = g.y - (n->top + n->gap / 2);
    return (g.vy > 0 && below > 30) || (g.vy > -230 && below > 90);
}
static Game play(uint32_t seed, int target, float dt) {
    Game g; reset(g, seed); press(g, seed);
    while (g.state == State::Playing && g.score < target) { if (wants(g)) press(g, seed); advance(g, dt); }
    return g;
}
// Is there any way through? Tries press / don't press ten times a second and keeps every
// distinct survivor, so each survivor is a real playthrough. Returns the furthest score.
static int solve(uint32_t seed, int target) {
    Game g; reset(g, seed); press(g, seed);
    std::vector<Game> now{g}, next; std::vector<uint8_t> seen;
    int best = 0;
    while (!now.empty() && best < target) {
        next.clear(); seen.assign(160 * 80, 0);
        for (const Game& from : now) for (int flap = 0; flap < 2; ++flap) {
            Game n = from; if (flap) press(n, seed);
            for (int i = 0; i < 12 && n.state == State::Playing; ++i) step(n);
            if (n.state != State::Playing) continue;
            uint8_t& cell = seen[std::clamp((int)(n.y / 5), 0, 159) * 80 + std::clamp((int)((n.vy + 450) / 20), 0, 79)];
            if (!cell) { cell = 1; next.push_back(n); best = std::max(best, n.score); }
        }
        now.swap(next);
    }
    return best;
}
static void shot(const Game& g, const std::string& base) {
    Image im; im.t = fopen((base + ".txt").c_str(), "w"); draw::frame(im, g); fclose(im.t);
    FILE* f = fopen((base + ".ppm").c_str(), "wb"); fprintf(f, "P6 %d %d 255\n", W, H); fwrite(im.d.data(), 1, im.d.size(), f); fclose(f);
}

int main(int argc, char** argv) {
    int beaten = 0, worst = 1 << 30;
    for (uint32_t s = 1; s <= 400; ++s) { const Game g = play(s * 7919, 150, 1 / 60.0f); beaten += g.score >= 150; worst = std::min(worst, g.score); }
    printf("bot reached 150 points in %d of 400 games (worst: %d)\n", beaten, worst); CHECK(beaten >= 360);
    { int n = 0; for (uint32_t s = 1; s <= 150; ++s) n += solve(s * 7919, 150) >= 150; printf("a route exists to 150 points in %d of 150 courses\n", n); CHECK(n == 150); }
    { int n = 0; for (uint32_t s = 1; s <= 100; ++s) n += play(s * 104729, 100, 1 / 30.0f).score >= 100; printf("at 30 fps: %d of 100 reached 100\n", n); CHECK(n >= 95); }
    { Game a, b; reset(a, 5); reset(b, 5); press(a, 5); press(b, 5);                         // same result at any frame rate
      for (int i = 0; i < 24; ++i) step(a); for (int i = 0; i < 24; ++i) step(b); CHECK(a.y == b.y);
      Game c; reset(c, 5); press(c, 5); for (int i = 0; i < 12; ++i) advance(c, 1 / 60.0f + 1e-7f); CHECK(std::abs(c.y - a.y) < 6); }
    { Game g; reset(g, 3); press(g, 3); for (int i = 0; i < 600; ++i) advance(g, 1 / 60.0f); CHECK(g.state == State::Dead && g.score == 0); // no input: falls
      CHECK(g.y <= GROUND); press(g, 9); CHECK(g.state == State::Ready); }
    { Game g; reset(g, 3); press(g, 3); for (int i = 0; i < 2000 && g.state == State::Playing; ++i) { press(g, 3); advance(g, 1 / 60.0f); }
      CHECK(g.state == State::Dead); }                                                        // mashing can't skip over cacti
    { Game g; reset(g, 3); press(g, 3); advance(g, 2.0f); CHECK(g.state == State::Paused); const float y = g.y; advance(g, .1f); CHECK(g.y == y);
      press(g, 3); CHECK(g.state == State::Paused && g.resume > 0);                             // counts down, then carries on
      for (int i = 0; i < 85; ++i) advance(g, 1 / 60.0f); CHECK(g.state == State::Paused && g.y == y);
      for (int i = 0; i < 8; ++i) advance(g, 1 / 60.0f); CHECK(g.state == State::Playing); }
    { Game g = play(4, 2, 1 / 60.0f); const Game was = g; togglePause(g); CHECK(g.state == State::Paused);
      for (int i = 0; i < 600; ++i) advance(g, 1 / 60.0f); CHECK(g.y == was.y && g.vy == was.vy && g.scroll == was.scroll && g.cacti[0].x == was.cacti[0].x);
      togglePause(g); CHECK(g.resume > 0); togglePause(g); CHECK(g.state == State::Paused && g.resume == 0);  // plus again cancels the countdown
      togglePause(g); advance(g, 2.0f); CHECK(g.state == State::Paused && g.resume == 0);        // hiding does too
      Game r; reset(r, 1); togglePause(r); CHECK(r.state == State::Ready);
      while (g.state != State::Dead) { g.state = State::Playing; advance(g, 1 / 60.0f); } togglePause(g); CHECK(g.state == State::Dead); }
    { Game g; g.best = 14; reset(g, 1); CHECK(unlockedCount(14) == 3); browse(g, 1); browse(g, 1); CHECK(g.skin == 2);
      browse(g, 1); CHECK(g.browse == 3 && g.skin == 2); press(g, 1); CHECK(g.state == State::Playing && g.skin == 2);  // locked: fly as the last one
      browse(g, 1); CHECK(g.skin == 2);                                                         // not mid-run
      g.score = 31; g.y = GROUND; step(g); CHECK(g.unlocked == 2 && g.best == 31); reset(g, 2); CHECK(g.skin == 2 && g.browse == 2 && g.unlocked == 0);
      browse(g, -3); CHECK(g.browse == 7 && g.skin == 2); CHECK(!isUnlocked(-1, 999) && !isUnlocked(SKIN_COUNT, 999)); }
    { Game g = play(11, 5, 1 / 60.0f); g.vy = 600; while (g.state != State::Dead) advance(g, 1 / 60.0f); press(g, 1); CHECK(g.state == State::Dead); CHECK(g.best >= 5 && g.newBest); }
    { const std::string p = "/tmp/ptero_best.txt"; remove((p + ".tmp").c_str()); CHECK(saveBest(42, p) && saveBest(43, p) && loadBest(p) == 43);
      rename(p.c_str(), (p + ".tmp").c_str()); CHECK(loadBest(p) == 43); remove((p + ".tmp").c_str());
      FILE* f = fopen(p.c_str(), "w"); fputs("ptero 99999 1", f); fclose(f); CHECK(loadBest(p) == 0); }
    int most = 0;
    for (uint32_t s = 1; s <= 12; ++s) { Game g; g.best = 999; g.skin = s % SKIN_COUNT; reset(g, s * 31); { Image im; for (int b = 0; b < SKIN_COUNT; ++b) { browse(g, 1); draw::frame(im, g); } if (im.bad) ++fails; } g.skin = s % SKIN_COUNT; press(g, s);
        for (int i = 0; i < 3000; ++i) { if (g.state == State::Playing && g.score < 45 && wants(g)) press(g, s); advance(g, 1 / 60.0f);
            if (i % 5 == 0) { Image im; draw::frame(im, g); most = std::max(most, im.rects); if (im.bad) { ++fails; break; } } } }
    printf("most rectangles in one frame: %d; game state: %zu bytes\n", most, sizeof(Game));
    if (argc > 1) {
        const std::string d = std::string(argv[1]) + "/"; Game g; reset(g, 77); g.best = 27; for (int i = 0; i < 70; ++i) step(g); shot(g, d + "0");
        const int at[] = {3, 13, 23, 33}; for (int i = 0; i < 4; ++i) { g = play(77 + i, at[i], 1 / 60.0f); for (int k = 0; k < 24 + i * 9; ++k) { if (wants(g)) press(g, 1); advance(g, 1 / 60.0f); } g.sky = i; shot(g, d + std::to_string(i + 1)); }
        g = play(78, 13, 1 / 60.0f); g.sky = 1; while (g.state != State::Dead) advance(g, 1 / 60.0f); for (int i = 0; i < 90; ++i) step(g); shot(g, d + "5");
        for (int k = 0; k < SKIN_COUNT; ++k) { Game q; q.best = 999; q.skin = k; reset(q, 77); press(q, 1); for (int i = 0; i < 40 + k % 3 * 12; ++i) step(q); q.vy = k % 2 ? -150 : 60; shot(q, d + "s" + std::to_string(k)); }
        Game q; q.best = 14; q.skin = 2; reset(q, 77); for (int i = 0; i < 70; ++i) step(q); shot(q, d + "p0"); browse(q, 1); shot(q, d + "p1");
        q = play(77, 8, 1 / 60.0f); togglePause(q); shot(q, d + "p2"); togglePause(q); shot(q, d + "p3");
        q = play(78, 23, 1 / 60.0f); q.best = 14; q.sky = 2; while (q.state != State::Dead) advance(q, 1 / 60.0f); for (int i = 0; i < 90; ++i) step(q); shot(q, d + "p4");
    }
    puts(fails ? "FAILED" : "all passed"); return fails != 0;
}
