#pragma once
#include "Theme.hpp"

class VoidMenu : public CCLayerColor {
protected:
    CCNode* m_panel = nullptr;
    CCNode* m_tabsNode = nullptr;
    CCNode* m_contentNode = nullptr;
    int m_tab = 0;
    bool m_closing = false;
    CCSize m_size { 380.f, 285.f };

    bool init() override;
    void onEnter() override;
    void registerWithTouchDispatcher() override;
    bool ccTouchBegan(CCTouch*, CCEvent*) override;
    void keyBackClicked() override;

    void buildFrame();
    void buildTabs();
    void buildContent();
    void addToggle(CCMenu* menu, CCPoint pos, char const* key, char const* title, char const* hint);
    void addSpeedRow(CCNode* parent, CCMenu* menu, float y);
    CCMenuItemSpriteExtra* makeSmallButton(char const* text, int tag, SEL_MenuHandler sel);
    void addThemeCard(CCMenu* menu, CCPoint pos, int idx);
    void addFpsRow(CCNode* parent, CCMenu* menu, float y);
    void onFps(CCObject*);
    void addCornerCard(CCMenu* menu, CCPoint pos);
    void onCorner(CCObject*);
    void rebuildAll();
    void requestRebuild();
    void doRebuild(float);
    void onTheme(CCObject*);

    void onTab(CCObject*);
    void onToggle(CCObject*);
    void onSpeed(CCObject*);
    void onClose(CCObject*);

public:
    static VoidMenu* create();
    static void toggle();
    static CCNode* createLauncherSprite();
};
