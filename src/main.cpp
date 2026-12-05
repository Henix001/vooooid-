#include "Theme.hpp"
#include "VoidMenu.hpp"
#include "Fps.hpp"
#include "Snow.hpp"

#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/GJGroundLayer.hpp>
#ifndef GEODE_IS_MOBILE
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#endif

#include <chrono>
#include <ctime>
#include <deque>

#ifdef GEODE_IS_WINDOWS
#include <Windows.h>

static bool gameWindowFocused() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId();
}

static void pollRightShift() {
    static bool wasDown = false;
    bool down = (GetAsyncKeyState(VK_RSHIFT) & 0x8000) != 0 && gameWindowFocused();
    if (down && !wasDown) {
        // открываем меню вне цикла планировщика
        queueInMainThread([] { VoidMenu::toggle(); });
    }
    wasDown = down;
}
#endif

using Clock = std::chrono::steady_clock;
static std::deque<Clock::time_point> g_clicks;

static int currentCPS() {
    auto now = Clock::now();
    while (!g_clicks.empty() && now - g_clicks.front() > std::chrono::seconds(1))
        g_clicks.pop_front();
    return static_cast<int>(g_clicks.size());
}

// Общий "оттенок" для радужных эффектов, крутится в реальном времени
static float rainbowHue(float speed = 120.f) {
    using namespace std::chrono;
    auto ms = duration_cast<milliseconds>(Clock::now().time_since_epoch()).count();
    return std::fmod(ms / 1000.f * speed, 360.f);
}

// ================= FPS unlock =================
$on_mod(Loaded) {
    fps::apply();
    listenForSettingChanges("fps-unlock", [](bool) { fps::apply(); });
    listenForSettingChanges("fps-value", [](int64_t) { fps::apply(); });
}

// ================= Speedhack =================
// Speed Audio: высота и темп музыки следуют за speedhack
static void applySpeedAudio() {
    static float lastPitch = 1.f;
    float pitch = getBool("speed-audio") ? getSpeed() : 1.f;
    if (pitch == lastPitch) return;
    auto fmod = FMODAudioEngine::sharedEngine();
    if (fmod && fmod->m_globalChannel) {
        fmod->m_globalChannel->setPitch(pitch);
        lastPitch = pitch;
    }
}

class $modify(VoidScheduler, CCScheduler) {
    void update(float dt) {
#ifdef GEODE_IS_WINDOWS
        pollRightShift();
#endif
        applySpeedAudio();
        CCScheduler::update(dt * getSpeed());
    }
};

// ================= CPS, Jump hack, No shake, No mirror =================
class $modify(VoidBGL, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (down) {
            g_clicks.push_back(Clock::now());
            // Jump hack: перед нажатием считаем, что игрок стоит на земле
            if (getBool("jump-hack")) {
                if (m_player1) m_player1->m_isOnGround = true;
                if (m_player2) m_player2->m_isOnGround = true;
            }
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void shakeCamera(float duration, float strength, float interval) {
        if (getBool("no-shake")) return;
        GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }

    void toggleFlipped(bool flip, bool instant) {
        if (getBool("no-mirror")) return;
        GJBaseGameLayer::toggleFlipped(flip, instant);
    }
};

// ================= No death effect =================
class $modify(VoidPlayer, PlayerObject) {
    void playDeathEffect() {
        if (getBool("no-death-effect")) return;
        PlayerObject::playDeathEffect();
    }
};

// ================= Practice music + разблокировка =================
class $modify(VoidStats, GameStatsManager) {
    bool isItemUnlocked(UnlockType type, int key) {
        if (getBool("practice-music") && type == UnlockType::GJItem && key == 17) return true;
        // Всё косметическое (иконки, цвета, трейлы, взрывы) — включая товары из магазинов
        if (getBool("unlock-icons") && type != UnlockType::GJItem) return true;
        return GameStatsManager::isItemUnlocked(type, key);
    }
};

class $modify(VoidGM, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        if (getBool("unlock-icons")) return true;
        return GameManager::isIconUnlocked(id, type);
    }
    bool isColorUnlocked(int id, UnlockType type) {
        if (getBool("unlock-icons")) return true;
        return GameManager::isColorUnlocked(id, type);
    }
};

// ================= Layout: плоский цвет земли =================
static bool layoutActive() {
    return getBool("layout-mode") && PlayLayer::get();
}

