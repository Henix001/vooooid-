#pragma once
#include "Theme.hpp"

// FPS unlock: меняем интервал кадра у CCDirector.
// Исходный интервал игры запоминаем, чтобы вернуть его при выключении.
namespace fps {
    inline double& originalInterval() {
        static double v = 0.0;
        return v;
    }

    inline int target() {
        auto v = Mod::get()->getSettingValue<int64_t>("fps-value");
        return static_cast<int>(std::clamp<int64_t>(v, 30, 1000));
    }

    inline void setTarget(int v) {
        Mod::get()->setSettingValue<int64_t>("fps-value", std::clamp(v, 30, 1000));
    }

    inline void apply() {
        auto dir = CCDirector::get();
        if (!dir) return;
        auto& orig = originalInterval();

        if (getBool("fps-unlock")) {
            if (orig <= 0.0) orig = dir->getAnimationInterval();
            dir->setAnimationInterval(1.0 / target());
        } else if (orig > 0.0) {
            dir->setAnimationInterval(orig);
            orig = 0.0;
        }
    }
}
