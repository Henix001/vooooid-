#include "VoidMenu.hpp"
#include "Fps.hpp"
#include "Snow.hpp"

// Шрифты GD не содержат кириллицу, поэтому текст в игре на английском.

VoidMenu* VoidMenu::create() {
    auto ret = new VoidMenu();
    if (ret->init()) { ret->autorelease(); return ret; }
    delete ret;
    return nullptr;
}

void VoidMenu::toggle() {
    auto scene = CCDirector::get()->getRunningScene();
    if (!scene) return;
    if (auto existing = scene->getChildByID("void-menu"_spr)) {
        static_cast<VoidMenu*>(existing)->onClose(nullptr);
        return;
    }
    auto menu = VoidMenu::create();
    menu->setID("void-menu"_spr);
    scene->addChild(menu, 10000);
}

bool VoidMenu::init() {
    if (!CCLayerColor::initWithColor({ 0, 0, 0, 0 })) return false;
    this->runAction(CCFadeTo::create(0.15f, 170));
    this->setTouchEnabled(true);
    this->setKeypadEnabled(true);

    auto win = CCDirector::get()->getWinSize();
    m_panel = CCNode::create();
    m_panel->setContentSize(m_size);
    m_panel->setAnchorPoint({ 0.5f, 0.5f });
    m_panel->setPosition(win / 2);
    this->addChild(m_panel);

    buildFrame();
    buildTabs();
    buildContent();

    m_panel->setScale(0.75f);
    m_panel->runAction(CCEaseBackOut::create(CCScaleTo::create(0.25f, 1.f)));
    return true;
}

void VoidMenu::onEnter() {
    CCLayerColor::onEnter();
    handleTouchPriority(this);
}

void VoidMenu::registerWithTouchDispatcher() {
    CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, -500, true);
}

bool VoidMenu::ccTouchBegan(CCTouch*, CCEvent*) { return true; }

void VoidMenu::keyBackClicked() { onClose(nullptr); }

void VoidMenu::onClose(CCObject*) {
    if (m_closing) return;
    m_closing = true;
    this->setKeypadEnabled(false);
    this->setTouchEnabled(false);
    this->runAction(CCFadeTo::create(0.12f, 0));
    m_panel->runAction(CCSequence::create(
        CCEaseIn::create(CCScaleTo::create(0.12f, 0.8f), 2.f),
        CCCallFunc::create(this, callfunc_selector(CCNode::removeFromParent)),
        nullptr
    ));
}

// ---------- рамка, заголовок ----------
void VoidMenu::buildFrame() {
    auto dn = CCDrawNode::create();
    m_panel->addChild(dn, -1);

    CCRect full { 0, 0, m_size.width, m_size.height };
    theme::glow(dn, full, 14.f);
    theme::roundRect(dn, full, 14.f, theme::panelBg(), 1.2f, theme::accent());

    // акцентная линия под заголовком
    dn->drawSegment({ 20, m_size.height - 34 }, { m_size.width - 20, m_size.height - 34 },
                    0.6f, theme::f4(theme::cur().accent, 160));

    if (theme::cur().festive) {
        // гирлянда: провисающий провод с разноцветными лампочками вдоль верхней кромки
        ccColor3B bulbs[] = { { 255, 60, 60 }, { 60, 220, 90 }, { 255, 210, 80 }, { 80, 160, 255 } };
        float top = m_size.height - 2.f;
        int n = 22;
        CCPoint prev;
        for (int i = 0; i <= n; i++) {
            float x = 16.f + (m_size.width - 32.f) * i / n;
            float sag = std::sin((i % 4) / 4.f * 3.14159f) * 5.f;
            CCPoint p { x, top - sag };
            if (i > 0) dn->drawSegment(prev, p, 0.5f, theme::c4(40, 70, 40));
            if (i % 2 == 1) {
                dn->drawDot({ x, p.y - 3.f }, 4.5f, theme::f4(bulbs[(i / 2) % 4], 60));
                dn->drawDot({ x, p.y - 3.f }, 2.4f, theme::f4(bulbs[(i / 2) % 4]));
            }
            prev = p;
        }

        // снег внутри панели, под кнопками
        auto snow = Snowfall::create({ m_size.width - 16.f, m_size.height - 12.f }, 45);
        snow->setPosition({ 8.f, 6.f });
        m_panel->addChild(snow, 0);
    }

    auto title = CCLabelBMFont::create("VOID MENU", "bigFont.fnt");
    title->setScale(0.55f);
    title->setColor(theme::textAccent());
    title->setAnchorPoint({ 0.f, 0.5f });
    title->setPosition({ 20, m_size.height - 18 });
    m_panel->addChild(title);

    auto sub = CCLabelBMFont::create("v1.7  |  RShift / Tab", "chatFont.fnt");
    sub->setScale(0.5f);
    sub->setColor(theme::textDim());
    sub->setAnchorPoint({ 0.f, 0.5f });
    sub->setPosition({ 20 + title->getScaledContentSize().width + 10, m_size.height - 19 });
    m_panel->addChild(sub);

    // кнопка закрытия
    auto closeNode = CCNode::create();
    closeNode->setContentSize({ 22, 22 });
    auto cdn = CCDrawNode::create();
    theme::roundRect(cdn, { 0, 0, 22, 22 }, 11.f, theme::rowBg(), 1.f, theme::accent());
    closeNode->addChild(cdn);
    auto x = CCLabelBMFont::create("X", "bigFont.fnt");
    x->setScale(0.4f);
    x->setColor(theme::textAccent());
    x->setPosition({ 11, 11.5f });
    closeNode->addChild(x);

    auto closeBtn = CCMenuItemSpriteExtra::create(closeNode, this, menu_selector(VoidMenu::onClose));
    auto closeMenu = CCMenu::create();
    closeMenu->setPosition({ 0, 0 });
    closeMenu->addChild(closeBtn);
    closeBtn->setPosition({ m_size.width - 22, m_size.height - 18 });
    m_panel->addChild(closeMenu);
}

