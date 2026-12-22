// Pet rules. No Switch code in here, so it can be tested on any computer.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <string>

namespace pet {

enum class Stage : int { Egg, Baby, Kid, Bloom, Rocky, Ghost };
enum class Act   : int { None, Feed, Play, Wash, Hatch, Evolve, Refuse, Warm };
enum class Mood  : int { Happy, Okay, Sad, Sulking, Asleep };

// Tune these to make the pet easier or needier.
constexpr float HUNGER_PER_HOUR   = 7.0f;    // full to empty in ~14 h
constexpr float FUN_PER_HOUR      = 8.0f;
constexpr float ENERGY_PER_HOUR   = 5.0f;    // while awake
constexpr float SLEEP_PER_HOUR    = 14.0f;   // energy regained asleep
constexpr float ASLEEP_FACTOR     = 0.4f;    // hunger and fun drop slower asleep
constexpr int   MINUTES_PER_MESS  = 300;
constexpr int   MAX_MESS          = 3;
constexpr int   KID_AT_MINUTES    = 24 * 60;       // 1 day
constexpr int   ADULT_AT_MINUTES  = 4 * 24 * 60;   // 4 days
constexpr int   MAX_AWAY_MINUTES  = 7 * 24 * 60;   // time away is capped at a week
constexpr int   SULK_AFTER_MINUTES= 24 * 60;
constexpr int   WARMTH_TO_HATCH   = 10;
constexpr int64_t CLOCK_VALID     = 1500000000;    // earlier than this = clock not set

struct Pet {
    Stage stage = Stage::Egg;
    float hunger = 80, fun = 80, energy = 100;   // 0..100, higher is better
    float care = 60;                             // slow average, picks the adult form
    int   mess = 0, messMinutes = 0;
    int   ageMinutes = 0;                        // since hatching
    int   warmth = 0;
    int   sulk = 0;                              // kind actions needed to be forgiven
    bool  asleep = false;
    int64_t last = 0;                            // unix time already simulated up to
};

inline float clamp100(float v) { return std::clamp(v, 0.0f, 100.0f); }
inline bool  isAdult(const Pet& p) { return p.stage >= Stage::Bloom; }

inline float wellbeing(const Pet& p) {
    return clamp100((p.hunger + p.fun + p.energy) / 3.0f - 12.0f * p.mess);
}

inline Mood mood(const Pet& p) {
    if (p.asleep) return Mood::Asleep;
    if (p.sulk > 0) return Mood::Sulking;
    if (std::min({p.hunger, p.fun, p.energy}) < 20 || p.mess >= MAX_MESS) return Mood::Sad;
    return wellbeing(p) >= 60 ? Mood::Happy : Mood::Okay;
}

inline const char* stageName(Stage s) {
    static const char* n[] = {"Egg", "Sproutling", "Pipkin", "Bloomer", "Grumblestone", "Wispet"};
    return n[static_cast<int>(s)];
}

inline Act grow(Pet& p) {
    if (p.stage == Stage::Egg && p.warmth >= WARMTH_TO_HATCH) { p.stage = Stage::Baby; return Act::Hatch; }
    if (p.stage == Stage::Baby && p.ageMinutes >= KID_AT_MINUTES) { p.stage = Stage::Kid; return Act::Evolve; }
    if (p.stage == Stage::Kid && p.ageMinutes >= ADULT_AT_MINUTES) {
        p.stage = p.care >= 45 ? Stage::Bloom : p.care >= 20 ? Stage::Rocky : Stage::Ghost;
        return Act::Evolve;
    }
    return Act::None;
}

inline void minute(Pet& p) {
    const float f = p.asleep ? ASLEEP_FACTOR : 1.0f;
    p.hunger = clamp100(p.hunger - HUNGER_PER_HOUR / 60 * f);
    p.fun    = clamp100(p.fun    - FUN_PER_HOUR    / 60 * f);
    p.energy = clamp100(p.energy + (p.asleep ? SLEEP_PER_HOUR : -ENERGY_PER_HOUR) / 60);
    if (p.asleep && p.energy >= 100) p.asleep = false;
    else if (!p.asleep && p.energy <= 0) p.asleep = true;
    if (!p.asleep && ++p.messMinutes >= MINUTES_PER_MESS) {
        p.messMinutes = 0;
        p.mess = std::min(p.mess + 1, MAX_MESS);
    }
    p.care += (wellbeing(p) - p.care) / (24 * 60);   // about a one-day memory
    ++p.ageMinutes;
}

// Catch up with the clock. This is why nothing has to run in the background.
inline Act tick(Pet& p, int64_t now) {
    if (now < CLOCK_VALID) return Act::None;             // clock unavailable: freeze
    if (p.last < CLOCK_VALID || now < p.last) {          // first run, or clock moved back
        p.last = now;
        return Act::None;
    }
    const int64_t away = (now - p.last) / 60;
    if (away <= 0) return Act::None;
    p.last += away * 60;                                 // keep the leftover seconds
    if (p.stage == Stage::Egg) return grow(p);           // eggs wait for you
    Act result = Act::None;
    const int n = static_cast<int>(std::min<int64_t>(away, MAX_AWAY_MINUTES));
    for (int i = 0; i < n; ++i) {
        minute(p);
        if (Act g = grow(p); g != Act::None) result = g;
    }
    if (away >= SULK_AFTER_MINUTES) p.sulk = 3;
    return result;
}

inline void forgive(Pet& p) { if (p.sulk > 0) --p.sulk; }

inline Act warm(Pet& p) {
    ++p.warmth;
    const Act g = grow(p);
    return g == Act::None ? Act::Warm : g;
}
inline Act feed(Pet& p) {
    if (p.stage == Stage::Egg) return warm(p);
    if (p.asleep || p.hunger > 95) return Act::Refuse;
    p.hunger = clamp100(p.hunger + 30); forgive(p); return Act::Feed;
}
inline Act play(Pet& p) {
    if (p.stage == Stage::Egg) return warm(p);
    if (p.asleep || p.energy < 10) return Act::Refuse;
    p.fun = clamp100(p.fun + 25); p.energy = clamp100(p.energy - 6); p.hunger = clamp100(p.hunger - 3);
    forgive(p); return Act::Play;
}
inline Act wash(Pet& p) {
    if (p.stage == Stage::Egg) return warm(p);
    if (p.mess == 0) return Act::Refuse;
    p.mess = 0; p.messMinutes = 0; forgive(p); return Act::Wash;
}
inline Act toggleSleep(Pet& p) {
    if (p.stage == Stage::Egg) return warm(p);
    if (!p.asleep && p.energy > 90) return Act::Refuse;
    p.asleep = !p.asleep; return Act::None;
}

// ---- Saving ---------------------------------------------------------------
inline bool write(const Pet& p, const char* path) {
    FILE* f = fopen(path, "wb");
    if (!f) return false;
    const int n = fprintf(f,
        "pixelpet 1\nstage %d\nhunger %d\nfun %d\nenergy %d\ncare %d\nmess %d\nmessmin %d\n"
        "age %d\nwarmth %d\nsulk %d\nasleep %d\nlast %lld\nend 1\n",
        static_cast<int>(p.stage), static_cast<int>(p.hunger * 100), static_cast<int>(p.fun * 100),
        static_cast<int>(p.energy * 100), static_cast<int>(p.care * 100), p.mess, p.messMinutes,
        p.ageMinutes, p.warmth, p.sulk, p.asleep ? 1 : 0, static_cast<long long>(p.last));
    const bool flushed = fflush(f) == 0;
    return (fclose(f) == 0) && flushed && n > 0;
}

inline bool read(Pet& out, const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    Pet p; char key[16]; long long v; int version = 0; bool complete = false;
    while (fscanf(f, "%15s %lld", key, &v) == 2) {
        const int i = static_cast<int>(std::clamp<long long>(v, 0, 1000000000));
        const auto is = [&](const char* k) { return strcmp(key, k) == 0; };
        if      (is("pixelpet")) version = i;
        else if (is("stage"))   p.stage = static_cast<Stage>(std::min(i, 5));
        else if (is("hunger"))  p.hunger = clamp100(i / 100.0f);
        else if (is("fun"))     p.fun    = clamp100(i / 100.0f);
        else if (is("energy"))  p.energy = clamp100(i / 100.0f);
        else if (is("care"))    p.care   = clamp100(i / 100.0f);
        else if (is("mess"))    p.mess = std::min(i, MAX_MESS);
        else if (is("messmin")) p.messMinutes = std::min(i, MINUTES_PER_MESS);
        else if (is("age"))     p.ageMinutes = i;
        else if (is("warmth"))  p.warmth = std::min(i, WARMTH_TO_HATCH);
        else if (is("sulk"))    p.sulk = std::min(i, 3);
        else if (is("asleep"))  p.asleep = i != 0;
        else if (is("last"))    p.last = v;
        else if (is("end"))     complete = true;
    }
    fclose(f);
    if (version != 1 || !complete) return false;         // half-written or not ours
    out = p;
    return true;
}

// Writes a temporary file first, so a crash mid-save can't lose the pet.
// (Switch renames don't overwrite, hence the remove.)
inline bool save(const Pet& p, const std::string& path) {
    const std::string tmp = path + ".tmp";
    if (!write(p, tmp.c_str())) return false;
    remove(path.c_str());
    return rename(tmp.c_str(), path.c_str()) == 0;
}
inline bool load(Pet& p, const std::string& path) {
    return read(p, path.c_str()) || read(p, (path + ".tmp").c_str());
}

} // namespace pet
