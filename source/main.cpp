// Pixel Pet - a virtual pet overlay for Ultrahand / nx-ovlloader.
// Licensed under GPLv2, like the overlay library it builds on.
#define TESLA_INIT_IMPL   // this file provides the library's startup code
#include <exception_wrap.hpp>
#include <ultra.hpp>
#include <tesla.hpp>
#include <sys/stat.h>
#include <ctime>
#include "scene.hpp"

static constexpr const char* DIR_PATH  = "sdmc:/config/pixelpet";
static constexpr const char* SAVE_PATH = "sdmc:/config/pixelpet/pet.sav";

static pet::Pet  g_pet;
static pet::Act  g_act = pet::Act::None;
static u64       g_actStart = 0;
static bool      g_dirty = false;

static u64 nowMs() { return ult::nowNs() / 1000000ULL; }

static void savePet() {
    if (pet::save(g_pet, SAVE_PATH)) g_dirty = false;
}

static void showAct(pet::Act a) {
    if (a == pet::Act::None) return;
    g_act = a;
    g_actStart = nowMs();
}

struct SwitchCanvas {
    tsl::gfx::Renderer* r;
    static tsl::Color col(scene::Rgb q) { return tsl::gfx::Renderer::a(tsl::Color(q.r, q.g, q.b, 0xF)); }
    void rect(int x, int y, int w, int h, scene::Rgb q) { r->drawRect(x, y, w, h, col(q)); }
    void text(const char* s, int x, int y, int size, scene::Rgb q) { r->drawString(s, false, x, y, size, col(q)); }
};

class PetGui : public tsl::Gui {
public:
    virtual tsl::elm::Element* createUI() override {
        auto* frame = new tsl::elm::HeaderOverlayFrame(400);
        frame->setHeader(new tsl::elm::CustomDrawer([](tsl::gfx::Renderer* r, s32 x, s32 y, s32, s32) {
            static time_t hourFor = 0;
            static int hour = 12;
            const time_t t = time(nullptr);
            if (t / 60 != hourFor / 60) {
                struct tm local {};
                ult::localTime(t, &local);
                hour = local.tm_hour;
                hourFor = t;
            }
            SwitchCanvas c{r};
            const u64 ms = nowMs();
            scene::draw(c, x, y, g_pet, ms, hour, g_act, ms - g_actStart);
        }));

        auto* list = new tsl::elm::List();
        addAction(list, "Feed", pet::feed);
        addAction(list, "Play", pet::play);
        addAction(list, "Wash", pet::wash);
        m_sleepItem = addAction(list, "Sleep", pet::toggleSleep);
        frame->setContent(list);
        return frame;
    }

    virtual void update() override {
        const time_t now = time(nullptr);
        if (now != m_lastTick) {
            m_lastTick = now;
            const int64_t before = g_pet.last;
            showAct(pet::tick(g_pet, now));
            if (g_pet.last != before) g_dirty = true;       // changes once a minute
        }
        if (g_dirty) savePet();
        if (m_sleepItem && m_shownAsleep != g_pet.asleep) {
            m_shownAsleep = g_pet.asleep;
            m_sleepItem->setText(m_shownAsleep ? "Wake up" : "Sleep");
        }
    }

private:
    static tsl::elm::ListItem* addAction(tsl::elm::List* list, const char* name, pet::Act (*fn)(pet::Pet&)) {
        auto* item = new tsl::elm::MiniListItem(name);
        item->setClickListener([fn](u64 keys) {
            if (!(keys & HidNpadButton_A)) return false;
            showAct(fn(g_pet));
            g_dirty = true;
            return true;
        });
        list->addItem(item);
        return item;
    }

    tsl::elm::ListItem* m_sleepItem = nullptr;
    bool   m_shownAsleep = false;
    time_t m_lastTick = 0;
};

class PetOverlay : public tsl::Overlay {
public:
    virtual void initServices() override {
        mkdir("sdmc:/config", 0777);
        mkdir(DIR_PATH, 0777);
        if (!pet::load(g_pet, SAVE_PATH)) g_pet = pet::Pet{};
    }
    virtual void exitServices() override { if (g_dirty) savePet(); }
    virtual void onHide() override { if (g_dirty) savePet(); }

    virtual std::unique_ptr<tsl::Gui> loadInitialGui() override { return initially<PetGui>(); }
};

int main(int argc, char** argv) {
    return tsl::loop<PetOverlay>(argc, argv);
}