// ---------- вкладки ----------
void VoidMenu::buildTabs() {
    if (m_tabsNode) m_tabsNode->removeFromParent();
    m_tabsNode = CCNode::create();
    m_panel->addChild(m_tabsNode);

    auto menu = CCMenu::create();
    menu->setPosition({ 0, 0 });
    m_tabsNode->addChild(menu);

    char const* names[] = { "PLAYER", "VISUAL", "FX", "HUD", "MISC", "THEME" };
    constexpr float tw = 54.f;
    for (int i = 0; i < 6; i++) {
        bool sel = (i == m_tab);
        auto node = CCNode::create();
        node->setContentSize({ tw, 22 });
        auto dn = CCDrawNode::create();
        theme::roundRect(dn, { 0, 0, tw, 22 }, 11.f,
                         sel ? theme::accent() : theme::rowBg(),
                         1.f, sel ? theme::accentHi() : theme::borderDim());
        node->addChild(dn);

        auto lbl = CCLabelBMFont::create(names[i], "bigFont.fnt");
        lbl->setScale(0.35f);
        lbl->setColor(sel ? ccColor3B{ 255, 255, 255 } : theme::textDim());
        lbl->setPosition({ tw / 2, 11.5f });
        node->addChild(lbl);

        auto btn = CCMenuItemSpriteExtra::create(node, this, menu_selector(VoidMenu::onTab));
        btn->setTag(i);
        btn->setPosition({ m_size.width / 2 + (i - 2.5f) * 59.f, m_size.height - 52 });
        menu->addChild(btn);
    }
}

void VoidMenu::onTab(CCObject* sender) {
    m_tab = static_cast<CCNode*>(sender)->getTag();
    requestRebuild();
}

