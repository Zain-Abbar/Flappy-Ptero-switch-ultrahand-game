// Draws the pet with plain rectangles. "Canvas" is the Switch renderer in the
// overlay and an image buffer in the preview, so both show the same picture.
#pragma once
#include "pet.hpp"

namespace scene {

struct Rgb { uint8_t r, g, b; };   // 0..15 each, the overlay's native colour depth

// Left half of each 16x16 sprite; the right half is mirrored.
// o outline  b body  l light  d shade  w belly  g accent  h accent light  s spots
using Sprite = const char* const[16];
inline constexpr Sprite EGG = {
    "........", "........", "......oo", ".....obl", "....obll", "....obbl", "...obbbb", "...obsbb",
    "..obbssb", "..obbbbb", "..obbbbs", "..osbbbb", "..odbbbb", "...oddbb", "....oodd", "......oo"};
inline constexpr Sprite BABY = {
    "........", "........", "........", ".......g", ".....ghg", "......gg", ".......o", ".....oob",
    "....obll", "...obblb", "...obbbb", "...obbbb", "...obbbw", "...odbww", "....oddd", ".....ooo"};
inline constexpr Sprite KID = {
    "........", ".....gg.", "....ghhg", ".....ggg", ".......o", "....ooob", "...oblll", "..obblbb",
    "..obbbbb", "..obbbbb", "..obbbbb", ".oobbbww", "obbobwww", ".oodbwww", "...odddd", "...ooo.."};
inline constexpr Sprite BLOOM = {
    ".....gg.", "...gghhg", "...ghhhs", "...gghss", ".....ggs", "...ooooo", "..obllll", ".obblbbb",
    ".obbbbbb", ".obbbbbb", ".obbbbbb", "oobbbbww", "obbobwww", ".oodbwww", "..oddddd", "..oooo.."};
inline constexpr Sprite ROCKY = {
    "........", "...o....", "..ogo.oo", "..oggobb", "..oobbll", ".obblllb", ".obbbbbb", "obbbbbbb",
    "obbbbbbb", "obbbbbbb", "obsbbbbb", "obssbbbb", "odbbbbbb", "oddbbbbb", ".odddddd", "..oooooo"};
inline constexpr Sprite GHOST = {
    "........", ".......g", "......gh", ".....oog", "...ooblo", "..oblllb", "..obllbb", ".obblbbb",
    ".obbbbbb", ".obbbbbb", ".obbbbbb", ".obbbbbb", ".obdbbbb", ".odobdbb", "..o.odod", ".....o.o"};

struct Look { Sprite* px; Rgb o, b, l, d, w, g, h, s; int eyeY, eyeX; };

inline Look look(pet::Stage s) {
    switch (s) {
        case pet::Stage::Egg:   return {&EGG,  {4,4,6},{14,14,12},{15,15,15},{11,11,10},{15,15,15},{0,0,0},{0,0,0},{6,12,9}, 0, 0};
        case pet::Stage::Baby:  return {&BABY, {2,5,5},{8,13,9},{12,15,12},{5,10,8},{14,15,13},{4,11,4},{9,14,6},{4,9,7}, 10, 5};
        case pet::Stage::Kid:   return {&KID,  {2,4,6},{6,12,11},{10,15,14},{4,9,9},{14,15,14},{5,12,4},{10,15,6},{4,8,8}, 9, 5};
        case pet::Stage::Bloom: return {&BLOOM,{6,2,6},{15,10,11},{15,13,14},{12,7,9},{15,15,13},{14,4,8},{15,8,11},{15,13,4}, 9, 4};
        case pet::Stage::Rocky: return {&ROCKY,{3,3,4},{9,9,11},{12,12,14},{6,6,8},{12,12,13},{15,9,3},{15,13,6},{5,10,6}, 8, 4};
        default:                return {&GHOST,{4,3,8},{11,10,15},{15,14,15},{8,7,13},{15,15,15},{6,14,15},{13,15,15},{7,6,12}, 8, 4};
    }
}

template <class C> void sprite(C& c, const Look& k, int x, int y, int px, int squash) {
    // squash: shorter and wider by whole pixels, for the bounce
    for (int row = 0; row < 16; ++row) {
        const char* src = (*k.px)[row];
        const int y0 = y + squash + row * (16 * px - squash) / 16;
        const int y1 = y + squash + (row + 1) * (16 * px - squash) / 16;
        for (int col = 0; col < 16;) {
            const auto at = [&](int i) { return src[i < 8 ? i : 15 - i]; };
            const char ch = at(col);
            int end = col + 1;
            while (end < 16 && at(end) == ch) ++end;   // merge runs: far fewer draw calls
            if (ch != '.') {
                const Rgb q = ch == 'o' ? k.o : ch == 'b' ? k.b : ch == 'l' ? k.l : ch == 'd' ? k.d
                            : ch == 'w' ? k.w : ch == 'g' ? k.g : ch == 'h' ? k.h : k.s;
                c.rect(x + col * px, y0, (end - col) * px, y1 - y0, q);
            }
            col = end;
        }
    }
}

template <class C> void bitmap(C& c, const char* const* rows, int n, int x, int y, int px, Rgb a, Rgb b) {
    for (int r = 0; r < n; ++r)
        for (int i = 0; rows[r][i]; ++i)
            if (rows[r][i] != '.') c.rect(x + i * px, y + r * px, px, px, rows[r][i] == '#' ? a : b);
}

inline constexpr const char* HEART[] = {".#.#.", "#####", "#####", ".###.", "..#.."};
inline constexpr const char* MESS[]  = {"...#....", "..##....", "..####..", ".##+###.", "########"};
inline constexpr const char* APPLE[] = {"...+..", "..+...", ".####.", "######", "######", ".####."};
inline constexpr const char* BALL[]  = {".###.", "##+##", "#+++#", "##+##", ".###."};
inline constexpr const char* ZED[]   = {"####", "..#.", ".#..", "####"};
inline constexpr const char* SPARK[] = {"..#..", "..#..", "##+##", "..#..", "..#.."};

inline const char* line(const pet::Pet& p, pet::Act act) {
    using pet::Act; using pet::Mood;
    switch (act) {
        case Act::Warm:   return "Something wiggled!";
        case Act::Hatch:  return "It hatched!";
        case Act::Evolve: return "Whoa, it evolved!";
        case Act::Feed:   return "Nom nom nom.";
        case Act::Play:   return "Wheee!";
        case Act::Wash:   return "Squeaky clean!";
        case Act::Refuse: return p.asleep ? "Shh, it's sleeping." : "No thanks!";
        default: break;
    }
    if (p.stage == pet::Stage::Egg) return "Press any action to warm the egg.";
    switch (pet::mood(p)) {
        case Mood::Asleep:  return "Zzz...";
        case Mood::Sulking: return "You left me! Hmph.";
        case Mood::Sad:
            if (p.mess >= pet::MAX_MESS) return "It's filthy in here!";
            if (p.hunger <= p.fun && p.hunger <= p.energy) return "I'm starving!";
            return p.fun <= p.energy ? "I'm so bored." : "So sleepy...";
        case Mood::Happy:   return "Life is good.";
        default:            return "Hanging in there.";
    }
}

template <class C> void bar(C& c, int x, int y, int w, const char* name, float v, Rgb col) {
    c.text(name, x, y + 13, 15, {13, 13, 14});
    const int bx = x + 62, bw = w - 62;
    c.rect(bx, y, bw, 14, {3, 3, 4});
    if (v < 20) col = {15, 5, 4};
    c.rect(bx + 2, y + 2, static_cast<int>((bw - 4) * v / 100), 10, col);
}

// ms: a running clock for animation. actMs: how long ago the last action began.
// hour: local time 0..23. The scene needs a 448 x 400 area.
template <class C> void draw(C& c, int x, int y, const pet::Pet& p, uint64_t ms, int hour, pet::Act act, uint64_t actMs) {
    using pet::Act; using pet::Mood; using pet::Stage;
    constexpr int ACT_MS = 1800;
    const bool acting = act != Act::None && actMs < ACT_MS;
    const Mood m = pet::mood(p);
    const bool egg = p.stage == Stage::Egg;

    c.text("Pixel Pet", x + 24, y + 42, 28, {15, 15, 15});
    char info[48];
    if (egg) snprintf(info, sizeof info, "Warmth %d/%d", p.warmth, pet::WARMTH_TO_HATCH);
    else     snprintf(info, sizeof info, "%s, day %d", pet::stageName(p.stage), p.ageMinutes / 1440 + 1);
    c.text(info, x + 24, y + 68, 17, {11, 12, 13});

    // Room, with a sky that follows the console's clock
    const int rx = x + 24, ry = y + 82, rw = 400, rh = 232, floorY = ry + 176;
    const bool night = hour < 6 || hour >= 20, dusk = !night && (hour < 8 || hour >= 18);
    const bool dark = p.asleep;
    const Rgb wall = dark ? Rgb{2,2,5} : Rgb{5,5,9}, stripe = dark ? Rgb{2,3,6} : Rgb{6,6,10};
    c.rect(rx, ry, rw, 176, wall);
    for (int i = 0; i < 10; ++i) c.rect(rx + i * 40, ry, 20, 176, stripe);
    c.rect(rx, floorY, rw, rh - 176, dark ? Rgb{3,2,3} : Rgb{9,6,5});
    c.rect(rx, floorY, rw, 4, dark ? Rgb{5,4,5} : Rgb{12,9,7});

    const int wx = rx + 24, wy = ry + 22;
    c.rect(wx - 6, wy - 6, 92, 80, {13, 12, 11});
    const Rgb top = night ? Rgb{1,1,5} : dusk ? Rgb{10,5,9} : Rgb{6,11,15};
    const Rgb low = night ? Rgb{2,2,7} : dusk ? Rgb{15,9,6} : Rgb{9,13,15};
    c.rect(wx, wy, 80, 40, top);
    c.rect(wx, wy + 40, 80, 28, low);
    if (night) {
        c.rect(wx + 50, wy + 10, 16, 16, {15,15,12});
        c.rect(wx + 46, wy + 10, 12, 12, top);
        c.rect(wx + 12, wy + 14, 3, 3, {15,15,15});
        c.rect(wx + 28, wy + 30, 3, 3, {13,13,15});
        c.rect(wx + 18, wy + 52, 3, 3, {15,15,15});
    } else {
        c.rect(wx + 50, wy + (dusk ? 40 : 10), 18, 18, dusk ? Rgb{15,6,4} : Rgb{15,14,6});
        const int cl = static_cast<int>(ms / 180 % 60);
        c.rect(wx + cl, wy + 28, 20, 6, {15,15,15});
        c.rect(wx + cl + 4, wy + 23, 10, 6, {15,15,15});
    }
    c.rect(wx + 38, wy, 4, 68, {13,12,11});

    // Pet
    const int px = egg ? 8 : p.stage == Stage::Baby ? 7 : p.stage == Stage::Kid ? 8 : 9;
    const int phase = static_cast<int>(ms / 40 % 40);
    const int wave = phase < 20 ? phase : 40 - phase;    // 0..20..0
    int ox = 0, lift = 0, squash = m == Mood::Asleep ? wave / 4 : wave / 2;
    if (egg) { squash = 0; if (acting) ox = (actMs / 80 % 2) ? 4 : -4; }
    else if (acting && act == Act::Refuse) ox = (actMs / 100 % 2) ? 5 : -5;
    else if (acting && (act == Act::Play || act == Act::Evolve || act == Act::Hatch)) {
        const int t = static_cast<int>(actMs % 600);                 // three hops
        lift = 44 - (t - 300) * (t - 300) / 2045; squash = 0;
    } else if (p.stage == Stage::Ghost && !p.asleep) { lift = 8 + wave / 2; squash = 0; }
    const int sx = rx + 200 - 8 * px + 24 + ox, sy = floorY + 24 - 16 * px - lift;
    const int sh = 11 * px - lift;                                   // shadow shrinks mid-air
    c.rect(rx + 224 - sh / 2 + ox, floorY + 20, sh, 8, dark ? Rgb{2,1,2} : Rgb{6,4,4});
    const Look k = look(p.stage);
    sprite(c, k, sx, sy, px, squash);

    if (!egg) {
        const int ey = sy + squash + k.eyeY * (16 * px - squash) / 16;
        const int lx = sx + k.eyeX * px, ex = sx + (15 - k.eyeX) * px;
        const bool blink = ms % 3700 < 140;
        const bool joy = acting && (act == Act::Feed || act == Act::Play || act == Act::Wash ||
                                    act == Act::Hatch || act == Act::Evolve);
        const Rgb ink{1, 1, 2};
        for (int e = 0; e < 2; ++e) {
            const int q = e ? ex : lx;
            if (m == Mood::Asleep || blink) c.rect(q - 1, ey + px / 2, px + 2, 3, ink);
            else if (joy) {                                          // happy arches
                c.rect(q - 2, ey + 4, 4, 5, ink); c.rect(q + px - 2, ey + 4, 4, 5, ink);
                c.rect(q, ey, px, 4, ink);
            } else {
                c.rect(q, ey - 3, px, px + 5, ink);
                c.rect(q + 1, ey - 2, 3, 3, {15, 15, 15});
                if (m == Mood::Sulking) {                            // angry brow
                    c.rect(e ? q - 3 : q + 2, ey - 6, px + 1, 4, ink);
                    c.rect(e ? q + 2 : q - 3, ey - 9, px + 1, 4, ink);
                }
            }
            c.rect(e ? q + px - 1 : q - px + 1, ey + px + 3, px, 4, {15, 8, 9});   // cheeks
        }
        const int mx = sx + 8 * px, my = ey + px + 4;
        const bool chew = acting && act == Act::Feed && actMs / 150 % 2;
        if (chew || (joy && act != Act::Feed)) { c.rect(mx - 6, my, 12, 8, ink); c.rect(mx - 4, my + 4, 8, 4, {14,6,7}); }
        else if (m == Mood::Sad || m == Mood::Sulking) { c.rect(mx - 4, my, 8, 3, ink); c.rect(mx - 7, my + 3, 3, 3, ink); c.rect(mx + 4, my + 3, 3, 3, ink); }
        else { c.rect(mx - 7, my, 3, 3, ink); c.rect(mx + 4, my, 3, 3, ink); c.rect(mx - 4, my + 3, 8, 3, ink); }
    }

    for (int i = 0; i < p.mess; ++i) {
        static constexpr int at[] = {48, 334, 104};
        bitmap(c, MESS, 5, rx + at[i], floorY + (i == 2 ? 2 : 8), 4, {6,8,3}, {11,13,6});
    }

    // Effects
    if (m == Mood::Asleep) for (int i = 0; i < 3; ++i) {
        const int t = static_cast<int>((ms / 24 + i * 40) % 120);
        bitmap(c, ZED, 4, sx + 13 * px + 8 + t / 3, sy + 20 - t / 2, 2 + i, {12,13,15}, {0,0,0});
    }
    if (acting && !egg) {
        const int t = static_cast<int>(actMs);
        if (act == Act::Feed && t < 1300) {
            const int left = 6 - t / 250;                            // eaten row by row
            bitmap(c, APPLE + (6 - left), left, sx - 34, sy + 9 * px + (6 - left) * 5, 5, {14,4,4}, {6,11,4});
        }
        if (act == Act::Play) {
            const int b = t % 600;
            bitmap(c, BALL, 5, rx + 330, floorY + 14 - (60 - (b - 300) * (b - 300) / 1500), 6, {14,5,5}, {15,14,8});
        }
        if (act == Act::Wash) for (int i = 0; i < 9; ++i) {
            const int s = 6 + i % 3 * 4, bx = sx - 20 + i * (16 * px + 30) / 9;
            const int by = sy + 14 * px - (t / 14 + i * 37) % (15 * px);
            c.rect(bx, by, s, s, {11,14,15}); c.rect(bx + 2, by + 2, 3, 3, {15,15,15});
        }
        if (act == Act::Feed || act == Act::Play || act == Act::Wash) for (int i = 0; i < 2; ++i)
            bitmap(c, HEART, 5, sx + (i ? 15 * px : -8), sy + 26 - t / 40 - i * 14, 4, {15,5,8}, {0,0,0});
        if (act == Act::Hatch || act == Act::Evolve) for (int i = 0; i < 6; ++i)
            if ((t / 150 + i) % 3) bitmap(c, SPARK, 5, sx - 30 + i * (16 * px + 50) / 6, sy - 6 + i * 47 % 90, 4, {15,14,6}, {15,15,15});
    }

    c.text(line(p, acting ? act : Act::None), rx + 14, ry + rh - 10, 17, dark ? Rgb{12,12,14} : Rgb{15,15,14});

    const int by = ry + rh + 16;
    bar(c, x + 24, by, 190, "Food", egg ? 0 : p.hunger, {15, 10, 4});
    bar(c, x + 234, by, 190, "Fun", egg ? 0 : p.fun, {14, 7, 12});
    bar(c, x + 24, by + 26, 190, "Energy", egg ? 0 : p.energy, {6, 12, 15});
    bar(c, x + 234, by + 26, 190, "Clean", egg ? 0 : 100 - p.mess * 100.0f / pet::MAX_MESS, {6, 13, 9});
}

} // namespace scene
