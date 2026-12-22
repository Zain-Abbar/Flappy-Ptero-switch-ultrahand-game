// Build and run: g++ -std=c++20 -Isource tests/test.cpp -o /tmp/t && /tmp/t
#include "scene.hpp"
#include <cstdlib>
#include <vector>
using namespace pet;
static int fails = 0;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); ++fails; } } while (0)

struct Image {
    std::vector<uint8_t> d = std::vector<uint8_t>(448 * 400 * 3, 2 * 17);
    FILE* t = nullptr; int rects = 0; bool out = false;
    void rect(int x, int y, int w, int h, scene::Rgb q) {
        ++rects;
        if (w < 0 || h < 0 || q.r > 15 || q.g > 15 || q.b > 15 || x < 0 || y < 0 || x + w > 448 || y + h > 400) out = true;
        for (int j = std::max(y, 0); j < std::min(y + h, 400); ++j) for (int i = std::max(x, 0); i < std::min(x + w, 448); ++i) {
            uint8_t* p = &d[(j * 448 + i) * 3]; p[0] = q.r * 17; p[1] = q.g * 17; p[2] = q.b * 17; }
    }
    void text(const char* s, int x, int y, int z, scene::Rgb q) { if (t) fprintf(t, "%d %d %d %d %d %d %s\n", x, y, z, q.r * 17, q.g * 17, q.b * 17, s); }
};

int main(int argc, char** argv) {
    constexpr int64_t T = 1790000000;
    const auto fresh = [&] { Pet p; tick(p, T); for (int i = 0; i < 10; ++i) feed(p); return p; };
    { Pet p; tick(p, T); tick(p, T + 9999999); CHECK(p.stage == Stage::Egg && p.sulk == 0 && p.hunger == 80); }
    { Pet p = fresh(); CHECK(p.stage == Stage::Baby); }
    { Pet a = fresh(), b = a; tick(a, T + 36000); for (int i = 1; i <= 36000; ++i) tick(b, T + i);   // one jump == every second
      CHECK(a.hunger == b.hunger && a.energy == b.energy && a.mess == b.mess && a.last == b.last); }
    { Pet p = fresh(); tick(p, T - 5000); CHECK(p.hunger == 80 && p.last == T - 5000); }              // clock moved back
    { Pet p = fresh(); tick(p, 0); tick(p, -1); CHECK(p.last == T && p.hunger == 80); }               // no clock
    { Pet p = fresh(); tick(p, T + 10LL * 365 * 86400); CHECK(p.ageMinutes == MAX_AWAY_MINUTES && p.sulk == 3 && isAdult(p));
      printf("ignored for years: %s, care %.0f\n", stageName(p.stage), p.care); }
    { for (int every : {4, 12, 24, 0}) { Pet p = fresh();                                             // hours between visits
        for (int h = 1; h <= 97; ++h) { tick(p, T + h * 3600LL); if (every && h % every == 0) { if (p.energy < 35) p.asleep = true; else p.asleep = false;
            for (int i = 0; i < 4; ++i) { bool z = p.asleep; p.asleep = false; feed(p); if (p.fun < 90) play(p); p.asleep = z; } wash(p); } }
        printf("cared for every %2d h: %s, care %.0f\n", every, stageName(p.stage), p.care); CHECK(isAdult(p));
        CHECK(p.stage == (every == 0 ? Stage::Ghost : every == 24 ? Stage::Rocky : Stage::Bloom)); } }
    { Pet p = fresh(); p.asleep = true; CHECK(feed(p) == Act::Refuse); }
    { Pet p = fresh(), q; tick(p, T + 90000); CHECK(save(p, "/tmp/pp.sav")); CHECK(load(q, "/tmp/pp.sav"));
      CHECK(q.last == p.last && q.stage == p.stage && q.mess == p.mess && abs(q.hunger - p.hunger) < .011);
      CHECK(save(p, "/tmp/pp.sav"));
      rename("/tmp/pp.sav", "/tmp/pp.sav.tmp"); CHECK(load(q, "/tmp/pp.sav"));                        // crash between remove and rename
      FILE* f = fopen("/tmp/pp.sav", "wb"); fputs("pixelpet 1\nstage 3\nhun", f); fclose(f);
      CHECK(load(q, "/tmp/pp.sav") && q.stage == p.stage);                                            // half-written main
      remove("/tmp/pp.sav.tmp"); q = Pet{}; CHECK(!load(q, "/tmp/pp.sav") && q.stage == Stage::Egg);
      for (int s = 0; s < 3000; ++s) { srand(s); f = fopen("/tmp/pp.sav", "wb"); write(p, "/tmp/pp2");   // corrupted saves stay in range
        FILE* g = fopen("/tmp/pp2", "rb"); int ch; while ((ch = fgetc(g)) != EOF) fputc(rand() % 40 ? ch : 32 + rand() % 95, f); fclose(g); fclose(f);
        Pet r; if (load(r, "/tmp/pp.sav")) { CHECK(r.hunger >= 0 && r.hunger <= 100 && (int)r.stage <= 5 && r.mess <= 3); tick(r, T + 100000); } } }
    int worst = 0;                                                                                     // every frame of every state stays on screen
    for (int s = 0; s < 6; ++s) for (int a = 0; a < 8; ++a) for (int z = 0; z < 2; ++z) for (int t = 0; t < 4000; t += 37) {
        Pet p; p.stage = (Stage)s; p.asleep = z; p.mess = 3; Image im; scene::draw(im, 0, 0, p, t, t % 24, (Act)a, t);
        if (im.out) { printf("off screen: stage %d act %d t %d\n", s, a, t); ++fails; } worst = std::max(worst, im.rects); }
    printf("most rectangles in one frame: %d; pet state: %zu bytes\n", worst, sizeof(Pet));

    if (argc > 1) {
        struct Shot { Stage s; float h, f, e; int mess, sulk; bool z; int hour; Act a; int t; int day; };
        const Shot shots[] = {
            {Stage::Egg,80,80,100,0,0,false,10,Act::Warm,100,0}, {Stage::Baby,70,85,90,0,0,false,12,Act::Feed,400,0},
            {Stage::Kid,75,60,80,1,0,false,19,Act::Play,250,2},  {Stage::Bloom,90,85,80,0,0,false,14,Act::None,0,5},
            {Stage::Rocky,40,50,60,2,2,false,17,Act::None,0,6},  {Stage::Ghost,60,30,70,1,0,false,23,Act::None,0,8},
            {Stage::Bloom,60,55,30,0,0,true,22,Act::None,0,5},   {Stage::Kid,60,55,80,0,0,false,9,Act::Wash,600,3},
            {Stage::Ghost,10,30,50,3,0,false,12,Act::None,0,9}};
        int n = 0;
        for (const Shot& q : shots) { Pet p; p.stage = q.s; p.hunger = q.h; p.fun = q.f; p.energy = q.e; p.mess = q.mess; p.sulk = q.sulk; p.asleep = q.z;
            p.ageMinutes = q.day * 1440; p.warmth = 4; Image im; std::string b = std::string(argv[1]) + "/" + std::to_string(n++);
            im.t = fopen((b + ".txt").c_str(), "w"); scene::draw(im, 0, 0, p, 1000, q.hour, q.a, q.t); fclose(im.t);
            FILE* f = fopen((b + ".ppm").c_str(), "wb"); fprintf(f, "P6 448 400 255\n"); fwrite(im.d.data(), 1, im.d.size(), f); fclose(f); }
    }
    puts(fails ? "FAILED" : "all passed"); return fails != 0;
}