// ---------- содержимое ----------
void VoidMenu::addToggle(CCMenu* menu, CCPoint pos, char const* key, char const* title, char const* hint) {
    constexpr float w = 170.f, h = 30.f;
    bool on = getBool(key);

    auto node = CCNode::create();
    node->setContentSize({ w, h });

    auto dn = CCDrawNode::create();
    theme::roundRect(dn, { 0, 0, w, h }, 8.f,
                     on ? theme::rowOn() : theme::rowBg(),
                     1.f, on ? theme::accent() : theme::borderDim());
    // переключатель
    CCRect sw { w - 44, 7, 34, 16 };
    theme::roundRect(dn, sw, 8.f, on ? theme::accentHi() : theme::knobOff());
    dn->drawDot({ on ? sw.getMaxX() - 8 : sw.getMinX() + 8, sw.getMidY() }, 6.f,
                on ? theme::white() : theme::f4(theme::textDim()));
    node->addChild(dn);

    auto lbl = CCLabelBMFont::create(title, "bigFont.fnt");
    lbl->setAnchorPoint({ 0.f, 0.5f });
    lbl->limitLabelWidth(112.f, 0.33f, 0.1f);
    lbl->setPosition({ 10, 20 });
    node->addChild(lbl);

    auto hl = CCLabelBMFont::create(hint, "chatFont.fnt");
    hl->setAnchorPoint({ 0.f, 0.5f });
    hl->setScale(0.45f);
    hl->setColor(on ? theme::textAccent() : theme::textDim());
    hl->setPosition({ 10, 8.5f });
    node->addChild(hl);

    auto btn = CCMenuItemSpriteExtra::create(node, this, menu_selector(VoidMenu::onToggle));
    btn->setID(key);
    btn->m_scaleMultiplier = 1.04f;
    btn->setPosition(pos);
    menu->addChild(btn);
}

void VoidMenu::onToggle(CCObject* sender) {
    auto id = static_cast<CCNode*>(sender)->getID();
    setBool(id.c_str(), !getBool(id.c_str()));
    requestRebuild();
}

CCMenuItemSpriteExtra* VoidMenu::makeSmallButton(char const* text, int tag, SEL_MenuHandler sel) {
    auto node = CCNode::create();
    node->setContentSize({ 30, 22 });
    auto dn = CCDrawNode::create();
    theme::roundRect(dn, { 0, 0, 30, 22 }, 7.f, theme::rowOn(), 1.f, theme::accent());
    node->addChild(dn);
    auto lbl = CCLabelBMFont::create(text, "bigFont.fnt");
    lbl->setScale(0.38f);
    lbl->setPosition({ 15, 11.5f });
    node->addChild(lbl);
    auto btn = CCMenuItemSpriteExtra::create(node, this, sel);
    btn->setTag(tag);
    return btn;
}

void VoidMenu::addSpeedRow(CCNode* parent, CCMenu* menu, float y) {
    constexpr float w = 350.f, h = 30.f;
    float x0 = (m_size.width - w) / 2;

    auto dn = CCDrawNode::create();
    theme::roundRect(dn, { x0, y - h / 2, w, h }, 8.f, theme::rowBg(), 1.f, theme::borderDim());
    parent->addChild(dn);

    auto speed = Mod::get()->getSettingValue<double>("speed");
    auto lbl = CCLabelBMFont::create(fmt::format("SPEED  x{:.2f}", speed).c_str(), "bigFont.fnt");
    lbl->setScale(0.38f);
    lbl->setColor(getBool("speedhack") ? theme::textAccent() : theme::textDim());
    lbl->setAnchorPoint({ 0.f, 0.5f });
    lbl->setPosition({ x0 + 12, y + 1 });
    parent->addChild(lbl);

    char const* texts[] = { "-", "+", "1x", "2x" };
    for (int i = 0; i < 4; i++) {
        auto b = makeSmallButton(texts[i], i, menu_selector(VoidMenu::onSpeed));
        b->setPosition({ x0 + w - 150 + i * 36.f, y });
        menu->addChild(b);
    }
}

void VoidMenu::onSpeed(CCObject* sender) {
    double s = Mod::get()->getSettingValue<double>("speed");
    switch (static_cast<CCNode*>(sender)->getTag()) {
        case 0: s -= 0.1; break;
        case 1: s += 0.1; break;
        case 2: s = 1.0; break;
        case 3: s = 2.0; break;
    }
    s = std::clamp(std::round(s * 100.0) / 100.0, 0.1, 5.0);
    Mod::get()->setSettingValue<double>("speed", s);
    requestRebuild();
}

