#pragma once
#include <Geode/Geode.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

using namespace geode::prelude;

// ---------- настройки ----------
inline bool getBool(char const* key) {
    return Mod::get()->getSettingValue<bool>(key);
}
inline void setBool(char const* key, bool v) {
    Mod::get()->setSettingValue<bool>(key, v);
}
inline float getSpeed() {
    if (!getBool("speedhack")) return 1.f;
    return static_cast<float>(Mod::get()->getSettingValue<double>("speed"));
}
inline bool cheatsActive() {
    return getBool("noclip") || getSpeed() != 1.f || getBool("jump-hack") || getBool("auto-clicker");
}

// HSV -> RGB для радужных эффектов (h: 0..360)
inline ccColor3B hsv(float h, float s = 1.f, float v = 1.f) {
    h = std::fmod(h, 360.f); if (h < 0) h += 360.f;
    float c = v * s, x = c * (1 - std::fabs(std::fmod(h / 60.f, 2.f) - 1)), m = v - c;
    float r = 0, g = 0, b = 0;
    if (h < 60)       { r = c; g = x; }
    else if (h < 120) { r = x; g = c; }
    else if (h < 180) { g = c; b = x; }
    else if (h < 240) { g = x; b = c; }
    else if (h < 300) { r = x; b = c; }
    else              { r = c; b = x; }
    return { (GLubyte)((r + m) * 255), (GLubyte)((g + m) * 255), (GLubyte)((b + m) * 255) };
}

// ---------- темы ----------
namespace theme {
    struct Def {
        char const* name;
        ccColor3B accent;   // основной цвет: рамка, активные вкладки
        ccColor3B hi;       // светлый акцент: текст, включённые тумблеры
        ccColor3B base;     // оттенок фона панели и строк
        bool festive = false; // новогодние украшения: снег и гирлянда
    };

    inline constexpr int COUNT = 9;

    inline std::array<Def, COUNT> const& all() {
        static std::array<Def, COUNT> list = {{
            { "Void",     { 147,  51, 234 }, { 192, 132, 252 }, { 147,  51, 234 } },
            { "Crimson",  { 220,  38,  38 }, { 252, 140, 140 }, { 220,  38,  38 } },
            { "Ocean",    {  37,  99, 235 }, { 125, 180, 255 }, {  37,  99, 235 } },
            { "Toxic",    {  22, 180,  80 }, { 134, 239, 172 }, {  22, 180,  80 } },
            { "Sunset",   { 234,  88,  12 }, { 253, 186, 116 }, { 234,  88,  12 } },
            { "Sakura",   { 236,  72, 153 }, { 249, 168, 212 }, { 236,  72, 153 } },
            { "Gold",     { 202, 138,   4 }, { 253, 224,  71 }, { 202, 138,   4 } },
            { "Mono",     { 140, 140, 150 }, { 235, 235, 240 }, { 140, 140, 150 } },
            // Новый год: красный акцент, золотой текст, хвойно-зелёный фон
            { "New Year", { 214,  40,  57 }, { 255, 214, 110 }, {  20, 120,  60 }, true },
        }};
        return list;
    }

    inline int index() {
        auto i = Mod::get()->getSettingValue<int64_t>("theme");
        return static_cast<int>(std::clamp<int64_t>(i, 0, COUNT - 1));
    }
    inline void setIndex(int i) {
        Mod::get()->setSettingValue<int64_t>("theme", i);
    }
    inline Def const& cur() { return all()[index()]; }

    inline ccColor4F c4(int r, int g, int b, int a = 255) {
        return { r / 255.f, g / 255.f, b / 255.f, a / 255.f };
    }
    inline ccColor4F f4(ccColor3B c, int a = 255) { return c4(c.r, c.g, c.b, a); }

    // смешивание цвета темы с почти чёрным фоном
    inline ccColor3B shade(ccColor3B c, float k) {
        return { (GLubyte)(6 + c.r * k), (GLubyte)(5 + c.g * k), (GLubyte)(8 + c.b * k) };
    }
    inline ccColor3B blend(ccColor3B a, ccColor3B b, float t) {
        return { (GLubyte)(a.r + (b.r - a.r) * t), (GLubyte)(a.g + (b.g - a.g) * t), (GLubyte)(a.b + (b.b - a.b) * t) };
    }

    inline ccColor4F panelBg(Def const& t = cur())   { return f4(shade(t.base, 0.05f), 248); }
    inline ccColor4F rowBg(Def const& t = cur())     { return f4(shade(t.base, 0.11f)); }
    inline ccColor4F rowOn(Def const& t = cur())     { return f4(shade(t.accent, 0.42f)); }
    inline ccColor4F borderDim(Def const& t = cur()) { return f4(shade(t.base, 0.35f)); }
    inline ccColor4F knobOff(Def const& t = cur())   { return f4(shade(t.base, 0.28f)); }
    inline ccColor4F accent(Def const& t = cur())    { return f4(t.accent); }
    inline ccColor4F accentHi(Def const& t = cur())  { return f4(t.hi); }
    inline ccColor4F white()                         { return c4(255, 255, 255, 255); }
    inline ccColor4F none()                          { return c4(0, 0, 0, 0); }

    inline ccColor3B textAccent(Def const& t = cur()) { return t.hi; }
    inline ccColor3B textDim(Def const& t = cur())    { return blend({ 140, 140, 150 }, t.hi, 0.35f); }

    inline void roundRect(CCDrawNode* n, CCRect r, float rad,
                          ccColor4F fill, float bw = 0.f, ccColor4F border = none()) {
        constexpr int seg = 6;
        constexpr float half = 3.14159265f / 2.f;
        rad = std::min(rad, std::min(r.size.width, r.size.height) / 2.f);
        std::vector<CCPoint> pts;
        auto corner = [&](float cx, float cy, float a0) {
            for (int i = 0; i <= seg; i++) {
                float a = a0 + half * i / seg;
                pts.emplace_back(cx + std::cos(a) * rad, cy + std::sin(a) * rad);
            }
        };
        corner(r.getMaxX() - rad, r.getMaxY() - rad, 0.f);
        corner(r.getMinX() + rad, r.getMaxY() - rad, half);
        corner(r.getMinX() + rad, r.getMinY() + rad, half * 2);
        corner(r.getMaxX() - rad, r.getMinY() + rad, half * 3);
        n->drawPolygon(pts.data(), static_cast<unsigned>(pts.size()), fill, bw, border);
    }

    // Мягкое свечение цвета темы вокруг прямоугольника
    inline void glow(CCDrawNode* n, CCRect r, float rad, int layers = 5) {
        if (!getBool("menu-glow")) return;
        auto c = cur().accent;
        for (int i = layers; i >= 1; i--) {
            CCRect g = r;
            g.origin.x -= i * 2.5f; g.origin.y -= i * 2.5f;
            g.size.width += i * 5.f; g.size.height += i * 5.f;
            roundRect(n, g, rad + i * 2.5f, f4(c, 14));
        }
    }
}
