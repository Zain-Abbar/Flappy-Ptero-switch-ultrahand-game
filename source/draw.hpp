// Draws the game with plain rectangles, for the Switch and for PC previews.
#pragma once
#include "game.hpp"

namespace draw {
using namespace game;
struct Rgb { uint8_t r, g, b; };   // 0..15 each

// 28 x 9 body and separate wings. b body d shade l light k beak c crest e eye
inline constexpr const char* BODY[9] = {
    ".......cc...................",
    "........cccc................",
    "..........cccbbb............",
    "............bbebbk..........",
    "....bbbbbb...bbbbkkkkkk.....",
    "..bbbbbbbbbbbbbb.kkkkkkkkkk.",
    "bbbbbbbbbbbbb.......kkk.....",
    "..dllllllld.................",
    "dd.ddd......................"};
inline constexpr const char* WING_UP[11] = {
    "w...............", "ww..............", ".www............", ".wwww...........", "..wwwww.........", "..wwwwww........",
    "...wwwwwww......", "...vwwwwwww.....", "....vwwwwwww....", ".....vvwwwww....", ".......vvvw....."};
inline constexpr const char* WING_MID[5] = {
    "wwwww...........", ".wwwwwwwww......", "..vwwwwwwwww....", "....vvwwwwww....", ".......vvvv....."};
inline constexpr const char* WING_DOWN[10] = {
    ".......wwwww....", "......wwwwww....", ".....wwwwwww....", ".....wwwwww.....", "....wwwwww......", "....wwwww.......",
    "...wwwww........", "..vwwww.........", ".vvww...........", ".vv............."};

template <class C, class F> void cells(C& c, const char* const* rows, int n, float x, float y, int px, float slope, F colour) {
    // Vertical runs of one colour, each column nudged up or down to tilt the ptero
    const auto same = [](Rgb a, Rgb b) { return a.r == b.r && a.g == b.g && a.b == b.b; };
    for (int col = 0; rows[0][col]; ++col) {
        for (int r = 0; r < n;) {
            if (rows[r][col] == '.') { ++r; continue; }
            const Rgb q = colour(rows[r][col], r, col); int e = r + 1;
            while (e < n && rows[e][col] != '.' && same(q, colour(rows[e][col], e, col))) ++e;
            c.rect((int)(x + col * px), (int)(y + r * px + (x + col * px - PX) * slope), px, (e - r) * px, q);
            r = e;
        }
    }
}

struct Look { Rgb body, shade, belly, beak, crest, wing, wingShade, eye, ink; };
inline constexpr Look LOOKS[SKIN_COUNT] = {
    {{13,6,7},  {9,4,6},   {15,11,9},  {15,12,4}, {15,5,4},   {15,8,8},   {10,4,7},  {3,1,3},   {3,1,3}},    // Rosie
    {{4,8,14},  {3,5,10},  {11,14,15}, {15,10,4}, {15,14,6},  {6,12,15},  {3,7,12},  {1,1,4},   {1,2,5}},    // Azure
    {{5,11,5},  {3,7,4},   {11,14,7},  {15,13,8}, {15,6,10},  {7,13,6},   {4,9,5},   {1,3,2},   {1,3,3}},    // Prickle
    {{14,6,2},  {9,3,2},   {15,12,5},  {5,3,3},   {15,14,5},  {15,9,2},   {13,4,2},  {15,15,10},{4,1,1}},    // Ember
    {{14,14,12},{9,9,9},   {5,5,7},    {15,15,13},{11,11,10}, {14,14,13}, {9,9,9},   {15,4,4},  {2,2,4}},    // Bones
    {{10,11,13},{6,7,9},   {12,13,14}, {13,13,14},{15,5,4},   {9,11,13},  {6,7,10},  {4,15,15}, {2,3,5}},    // Robo
    {{15,12,3}, {11,7,2},  {15,15,10}, {15,14,9}, {15,15,12}, {15,13,4},  {12,9,2},  {5,2,1},   {5,3,1}},    // Goldie
    {{15,15,15},{11,11,13},{15,15,15}, {15,14,8}, {15,15,15}, {15,15,15}, {11,11,13},{2,1,4},   {3,1,5}}};   // Prism

inline Rgb rainbow(int i) {
    static constexpr Rgb R[] = {{15,5,6},{15,9,4},{15,14,5},{7,14,6},{5,13,14},{7,9,15},{12,7,15},{15,6,12}};
    return R[((i % 8) + 8) % 8];
}

template <class C> void ptero(C& c, const Game& g) {
    constexpr int p = 3;
    const bool dead = g.state == State::Dead, ready = g.state == State::Ready;
    const int skin = ready ? g.browse : g.skin;
    const bool hidden = ready && !isUnlocked(skin, g.best);              // a locked skin shows as a silhouette
    const Look& k = LOOKS[skin];
    const float slope = ready ? 0 : std::clamp(g.vy / 1300, -0.28f, 0.5f);
    const float x = PX - 12 * p, y = g.y - 5 * p;
    int frame = g.sinceFlap < .09f ? 2 : g.sinceFlap < .17f ? 1 : g.sinceFlap < .3f ? 0 : g.vy > 150 ? 0 : 1;
    if (ready) frame = (int)(g.clock * 6) % 4 == 3 ? 1 : (int)(g.clock * 6) % 4;
    const char* const* wing = frame == 0 ? WING_UP : frame == 1 ? WING_MID : WING_DOWN;
    const int wn = frame == 0 ? 11 : frame == 1 ? 5 : 10;
    const float wx = x - (frame == 1 ? 3 : 1) * p, wy = y + (frame == 0 ? -4 : frame == 1 ? 3 : 5) * p;
    const int tick = (int)(g.clock * 10);

    if (skin == 3 && !hidden && !dead) for (int i = 0; i < 6; ++i) {     // Ember leaves sparks
        const int t = (tick * 2 + i * 5) % 30, q = 7 - t / 5;
        c.rect((int)(x - 4 - t * 2), (int)(y + 14 + i * 7 % 13 - t * slope * 2), q, q, t < 10 ? Rgb{15,14,6} : t < 20 ? Rgb{15,9,3} : Rgb{12,4,3});
    }

    const Rgb ink = hidden ? Rgb{2,1,4} : k.ink;
    const auto dark = [&](char, int, int) { return ink; };
    const auto body = [&](char ch, int r, int col) -> Rgb {
        if (hidden) return ink;
        if (ch == 'e') return dead ? Rgb{15,15,15} : k.eye;
        if (ch == 'k') return k.beak;
        if (ch == 'c') return k.crest;
        if (skin == 2 && ch == 'b' && (r * 3 + col) % 5 == 0) return {13,15,10};          // spines
        if (skin == 4 && ch != 'd' && col < 12 && col % 3 == 2) return k.belly;           // gaps between ribs
        if (skin == 5 && ch == 'b' && col == 9) return k.shade;                           // panel line
        if (skin == 7 && ch != 'd') return rainbow((col + tick) / 3);
        return ch == 'd' ? k.shade : ch == 'l' ? k.belly : k.body;
    };
    const auto wings = [&](char ch, int r, int col) -> Rgb {
        if (hidden) return ink;
        if (skin == 2 && (r * 3 + col * 2) % 7 == 0) return {13,15,10};
        if (skin == 3 && ch == 'w' && (frame == 2 ? r > 6 : col < 5)) return {15,14,6};   // hot wing tips
        if (skin == 4) return (r + col) % 4 == 0 || ch == 'v' ? k.wing : k.belly;         // finger bones
        if (skin == 5 && (col + r) % 5 == 0) return k.wingShade;
        if (skin == 7) return ch == 'v' ? k.wingShade : rainbow((col + r + tick) / 3 + 3);
        return ch == 'v' ? k.wingShade : k.wing;
    };
    static constexpr int off[4][2] = {{-2, 0}, {2, 0}, {0, -2}, {0, 2}};
    if (!hidden) for (auto& o : off) cells(c, BODY, 9, x + o[0], y + o[1], p, slope, dark);
    cells(c, BODY, 9, x, y, p, slope, body);
    if (!hidden) for (auto& o : off) cells(c, wing, wn, wx + o[0], wy + o[1], p, slope, dark);
    cells(c, wing, wn, wx, wy, p, slope, wings);

    if (skin >= 6 && !hidden && !dead) for (int i = 0; i < 4; ++i) {     // Goldie and Prism twinkle
        const int t = (tick + i * 4) % 16;
        if (t > 3) continue;
        const int sx = (int)x + (i * 37 + tick / 16 * 23) % 84, sy = (int)y - 14 + (i * 19 + tick / 16 * 11) % 50, q = t == 0 || t == 3 ? 2 : 4;
        c.rect(sx - q, sy, q * 2 + 2, 2, {15,15,15}); c.rect(sx, sy - q, 2, q * 2 + 2, {15,15,15});
    }
}

struct Sky { Rgb top, mid, low, sun, far, near; };
inline constexpr Sky SKIES[4] = {
    {{6,11,15}, {9,13,15},  {13,15,15}, {15,15,9},  {13,10,8}, {12,8,5}},    // day
    {{8,5,11},  {14,7,8},   {15,11,6},  {15,14,8},  {10,5,7},  {8,4,5}},     // sunset
    {{1,1,4},   {2,2,7},    {4,3,9},    {14,14,15}, {3,2,6},   {2,2,4}},     // night
    {{6,6,12},  {12,8,12},  {15,12,11}, {15,13,11}, {10,7,10}, {9,6,7}}};    // dawn
inline Rgb mix(Rgb a, Rgb b, float t) {
    const auto m = [t](int p, int q) { return (uint8_t)std::clamp((int)(p + (q - p) * t + .5f), 0, 15); };
    return {m(a.r, b.r), m(a.g, b.g), m(a.b, b.b)};
}
inline int wrap(float v, int m) { const int i = (int)v % m; return i < 0 ? i + m : i; }

template <class C> void digits(C& c, int value, int cx, int y, int px, Rgb col) {
    static constexpr uint16_t F[10] = {0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9, 0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF};
    char s[12]; const int n = snprintf(s, sizeof s, "%d", value);
    const int x0 = cx - (n * 4 - 1) * px / 2;
    for (int pass = 0; pass < 2; ++pass) for (int i = 0; i < n; ++i) for (int b = 0; b < 15; ++b)
        if (F[s[i] - '0'] >> (14 - b) & 1) {
            const int x = x0 + (i * 4 + b % 3) * px, yy = y + b / 3 * px;
            if (pass) c.rect(x, yy, px, px, col); else c.rect(x - 3, yy - 3, px + 6, px + 6, {2, 1, 3});
        }
}

template <class C> void cactus(C& c, const Cactus& k, bool hanging, bool night) {
    if (k.x < -70 || k.x > W + 70) return;
    const Rgb ink{1,3,3}, body = night ? Rgb{3,8,6} : Rgb{4,10,5}, light = night ? Rgb{5,11,8} : Rgb{8,14,6}, dark = night ? Rgb{2,6,5} : Rgb{3,7,4};
    const auto pill = [&](const Box& b, int kind, int grow, Rgb q) {   // stepped corners at the open end
        const int x = (int)std::floor(b.x) - grow, y = (int)b.y - grow, w = (int)b.w + 2 * grow, h = (int)b.h + 2 * grow;
        if (kind == 2) { c.rect(x, y, w, h, q); return; }
        const int r = kind == 0 ? 8 : 4;
        if (hanging) { c.rect(x, y, w, h - r, q); c.rect(x + r / 2, y + h - r, w - r, r / 2, q); c.rect(x + r, y + h - r / 2, w - 2 * r, r / 2, q); }
        else         { c.rect(x + r, y, w - 2 * r, r / 2, q); c.rect(x + r / 2, y + r / 2, w - r, r / 2, q); c.rect(x, y + r, w, h - r, q); }
    };
    parts(k, hanging, [&](const Box& b, int kind) { pill(b, kind, 0, ink); });
    parts(k, hanging, [&](const Box& b, int kind) { pill({b.x, b.y, b.w, b.h}, kind, -3, body); });
    parts(k, hanging, [&](const Box& b, int kind) {
        const int x = (int)std::floor(b.x), y = (int)b.y, h = (int)b.h;
        if (kind == 1) { c.rect(x + 5, y + 6, 3, h - 12, light); return; }
        if (kind == 2) { const bool leftArm = b.x < k.x;                // join the arm to the trunk
            c.rect(leftArm ? x + 13 : x - 1, y + 3, 14, 8, body); return; }
        c.rect(x + 8, y + 10, 4, h - 20, light); c.rect(x + 21, y + 8, 3, h - 16, dark); c.rect(x + 34, y + 10, 4, h - 20, dark);
        for (int i = 0; i * 26 + 24 < h - 8; ++i) {                      // spines, spaced from the tip
            const int sy = hanging ? y + h - 20 - i * 26 : y + 18 + i * 26;
            c.rect(x + 14, sy, 5, 2, {15,15,12}); c.rect(x + 27, sy + 11, 5, 2, {15,15,12});
        }
        if ((k.look >> (hanging ? 20 : 21)) & 1) {                       // a flower at the base of the tip
            const int fy = hanging ? y + h - 13 : y + 5;
            c.rect(x + 17, fy, 12, 8, {15,6,10}); c.rect(x + 21, fy + 2, 4, 4, {15,14,5});
        }
    });
}

constexpr int SKIN_Y = 480, SKIN_H = 84;

// The canvas needs rect(x,y,w,h,Rgb) and centre(text,cx,y,size,Rgb).
template <class C> void frame(C& c, const Game& g) {
    const int s0 = (int)g.sky; const float t = g.sky - s0;
    const Sky &a = SKIES[s0 % 4], &b = SKIES[(s0 + 1) % 4];
    const bool night = (t < .5f ? s0 : s0 + 1) % 4 == 2;
    const Rgb top = mix(a.top, b.top, t), mid = mix(a.mid, b.mid, t), low = mix(a.low, b.low, t);
    constexpr int BANDS = 14, BH = 36;
    for (int i = 0; i < BANDS; ++i) {
        const float f = i / (BANDS - 1.0f);
        c.rect(0, i * BH, W, BH, f < .5f ? mix(top, mid, f * 2) : mix(mid, low, f * 2 - 1));
    }
    c.rect(0, BANDS * BH, W, GROUND - BANDS * BH, low);
    if (night) for (int i = 0; i < 26; ++i) {
        const int q = i % 5 == 0 ? 4 : 2;
        if (((int)(g.clock * 2) + i) % 9) c.rect((i * 97 + 31) % W, 24 + i * 61 % 330, q, q, {15,15,14});
    }
    const Rgb sun = mix(a.sun, b.sun, t);
    c.rect(330, 88, 48, 80, sun); c.rect(322, 96, 64, 64, sun); c.rect(314, 104, 80, 48, sun);

    const Rgb far = mix(a.far, b.far, t), near = mix(a.near, b.near, t);
    for (int i = 0; i < 4; ++i) {                                        // mesas
        const int x = wrap(i * 190 - g.scroll * .12f, 760) - 190, h = 90 + i * 53 % 80;
        c.rect(x + 14, GROUND - 50 - h, 110, h + 50, far);
        c.rect(x, GROUND - 32 - h * 2 / 3, 138, h, far);
        c.rect(x + 30, GROUND - 62 - h, 60, 14, far);
    }
    for (int i = 0; i < 6; ++i) {                                        // dunes
        const int x = wrap(i * 112 - g.scroll * .35f, 672) - 170;
        for (int s = 0; s < 5; ++s) c.rect(x + s * 14, GROUND - 12 - s * 9, 170 - s * 28, 12 + s * 9, near);
    }

    for (const Cactus& k : g.cacti) { cactus(c, k, true, night); cactus(c, k, false, night); }

    // Rock ledge above, sand below
    const Rgb rock = night ? Rgb{5,3,5} : Rgb{9,5,4}, sand = night ? Rgb{7,6,8} : Rgb{14,11,6}, sand2 = night ? Rgb{5,4,7} : Rgb{12,8,4};
    c.rect(0, 0, W, CEILING, rock);
    for (int i = 0; i < 9; ++i) c.rect(wrap(i * 62 - g.scroll, 558) - 60, CEILING, 34 + i * 7 % 18, 5, rock);
    c.rect(0, GROUND, W, H - GROUND, sand);
    c.rect(0, GROUND, W, 4, night ? Rgb{10,9,11} : Rgb{15,14,9});
    for (int i = 0; i < 12; ++i) c.rect(wrap(i * 47 - g.scroll, 564) - 60, GROUND + 9 + i * 5 % 14, 10 + i * 7 % 16, 3, sand2);
    c.rect(0, 648, W, H - 648, {2,1,3});                                 // button bar

    ptero(c, g);
    if (g.state == State::Dead && g.sinceDeath < .4f) for (int i = 0; i < 8; ++i) {
        const float d = g.sinceDeath * 150 + 14, ang = i * .785f;
        const int q = 9 - (int)(g.sinceDeath * 18);
        c.rect((int)(PX + std::cos(ang) * d), (int)(g.y + std::sin(ang) * d), q, q, {15,15,12});
    }

    const Rgb white{15,15,15}, soft{13,13,14}, gold{15,13,5};
    char s[48];
    const auto card = [&](int y, int h) { c.rect(54, y - 4, 340, h + 8, {2,1,3}); c.rect(58, y, 332, h, {5,3,6}); };
    if (g.state == State::Playing) digits(c, g.score, W / 2, 48, 11, white);
    else if (g.state == State::Ready) {
        card(118, 100);
        c.centre("Ptero Flap", W / 2, 164, 36, gold);
        snprintf(s, sizeof s, "Best: %d", g.best); c.centre(s, W / 2, 198, 20, soft);
        c.centre("Press A or tap to fly", W / 2, 404, 22, night ? white : Rgb{3,1,4});
        // Skin picker. SKIN_Y and SKIN_H are also its touch area.
        const bool open = isUnlocked(g.browse, g.best);
        card(SKIN_Y, SKIN_H);
        c.centre(open ? SKINS[g.browse].name : "???", W / 2, SKIN_Y + 38, 26, open ? white : soft);
        if (open) snprintf(s, sizeof s, "Skin %d of %d", g.browse + 1, SKIN_COUNT);
        else      snprintf(s, sizeof s, "Score %d to unlock", SKINS[g.browse].need);
        c.centre(s, W / 2, SKIN_Y + 66, 18, open ? soft : gold);
        for (int i = 0; i < 6; ++i) {                                    // arrows
            c.rect(78 + i * 4, SKIN_Y + 40 - i * 4, 4, 8 + i * 8, gold);
            c.rect(366 - i * 4, SKIN_Y + 40 - i * 4, 4, 8 + i * 8, gold);
        }
    } else if (g.state == State::Paused) {
        digits(c, g.score, W / 2, 48, 11, white);
        if (g.resume > 0) digits(c, std::min(3, (int)(g.resume / COUNTDOWN * 3) + 1), W / 2, 250, 20, gold);
        else {
            card(240, 96);
            c.centre("Paused", W / 2, 284, 32, white); c.centre("Press + or A to carry on", W / 2, 316, 19, soft);
        }
    } else if (g.sinceDeath > .45f) {
        card(170, 260);
        c.centre(g.newBest ? "New best!" : "Ouch!", W / 2, 214, 32, g.newBest ? gold : white);
        digits(c, g.score, W / 2, 238, 13, white);
        snprintf(s, sizeof s, "Best: %d", g.best); c.centre(s, W / 2, 342, 21, soft);
        const int have = unlockedCount(g.best);
        if (g.unlocked > 1)         snprintf(s, sizeof s, "%d new skins unlocked!", g.unlocked);
        else if (g.unlocked == 1)   snprintf(s, sizeof s, "New skin: %s!", SKINS[have - 1].name);
        else if (have < SKIN_COUNT) snprintf(s, sizeof s, "Next skin at %d", SKINS[have].need);
        else                        snprintf(s, sizeof s, "Every skin unlocked!");
        c.centre(s, W / 2, 374, 20, g.unlocked ? gold : soft);
        c.centre("Press A or tap to try again", W / 2, 410, 19, soft);
    } else digits(c, g.score, W / 2, 48, 11, white);
}
} // namespace draw