void VoidMenu::buildContent() {
    if (m_contentNode) m_contentNode->removeFromParent();
    m_contentNode = CCNode::create();
    m_panel->addChild(m_contentNode);

    auto menu = CCMenu::create();
    menu->setPosition({ 0, 0 });
    m_contentNode->addChild(menu, 1);

    float cL = 100.f, cR = 280.f;
    float r[] = { 200.f, 166.f, 132.f, 98.f, 64.f, 30.f };

    switch (m_tab) {
        case 0: // PLAYER
            addToggle(menu, { cL, r[0] }, "noclip",          "Noclip",       "Ignore deaths");
            addToggle(menu, { cR, r[0] }, "noclip-flash",    "Noclip Flash", "Red flash on hit");
            addToggle(menu, { cL, r[1] }, "speedhack",       "Speedhack",    "Change game speed");
            addToggle(menu, { cR, r[1] }, "safe-mode",       "Safe Mode",    "Block progress saving");
            addToggle(menu, { cL, r[2] }, "no-death-effect", "No Death FX",  "Hide explosion");
            addToggle(menu, { cR, r[2] }, "jump-hack",       "Jump Hack",    "Jump in mid-air");
            addSpeedRow(m_contentNode, menu, r[3]);
            addToggle(menu, { cL, r[4] }, "auto-clicker",  "Auto Clicker",  "10 clicks per second");
            addToggle(menu, { cR, r[4] }, "speed-audio",   "Speed Audio",   "Music follows speed");
            break;
        case 1: // VISUAL
            addToggle(menu, { cL, r[0] }, "hitboxes",         "Hitboxes",       "Show collision boxes");
            addToggle(menu, { cR, r[0] }, "rainbow-icon",     "Rainbow Icon",   "Cycling player colors");
            addToggle(menu, { cL, r[1] }, "rainbow-trail",    "Rainbow Trail",  "Cycling trail color");
            addToggle(menu, { cR, r[1] }, "no-shake",         "No Shake",       "Disable camera shake");
            addToggle(menu, { cL, r[2] }, "no-mirror",        "No Mirror",      "Ignore mirror portals");
            addToggle(menu, { cR, r[2] }, "accurate-percent", "Accurate %",     "Percent with decimals");
            addToggle(menu, { cL, r[3] }, "hide-progress",    "Hide Progress",  "Hide progress bar");
            addToggle(menu, { cR, r[3] }, "hide-attempts",    "Hide Attempts",  "Hide attempt text");
            addToggle(menu, { cL, r[4] }, "hide-icon",        "Hide Icon",      "Invisible player");
            addToggle(menu, { cR, r[4] }, "hide-ground",      "Hide Ground",    "Remove ground & ceiling");
            addToggle(menu, { cL, r[5] }, "hide-ui",          "Hide UI",        "Clean view (PC)");
            break;
        case 2: // FX
            addToggle(menu, { cL, r[0] }, "no-trail",      "No Trail",      "Hide icon trail");
            addToggle(menu, { cR, r[0] }, "no-wave-trail", "No Wave Trail", "Hide wave line");
            addToggle(menu, { cL, r[1] }, "no-ghost",      "No Ghost",      "Hide afterimages");
            addToggle(menu, { cR, r[1] }, "no-particles",  "No Particles",  "Player particles");
            addToggle(menu, { cL, r[2] }, "layout-mode",   "Layout Mode",   "Hide deco, flat colors");
            addToggle(menu, { cR, r[2] }, "layout-bg",     "Layout BG",     "Dark background");
            break;
        case 3: // HUD
            addToggle(menu, { cL, r[0] }, "show-status",   "Indicator",     "Active cheats label");
            addToggle(menu, { cR, r[0] }, "show-fps",      "FPS Counter",   "Frames per second");
            addToggle(menu, { cL, r[1] }, "show-cps",      "CPS Counter",   "Clicks per second");
            addToggle(menu, { cR, r[1] }, "show-accuracy", "Noclip Acc.",   "% of frames alive");
            addToggle(menu, { cL, r[2] }, "show-attempts", "Attempts",      "Session attempts");
            addToggle(menu, { cR, r[2] }, "show-session",  "Session Time",  "Time on this level");
            addToggle(menu, { cL, r[3] }, "show-clock",    "Clock",         "Real time");
            addToggle(menu, { cR, r[3] }, "rainbow-hud",   "Rainbow HUD",   "Cycling HUD color");
            addToggle(menu, { cL, r[4] }, "cheat-indicator", "Cheat Dot",   "Green / orange / red");
            addCornerCard(menu, { cR, r[4] });
            addToggle(menu, { cL, r[5] }, "show-best",     "Best Run",      "Best & last death %");
            addToggle(menu, { cR, r[5] }, "show-level",    "Level Info",    "Level name & ID");
            break;
        case 4: // MISC
            addToggle(menu, { cL, r[0] }, "unlock-icons",   "Unlock Icons",   "Icons, colors, trails");
            addToggle(menu, { cR, r[0] }, "practice-music", "Practice Music", "Real song in practice");
            addToggle(menu, { cL, r[1] }, "quick-restart",  "R to Restart",   "Restart level (PC)");
            addToggle(menu, { cR, r[1] }, "hide-launcher",  "Hide Button",    "Hide V in main menu");
            addToggle(menu, { cL, r[2] }, "fps-unlock",     "FPS Unlock",     "Remove 60 FPS cap");
            addFpsRow(m_contentNode, menu, r[3]);
            break;
        case 5: // THEME
            {
                float cols[] = { 72.f, 190.f, 308.f };
                for (int i = 0; i < theme::COUNT; i++) {
                    addThemeCard(menu, { cols[i % 3], r[i / 3] }, i);
                }
            }
            addToggle(menu, { cL, r[3] }, "menu-glow", "Glow",      "Soft glow around menu");
            addToggle(menu, { cR, r[3] }, "theme-hud", "Theme HUD", "HUD uses theme color");
            addToggle(menu, { cL, r[4] }, "snowfall",  "Snowfall",  "Snow in menus & levels");
            break;
    }
}