class $modify(VoidGround, GJGroundLayer) {
    void updateGround01Color(ccColor3B color) {
        GJGroundLayer::updateGround01Color(layoutActive() ? ccColor3B{ 60, 60, 70 } : color);
    }
    void updateGround02Color(ccColor3B color) {
        GJGroundLayer::updateGround02Color(layoutActive() ? ccColor3B{ 45, 45, 55 } : color);
    }
};

// ================= PlayLayer =================
class $modify(VoidPlayLayer, PlayLayer) {
    struct Fields {
        bool cheated = false;
        int noclipHits = 0;
        bool hitThisFrame = false;
        int totalFrames = 0;
        int deadFrames = 0;
        int sessionAttempts = 1;
        Clock::time_point sessionStart = Clock::now();
        bool forcedHitboxes = false;
        bool recolored = false;
        CCLabelBMFont* hud = nullptr;
        CCLayerColor* flash = nullptr;
        CCNode* indicator = nullptr;
        CCDrawNode* indicatorDot = nullptr;
        CCLabelBMFont* indicatorText = nullptr;
        int indicatorState = -1;
        float bestRun = 0.f;
        float lastDeath = -1.f;
        bool autoDown = false;
        bool hidIcon = false;
        bool p2WasVisible = false;
        bool hidGround = false;
        bool ground1WasVisible = true;
        bool ground2WasVisible = true;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        auto win = CCDirector::get()->getWinSize();

        auto hud = CCLabelBMFont::create("", "bigFont.fnt");
        hud->setScale(0.32f);
        hud->setOpacity(200);
        hud->setColor(theme::textAccent());
        hud->setAnchorPoint({ 0.f, 1.f });
        hud->setAlignment(kCCTextAlignmentLeft);
        hud->setPosition({ 6.f, win.height - 6.f });
        this->addChild(hud, 1000);
        m_fields->hud = hud;

        auto flash = CCLayerColor::create({ 255, 0, 60, 0 });
        this->addChild(flash, 999);
        m_fields->flash = flash;

        // чит-индикатор: точка со свечением и подпись
        auto ind = CCNode::create();
        auto dot = CCDrawNode::create();
        ind->addChild(dot);
        auto indText = CCLabelBMFont::create("", "bigFont.fnt");
        indText->setScale(0.25f);
        ind->addChild(indText);
        this->addChild(ind, 1001);
        m_fields->indicator = ind;
        m_fields->indicatorDot = dot;
        m_fields->indicatorText = indText;

        auto snow = Snowfall::create(win, 90, "snowfall");
        this->addChild(snow, 998);

        fps::apply();   // игра может сбросить интервал кадра при загрузке уровня

        m_fields->cheated = cheatsActive();
        m_fields->sessionStart = Clock::now();
        this->schedule(schedule_selector(VoidPlayLayer::updateHud), 0.2f);
        this->schedule(schedule_selector(VoidPlayLayer::updateAutoClick), 0.05f);
        updateHud(0.f);
        return true;
    }

    // 0 = LEGIT (зелёный), 1 = CHEATED в этой попытке (оранжевый), 2 = читы включены (красный)
    void updateIndicator() {
        auto f = m_fields.self();
        if (!f->indicator) return;
        bool show = getBool("cheat-indicator");
        f->indicator->setVisible(show);
        if (!show) return;

        int state = cheatsActive() ? 2 : (f->cheated ? 1 : 0);
        int corner = static_cast<int>(Mod::get()->getSettingValue<int64_t>("indicator-pos"));
        bool right = (corner == 1 || corner == 3);
        bool top = (corner >= 2);

        auto win = CCDirector::get()->getWinSize();
        float x = right ? win.width - 10.f : 10.f;
        float y = top ? win.height - 10.f : 10.f;
        // слева сверху уже стоит HUD-текст, поэтому сдвигаем индикатор под кнопку паузы / вниз
        if (top && right) y -= 22.f;
        f->indicator->setPosition({ x, y });

        f->indicatorText->setAnchorPoint({ right ? 1.f : 0.f, 0.5f });
        f->indicatorText->setPosition({ right ? -9.f : 9.f, 0.5f });

        if (state == f->indicatorState) return;
        f->indicatorState = state;

        ccColor3B colors[] = { { 60, 220, 100 }, { 255, 160, 40 }, { 255, 50, 60 } };
        char const* names[] = { "LEGIT", "CHEATED", "CHEATS ON" };
        auto c = colors[state];

        f->indicatorDot->clear();
        f->indicatorDot->drawDot({ 0, 0 }, 7.f, theme::f4(c, 45));
        f->indicatorDot->drawDot({ 0, 0 }, 4.5f, theme::f4(c, 255));
        f->indicatorDot->drawDot({ -1.2f, 1.2f }, 1.5f, theme::c4(255, 255, 255, 140));

        f->indicatorText->setString(names[state]);
        f->indicatorText->setColor(c);

        // короткий "пульс" при смене состояния
        f->indicatorDot->stopAllActions();
        f->indicatorDot->setScale(1.6f);
        f->indicatorDot->runAction(CCEaseBackOut::create(CCScaleTo::create(0.25f, 1.f)));
    }

