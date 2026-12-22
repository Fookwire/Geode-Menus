#include "MenuTheme.hpp"
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/modify/CustomListView.hpp>
#include <Geode/modify/FLAlertLayer.hpp>
#include <Geode/modify/GJCommentListLayer.hpp>
#include <Geode/modify/GJListLayer.hpp>
#include <Geode/modify/OptionsLayer.hpp>

using namespace geode::prelude;

namespace {
    constexpr ccColor3B panel{49, 40, 58};
    constexpr ccColor3B inset{26, 25, 35};
    constexpr ccColor3B search{83, 65, 109};
    constexpr ccColor3B gold{255, 214, 70};

    bool useTheme = false;

    bool enabled() {
        return useTheme;
    }

    void styleButton(ButtonSprite* button) {
        if (button && button->m_BGSprite && button->m_label) {
            button->updateBGImage("geode.loader/GE_button_05.png");
        }
    }

    void styleButtons(CCNode* menu) {
        if (!menu) return;
        for (auto item : CCArrayExt<CCNode*>(menu->getChildren())) {
            if (auto button = typeinfo_cast<CCMenuItemSpriteExtra*>(item)) {
                styleButton(typeinfo_cast<ButtonSprite*>(button->getNormalImage()));
            }
        }
    }

    void tint(CCNode* screen, char const* id, ccColor3B color) {
        if (auto bg = typeinfo_cast<CCScale9Sprite*>(screen->getChildByID(id))) {
            bg->setColor(color);
            bg->setOpacity(255);
        }
    }

    void styleFrame(CCLayerColor* list) {
        for (auto id : {"left-border", "right-border", "bottom-border", "top-border"}) {
            if (auto border = typeinfo_cast<CCSprite*>(list->getChildByID(id)))
                border->setColor({168, 147, 185});
        }
        if (auto title = typeinfo_cast<CCLabelBMFont*>(list->getChildByID("title")))
            title->setColor(gold);
    }
}

$on_mod(Loaded) {
    useTheme = Mod::get()->getSettingValue<bool>("geode-menu-colors");
    listenForSettingChanges<bool>("geode-menu-colors", [](bool value) { useTheme = value; });
}

void menuTheme::styleMainMenu(CCNode* screen) {
    if (!enabled()) return;
    auto menu = screen->getChildByID("bottom-menu");
    if (!menu) return;
    auto item = typeinfo_cast<CCMenuItemSpriteExtra*>(menu->getChildByID("settings-button"));
    if (!item || !item->getNormalImage()) return;

    auto size = item->getContentSize();
    auto gear = CircleButtonSprite::createWithSpriteFrameName(
        "geode.loader/settings.png", 1.f, CircleBaseColor::DarkPurple, CircleBaseSize::Medium
    );
    if (!gear || gear->getContentWidth() <= 0.f) return;
    gear->setScale(size.width / gear->getContentWidth());
    item->setNormalImage(gear);
    item->setContentSize(size);
    gear->setPosition({size.width / 2, size.height / 2});
}

// Keep the original nodes, hit targets, actions and z-order intact.
void menuTheme::apply(CCNode* screen) {
    if (!enabled()) return;
    tint(screen, "level-search-bg", search);
    for (auto id : {"level-search-bar-bg", "level-name-background", "description-background"})
        tint(screen, id, inset);
    for (auto id : {"quick-search-bg", "difficulty-filters-bg", "length-filters-bg",
                    "select-background", "title-background"})
        tint(screen, id, panel);
    for (auto id : {"quick-search-menu", "search-button-menu", "other-filter-menu"})
        styleButtons(screen->getChildByID(id));
}

class $modify(GeodifyOptions, OptionsLayer) {
    void customSetup() {
        OptionsLayer::customSetup();
        if (enabled() && m_mainLayer) {
            for (auto child : CCArrayExt<CCNode*>(m_mainLayer->getChildren()))
                if (auto menu = typeinfo_cast<CCMenu*>(child)) styleButtons(menu);
        }
    }
};

class $modify(GeodifyDialogs, FLAlertLayer) {
    void show() {
        // MoreOptionsLayer::init is inlined on some platforms. At show time
        // the game has finished constructing the panel and its controls.
        if (enabled() && m_mainLayer && (typeid(*this) == typeid(FLAlertLayer) ||
            typeinfo_cast<MoreOptionsLayer*>(this) || typeinfo_cast<VideoOptionsLayer*>(this) ||
            typeinfo_cast<MoreSearchLayer*>(this) || typeinfo_cast<ProfilePage*>(this) ||
            typeinfo_cast<InfoLayer*>(this) || typeinfo_cast<LevelLeaderboard*>(this))) {
            auto bg = m_mainLayer->getChildByType<CCScale9Sprite>(0);
            if (bg && bg->getContentWidth() > 150.f && bg->getContentHeight() > 80.f) {
                auto size = bg->getContentSize();
                if (auto skin = CCSprite::create("geode.loader/GE_square01.png")) {
                    bg->setSpriteFrame(skin->displayFrame());
                    bg->setContentSize(size);
                    bg->setColor(ccWHITE);
                }
            }
            tint(m_mainLayer, "music-offset-background", inset);
            tint(m_mainLayer, "custom-song-id-input-bg", inset);
            tint(m_mainLayer, "icon-background", panel);
            tint(m_mainLayer, "desc-background", inset);
            styleButton(m_button1);
            styleButton(m_button2);
        }
        FLAlertLayer::show();
    }
};

class $modify(GeodifyLists, GJListLayer) {
    bool init(BoomListView* view, char const* title, ccColor4B color, float w, float h, int type) {
        bool themed = enabled() && color.a != 0;
        if (themed) color = {25, 17, 37, color.a};
        if (!GJListLayer::init(view, title, color, w, h, type)) return false;
        if (themed) styleFrame(this);
        return true;
    }
};

class $modify(GeodifyComments, GJCommentListLayer) {
    bool init(BoomListView* view, char const* title, ccColor4B color, float w, float h, bool blue) {
        bool themed = enabled() && color.a != 0;
        if (themed) color = {26, 25, 35, color.a};
        if (!GJCommentListLayer::init(view, title, color, w, h, blue)) return false;
        if (themed) styleFrame(this);
        return true;
    }
};

class $modify(GeodifyRows, CustomListView) {
    void loadCell(TableViewCell* cell, int index) {
        CustomListView::loadCell(cell, index);
        if (cell && cell->m_backgroundLayer && enabled() &&
            (typeinfo_cast<LevelCell*>(cell) || typeinfo_cast<LevelListCell*>(cell) ||
             typeinfo_cast<GJScoreCell*>(cell) || typeinfo_cast<GJLevelScoreCell*>(cell) ||
             typeinfo_cast<CommentCell*>(cell))) {
            cell->m_backgroundLayer->setColor(index % 2 ? panel : ccColor3B{39, 34, 50});
        }
    }
};