// ---------- угол чит-индикатора ----------
void VoidMenu::addCornerCard(CCMenu* menu, CCPoint pos) {
    constexpr float w = 170.f, h = 30.f;
    int corner = static_cast<int>(Mod::get()->getSettingValue<int64_t>("indicator-pos"));
    char const* names[] = { "BOTTOM LEFT", "BOTTOM RIGHT", "TOP LEFT", "TOP RIGHT" };

    auto node = CCNode::create();
    node->setContentSize({ w, h });
    auto dn = CCDrawNode::create();
    theme::roundRect(dn, { 0, 0, w, h }, 8.f, theme::rowBg(), 1.f, theme::borderDim());

    // мини-схема экрана с отмеченным углом
    CCRect scr { w - 40, 5, 30, 20 };
    theme::roundRect(dn, scr, 3.f, theme::knobOff());
    bool right = (corner == 1 || corner == 3), top = (corner >= 2);
    dn->drawDot({ right ? scr.getMaxX() - 5 : scr.getMinX() + 5,
                  top ? scr.getMaxY() - 5 : scr.getMinY() + 5 }, 3.f, theme::accentHi());
    node->addChild(dn);

    auto lbl = CCLabelBMFont::create("Dot Corner", "bigFont.fnt");
    lbl->setAnchorPoint({ 0.f, 0.5f });
    lbl->limitLabelWidth(112.f, 0.33f, 0.1f);
    lbl->setPosition({ 10, 20 });
    node->addChild(lbl);

    auto hl = CCLabelBMFont::create(names[std::clamp(corner, 0, 3)], "chatFont.fnt");
    hl->setAnchorPoint({ 0.f, 0.5f });
    hl->setScale(0.45f);
    hl->setColor(theme::textAccent());
    hl->setPosition({ 10, 8.5f });
    node->addChild(hl);

    auto btn = CCMenuItemSpriteExtra::create(node, this, menu_selector(VoidMenu::onCorner));
    btn->m_scaleMultiplier = 1.04f;
    btn->setPosition(pos);
    menu->addChild(btn);
}

void VoidMenu::onCorner(CCObject*) {
    auto c = Mod::get()->getSettingValue<int64_t>("indicator-pos");
    Mod::get()->setSettingValue<int64_t>("indicator-pos", (c + 1) % 4);
    requestRebuild();
}

// ---------- FPS ----------
void VoidMenu::addFpsRow(CCNode* parent, CCMenu* menu, float y) {
    constexpr float w = 350.f, h = 30.f;
    float x0 = (m_size.width - w) / 2;

    auto dn = CCDrawNode::create();
    theme::roundRect(dn, { x0, y - h / 2, w, h }, 8.f, theme::rowBg(), 1.f, theme::borderDim());
    parent->addChild(dn);

    auto lbl = CCLabelBMFont::create(fmt::format("FPS  {}", fps::target()).c_str(), "bigFont.fnt");
    lbl->setScale(0.38f);
    lbl->setColor(getBool("fps-unlock") ? theme::textAccent() : theme::textDim());
    lbl->setAnchorPoint({ 0.f, 0.5f });
    lbl->setPosition({ x0 + 12, y + 1 });
    parent->addChild(lbl);

    char const* texts[] = { "-", "+", "144", "240", "360" };
    for (int i = 0; i < 5; i++) {
        auto b = makeSmallButton(texts[i], i, menu_selector(VoidMenu::onFps));
        b->setPosition({ x0 + w - 186 + i * 36.f, y });
        menu->addChild(b);
    }
}