    void updateHud(float) {
        auto f = m_fields.self();
        updateIndicator();
        if (!f->hud) return;
        std::string t;

        if (getBool("show-status")) {
            if (getBool("noclip")) t += fmt::format("Noclip ({})\n", f->noclipHits);
            if (getSpeed() != 1.f) t += fmt::format("Speed x{:.2f}\n", getSpeed());
            if (getBool("jump-hack")) t += "Jump Hack\n";
            if (getBool("hitboxes")) t += "Hitboxes\n";
            if (f->cheated && getBool("safe-mode")) t += "Safe Mode\n";
        }
        if (getBool("show-accuracy") && getBool("noclip")) {
            float acc = f->totalFrames > 0
                ? 100.f * (1.f - static_cast<float>(f->deadFrames) / f->totalFrames) : 100.f;
            t += fmt::format("Accuracy {:.2f}%\n", acc);
        }
        if (getBool("show-best")) {
            if (f->lastDeath >= 0.f)
                t += fmt::format("Best {:.0f}%  Last {:.0f}%\n", f->bestRun, f->lastDeath);
            else
                t += fmt::format("Best {:.0f}%\n", f->bestRun);
        }
        if (getBool("show-level") && m_level) {
            std::string name = m_level->m_levelName;
            int id = m_level->m_levelID.value();
            t += id > 0 ? fmt::format("{} ({})\n", name, id) : fmt::format("{}\n", name);
        }
        if (getBool("show-fps")) {
            float dt = CCDirector::get()->getDeltaTime();
            t += fmt::format("FPS {}\n", dt > 0 ? static_cast<int>(1.f / dt + 0.5f) : 0);
        }
        if (getBool("show-cps")) t += fmt::format("CPS {}\n", currentCPS());
        if (getBool("show-attempts")) t += fmt::format("Attempts {}\n", f->sessionAttempts);
        if (getBool("show-session")) {
            auto s = std::chrono::duration_cast<std::chrono::seconds>(Clock::now() - f->sessionStart).count();
            t += fmt::format("Session {:02}:{:02}:{:02}\n", s / 3600, (s / 60) % 60, s % 60);
        }
        if (getBool("show-clock")) {
            std::time_t now = std::time(nullptr);
            std::tm tm = *std::localtime(&now);
            t += fmt::format("{:02}:{:02}\n", tm.tm_hour, tm.tm_min);
        }

        f->hud->setString(t.c_str());
        f->hud->setVisible(!t.empty());
        ccColor3B hudColor = getBool("theme-hud") ? theme::textAccent() : ccColor3B{ 255, 255, 255 };
        if (getBool("rainbow-hud")) hudColor = hsv(rainbowHue(90.f), 0.55f, 1.f);
        f->hud->setColor(hudColor);
    }

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        // Античит-шип игры всегда пропускаем через оригинал
        if (getBool("noclip") && obj != m_anticheatSpike) {
            m_fields->cheated = true;
            m_fields->noclipHits++;
            m_fields->hitThisFrame = true;
            if (m_fields->indicatorState != 2) updateIndicator();
            if (getBool("noclip-flash") && m_fields->flash) {
                m_fields->flash->stopAllActions();
                m_fields->flash->setOpacity(80);
                m_fields->flash->runAction(CCFadeTo::create(0.3f, 0));
            }
            return;
        }
        if (obj != m_anticheatSpike) {
            float pct = this->getCurrentPercent();
            m_fields->lastDeath = pct;
            m_fields->bestRun = std::max(m_fields->bestRun, pct);
        }
        PlayLayer::destroyPlayer(player, obj);
    }

    // Layout: декорации прячутся при загрузке уровня (переключение вступает в силу после перезахода)
    void addObject(GameObject* obj) {
        PlayLayer::addObject(obj);
        if (obj && getBool("layout-mode") && obj->m_objectType == GameObjectType::Decoration) {
            obj->m_isHide = true;
        }
    }

    // Трейлы и частицы игрока
    void applyEffects() {
        bool noTrail = getBool("no-trail");
        bool noWave = getBool("no-wave-trail");
        bool noGhost = getBool("no-ghost");
        bool noParticles = getBool("no-particles");

        for (auto p : { m_player1, m_player2 }) {
            if (!p) continue;
            if (noTrail && p->m_regularTrail) p->m_regularTrail->setVisible(false);
            if (noWave && p->m_waveTrail) p->m_waveTrail->setVisible(false);
            if (noGhost && p->m_ghostTrail) p->m_ghostTrail->setVisible(false);
            if (noParticles) {
                CCNode* parts[] = {
                    p->m_playerGroundParticles, p->m_trailingParticles,
                    p->m_shipClickParticles, p->m_vehicleGroundParticles,
                    p->m_ufoClickParticles, p->m_robotBurstParticles,
                    p->m_dashParticles,
                };
                for (auto n : parts) if (n) n->setVisible(false);
            }
        }

        if (getBool("layout-mode") && getBool("layout-bg") && m_background) {
            m_background->setColor({ 28, 28, 36 });
        }
    }

    // Auto Clicker: 10 нажатий в секунду (0.05 с нажато, 0.05 с отпущено)
    void updateAutoClick(float) {
        auto f = m_fields.self();
        auto scene = CCDirector::get()->getRunningScene();
        bool paused = scene && scene->getChildByType<PauseLayer>(0);
        if (!getBool("auto-clicker") || paused) {
            if (f->autoDown) { this->handleButton(false, 1, true); f->autoDown = false; }
            return;
        }
        f->autoDown = !f->autoDown;
        this->handleButton(f->autoDown, 1, true);
    }

    void applyHides() {
        auto f = m_fields.self();

        // невидимая иконка
        if (getBool("hide-icon")) {
            if (!f->hidIcon) f->p2WasVisible = m_player2 && m_player2->isVisible();
            f->hidIcon = true;
            if (m_player1) m_player1->setVisible(false);
            if (m_player2) m_player2->setVisible(false);
        } else if (f->hidIcon) {
            f->hidIcon = false;
            if (m_player1) m_player1->setVisible(true);
            if (m_player2) m_player2->setVisible(f->p2WasVisible);
        }

        // земля и потолок: запоминаем видимость, чтобы вернуть как было
        if (getBool("hide-ground")) {
            if (!f->hidGround) {
                f->hidGround = true;
                f->ground1WasVisible = m_groundLayer && m_groundLayer->isVisible();
                f->ground2WasVisible = m_groundLayer2 && m_groundLayer2->isVisible();
            }
            if (m_groundLayer) m_groundLayer->setVisible(false);
            if (m_groundLayer2) m_groundLayer2->setVisible(false);
        } else if (f->hidGround) {
            f->hidGround = false;
            if (m_groundLayer) m_groundLayer->setVisible(f->ground1WasVisible);
            if (m_groundLayer2) m_groundLayer2->setVisible(f->ground2WasVisible);
        }

        // интерфейс уровня (кнопка паузы и т.п.)
        if (m_uiLayer) m_uiLayer->setVisible(!getBool("hide-ui"));
    }

    void applyRainbow() {
        auto f = m_fields.self();
        bool icon = getBool("rainbow-icon");
        bool trail = getBool("rainbow-trail");

        if (!icon && !trail) {
            // вернуть родные цвета игрока после выключения
            if (f->recolored) {
                f->recolored = false;
                auto gm = GameManager::get();
                auto c1 = gm->colorForIdx(gm->getPlayerColor());
                auto c2 = gm->colorForIdx(gm->getPlayerColor2());
                for (auto p : { m_player1, m_player2 }) {
                    if (!p) continue;
                    p->setColor(c1);
                    p->setSecondColor(c2);
                    if (p->m_regularTrail) p->m_regularTrail->setColor(c1);
                }
            }
            return;
        }

        f->recolored = true;
        float h = rainbowHue();
        auto main = hsv(h);
        auto second = hsv(h + 180.f);
        for (auto p : { m_player1, m_player2 }) {
            if (!p) continue;
            if (icon) {
                p->setColor(main);
                p->setSecondColor(second);
            }
            if (trail && p->m_regularTrail) p->m_regularTrail->setColor(main);
        }
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto f = m_fields.self();

        // noclip accuracy
        if (getBool("noclip")) {
            f->totalFrames++;
            if (f->hitThisFrame) f->deadFrames++;
        }
        f->hitThisFrame = false;

        if (m_attemptLabel) m_attemptLabel->setVisible(!getBool("hide-attempts"));
        if (m_progressBar) m_progressBar->setVisible(!getBool("hide-progress"));
        if (m_percentageLabel && getBool("hide-progress")) m_percentageLabel->setVisible(false);

        applyRainbow();
        applyEffects();
        applyHides();

        // hitboxes
        if (m_debugDrawNode) {
            if (getBool("hitboxes")) {
                f->forcedHitboxes = true;
                m_isDebugDrawEnabled = true;
                m_debugDrawNode->setVisible(true);
                this->updateDebugDraw();
            } else if (f->forcedHitboxes) {
                f->forcedHitboxes = false;
                m_isDebugDrawEnabled = false;
                m_debugDrawNode->clear();
                m_debugDrawNode->setVisible(false);
            }
        }
    }

    void updateProgressbar() {
        PlayLayer::updateProgressbar();
        if (getBool("accurate-percent") && m_percentageLabel && !m_isPlatformer) {
            m_percentageLabel->setString(fmt::format("{:.2f}%", this->getCurrentPercent()).c_str());
        }
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        auto f = m_fields.self();
        f->cheated = cheatsActive();
        f->noclipHits = 0;
        f->totalFrames = 0;
        f->deadFrames = 0;
        f->sessionAttempts++;
    }

    void levelComplete() {
        m_fields->bestRun = 100.f;
        if (cheatsActive()) m_fields->cheated = true;
        // Safe mode: завершаем как тестовый прогон, прогресс не сохраняется
        if (m_fields->cheated && getBool("safe-mode")) {
            bool old = m_isTestMode;
            m_isTestMode = true;
            PlayLayer::levelComplete();
            m_isTestMode = old;
            return;
        }
        PlayLayer::levelComplete();
    }
};

