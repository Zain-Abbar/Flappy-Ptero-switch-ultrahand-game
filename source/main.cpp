// Ptero Flap - a one-button game overlay for Ultrahand / nx-ovlloader.
// Licensed under GPLv2, like the overlay library it builds on.
#define TESLA_INIT_IMPL   // this file provides the library's startup code
#include <exception_wrap.hpp>
#include <ultra.hpp>
#include <tesla.hpp>
#include <sys/stat.h>
#include "draw.hpp"

static constexpr const char* DIR_PATH  = "sdmc:/config/pteroflap";
static constexpr const char* SAVE_PATH = "sdmc:/config/pteroflap/best.txt";
static constexpr const char* SKIN_PATH = "sdmc:/config/pteroflap/skin.txt";

static game::Game g_game;
static int g_savedBest = 0, g_savedSkin = 0;
static u64 g_lastNs = 0;

static void press() { game::press(g_game, static_cast<uint32_t>(ult::nowNs() >> 8)); }
static void saveIfChanged() {
    if (g_game.skin != g_savedSkin && game::saveBest(g_game.skin, SKIN_PATH)) g_savedSkin = g_game.skin;
    if (g_game.best > g_savedBest && game::saveBest(g_game.best, SAVE_PATH)) g_savedBest = g_game.best;
}

struct SwitchCanvas {
    tsl::gfx::Renderer* r;
    static tsl::Color col(draw::Rgb q) { return tsl::gfx::Renderer::a(tsl::Color(q.r, q.g, q.b, 0xF)); }
    void rect(int x, int y, int w, int h, draw::Rgb q) { r->drawRect(x, y, w, h, col(q)); }
    void centre(const char* s, int cx, int y, int size, draw::Rgb q) {
        const std::string text(s);
        const s32 w = r->getTextDimensions(text, false, size).first;
        r->drawString(text, false, cx - w / 2, y, size, col(q));
    }
};

class GameView : public tsl::elm::Element {
public:
    static constexpr s32 PAUSE_X = 296;

    GameView() { m_isItem = false; }

    virtual void draw(tsl::gfx::Renderer* renderer) override {
        SwitchCanvas c{renderer};
        draw::frame(c, g_game);
        // Standard footer. This also sets up the library's touch areas for both buttons.
        const std::string back = "\uE0E1" + ult::GAP_2 + ult::BACK, fly = "\uE0E0" + ult::GAP_2 + "Fly";
        tsl::updateFooterButtonWidths(renderer, back, fly, false);
        const tsl::Color white = SwitchCanvas::col({15, 15, 15});
        renderer->drawString(back, false, 30, 693, 23, white);
        renderer->drawString(fly, false, 30 + static_cast<s32>(ult::backWidth.load(std::memory_order_acquire)), 693, 23, white);
        if (g_game.state == game::State::Playing || g_game.state == game::State::Paused)
            renderer->drawString("\uE0B5" + ult::GAP_2 + (g_game.state == game::State::Playing ? "Pause" : "Resume"), false, PAUSE_X, 693, 23, white);
    }
    virtual void layout(u16 px, u16 py, u16 pw, u16 ph) override { setBoundaries(px, py, pw, ph); }
    virtual tsl::elm::Element* requestFocus(tsl::elm::Element*, tsl::FocusDirection) override { return nullptr; }

    virtual bool onTouch(tsl::elm::TouchEvent event, s32 x, s32 y, s32, s32, s32, s32) override {
        if (event != tsl::elm::TouchEvent::Touch) return false;
        x -= ult::layerEdge;                                                 // the panel can sit on either side
        if (y > 647) {                                                       // Back and Fly are handled by the library
            if (x < PAUSE_X - 8) return false;
            game::togglePause(g_game);
            return true;
        }
        if (g_game.state == game::State::Ready && y >= draw::SKIN_Y - 8 && y < draw::SKIN_Y + draw::SKIN_H + 8) {
            game::browse(g_game, x < game::W / 2 ? -1 : 1);
            return true;
        }
        press();
        return true;
    }
};

class GameGui : public tsl::Gui {
public:
    virtual tsl::elm::Element* createUI() override { return new GameView(); }

    virtual void update() override {
        const u64 now = ult::nowNs();
        const float dt = g_lastNs ? static_cast<float>(now - g_lastNs) / 1e9f : 0.0f;
        g_lastNs = now;
        game::advance(g_game, dt);
        if (g_game.state == game::State::Dead && g_game.sinceDeath > 0.5f) saveIfChanged();
    }

    virtual bool handleInput(u64 keysDown, u64, const HidTouchState&, HidAnalogStickState, HidAnalogStickState) override {
        if (keysDown & HidNpadButton_Plus) { game::togglePause(g_game); return true; }
        if (g_game.state == game::State::Ready && (keysDown & (HidNpadButton_AnyLeft | HidNpadButton_AnyRight))) {
            game::browse(g_game, keysDown & HidNpadButton_AnyLeft ? -1 : 1);
            return true;
        }
        if (keysDown & (HidNpadButton_A | HidNpadButton_Up | HidNpadButton_ZR)) { press(); return true; }
        return false;                                                        // B goes back as usual
    }
};

class GameOverlay : public tsl::Overlay {
public:
    virtual void initServices() override {
        mkdir("sdmc:/config", 0777);
        mkdir(DIR_PATH, 0777);
        g_game.best = g_savedBest = game::loadBest(SAVE_PATH);
        const int skin = game::loadBest(SKIN_PATH);
        if (game::isUnlocked(skin, g_game.best)) g_game.skin = g_savedSkin = skin;
        game::reset(g_game, static_cast<uint32_t>(ult::nowNs() >> 8));
    }
    virtual void exitServices() override { saveIfChanged(); }
    virtual void onHide() override {
        game::pause(g_game);
        saveIfChanged();
    }
    virtual std::unique_ptr<tsl::Gui> loadInitialGui() override { return initially<GameGui>(); }
};

int main(int argc, char** argv) {
    return tsl::loop<GameOverlay>(argc, argv);
}
