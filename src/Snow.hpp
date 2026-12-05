#pragma once
#include "Theme.hpp"
#include <cstdlib>

// Простой снегопад: белые точки падают внутри заданной области и покачиваются.
class Snowfall : public CCNode {
protected:
    struct Flake { float x, y, r, speed, drift, phase; };
    std::vector<Flake> m_flakes;
    CCDrawNode* m_draw = nullptr;
    CCSize m_area;
    char const* m_settingKey = nullptr;   // если задан, снег виден только при включённой настройке
    float m_time = 0.f;

    static float rnd(float a, float b) {
        return a + (b - a) * (static_cast<float>(std::rand()) / RAND_MAX);
    }

    bool init(CCSize area, int count, char const* settingKey) {
        if (!CCNode::init()) return false;
        m_area = area;
        m_settingKey = settingKey;
        this->setContentSize(area);
        m_draw = CCDrawNode::create();
        this->addChild(m_draw);
        for (int i = 0; i < count; i++) {
            m_flakes.push_back({ rnd(0, area.width), rnd(0, area.height),
                                 rnd(0.8f, 2.2f), rnd(14.f, 38.f),
                                 rnd(4.f, 12.f), rnd(0.f, 6.28f) });
        }
        this->scheduleUpdate();
        return true;
    }

public:
    static Snowfall* create(CCSize area, int count, char const* settingKey = nullptr) {
        auto ret = new Snowfall();
        if (ret->init(area, count, settingKey)) { ret->autorelease(); return ret; }
        delete ret;
        return nullptr;
    }

    void update(float dt) override {
        bool show = !m_settingKey || getBool(m_settingKey);
        this->setVisible(show);
        if (!show) return;

        m_time += dt;
        m_draw->clear();
        for (auto& f : m_flakes) {
            f.y -= f.speed * dt;
            if (f.y < -4.f) {
                f.y = m_area.height + 4.f;
                f.x = rnd(0, m_area.width);
            }
            float x = f.x + std::sin(m_time * 1.3f + f.phase) * f.drift;
            if (x < 2.f || x > m_area.width - 2.f) continue;
            m_draw->drawDot({ x, f.y }, f.r, theme::c4(255, 255, 255, 170 + (int)(f.r * 30)));
        }
    }
};