// ================= Кнопки открытия меню =================
static void addLauncher(CCNode* parent, CCObject* target, SEL_MenuHandler sel, CCPoint pos) {
    auto btn = CCMenuItemSpriteExtra::create(VoidMenu::createLauncherSprite(), target, sel);
    auto menu = CCMenu::create();
    menu->setID("void-launcher"_spr);
    menu->setPosition(pos);
    menu->addChild(btn);
    parent->addChild(menu, 100);
}

class $modify(VoidMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto win = CCDirector::get()->getWinSize();
        fps::apply();
        this->addChild(Snowfall::create(win, 90, "snowfall"), 50);
        if (getBool("hide-launcher")) return true;   // меню всё равно открывается по Tab и из паузы
        addLauncher(this, this, menu_selector(VoidMenuLayer::onVoid), { 26.f, win.height / 2 - 30.f });
        return true;
    }
    void onVoid(CCObject*) { VoidMenu::toggle(); }
};

class $modify(VoidPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto win = CCDirector::get()->getWinSize();
        addLauncher(this, this, menu_selector(VoidPauseLayer::onVoid), { 26.f, win.height / 2 });
    }
    void onVoid(CCObject*) { VoidMenu::toggle(); }
};

// ================= Горячие клавиши (ПК) =================
#ifndef GEODE_IS_MOBILE
class $modify(VoidKeys, CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes key, bool down, bool repeat) {
        if (down && !repeat) {
            if (key == KEY_Tab) {
                VoidMenu::toggle();
                return true;
            }
#ifndef GEODE_IS_WINDOWS
            // macOS: правый Shift приходит обычным событием клавиатуры
            if (key == KEY_RightShift) {
                VoidMenu::toggle();
                return true;
            }
#endif
            if (key == KEY_R && getBool("quick-restart")) {
                auto pl = PlayLayer::get();
                auto scene = CCDirector::get()->getRunningScene();
                bool paused = scene && scene->getChildByType<PauseLayer>(0);
                bool menuOpen = scene && scene->getChildByID("void-menu"_spr);
                if (pl && !paused && !menuOpen) {
                    pl->resetLevelFromStart();
                    return true;
                }
            }
        }
        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, repeat);
    }
};
#endif