void VoidMenu::onFps(CCObject* sender) {
    int v = fps::target();
    switch (static_cast<CCNode*>(sender)->getTag()) {
        case 0: v -= 30; break;
        case 1: v += 30; break;
        case 2: v = 144; break;
        case 3: v = 240; break;
        case 4: v = 360; break;
    }
    fps::setTarget(v);
    requestRebuild();
}

// ---------- темы ----------
void VoidMenu::addThemeCard(CCMenu* menu, CCPoint pos, int idx) {
    constexpr float w = 110.f, h = 30.f;
    auto const& t = theme::all()[idx];
    bool active = (idx == theme::index());

    auto node = CCNode::create();
    node->setContentSize({ w, h });

    // карточка рисуется цветами своей темы, это и есть превью
    auto dn = CCDrawNode::create();
    theme::roundRect(dn, { 0, 0, w, h }, 8.f, theme::rowBg(t),
                     active ? 1.8f : 1.f, active ? theme::accentHi(t) : theme::borderDim(t));
    dn->drawDot({ 13, h / 2 + 5 }, 4.5f, theme::accent(t));
    dn->drawDot({ 13, h / 2 - 5 }, 4.5f, theme::accentHi(t));
    if (active) dn->drawDot({ w - 10, h / 2 }, 3.f, theme::accentHi(t));
    if (t.festive) {
        // мини-гирлянда сверху карточки
        ccColor3B bulbs[] = { { 255, 60, 60 }, { 60, 220, 90 }, { 255, 210, 80 }, { 80, 160, 255 } };
        for (int i = 0; i < 7; i++)
            dn->drawDot({ 24 + i * 12.f, h - 4 }, 1.8f, theme::f4(bulbs[i % 4]));
    }
    node->addChild(dn);

    auto name = CCLabelBMFont::create(t.name, "bigFont.fnt");
    name->setColor(t.hi);
    name->setAnchorPoint({ 0.f, 0.5f });
    name->limitLabelWidth(70.f, 0.34f, 0.1f);
    name->setPosition({ 24, h / 2 });
    node->addChild(name);

    auto btn = CCMenuItemSpriteExtra::create(node, this, menu_selector(VoidMenu::onTheme));
    btn->setTag(idx);
    btn->m_scaleMultiplier = 1.04f;
    btn->setPosition(pos);
    menu->addChild(btn);
}

void VoidMenu::onTheme(CCObject* sender) {
    theme::setIndex(static_cast<CCNode*>(sender)->getTag());
    requestRebuild();
}

// Перестройка откладывается на следующий кадр, чтобы не удалить
// нажатую кнопку прямо во время её собственного обработчика.
void VoidMenu::requestRebuild() {
    if (m_closing) return;
    this->unschedule(schedule_selector(VoidMenu::doRebuild));
    this->scheduleOnce(schedule_selector(VoidMenu::doRebuild), 0.f);
}

void VoidMenu::doRebuild(float) {
    if (!m_closing) rebuildAll();
}

void VoidMenu::rebuildAll() {
    m_panel->removeAllChildren();
    m_tabsNode = nullptr;
    m_contentNode = nullptr;
    buildFrame();
    buildTabs();
    buildContent();
    handleTouchPriority(this, true);
}

// ---------- кнопка-лаунчер ----------
CCNode* VoidMenu::createLauncherSprite() {
    auto node = CCNode::create();
    node->setContentSize({ 34, 34 });
    auto dn = CCDrawNode::create();
    theme::glow(dn, { 0, 0, 34, 34 }, 17.f, 3);
    theme::roundRect(dn, { 0, 0, 34, 34 }, 17.f, theme::panelBg(), 1.5f, theme::accent());
    node->addChild(dn);
    auto v = CCLabelBMFont::create("V", "bigFont.fnt");
    v->setScale(0.6f);
    v->setColor(theme::textAccent());
    v->setPosition({ 17, 18 });
    node->addChild(v);
    return node;
}
